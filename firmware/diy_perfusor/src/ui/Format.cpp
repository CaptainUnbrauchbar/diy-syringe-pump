#include "Format.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <cmath>

namespace {

bool isNumber(float v) { return std::isfinite(v); }

// Half of the last shown digit: smaller values print as 0 (no "-0,00").
float zeroBelow(uint8_t decimals) {
  float h = 0.5f;
  for (uint8_t i = 0; i < decimals; i++) h *= 0.1f;
  return h;
}

void decimalComma(char* s) {
  for (; *s; s++)
    if (*s == '.') *s = ',';
}

const char* withUnit(char* buf, size_t n, float v, uint8_t decimals, const char* unit) {
  if (n == 0) return buf;
  if (!isNumber(v)) {
    snprintf(buf, n, "-- %s", unit);
    return buf;
  }
  if (fabsf(v) < zeroBelow(decimals)) v = 0;
  snprintf(buf, n, "%.*f %s", decimals, static_cast<double>(v), unit);
  decimalComma(buf);
  return buf;
}

}  // namespace

float valueGrid(float v) {
  const float a = fabsf(v);
  return a < 1 ? 0.01f : (a < 1000 ? 0.1f : 1.0f);
}

uint8_t valueDecimals(float v) {
  // Thresholds a half digit lower, so 0.999 shows as "1,0" and 999.97 as "1000".
  const float a = fabsf(v);
  return a < 0.995f ? 2 : (a < 999.95f ? 1 : 0);
}

const char* fmtNumber(char* buf, size_t n, float v, uint8_t decimals) {
  if (n == 0) return buf;
  if (!isNumber(v)) {
    snprintf(buf, n, "--");
    return buf;
  }
  if (fabsf(v) < zeroBelow(decimals)) v = 0;
  snprintf(buf, n, "%.*f", decimals, static_cast<double>(v));
  decimalComma(buf);
  return buf;
}

const char* fmtVolumeNum(char* buf, size_t n, float ml) { return fmtNumber(buf, n, ml, volumeDecimals(ml)); }
const char* fmtVolume(char* buf, size_t n, float ml) { return withUnit(buf, n, ml, volumeDecimals(ml), "ml"); }
const char* fmtRateNum(char* buf, size_t n, float mlH) { return fmtNumber(buf, n, mlH, rateDecimals(mlH)); }
const char* fmtRate(char* buf, size_t n, float mlH) { return withUnit(buf, n, mlH, rateDecimals(mlH), "ml/h"); }
const char* fmtForceNum(char* buf, size_t n, float N) { return fmtNumber(buf, n, N, 1); }
const char* fmtForce(char* buf, size_t n, float N) { return withUnit(buf, n, N, 1, "N"); }
const char* fmtPressureNum(char* buf, size_t n, float psi) { return fmtNumber(buf, n, psi, 1); }
const char* fmtPressure(char* buf, size_t n, float psi) { return withUnit(buf, n, psi, 1, "PSI"); }

const char* fmtDuration(char* buf, size_t n, uint32_t seconds) {
  if (n == 0) return buf;
  // Nearest minute (a program of 4 min 57 s reads "5 min"), below one minute "< 1 min".
  const uint32_t minutes = seconds < 60 ? 0 : (seconds + 30) / 60;
  if (minutes == 0) snprintf(buf, n, "< 1 min");
  else if (minutes < 60) snprintf(buf, n, "%u min", static_cast<unsigned>(minutes));
  else if (minutes < 100 * 60)
    snprintf(buf, n, "%u h %02u min", static_cast<unsigned>(minutes / 60), static_cast<unsigned>(minutes % 60));
  else snprintf(buf, n, "> 99 h");
  return buf;
}

const char* fmtDurationSec(char* buf, size_t n, uint32_t seconds) {
  if (n == 0) return buf;
  const unsigned h = static_cast<unsigned>(seconds / 3600), m = static_cast<unsigned>(seconds / 60 % 60),
                 s = static_cast<unsigned>(seconds % 60);
  if (seconds < 60) snprintf(buf, n, "%u s", s);
  else if (seconds < 3600) snprintf(buf, n, "%u min %02u s", m, s);
  else if (h < 100) snprintf(buf, n, "%u:%02u:%02u h", h, m, s);  // "h min s" does not fit a cell
  else snprintf(buf, n, "> 99 h");
  return buf;
}

const char* fmtHmm(char* buf, size_t n, uint32_t minutes) {
  if (n == 0) return buf;
  snprintf(buf, n, "%u:%02u", static_cast<unsigned>(minutes / 60), static_cast<unsigned>(minutes % 60));
  return buf;
}
