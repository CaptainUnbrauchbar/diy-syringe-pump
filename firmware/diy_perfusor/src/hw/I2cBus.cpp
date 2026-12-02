#include "I2cBus.h"
#include <Wire.h>
#include "../Config.h"
#include "../Pins.h"

namespace {
constexpr size_t CHUNK = 128;  // data bytes per transaction (Wire buffer 256)
}

void I2cBus::begin() {
  Wire.setSDA(pins::I2C_SDA);
  Wire.setSCL(pins::I2C_SCL);
  Wire.begin();
  Wire.setClock(cfg::I2C_HZ);
  Wire.setTimeout(cfg::I2C_TIMEOUT_MS, true);
}

bool I2cBus::count(uint8_t code) {
  if (code == 0) {
    stats_.ok++;
    return true;
  }
  if (code == 5) {
    stats_.timeout++;
  } else {
    stats_.nack++;
  }
  return false;
}

bool I2cBus::probe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return count(Wire.endTransmission());
}

bool I2cBus::writeReg(uint8_t addr, uint8_t reg, const uint8_t* data, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (n) Wire.write(data, n);
  return count(Wire.endTransmission());
}

bool I2cBus::readReg(uint8_t addr, uint8_t reg, uint8_t* out, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (!count(Wire.endTransmission(false))) return false;
  if (Wire.requestFrom(addr, n) != n) return count(4);
  for (size_t i = 0; i < n; i++) out[i] = static_cast<uint8_t>(Wire.read());
  return true;
}

bool I2cBus::writeMem(uint8_t addr, uint16_t mem, const uint8_t* data, size_t n) {
  while (n) {
    const size_t k = n < CHUNK ? n : CHUNK;
    Wire.beginTransmission(addr);
    Wire.write(static_cast<uint8_t>(mem >> 8));
    Wire.write(static_cast<uint8_t>(mem));
    Wire.write(data, k);
    if (!count(Wire.endTransmission())) return false;
    mem = static_cast<uint16_t>(mem + k);
    data += k;
    n -= k;
  }
  return true;
}

bool I2cBus::readMem(uint8_t addr, uint16_t mem, uint8_t* out, size_t n) {
  while (n) {
    const size_t k = n < CHUNK ? n : CHUNK;
    Wire.beginTransmission(addr);
    Wire.write(static_cast<uint8_t>(mem >> 8));
    Wire.write(static_cast<uint8_t>(mem));
    if (!count(Wire.endTransmission(false))) return false;
    if (Wire.requestFrom(addr, k) != k) return count(4);
    for (size_t i = 0; i < k; i++) out[i] = static_cast<uint8_t>(Wire.read());
    mem = static_cast<uint16_t>(mem + k);
    out += k;
    n -= k;
  }
  return true;
}
