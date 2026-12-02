#pragma once
#include <Arduino.h>

// I2C0 of the carrier v2 (GP16 SDA, GP17 SCL, 400 kHz): TCA9555, INA226, FRAM. The only user of Wire;
// Wire1 must never be started, its default pins GP26/GP27 are the ADC inputs of this board.
// Every access is bounded by cfg::I2C_TIMEOUT_MS. A bus held low by a device is cleared by Wire
// itself on a timeout (9 SCL pulses, reset_with_timeout). The counters show the bus health in the
// service menu; a device that failed I2C_FAILS_OFFLINE times in a row counts as offline.
class I2cBus {
public:
  struct Stats {
    uint32_t ok = 0;
    uint32_t nack = 0;
    uint32_t timeout = 0;
  };

  void begin();
  bool probe(uint8_t addr);
  // Register access (TCA9555, INA226): one register pointer byte, repeated start for reads.
  bool writeReg(uint8_t addr, uint8_t reg, const uint8_t* data, size_t n);
  bool readReg(uint8_t addr, uint8_t reg, uint8_t* out, size_t n);
  // Memory access with a 2-byte address (FRAM), split into chunks of the Wire buffer.
  bool writeMem(uint8_t addr, uint16_t mem, const uint8_t* data, size_t n);
  bool readMem(uint8_t addr, uint16_t mem, uint8_t* out, size_t n);

  const Stats& stats() const { return stats_; }

private:
  bool count(uint8_t code);  // Wire return code -> statistics, true = ok

  Stats stats_;
};
