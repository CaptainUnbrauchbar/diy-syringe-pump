#pragma once
#include <stddef.h>
#include <stdint.h>
#include "sim_dll.h"
// I2C of the simulated board with the TwoWire API of arduino-pico 6.2 (libraries/Wire). Return codes
// as in its Wire.cpp: endTransmission() 0 = ok, 2 = no ACK of a probe (0-byte write), 4 = NACK or
// bus not running, 5 = timeout; requestFrom() returns 0 on a NACK or a timeout. Transactions go to
// the device models registered with sim::i2cAttach() (sim.h) and take the bus time (9 bit times per
// byte plus start and stop); the repeating timers run meanwhile, like interrupts on the chip.
class TwoWire {
public:
  bool setSDA(uint8_t pin);
  bool setSCL(uint8_t pin);
  void begin();
  void end();
  void setClock(uint32_t hz);
  void setTimeout(uint32_t ms = 25, bool resetWithTimeout = false);
  bool getTimeoutFlag() const { return timeoutFlag_; }
  void clearTimeoutFlag() { timeoutFlag_ = false; }

  void beginTransmission(uint8_t address);
  uint8_t endTransmission(bool stopBit = true);
  size_t requestFrom(uint8_t address, size_t quantity, bool stopBit = true);
  size_t write(uint8_t data);
  size_t write(const uint8_t* data, size_t quantity);
  int available();
  int read();
  int peek();
  void flush() {}

  // For the simulation only.
  uint8_t sdaPin() const { return sda_; }
  uint8_t sclPin() const { return scl_; }
  bool running() const { return running_; }
  uint32_t clockHz() const { return hz_; }

private:
  bool timedOut();  // bus stuck: wait the timeout, recover if set up so; true = the transaction failed
  void busTime(size_t bytes);

  uint8_t sda_ = 4, scl_ = 5;  // arduino-pico defaults of Wire (I2C0) on the Pico boards
  bool running_ = false;
  uint32_t hz_ = 100000;
  uint32_t timeoutMs_ = 25;
  bool resetWithTimeout_ = false;
  bool timeoutFlag_ = false;
  bool txBegun_ = false;
  uint8_t addr_ = 0;
  uint8_t buf_[256] = {};
  size_t len_ = 0;
  size_t off_ = 0;
};

extern SIM_DATA TwoWire Wire;   // I2C0
extern SIM_DATA TwoWire Wire1;  // I2C1 (defaults GP26/GP27 on the Pico boards: the ADC pins of this board)
