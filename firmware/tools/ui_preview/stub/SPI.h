#pragma once
#include <stdint.h>
#include "sim_dll.h"
struct SPIClass {
  void begin() {}
  bool setSCK(int) { return true; }
  bool setTX(int) { return true; }
  bool setRX(int) { return true; }
  bool setCS(int) { return true; }
};
extern SIM_DATA SPIClass SPI, SPI1;
