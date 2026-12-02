#include "DiagLoadCell.h"
#include <math.h>
#include "../hw/LoadCell.h"
#include "DiagLog.h"

namespace diag {

namespace {
int16_t clamp16(uint32_t v) { return static_cast<int16_t>(v > 32767u ? 32767u : v); }
int16_t x10(float v) {
  const long r = lroundf(v * 10.0f);
  return static_cast<int16_t>(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
}
}  // namespace

void LoadCellWatch::update(DiagLog& log, const LoadCell& lc, bool sensorAlarm, bool motorMoving, uint32_t now) {
  if (sensorAlarm && !alarm_) {
    const int32_t raw = lc.lastRead();
    log.event(Ev::LoadCell, lc.faultBits(), clamp16(lc.msSinceSample()), static_cast<int16_t>(raw >> 8),
              static_cast<int16_t>(raw & 0xFF), x10(lc.rateHz()), static_cast<int16_t>(lroundf(lc.nominalRateHz())),
              x10(lc.forceFastN()));
  }
  alarm_ = sensorAlarm;

  const uint32_t gaps = lc.gapCount();
  if (gaps != seenGaps_) {
    pending_ += gaps - seenGaps_;
    seenGaps_ = gaps;
    pendingLastMs_ = lc.lastGapMs();
    if (pendingLastMs_ > pendingLongestMs_) pendingLongestMs_ = pendingLastMs_;
    pendingMoving_ = pendingMoving_ || motorMoving;
  }
  if (pending_ && (!logged_ || now - loggedMs_ >= GAP_LOG_MS)) {
    log.event(Ev::LoadCellGap, clamp16(pendingLastMs_), clamp16(pending_), clamp16(pendingLongestMs_), x10(lc.rateHz()),
              static_cast<int16_t>(lroundf(lc.nominalRateHz())), pendingMoving_ ? 1 : 0);
    logged_ = true;
    loggedMs_ = now;
    pending_ = 0;
    pendingLongestMs_ = 0;
    pendingMoving_ = false;
  }
}

}  // namespace diag
