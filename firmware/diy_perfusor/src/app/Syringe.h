#pragma once
#include <stdint.h>

struct SettingsData;

// Conversions between volume, travel and motor steps for the syringe described by the settings.
// mlPerCm is the plunger area in cm^2, so force N = pressure bar * 10 * mlPerCm.
// Volumes and travels here are magnitudes: delivering moves the head into negative positions.
namespace syringe {

float mlPerCm(const SettingsData& s);           // sanitised (never 0)
float mmPerMl(const SettingsData& s);           // 10 / mlPerCm
float stepsPerMl(const SettingsData& s);
float mlFromMm(const SettingsData& s, float mm);
float mmFromMl(const SettingsData& s, float ml);
float mlFromSteps(const SettingsData& s, int32_t steps);
int32_t stepsFromMl(const SettingsData& s, float ml);   // rounded
int32_t stepsFromMm(float mm);                           // rounded, signed

float speedMmS(const SettingsData& s, float rateMlH);   // magnitude
float rateFromSpeed(const SettingsData& s, float mmS);
float maxRateMlH(const SettingsData& s);                // min(RATE_MAX_ML_H, INFUSION_MAX_SPEED_MM_S)
float maxBolusRateMlH(const SettingsData& s);           // mechanical limit, at most BOLUS_RATE_MAX_ML_H

float forceFromBar(const SettingsData& s, float bar);
float barFromForce(const SettingsData& s, float forceN);
float forceFromPsi(const SettingsData& s, float psi);
float psiFromForce(const SettingsData& s, float forceN);

}  // namespace syringe
