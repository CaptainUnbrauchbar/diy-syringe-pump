#include "PortExpander.h"
#include "../Config.h"
#include "../Pins.h"

namespace {

constexpr uint8_t REG_IN0 = 0, REG_OUT0 = 2, REG_CFG0 = 6;
constexpr uint8_t COLS = 0x07, ROWS = 0x18;  // P00-P02, P03-P04
// Port 1: P10 CHG_STAT, P11 PWR_INT in; P12 WDT_EN, P13 ALM_SET, P14 ALM_CLR out; P15 ALM_STATE,
// P16 INA_ALERT in; P17 LED_RED out.
constexpr uint8_t CFG1 = 0x63;
// At rest the driving lines of the matrix are outputs at low (the output register of port 0 stays 0).
constexpr uint8_t CFG0_IDLE = cfg::KEY_SCAN_ROWS ? static_cast<uint8_t>(0xFF & ~ROWS) : static_cast<uint8_t>(0xFF & ~COLS);
// Port 1 after power-on as the firmware wants it: watchdog off (WDT_EN high), alarm lines low, LED off.
constexpr uint8_t OUT1_COLD = static_cast<uint8_t>(1u << (pins::xp::WDT_EN - 8));

uint8_t popcount(uint8_t v) {
  uint8_t n = 0;
  for (; v; v &= static_cast<uint8_t>(v - 1)) n++;
  return n;
}

}  // namespace

uint8_t PortExpander::cfgFailsOffline() { return cfg::I2C_FAILS_OFFLINE; }

bool PortExpander::begin(I2cBus& bus) {
  bus_ = &bus;
  uint8_t c[2] = {0xFF, 0xFF};
  if (!bus.readReg(pins::I2C_EXPANDER, REG_CFG0, c, 2)) {
    fails_ = cfgFailsOffline();
    return false;
  }
  warm_ = !(c[0] == 0xFF && c[1] == 0xFF);
  out1_ = OUT1_COLD;
  if (warm_) {
    uint8_t o[2] = {0, 0};
    if (bus.readReg(pins::I2C_EXPANDER, REG_OUT0, o, 2)) {
      const uint8_t wdt = bit1(WDT_EN_BIT);
      out1_ = static_cast<uint8_t>((out1_ & ~wdt) | (o[1] & wdt));  // a running watchdog stays on
    }
  }
  if (!setup()) return false;
  lastPoll_ = lastCheck_ = millis();
  poll(lastPoll_);
  // ~INT already low at the start belongs to a press from before this boot: switching off with the
  // adapter plugged reboots into the charge display within about half a second, while the key is
  // usually still held, and the LTC2955 keeps ~INT low as long as it is held. That press must not
  // switch the pump on again; the key counts again after a release. Nothing is lost by this: after a
  // turn-on by the key the LTC2955 ignores the same press (datasheet, "Operation", after Figure 1).
  if (!input(pins::xp::PWR_INT)) pwrDown_ = true;
  return ok();
}

bool PortExpander::setup() {
  const uint8_t out[2] = {0x00, out1_};
  const uint8_t cf[2] = {CFG0_IDLE, CFG1};
  if (!bus_->writeReg(pins::I2C_EXPANDER, REG_OUT0, out, 2) || !bus_->writeReg(pins::I2C_EXPANDER, REG_CFG0, cf, 2)) {
    failed();
    return false;
  }
  out1Dirty_ = false;
  fails_ = 0;
  return true;
}

void PortExpander::failed() {
  if (fails_ < 255) fails_++;
  if (!ok()) {  // offline: no keys, no stale press
    keyMask_ = 0;
    pwrLowPolls_ = 0;
    pwrDown_ = false;
  }
}

bool PortExpander::writeCfg0(uint8_t v) { return bus_->writeReg(pins::I2C_EXPANDER, REG_CFG0, &v, 1); }

bool PortExpander::readIn0(uint8_t& v) { return bus_->readReg(pins::I2C_EXPANDER, REG_IN0, &v, 1); }

// One driving line at a time; the lines read low belong to pressed keys of that line.
bool PortExpander::scanKeys(uint8_t& mask) {
  mask = 0;
  for (uint8_t d = 0; d < (cfg::KEY_SCAN_ROWS ? 2 : 3); d++) {
    const uint8_t drive = cfg::KEY_SCAN_ROWS ? static_cast<uint8_t>(1u << (3 + d)) : static_cast<uint8_t>(1u << d);
    const uint8_t cfg0 = static_cast<uint8_t>(0xFF & ~drive);
    uint8_t in = 0xFF;
    if (!writeCfg0(cfg0) || !readIn0(in)) return false;
    for (uint8_t s = 0; s < (cfg::KEY_SCAN_ROWS ? 3 : 2); s++) {
      const uint8_t senseBit = cfg::KEY_SCAN_ROWS ? s : static_cast<uint8_t>(3 + s);
      if (in & (1u << senseBit)) continue;
      const uint8_t row = cfg::KEY_SCAN_ROWS ? d : s;
      const uint8_t col = cfg::KEY_SCAN_ROWS ? s : d;
      mask = static_cast<uint8_t>(mask | (1u << (row * 3 + col)));
    }
  }
  return writeCfg0(CFG0_IDLE);
}

void PortExpander::poll(uint32_t now) {
  if (!bus_) return;
  if (polls_ > 0 && now - lastPoll_ > maxGap_) maxGap_ = now - lastPoll_;
  lastPoll_ = now;
  polls_++;
  if (!ok() || now - lastCheck_ >= cfg::EXP_CHECK_MS) {  // restarted (power-on state) or back after a fault
    lastCheck_ = now;
    uint8_t c[2] = {0, 0};
    if (!bus_->readReg(pins::I2C_EXPANDER, REG_CFG0, c, 2)) {
      failed();
      return;
    }
    if (c[0] != CFG0_IDLE || c[1] != CFG1) {
      reinits_++;
      if (!setup()) return;
    }
  }
  if (out1Dirty_) {
    if (!bus_->writeReg(pins::I2C_EXPANDER, REG_OUT0 + 1, &out1_, 1)) {
      failed();
      return;
    }
    out1Dirty_ = false;
  }
  uint8_t in[2] = {0xFF, 0xFF};
  if (!bus_->readReg(pins::I2C_EXPANDER, REG_IN0, in, 2)) {
    failed();
    return;
  }
  fails_ = 0;
  inputs_ = static_cast<uint16_t>(in[0] | (in[1] << 8));
  const uint8_t sense = cfg::KEY_SCAN_ROWS ? COLS : ROWS;
  if ((in[0] & sense) == sense) {
    keyMask_ = 0;
  } else {
    uint8_t mask = 0;
    if (!scanKeys(mask)) {
      failed();
      return;
    }
    if (popcount(mask) <= 2) keyMask_ = mask;  // more: possibly a ghost key, keep the last state
  }
  // Power key: ~INT low in a row of polls
  if (!input(pins::xp::PWR_INT)) {
    if (pwrLowPolls_ < 255) pwrLowPolls_++;
    if (pwrLowPolls_ >= cfg::PWR_INT_CONFIRM_POLLS && !pwrDown_) {
      pwrDown_ = true;
      pwrPress_ = true;
    }
  } else {
    pwrLowPolls_ = 0;
    pwrDown_ = false;
  }
}

void PortExpander::update() {
  const uint32_t now = millis();
  if (now - lastPoll_ >= cfg::EXP_POLL_MS) poll(now);
}

void PortExpander::pollSoon() {
  const uint32_t now = millis();
  if (now - lastPoll_ >= cfg::EXP_POLL_MIN_MS) poll(now);
}

bool PortExpander::takePowerKeyPress() {
  const bool p = pwrPress_;
  pwrPress_ = false;
  return p;
}

void PortExpander::setOutput(uint8_t bit, bool high) {
  if (bit < 8 || bit > 15) return;
  const uint8_t m = bit1(bit);
  const uint8_t v = high ? static_cast<uint8_t>(out1_ | m) : static_cast<uint8_t>(out1_ & ~m);
  if (v == out1_ && !out1Dirty_) return;
  out1_ = v;
  if (!bus_ || !bus_->writeReg(pins::I2C_EXPANDER, REG_OUT0 + 1, &out1_, 1)) {
    out1Dirty_ = true;  // written with the next poll
    if (bus_) failed();
    return;
  }
  out1Dirty_ = false;
}
