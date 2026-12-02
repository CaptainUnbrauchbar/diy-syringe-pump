#pragma once
// I2C device models of the carrier v2 (fake_i2c.cpp) on the simulated bus (stub/Wire.h):
//   - TCA9555 at 0x20: power-on state output 0xFF, polarity 0, configuration 0xFF (all inputs with
//     their 100 kOhm pull-ups); the register pointer auto-increments inside its register pair.
//     Port 0: key matrix, columns P00-P02 (through 1 kOhm to J8), rows P03/P04 (10 kOhm pull-ups);
//     port 1: CHG_STAT, PWR_INT, WDT_EN (4.7 k pull-up), ALM_SET, ALM_CLR (10 k pull-downs),
//     ALM_STATE, INA_ALERT, LED_RED. Every byte written updates the pins at once, so a start-up order
//     that drives ALM_SET high for a moment arms the power-fail alarm (simpower counts the edge);
//   - INA226 at 0x40: 20 mOhm shunt in the battery path (+ = discharge), conversion time from CONFIG,
//     CVRF and the alert (bus under-voltage, latched or not) in MASK/ENABLE, ALERT active low on P16;
//   - FM24CL64B at 0x50: 8 KB, 2-byte address, sequential read and write with wrap at the end;
//     non-volatile: kept through every reset and power cycle until framErase().
// The 3.3 V devices start from their power-on state after a board power loss (simpower).
#include <stdint.h>

namespace simi2c {

constexpr uint8_t ADDR_EXPANDER = 0x20, ADDR_INA = 0x40, ADDR_FRAM = 0x50;
constexpr uint32_t FRAM_SIZE = 8192;

struct Expander {
  uint16_t out = 0xFFFF;      // output registers, bit i = P0i, bit 8 + i = P1i
  uint16_t pol = 0x0000;
  uint16_t cfg = 0xFFFF;      // 1 = input
  uint8_t ptr = 0;
  bool panelDiodes = false;   // 1N4148 at the keys in the v1 direction: only a low row pulls its column
  uint32_t shorts = 0;        // pin evaluations where two outputs drove different levels through keys
  uint32_t writes = 0;        // register bytes written
};

struct Ina {
  uint16_t config = 0x4127, cal = 0, maskEnable = 0, alertLimit = 0;
  int16_t shunt = 0, current = 0;
  uint16_t bus = 0, powerReg = 0;
  uint8_t ptr = 0;
  uint64_t nextConvUs = 0;
  bool alert = false;         // AFF
  uint32_t conversions = 0;
};

Expander& expander();
Ina& ina();
uint16_t levels();            // effective levels P00..P17 (bit i = P0i, bit 8 + i = P1i)
bool redLedOn();              // P17 output and high
bool inaAlertLow();           // ALERT pin asserted (active low)
void inaPowerOnReset();       // fault injection: the INA226 restarts (registers at their defaults)
uint8_t* fram();              // FRAM_SIZE bytes
void framErase();             // all 0x00, as a new chip
void reset();                 // devices attached at their addresses, power-on state (FRAM kept)

}  // namespace simi2c
