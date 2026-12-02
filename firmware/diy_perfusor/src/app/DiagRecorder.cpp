#include "DiagRecorder.h"
#include <math.h>

namespace diag {

namespace {
int16_t mv(float v) {
  const float r = roundf(v * 1000.0f);
  return static_cast<int16_t>(r > 32767.0f ? 32767 : r < 0.0f ? 0 : r);
}
}  // namespace

void Recorder::begin(DiagLog& log, uint32_t now) {
  log_ = &log;
  first_ = true;
  fastUntil_ = now + FAST_FOR_MS;
  lastSampleMs_ = now;
}

void Recorder::update(const Inputs& in, uint32_t now, float (*readTempC)()) {
  if (!log_ || !log_->enabled()) return;
  bool sampleNow = false;
  if (first_) {
    first_ = false;
    sampleNow = true;
  } else {
    const float pack = in.s.inaV > 1.0f ? in.s.inaV : in.s.vbatAdcV;
    if (in.s.mains != last_.s.mains) {
      log_->event(Ev::Mains, in.s.mains ? 1 : 0, mv(in.s.vinV), mv(pack));
      fastUntil_ = now + FAST_FOR_MS;
      sampleNow = true;
    }
    if (in.s.charger != last_.s.charger) {
      log_->event(Ev::Charger, last_.s.charger, in.s.charger);
      fastUntil_ = now + FAST_FOR_MS;
      sampleNow = true;
    }
    if (in.s.display != last_.s.display) log_->event(Ev::Display, last_.s.display, in.s.display);
    if (in.pumpState != last_.pumpState) log_->event(Ev::Pump, last_.pumpState, in.pumpState);
    if (in.mode != last_.mode) log_->event(Ev::Mode, last_.mode, in.mode, in.offReason);
    const uint16_t added = static_cast<uint16_t>(in.faults & ~last_.faults);
    if (added) {
      log_->event(Ev::Faults, static_cast<int16_t>(added), static_cast<int16_t>(in.faults),
                  static_cast<int16_t>(in.s.rawFaults));
    }
  }
  last_ = in;
  if (!sampleNow && now - lastSampleMs_ < (fast(now) ? FAST_MS : SLOW_MS)) return;
  lastSampleMs_ = now;
  Sample s = in.s;
  s.tempC = readTempC ? readTempC() : 0.0f;
  log_->sample(s);
}

}  // namespace diag
