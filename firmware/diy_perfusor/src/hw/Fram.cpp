#include "Fram.h"
#include "../Pins.h"

bool Fram::begin(I2cBus& bus) {
  bus_ = &bus;
  present_ = false;
  uint8_t old = 0;
  if (!bus.readMem(pins::I2C_FRAM, TEST_ADDR, &old, 1)) return false;
  const uint8_t probe = static_cast<uint8_t>(old ^ 0xA5);
  uint8_t back = 0;
  present_ = bus.writeMem(pins::I2C_FRAM, TEST_ADDR, &probe, 1) && bus.readMem(pins::I2C_FRAM, TEST_ADDR, &back, 1) &&
             back == probe;
  return present_;
}

bool Fram::read(uint16_t addr, void* buf, size_t n) {
  if (!present_ || addr + n > SIZE) return false;
  if (bus_->readMem(pins::I2C_FRAM, addr, static_cast<uint8_t*>(buf), n)) return true;
  errors_++;
  return false;
}

bool Fram::write(uint16_t addr, const void* buf, size_t n) {
  if (!present_ || addr + n > TEST_ADDR) return false;
  if (bus_->writeMem(pins::I2C_FRAM, addr, static_cast<const uint8_t*>(buf), n)) return true;
  errors_++;
  return false;
}
