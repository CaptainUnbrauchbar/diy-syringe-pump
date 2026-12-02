#pragma once
#include <Arduino.h>
#include "I2cBus.h"

// FRAM FM24CL64B (0x50, 8 KB, Plan 3.11): no write delay, practically unlimited write cycles. The last
// byte is reserved for the presence test at boot (written and read back).
class Fram {
public:
  static constexpr uint16_t SIZE = 8192;
  static constexpr uint16_t TEST_ADDR = SIZE - 1;

  bool begin(I2cBus& bus);
  bool present() const { return present_; }
  bool read(uint16_t addr, void* buf, size_t n);
  bool write(uint16_t addr, const void* buf, size_t n);
  uint32_t errors() const { return errors_; }

private:
  I2cBus* bus_ = nullptr;
  bool present_ = false;
  uint32_t errors_ = 0;
};
