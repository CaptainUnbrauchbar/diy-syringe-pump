// Simulated I2C bus behind stub/Wire.h: a device registry by address, fault injection and bus time.
#include <Wire.h>
#include <Arduino.h>
#include "sim.h"

TwoWire Wire;
TwoWire Wire1;

namespace {

I2cDevice* g_dev[128] = {};
bool g_absent[128] = {};
bool g_stuck = false;
bool g_stuckTransient = false;
sim::I2cStats g_stats;

I2cDevice* deviceAt(uint8_t a) { return a < 128 && !g_absent[a] ? g_dev[a] : nullptr; }

}  // namespace

bool TwoWire::setSDA(uint8_t pin) {
  if (running_) return false;
  sda_ = pin;
  return true;
}

bool TwoWire::setSCL(uint8_t pin) {
  if (running_) return false;
  scl_ = pin;
  return true;
}

void TwoWire::begin() {
  running_ = true;
  txBegun_ = false;
  len_ = off_ = 0;
}

void TwoWire::end() {
  running_ = false;
  txBegun_ = false;
}

void TwoWire::setClock(uint32_t hz) { hz_ = hz ? hz : 100000; }

void TwoWire::setTimeout(uint32_t ms, bool resetWithTimeout) {
  timeoutFlag_ = false;
  timeoutMs_ = ms;
  resetWithTimeout_ = resetWithTimeout;
}

void TwoWire::busTime(size_t bytes) {
  const uint64_t us = (static_cast<uint64_t>(bytes) * 9u * 1000000u + hz_ - 1) / hz_ + 5u;  // + start/stop
  g_stats.busUs += us;
  delayMicroseconds(static_cast<uint32_t>(us));
}

bool TwoWire::timedOut() {
  if (!g_stuck) return false;
  g_stats.timeouts++;
  timeoutFlag_ = true;
  delay(timeoutMs_);
  if (resetWithTimeout_) {  // Wire.cpp _handleTimeout(): end(), 9 SCL pulses while SDA is low, begin()
    g_stats.recoveries++;
    delayMicroseconds(100);
    if (g_stuckTransient) g_stuck = false;
  }
  return true;
}

void TwoWire::beginTransmission(uint8_t address) {
  addr_ = address;
  len_ = off_ = 0;
  txBegun_ = true;
}

uint8_t TwoWire::endTransmission(bool) {
  if (!running_ || !txBegun_) return 4;
  txBegun_ = false;
  g_stats.transactions++;
  if (timedOut()) return 5;
  busTime(1 + len_);
  g_stats.bytes += static_cast<uint32_t>(1 + len_);
  I2cDevice* d = deviceAt(addr_);
  const size_t n = len_;
  len_ = 0;
  if (!d) {
    g_stats.nacks++;
    return n ? 4 : 2;
  }
  if (n == 0) return 0;  // probe
  if (!d->i2cWrite(buf_, n)) {
    g_stats.nacks++;
    return 4;
  }
  return 0;
}

size_t TwoWire::requestFrom(uint8_t address, size_t quantity, bool) {
  if (!running_ || txBegun_ || quantity == 0 || quantity > sizeof buf_) return 0;
  g_stats.transactions++;
  off_ = len_ = 0;
  if (timedOut()) return 0;
  busTime(1 + quantity);
  g_stats.bytes += static_cast<uint32_t>(1 + quantity);
  I2cDevice* d = deviceAt(address);
  if (!d || !d->i2cRead(buf_, quantity)) {
    g_stats.nacks++;
    return 0;
  }
  len_ = quantity;
  return len_;
}

size_t TwoWire::write(uint8_t data) {
  if (!running_ || !txBegun_ || len_ >= sizeof buf_) return 0;
  buf_[len_++] = data;
  return 1;
}

size_t TwoWire::write(const uint8_t* data, size_t quantity) {
  size_t n = 0;
  while (n < quantity && write(data[n])) n++;
  return n;
}

int TwoWire::available() { return txBegun_ ? 0 : static_cast<int>(len_ - off_); }

int TwoWire::read() { return !txBegun_ && off_ < len_ ? buf_[off_++] : -1; }

int TwoWire::peek() { return !txBegun_ && off_ < len_ ? buf_[off_] : -1; }

namespace sim {

void i2cAttach(uint8_t address, I2cDevice* dev) {
  if (address < 128) g_dev[address] = dev;
}

void i2cSetAbsent(uint8_t address, bool absent) {
  if (address < 128) g_absent[address] = absent;
}

void i2cSetStuck(bool stuck, bool transient) {
  g_stuck = stuck;
  g_stuckTransient = transient;
}

bool i2cAbsent(uint8_t address) { return address < 128 && g_absent[address]; }
bool i2cStuck() { return g_stuck; }

const I2cStats& i2cStats() { return g_stats; }
void i2cResetStats() { g_stats = I2cStats(); }

}  // namespace sim
