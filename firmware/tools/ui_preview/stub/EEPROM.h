#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "sim_dll.h"
// Flash-emulated EEPROM with real storage (see sim::eepromData), so settings survive a simulated
// reboot and the migration from older settings versions can be tested.
struct EEPROMStub {
  static constexpr size_t CAPACITY = 4096;
  static uint8_t* data();
  void begin(size_t size) { size_ = size < CAPACITY ? size : CAPACITY; }
  size_t length() const { return size_; }
  uint8_t read(int a) const { return data()[a]; }
  void write(int a, uint8_t v) { data()[a] = v; }
  template <class T> T& get(int a, T& t) {
    memcpy(&t, data() + a, sizeof t);
    return t;
  }
  template <class T> const T& put(int a, const T& t) {
    memcpy(data() + a, &t, sizeof t);
    return t;
  }
  bool commit();
  size_t size_ = 512;
};
extern SIM_DATA EEPROMStub EEPROM;
