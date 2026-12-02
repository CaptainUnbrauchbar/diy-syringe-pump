#pragma once
#include <stdint.h>

// The region of the Pico flash for the diagnostic log (app/DiagLog): the file system area of the board
// option "Flash Size: 4MB (Sketch: 3MB, FS: 1MB)", used raw (no file system). It survives firmware
// uploads. Without that option the region is empty and the log stays off.
//
// Erasing and programming stop the whole chip (the code runs from this flash): about 1 ms for a page,
// 30-400 ms for a sector, with the interrupts off. The caller decides when that is allowed (DiagLog:
// motor standing or slow). Reading is memory-mapped and free.
namespace logflash {

constexpr uint32_t SECTOR = 4096;
constexpr uint32_t PAGE = 256;

bool available();                                    // at least two sectors
uint32_t size();                                     // bytes, a multiple of SECTOR
const uint8_t* data();                               // memory-mapped read access
void erase(uint32_t offset);                         // one sector, offset a multiple of SECTOR
void program(uint32_t offset, const uint8_t* page);  // one page of PAGE bytes, offset a multiple of PAGE

}  // namespace logflash
