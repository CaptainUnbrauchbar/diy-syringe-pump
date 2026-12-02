#include "OcclusionDetector.h"
#include <Arduino.h>
#include "Settings.h"
#include "../Config.h"
#include "../hw/LoadCell.h"

void OcclusionDetector::reset() {
  state_ = OcclusionState::Normal;
  forceN_ = 0.0f;
  baselineN_ = 0.0f;
  baselineEstablished_ = false;
  overLimit_ = false;
  overHard_ = false;
  lastUpdateMs_ = millis();
}

bool OcclusionDetector::update(LoadCell& lc, const SettingsData& settings, bool infusing, uint32_t runTimeMs) {
  if (!infusing) {
    reset();
    return false;
  }

  const uint32_t now = millis();
  const float dt = (now - lastUpdateMs_) / 1000.0f;
  lastUpdateMs_ = now;

  limitN_ = Settings::pressureLimitN(settings);

  // Sensor integrity check
  if (!lc.online() || lc.saturated()) {
    state_ = OcclusionState::SensorFault;
    return true; // Stop motor
  }

  // If load cell is not calibrated, we can't reliably detect occlusion in Newtons
  if (!lc.calibrated()) {
    state_ = OcclusionState::Normal;
    return false;
  }

  forceN_ = lc.forceN();
  const float fastForce = lc.forceFastN();

  // 1. Immediate Hard Limit check (prevents mechanical damage)
  const float hardLimit = Settings::hardLimitN(settings);
  if (fastForce >= hardLimit) {
    if (!overHard_) {
      overHard_ = true;
      hardLimitStartMs_ = now;
    }
    if (now - hardLimitStartMs_ >= lc.confirmMs(cfg::HARD_LIMIT_CONFIRM_MS)) {
      state_ = OcclusionState::HardLimit;
      return true; // Immediate stop
    }
  } else {
    overHard_ = false;
  }

  // Pressure alarm "Aus": no occlusion alarm and no rise warning, the gauge state against the force limit.
  if (Settings::pressureAlarmOff(settings)) {
    overLimit_ = false;
    baselineEstablished_ = false;
    state_ = classify(forceN_, limitN_) == OcclusionState::Normal ? OcclusionState::Normal : OcclusionState::Warning;
    return false;
  }

  // 2. Baseline tracking (starts after initial start-up stick-slip settles)
  if (runTimeMs >= cfg::PRESSURE_SETTLE_MS) {
    if (!baselineEstablished_) {
      baselineN_ = forceN_;
      baselineEstablished_ = true;
    } else if (forceN_ < limitN_ * 0.70f) {
      // Follow baseline slowly while pressure is well below alarm threshold
      const float alpha = constrain(dt / cfg::PRESSURE_BASELINE_TAU_S, 0.0f, 0.1f);
      baselineN_ += alpha * (forceN_ - baselineN_);
    }
  } else {
    baselineN_ = forceN_;
  }

  // 3. Sustained Occlusion Threshold check
  const uint32_t confirmMs = static_cast<uint32_t>(settings.occlusionConfirmS * 1000.0f);
  if (forceN_ >= limitN_) {
    if (!overLimit_) {
      overLimit_ = true;
      overLimitStartMs_ = now;
    }
    if (now - overLimitStartMs_ >= confirmMs) {
      state_ = OcclusionState::Occlusion;
      return true; // Stop motor
    }
  } else {
    overLimit_ = false;
  }

  // 4. Rise Warning check (early detection of building pressure)
  if (baselineEstablished_ && settings.riseWarningN > 0.0f) {
    if (forceN_ >= (baselineN_ + settings.riseWarningN)) {
      state_ = OcclusionState::Warning;
      return false; // Warning state, doesn't stop motor yet
    }
  }

  if (forceN_ >= limitN_ * 0.75f) {
    state_ = OcclusionState::Warning;
  } else {
    state_ = OcclusionState::Normal;
  }

  return false;
}

float OcclusionDetector::pressureFraction() const {
  if (limitN_ <= 0.0f) return 0.0f;
  return constrain(forceN_ / limitN_, 0.0f, 1.5f);
}

OcclusionState OcclusionDetector::classify(float forceN, float limitN) {
  if (limitN <= 0.0f) return OcclusionState::Normal;
  if (forceN >= limitN) return OcclusionState::Occlusion;
  if (forceN >= limitN * 0.75f) return OcclusionState::Warning;
  return OcclusionState::Normal;
}

