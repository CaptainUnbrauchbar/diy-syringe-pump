#pragma once
#include <stdint.h>
#include "../Config.h"

class LoadCell;
struct SettingsData;

enum class OcclusionState : uint8_t {
  Normal,      // Pressure normal
  Warning,     // Elevated pressure / rise warning
  Occlusion,   // Sustained occlusion threshold exceeded
  HardLimit,   // Absolute safety force limit exceeded
  SensorFault  // Load cell offline or saturated
};

// Occlusion detection on the smoothed force of the load cell. The alarm level comes from the
// selected pressure level of the settings; it must be exceeded for occlusionConfirmS. The hard limit
// (spike filtered force) stops after HARD_LIMIT_CONFIRM_MS. The rise warning compares with a slow
// baseline that is only established after PRESSURE_SETTLE_MS of motion. Pressure level "Aus": only the hard
// limit stops, the limit (gauge) is the hard limit.
class OcclusionDetector {
public:
  void reset();

  // Call every loop during infusion. Returns true if motor must be stopped (Occlusion, HardLimit, or Fault).
  // runTimeMs = time since this motion segment started (start or resume).
  bool update(LoadCell& lc, const SettingsData& settings, bool infusing, uint32_t runTimeMs);

  // State for a plain force reading outside an infusion (gauge while paused or ready).
  static OcclusionState classify(float forceN, float limitN);

  OcclusionState state() const { return state_; }
  float currentForceN() const { return forceN_; }
  float baselineForceN() const { return baselineN_; }
  bool baselineReady() const { return baselineEstablished_; }
  float limitForceN() const { return limitN_; }
  float pressureFraction() const; // 0.0 to 1.0 (or >1.0) relative to alarm limit

private:
  OcclusionState state_ = OcclusionState::Normal;
  float forceN_ = 0.0f;
  float baselineN_ = 0.0f;
  float limitN_ = cfg::DEF_PRESSURE_MEDIUM_N;
  bool baselineEstablished_ = false;

  bool overLimit_ = false;
  bool overHard_ = false;
  uint32_t overLimitStartMs_ = 0;
  uint32_t hardLimitStartMs_ = 0;
  uint32_t lastUpdateMs_ = 0;
};

