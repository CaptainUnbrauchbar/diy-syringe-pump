#include "Ina226.h"
#include "../Config.h"
#include "../Pins.h"

namespace {
constexpr uint8_t REG_CONFIG = 0x00, REG_BUS = 0x02, REG_CURRENT = 0x04, REG_CAL = 0x05, REG_MASK = 0x06;
constexpr uint8_t REG_MANUFACTURER = 0xFE, REG_DIE = 0xFF;
constexpr uint16_t MASK_CVRF = 1u << 3;
constexpr uint32_t RETRY_MS = 2000;
constexpr uint32_t CHECK_MS = 1000;
}  // namespace

bool Ina226::read16(uint8_t reg, uint16_t& v) {
  uint8_t b[2] = {0, 0};
  if (!bus_->readReg(pins::I2C_INA226, reg, b, 2)) return false;
  v = static_cast<uint16_t>((b[0] << 8) | b[1]);
  return true;
}

bool Ina226::write16(uint8_t reg, uint16_t v) {
  const uint8_t b[2] = {static_cast<uint8_t>(v >> 8), static_cast<uint8_t>(v)};
  return bus_->writeReg(pins::I2C_INA226, reg, b, 2);
}

bool Ina226::setup() {
  uint16_t man = 0, die = 0;
  if (!read16(REG_MANUFACTURER, man) || !read16(REG_DIE, die) || man != 0x5449 || (die & 0xFFF0) != 0x2260) return false;
  return write16(REG_CAL, cfg::INA_CAL) && write16(REG_CONFIG, cfg::INA_CONFIG);
}

bool Ina226::begin(I2cBus& bus) {
  bus_ = &bus;
  online_ = setup();
  fails_ = online_ ? 0 : cfg::I2C_FAILS_OFFLINE;
  lastPoll_ = lastRetry_ = millis();
  return online_;
}

void Ina226::failed() {
  if (fails_ < 255) fails_++;
  if (fails_ >= cfg::I2C_FAILS_OFFLINE) online_ = false;
}

void Ina226::update() {
  if (!bus_) return;
  const uint32_t now = millis();
  if (!online_) {
    if (now - lastRetry_ < RETRY_MS) return;
    lastRetry_ = now;
    online_ = setup();
    if (online_) fails_ = 0;
    return;
  }
  if (now - lastPoll_ < cfg::INA_POLL_MS) return;
  lastPoll_ = now;
  if (now - lastCheck_ >= CHECK_MS) {
    lastCheck_ = now;
    uint16_t cal = 0;
    if (!read16(REG_CAL, cal)) {
      failed();
      return;
    }
    if (cal != cfg::INA_CAL) {  // restarted: registers at their defaults
      online_ = setup();
      return;
    }
  }
  uint16_t mask = 0;
  if (!read16(REG_MASK, mask)) {
    failed();
    return;
  }
  if (!(mask & MASK_CVRF)) return;  // no new value yet
  uint16_t cur = 0, bus = 0;
  if (!read16(REG_CURRENT, cur) || !read16(REG_BUS, bus)) {
    failed();
    return;
  }
  fails_ = 0;
  currentA_ = static_cast<int16_t>(cur) * cfg::INA_CURRENT_LSB_A * trim_;
  busV_ = bus * 0.00125f;
  samples_++;
  sampleMs_ = now;
}
