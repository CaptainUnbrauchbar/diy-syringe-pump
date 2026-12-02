// I2C device models of the carrier v2, see fake_i2c.h.
#include "fake_i2c.h"
#include <math.h>
#include <string.h>
#include <Arduino.h>
#include "fake_power.h"
#include "sim.h"

namespace {

using simi2c::Expander;
using simi2c::Ina;

// --- TCA9555 ---------------------------------------------------------------------------------

// Port bits (Plan 3.12)
constexpr int P_COL0 = 0, P_ROW0 = 3, P_CHG_STAT = 8, P_PWR_INT = 9, P_WDT_EN = 10, P_ALM_SET = 11, P_ALM_CLR = 12,
              P_ALM_STATE = 13, P_INA_ALERT = 14, P_LED_RED = 15;

Expander g_exp;
uint32_t g_expGen = 0;

bool isOutput(int bit) { return !((g_exp.cfg >> bit) & 1u); }
bool outHigh(int bit) { return (g_exp.out >> bit) & 1u; }

// Key matrix: nodes 0-2 = columns P00-P02, 3-4 = rows P03/P04. Key i sits at row i / 3, column i % 3
// (row-major as in hw/Buttons.cpp).
void matrixLevels(bool level[5], bool countShorts) {
  bool driven[5];
  for (int n = 0; n < 5; n++) {
    driven[n] = isOutput(P_COL0 + n);
    level[n] = driven[n] ? outHigh(P_COL0 + n) : true;  // undriven: pull-up (internal 100 k, rows 10 k)
  }
  bool shortSeen = false;
  if (g_exp.panelDiodes) {
    // Anode at the column, cathode at the row: a low row pulls its column low, not the other way.
    for (int k = 0; k < 6; k++) {
      if (!sim::keyIsDown(static_cast<Key>(k))) continue;
      const int r = 3 + k / 3, c = k % 3;
      if (level[r]) continue;
      if (driven[c] && level[c]) shortSeen = true;
      else level[c] = false;
    }
  } else {
    // Without diodes a key joins its row and column; a group is low if one of them drives low.
    int group[5] = {0, 1, 2, 3, 4};
    auto root = [&](int n) {
      while (group[n] != n) n = group[n];
      return n;
    };
    for (int k = 0; k < 6; k++) {
      if (!sim::keyIsDown(static_cast<Key>(k))) continue;
      const int a = root(3 + k / 3), b = root(k % 3);
      if (a != b) group[a] = b;
    }
    for (int g = 0; g < 5; g++) {
      bool anyLow = false, anyHigh = false;
      for (int n = 0; n < 5; n++) {
        if (root(n) != g || !driven[n]) continue;
        if (outHigh(P_COL0 + n)) anyHigh = true;
        else anyLow = true;
      }
      if (anyLow && anyHigh) shortSeen = true;
      if (!anyLow) continue;
      for (int n = 0; n < 5; n++) {
        if (root(n) == g && !driven[n]) level[n] = false;
      }
    }
  }
  if (shortSeen && countShorts) g_exp.shorts++;
}

void expanderPowerOn() {
  const bool diodes = g_exp.panelDiodes;
  const uint32_t shorts = g_exp.shorts, writes = g_exp.writes;
  g_exp = Expander();
  g_exp.panelDiodes = diodes;
  g_exp.shorts = shorts;
  g_exp.writes = writes;
}

uint16_t pinLevels(bool countShorts) {
  bool m[5];
  matrixLevels(m, countShorts);
  uint16_t ext = 0xFFFF;  // P05-P07 and P17: pull-ups
  for (int n = 0; n < 5; n++) {
    if (!m[n]) ext = static_cast<uint16_t>(ext & ~(1u << (P_COL0 + n)));
  }
  auto set = [&](int bit, bool high) {
    if (!high) ext = static_cast<uint16_t>(ext & ~(1u << bit));
  };
  set(P_CHG_STAT, simpower::statHigh());
  set(P_PWR_INT, simpower::intHigh());
  set(P_ALM_SET, false);  // 10 k pull-down beats the internal 100 k pull-up
  set(P_ALM_CLR, false);
  set(P_ALM_STATE, simpower::almStateHigh());
  set(P_INA_ALERT, !simi2c::inaAlertLow());
  uint16_t lv = 0;
  for (int b = 0; b < 16; b++) {
    const bool high = isOutput(b) ? (b < 5 ? m[b] : outHigh(b)) : ((ext >> b) & 1u);
    if (high) lv = static_cast<uint16_t>(lv | (1u << b));
  }
  return lv;
}

void publishOutputs();

void checkExpanderPower() {
  const uint32_t gen = simpower::powerGeneration();
  if (gen == g_expGen) return;
  g_expGen = gen;
  expanderPowerOn();
  publishOutputs();
}

void publishOutputs() {
  const uint16_t lv = pinLevels(true);
  simpower::expanderOutputs((lv >> P_WDT_EN) & 1u, (lv >> P_ALM_SET) & 1u, (lv >> P_ALM_CLR) & 1u);
}

struct ExpanderDevice : I2cDevice {
  bool i2cWrite(const uint8_t* d, size_t n) override {
    checkExpanderPower();
    if (n == 0) return true;
    g_exp.ptr = static_cast<uint8_t>(d[0] & 7u);
    for (size_t i = 1; i < n; i++) {
      const uint8_t reg = g_exp.ptr;
      const int shift = (reg & 1u) ? 8 : 0;
      const uint16_t mask = static_cast<uint16_t>(0xFFu << shift);
      const uint16_t v = static_cast<uint16_t>(d[i] << shift);
      if (reg == 2 || reg == 3) g_exp.out = static_cast<uint16_t>((g_exp.out & ~mask) | v);
      if (reg == 4 || reg == 5) g_exp.pol = static_cast<uint16_t>((g_exp.pol & ~mask) | v);
      if (reg == 6 || reg == 7) g_exp.cfg = static_cast<uint16_t>((g_exp.cfg & ~mask) | v);
      g_exp.writes++;
      g_exp.ptr = static_cast<uint8_t>(reg ^ 1u);  // stays inside its pair
      publishOutputs();                           // the pins change after every byte
    }
    return true;
  }
  bool i2cRead(uint8_t* d, size_t n) override {
    checkExpanderPower();
    for (size_t i = 0; i < n; i++) {
      const uint8_t reg = g_exp.ptr;
      const int shift = (reg & 1u) ? 8 : 0;
      uint16_t v = 0;
      switch (reg >> 1) {
        case 0: v = static_cast<uint16_t>(pinLevels(true) ^ g_exp.pol); break;
        case 1: v = g_exp.out; break;
        case 2: v = g_exp.pol; break;
        default: v = g_exp.cfg; break;
      }
      d[i] = static_cast<uint8_t>(v >> shift);
      g_exp.ptr = static_cast<uint8_t>(reg ^ 1u);
    }
    return true;
  }
} g_expanderDev;

// --- INA226 ----------------------------------------------------------------------------------

constexpr double R_SHUNT = 0.020;
constexpr uint16_t CT_US[8] = {140, 204, 332, 588, 1100, 2116, 4156, 8244};
constexpr uint16_t AVG_N[8] = {1, 4, 16, 64, 128, 256, 512, 1024};
constexpr uint16_t ME_BUL = 1u << 12, ME_AFF = 1u << 4, ME_CVRF = 1u << 3, ME_APOL = 1u << 1, ME_LEN = 1u << 0;

Ina g_ina;
uint32_t g_inaGen = 0;

uint64_t inaPeriodUs() {
  const uint16_t c = g_ina.config;
  const uint64_t ct = static_cast<uint64_t>(CT_US[(c >> 6) & 7u]) + CT_US[(c >> 3) & 7u];
  return ct * AVG_N[(c >> 9) & 7u];
}

bool inaContinuous() { return (g_ina.config & 7u) >= 5; }

void inaPowerOn() {
  const uint32_t conv = g_ina.conversions;
  g_ina = Ina();
  g_ina.conversions = conv;
  g_ina.nextConvUs = sim::nowUs() + inaPeriodUs();
}

void inaConvert() {
  const double i = simpower::shuntA();
  const double sh = i * R_SHUNT / 2.5e-6;
  g_ina.shunt = static_cast<int16_t>(sh > 32767 ? 32767 : sh < -32768 ? -32768 : lround(sh));
  const double b = simpower::vbatChgV() / 1.25e-3;
  g_ina.bus = static_cast<uint16_t>(b < 0 ? 0 : b > 32767 ? 32767 : lround(b));
  const int32_t cur = static_cast<int32_t>(g_ina.shunt) * g_ina.cal / 2048;
  g_ina.current = static_cast<int16_t>(cur > 32767 ? 32767 : cur < -32768 ? -32768 : cur);
  const int32_t pw = (cur < 0 ? -cur : cur) * static_cast<int32_t>(g_ina.bus) / 20000;
  g_ina.powerReg = static_cast<uint16_t>(pw > 65535 ? 65535 : pw);
  g_ina.maskEnable = static_cast<uint16_t>(g_ina.maskEnable | ME_CVRF);
  g_ina.conversions++;
  const bool cond = (g_ina.maskEnable & ME_BUL) && g_ina.bus < g_ina.alertLimit;
  if (g_ina.maskEnable & ME_LEN) g_ina.alert = g_ina.alert || cond;
  else g_ina.alert = cond;
}

void inaUpdate() {
  const uint32_t gen = simpower::powerGeneration();
  if (gen != g_inaGen) {
    g_inaGen = gen;
    inaPowerOn();
  }
  if (!inaContinuous()) return;
  const uint64_t now = sim::nowUs();
  if (now < g_ina.nextConvUs) return;
  const uint64_t p = inaPeriodUs();
  g_ina.nextConvUs += ((now - g_ina.nextConvUs) / p + 1) * p;
  inaConvert();
}

uint16_t inaRegister(uint8_t reg) {
  switch (reg) {
    case 0x00: return g_ina.config;
    case 0x01: return static_cast<uint16_t>(g_ina.shunt);
    case 0x02: return g_ina.bus;
    case 0x03: return g_ina.powerReg;
    case 0x04: return static_cast<uint16_t>(g_ina.current);
    case 0x05: return g_ina.cal;
    case 0x06: {
      uint16_t v = static_cast<uint16_t>(g_ina.maskEnable & ~ME_AFF);
      if (g_ina.alert) v = static_cast<uint16_t>(v | ME_AFF);
      // Reading MASK/ENABLE clears CVRF and, in latch mode, the alert.
      g_ina.maskEnable = static_cast<uint16_t>(g_ina.maskEnable & ~ME_CVRF);
      if (g_ina.maskEnable & ME_LEN) g_ina.alert = false;
      return v;
    }
    case 0x07: return g_ina.alertLimit;
    case 0xFE: return 0x5449;  // "TI"
    case 0xFF: return 0x2260;
    default: return 0;
  }
}

struct InaDevice : I2cDevice {
  bool i2cWrite(const uint8_t* d, size_t n) override {
    inaUpdate();
    if (n == 0) return true;
    g_ina.ptr = d[0];
    if (n < 3) return true;
    const uint16_t v = static_cast<uint16_t>((d[1] << 8) | d[2]);
    switch (g_ina.ptr) {
      case 0x00:
        if (v & 0x8000u) {  // RST: all registers to their defaults
          inaPowerOn();
          return true;
        }
        g_ina.config = v;
        g_ina.nextConvUs = sim::nowUs() + inaPeriodUs();  // a write starts a new conversion
        break;
      case 0x05: g_ina.cal = static_cast<uint16_t>(v & 0x7FFFu); break;
      case 0x06: g_ina.maskEnable = static_cast<uint16_t>((v & 0xFC03u) | (g_ina.maskEnable & ME_CVRF)); break;
      case 0x07: g_ina.alertLimit = v; break;
      default: return true;  // read-only: ignored
    }
    return true;
  }
  bool i2cRead(uint8_t* d, size_t n) override {
    inaUpdate();
    const uint16_t v = inaRegister(g_ina.ptr);
    for (size_t i = 0; i < n; i++) d[i] = i == 0 ? static_cast<uint8_t>(v >> 8) : i == 1 ? static_cast<uint8_t>(v) : 0xFF;
    return true;
  }
} g_inaDev;

// --- FM24CL64B -------------------------------------------------------------------------------

uint8_t g_fram[simi2c::FRAM_SIZE];
bool g_framInit = false;
uint16_t g_framPtr = 0;

void framInit() {
  if (g_framInit) return;
  g_framInit = true;
  memset(g_fram, 0, sizeof g_fram);
}

struct FramDevice : I2cDevice {
  bool i2cWrite(const uint8_t* d, size_t n) override {
    framInit();
    if (n < 2) return true;  // the address must be complete (a probe or a lone byte writes nothing)
    g_framPtr = static_cast<uint16_t>(((d[0] << 8) | d[1]) & (simi2c::FRAM_SIZE - 1));
    for (size_t i = 2; i < n; i++) {
      g_fram[g_framPtr] = d[i];
      g_framPtr = static_cast<uint16_t>((g_framPtr + 1) & (simi2c::FRAM_SIZE - 1));
    }
    return true;
  }
  bool i2cRead(uint8_t* d, size_t n) override {
    framInit();
    for (size_t i = 0; i < n; i++) {
      d[i] = g_fram[g_framPtr];
      g_framPtr = static_cast<uint16_t>((g_framPtr + 1) & (simi2c::FRAM_SIZE - 1));
    }
    return true;
  }
} g_framDev;

}  // namespace

namespace simi2c {

Expander& expander() { return g_exp; }

Ina& ina() {
  inaUpdate();
  return g_ina;
}

uint16_t levels() {
  checkExpanderPower();
  return pinLevels(false);
}

bool redLedOn() {
  checkExpanderPower();
  return isOutput(P_LED_RED) && outHigh(P_LED_RED);
}

bool inaAlertLow() {
  inaUpdate();
  const bool activeHigh = (g_ina.maskEnable & ME_APOL) != 0;
  return g_ina.alert && !activeHigh;
}

void inaPowerOnReset() { inaPowerOn(); }

uint8_t* fram() {
  framInit();
  return g_fram;
}

void framErase() {
  g_framInit = true;
  memset(g_fram, 0, sizeof g_fram);
  g_framPtr = 0;
}

void reset() {
  framInit();
  g_exp = Expander();
  g_expGen = simpower::powerGeneration();
  g_inaGen = g_expGen;
  inaPowerOn();
  g_ina.conversions = 0;
  sim::i2cAttach(ADDR_EXPANDER, &g_expanderDev);
  sim::i2cAttach(ADDR_INA, &g_inaDev);
  sim::i2cAttach(ADDR_FRAM, &g_framDev);
  for (uint8_t a : {ADDR_EXPANDER, ADDR_INA, ADDR_FRAM}) sim::i2cSetAbsent(a, false);
  sim::i2cSetStuck(false);
  sim::i2cResetStats();
  publishOutputs();
}

}  // namespace simi2c
