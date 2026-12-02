#include "Program.h"
#include "../Config.h"

namespace {
float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
constexpr float CALC_TIME_MIN_S = 1.0f;  // a calculated time may be shorter than the editor minimum
}  // namespace

uint32_t Program::timeMinS() { return cfg::TIME_MIN_MIN * 60u; }
uint32_t Program::timeMaxS() { return cfg::TIME_MAX_MIN * 60u; }
float Program::rateMin() const { return cfg::RATE_MIN_ML_H < rateMax_ ? cfg::RATE_MIN_ML_H : rateMax_; }

void Program::setLimits(float maxRateMlH, float capacityMl) {
  rateMax_ = clampf(maxRateMlH, cfg::RATE_MIN_ML_H, cfg::RATE_MAX_ML_H);
  capacityMl_ = capacityMl > cfg::VOLUME_MIN_ML ? capacityMl : cfg::VOLUME_MIN_ML;
}

void Program::restore(float volumeMl, float timeS, float rateMlH, bool rateEditedLast, bool set) {
  volumeMl_ = volumeMl;
  timeS_ = timeS;
  rateMlH_ = rateMlH;
  rateEditedLast_ = rateEditedLast;
  set_ = set;
}

void Program::reset(float volumeMl, float rateMlH, float contentMl) {
  if (volumeMl <= 0.0f && contentMl < 0.0f) volumeMl = cfg::PROGRAM_VOLUME_UNKNOWN_ML;  // whole syringe needs the content
  // A default at or above the content is the whole syringe: the volume is the detected content and follows it
  // (priming), instead of a number clamped once (2026-11-28).
  if (volumeMl > 0.0f && contentMl >= cfg::VOLUME_MIN_ML && volumeMl >= contentMl - 1e-3f) volumeMl = 0.0f;
  volumeMl_ = volumeMl <= 0.0f ? 0.0f : clampf(volumeMl, cfg::VOLUME_MIN_ML, maxVolume(contentMl));
  rateMlH_ = clampf(rateMlH, rateMin(), rateMax_);
  rateEditedLast_ = true;
  recalc(contentMl);
  set_ = false;
}

uint32_t Program::timeS() const { return static_cast<uint32_t>(timeS_ + 0.5f); }

float Program::maxVolume(float contentMl) const {
  if (contentMl < 0.0f) return capacityMl_;
  return contentMl > cfg::VOLUME_MIN_ML ? contentMl : cfg::VOLUME_MIN_ML;
}

float Program::effectiveVolume(float contentMl) const {
  if (volumeMl_ > 0.0f) return volumeMl_;
  return contentMl > 0.0f ? contentMl : 0.0f;
}

bool Program::valid(float contentMl) const {
  const float v = effectiveVolume(contentMl);
  return v >= cfg::VOLUME_MIN_ML - 1e-4f && rateMlH_ >= rateMin() - 1e-4f && rateMlH_ <= rateMax_ + 1e-4f &&
         timeS_ > 0.0f;
}

bool Program::setVolume(float ml, float contentMl) {
  set_ = true;
  bool clamped = false;
  if (ml <= 0.0f) {
    if (contentMl < 0.0f) return true;  // whole syringe needs a known content: keep the old volume
    volumeMl_ = 0.0f;
  } else {
    const float v = clampf(ml, cfg::VOLUME_MIN_ML, maxVolume(contentMl));
    clamped = v != ml;
    volumeMl_ = v;
  }
  return recalc(contentMl) || clamped;
}

bool Program::setTime(uint32_t seconds, float contentMl) {
  set_ = true;
  const float t = clampf(static_cast<float>(seconds), static_cast<float>(timeMinS()), static_cast<float>(timeMaxS()));
  const bool clamped = t != static_cast<float>(seconds);
  timeS_ = t;
  rateEditedLast_ = false;
  return recalc(contentMl) || clamped;
}

bool Program::setRate(float mlH, float contentMl) {
  set_ = true;
  const float r = clampf(mlH, rateMin(), rateMax_);
  const bool clamped = r != mlH;
  rateMlH_ = r;
  rateEditedLast_ = true;
  return recalc(contentMl) || clamped;
}

bool Program::recalc(float contentMl) {
  const float v = effectiveVolume(contentMl);
  if (v <= 0.0f) return false;
  const float tMax = static_cast<float>(timeMaxS());
  bool clamped = false;
  if (rateEditedLast_) {
    timeS_ = v / rateMlH_ * 3600.0f;
    if (timeS_ > tMax) {  // too slow for the longest time: the rate follows
      timeS_ = tMax;
      rateMlH_ = clampf(v * 3600.0f / tMax, rateMin(), rateMax_);
      clamped = true;
    }
  } else {
    rateMlH_ = v * 3600.0f / timeS_;
    if (rateMlH_ > rateMax_ || rateMlH_ < rateMin()) {
      rateMlH_ = clampf(rateMlH_, rateMin(), rateMax_);
      timeS_ = clampf(v / rateMlH_ * 3600.0f, CALC_TIME_MIN_S, tMax);
      clamped = true;
    }
  }
  if (timeS_ < CALC_TIME_MIN_S) timeS_ = CALC_TIME_MIN_S;
  return clamped;
}
