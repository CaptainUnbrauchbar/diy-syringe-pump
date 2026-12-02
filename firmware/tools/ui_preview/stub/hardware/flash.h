#pragma once
#include <stddef.h>
#include <stdint.h>
// Flash of the simulated Pico: only the region of the diagnostic log exists (hw/LogFlash), a RAM
// array in the stubs (1 MB, erased = 0xFF) that survives simulated reboots until sim::logFlashReset().
// Offsets count from the start of that region. Programming only clears bits, as in a NOR flash.
#define LOGFLASH_SIM 1
#define XIP_BASE 0u
#define FLASH_SECTOR_SIZE 4096u
#define FLASH_PAGE_SIZE 256u
void flash_range_erase(uint32_t flash_offs, size_t count);
void flash_range_program(uint32_t flash_offs, const uint8_t* data, size_t count);
uint8_t* simLogFlashRegion();
uint32_t simLogFlashSize();
