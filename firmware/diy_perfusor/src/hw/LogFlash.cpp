#include "LogFlash.h"
#include <Arduino.h>
#include <hardware/flash.h>

#if defined(LOGFLASH_SIM)
// PC builds: the stub provides the region (a RAM array that survives simulated reboots).
namespace {
uint8_t* regionStart() { return simLogFlashRegion(); }
uint32_t regionSize() { return simLogFlashSize(); }
uint32_t regionOffset() { return 0; }
}  // namespace
#else
// Linker symbols of the arduino-pico core: the FS area of the board option "Flash Size".
extern uint8_t _FS_start;
extern uint8_t _FS_end;
namespace {
uint8_t* regionStart() { return &_FS_start; }
uint32_t regionSize() {
  const uint32_t n = static_cast<uint32_t>(&_FS_end - &_FS_start);
  return n - n % logflash::SECTOR;
}
uint32_t regionOffset() { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&_FS_start) - XIP_BASE); }
}  // namespace
#endif

namespace logflash {

bool available() { return regionSize() >= 2 * SECTOR; }

uint32_t size() { return regionSize(); }

const uint8_t* data() { return regionStart(); }

// As the core does it for the EEPROM emulation: interrupts off, the other core parked.
void erase(uint32_t offset) {
  if (!available() || offset % SECTOR != 0 || offset >= size()) return;
  noInterrupts();
  rp2040.idleOtherCore();
  flash_range_erase(regionOffset() + offset, SECTOR);
  rp2040.resumeOtherCore();
  interrupts();
}

void program(uint32_t offset, const uint8_t* page) {
  if (!available() || offset % PAGE != 0 || offset >= size()) return;
  noInterrupts();
  rp2040.idleOtherCore();
  flash_range_program(regionOffset() + offset, page, PAGE);
  rp2040.resumeOtherCore();
  interrupts();
}

}  // namespace logflash
