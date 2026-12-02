#pragma once
#include <stddef.h>
#include <stdint.h>

// Number formatting for the display (pure functions, no state, DESIGN.md 1.5): German style with
// a decimal comma, units ml, ml/h, min, h. Every function writes into buf (always terminated,
// shortened if n is too small) and returns buf, so it can be used inline:
//   char b[16]; p.text(r, fmtVolume(b, sizeof(b), ml), ...);
// NaN or infinity prints "--". Values that round to zero never show a minus sign.

// One grid for volumes and rates, shared by the display and the value editor, so a value looks
// the same everywhere: 0.01 below 1, 0.1 below 1000, 1 from 1000.
float valueGrid(float v);           // step of the grid at v (exact thresholds, for editing)
uint8_t valueDecimals(float v);     // decimals of the grid at v (after rounding, for display)
inline uint8_t volumeDecimals(float ml) { return valueDecimals(ml); }
inline uint8_t rateDecimals(float mlH) { return valueDecimals(mlH); }

const char* fmtNumber(char* buf, size_t n, float v, uint8_t decimals);   // "12,5"

const char* fmtVolumeNum(char* buf, size_t n, float ml);   // "38,2", "0,50"
const char* fmtVolume(char* buf, size_t n, float ml);      // "38,2 ml"
const char* fmtRateNum(char* buf, size_t n, float mlH);    // "5,0", "0,25", "1200"
const char* fmtRate(char* buf, size_t n, float mlH);       // "12,5 ml/h"
const char* fmtForceNum(char* buf, size_t n, float N);     // "12,3"
const char* fmtForce(char* buf, size_t n, float N);        // "12,3 N"
const char* fmtPressureNum(char* buf, size_t n, float psi);  // "8,2"
const char* fmtPressure(char* buf, size_t n, float psi);     // "8,2 PSI"

// Durations, rounded to the nearest minute (below 60 s "< 1 min"): "2 h 05 min", "45 min", "< 1 min"; from 100 h on
// "> 99 h" (keeps the text short; such times only occur with very low rates).
const char* fmtDuration(char* buf, size_t n, uint32_t seconds);
// To the second (the time left on the infusion screen, decided by the user 2026-10-28): "12 min 05 s",
// "45 s"; from one hour on as a clock "2:05:30 h" (h min s would not fit the cell); from 100 h on "> 99 h".
const char* fmtDurationSec(char* buf, size_t n, uint32_t seconds);
// Clock style for editors: minutes -> "1:05", "0:45", "99:59".
const char* fmtHmm(char* buf, size_t n, uint32_t minutes);
