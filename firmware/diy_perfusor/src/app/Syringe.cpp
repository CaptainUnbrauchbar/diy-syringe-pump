#include "Syringe.h"
#include <math.h>
#include "../Config.h"
#include "Settings.h"

namespace syringe {

float mlPerCm(const SettingsData& s) { return s.mlPerCm >= cfg::ML_PER_CM_MIN ? s.mlPerCm : cfg::DEF_ML_PER_CM; }

float mmPerMl(const SettingsData& s) { return 10.0f / mlPerCm(s); }

float stepsPerMl(const SettingsData& s) { return mmPerMl(s) * cfg::STEPS_PER_MM; }

float mlFromMm(const SettingsData& s, float mm) { return mm * mlPerCm(s) / 10.0f; }

float mmFromMl(const SettingsData& s, float ml) { return ml * mmPerMl(s); }

float mlFromSteps(const SettingsData& s, int32_t steps) { return static_cast<float>(steps) / stepsPerMl(s); }

int32_t stepsFromMl(const SettingsData& s, float ml) { return static_cast<int32_t>(lroundf(ml * stepsPerMl(s))); }

int32_t stepsFromMm(float mm) { return static_cast<int32_t>(lroundf(mm * cfg::STEPS_PER_MM)); }

float speedMmS(const SettingsData& s, float rateMlH) { return rateMlH / 3600.0f * mmPerMl(s); }

float rateFromSpeed(const SettingsData& s, float mmS) { return mmS * 3600.0f / mmPerMl(s); }

float maxRateMlH(const SettingsData& s) {
  const float mech = rateFromSpeed(s, cfg::INFUSION_MAX_SPEED_MM_S);
  return mech < cfg::RATE_MAX_ML_H ? mech : cfg::RATE_MAX_ML_H;
}

float maxBolusRateMlH(const SettingsData& s) {
  const float mech = rateFromSpeed(s, cfg::INFUSION_MAX_SPEED_MM_S);
  return mech < cfg::BOLUS_RATE_MAX_ML_H ? mech : cfg::BOLUS_RATE_MAX_ML_H;
}

constexpr float PSI_PER_BAR = 14.5037738f;

float forceFromBar(const SettingsData& s, float bar) { return bar * 10.0f * mlPerCm(s); }

float barFromForce(const SettingsData& s, float forceN) { return forceN / (10.0f * mlPerCm(s)); }

float forceFromPsi(const SettingsData& s, float psi) { return forceFromBar(s, psi / PSI_PER_BAR); }

float psiFromForce(const SettingsData& s, float forceN) { return barFromForce(s, forceN) * PSI_PER_BAR; }

}  // namespace syringe
