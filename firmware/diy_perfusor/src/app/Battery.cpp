#include "Battery.h"

namespace {

// LiPo cell at rest, every 5 % from 0 to 100 % (common table; 0 % = 3.27 V, the firmware stops at
// 3.3 V per cell under load). The power model of the PC preview uses the same table.
constexpr float OCV[21] = {3.27f, 3.61f, 3.69f, 3.71f, 3.73f, 3.75f, 3.77f, 3.79f, 3.80f, 3.82f, 3.84f,
                           3.85f, 3.87f, 3.91f, 3.95f, 3.98f, 4.02f, 4.08f, 4.11f, 4.15f, 4.20f};
constexpr float CAP_MIN = 0.6f, CAP_MAX = 1.1f;  // learnt capacity, share of the nominal one
constexpr float CAP_WEIGHT = 0.2f;              // smoothing of a new capacity value
constexpr float CAP_WEIGHT_CHARGE = 0.5f;       // a whole charge from "empty" to "full", counted without a gap
constexpr float RUN_TAU_MS = 120000.0f;         // smoothing of the infusion current

float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

}  // namespace

float Battery::socFromCellV(float v) {
  if (v <= OCV[0]) return 0.0f;
  if (v >= OCV[20]) return 100.0f;
  for (int i = 0; i < 20; i++) {
    if (v <= OCV[i + 1]) return (i + (v - OCV[i]) / (OCV[i + 1] - OCV[i])) * 5.0f;
  }
  return 100.0f;
}

float Battery::cellVFromSoc(float soc) {
  if (soc <= 0.0f) return OCV[0];
  if (soc >= 100.0f) return OCV[20];
  const float x = soc / 5.0f;
  const int i = static_cast<int>(x);
  return OCV[i] + (OCV[i + 1] - OCV[i]) * (x - static_cast<float>(i));
}

void Battery::begin(const BatteryNv& nv) {
  nv_ = nv;
  nv_.capacityMah = clampf(nv_.capacityMah, CAP_MIN * NOMINAL_MAH, CAP_MAX * NOMINAL_MAH);
  if (!(nv_.runA > 0.0f && nv_.runA < 3.0f)) nv_.runA = BatteryNv().runA;
  mah_ = nv_.socPct >= 0.0f ? nv_.socPct / 100.0f * nv_.capacityMah : -1.0f;
  if (nv_.emptySeen != EMPTY_SEEN) nv_.emptySeen = 0;
  sinceEmpty_ = nv_.emptySeen ? static_cast<float>(nv_.sinceEmptyMah) : 0.0f;
}

void Battery::estimateFromVoltage(float packV, float currentA, bool learn) {
  const float soc = socFromPack(packV, currentA);
  if (learn && nv_.fullSeen && soc < 50.0f) learnCapacity(nv_.sinceFullMah / (1.0f - soc / 100.0f), CAP_WEIGHT);
  mah_ = soc / 100.0f * nv_.capacityMah;
}

void Battery::integrate(float currentA, uint32_t dtMs) {
  if (!known()) return;
  const float dMah = currentA * static_cast<float>(dtMs) / 3600.0f;
  mah_ = clampf(mah_ - dMah, 0.0f, nv_.capacityMah);
  // Net: a charge in between is taken off again (before 2026-11-15 only the discharge counted, the
  // capacity learnt at "empty" came out too large after a partial charge).
  nv_.sinceFullMah = nv_.sinceFullMah + dMah > 0.0f ? nv_.sinceFullMah + dMah : 0.0f;
  if (dMah > 0.0f) nv_.cycles += dMah / nv_.capacityMah;
  if (nv_.emptySeen) sinceEmpty_ = clampf(sinceEmpty_ - dMah, 0.0f, 60000.0f);  // not limited by the capacity
}

void Battery::newPack(float capacityMah) {
  nv_.capacityMah = capacityMah;
  nv_.cycles = 0.0f;
  nv_.sinceFullMah = 0.0f;
  nv_.fullSeen = 0;
  dropEmptyAnchor();
}

void Battery::setFull() {
  // A whole charge from "empty": what went in (less the charging loss) is the usable capacity. Only a
  // value in the allowed range (an "empty" by a sagging voltage and a short charge would give nonsense).
  if (nv_.emptySeen) {
    const float c = sinceEmpty_ * CHARGE_EFF;
    if (c >= CAP_MIN * NOMINAL_MAH && c <= CAP_MAX * NOMINAL_MAH) learnCapacity(c, CAP_WEIGHT_CHARGE);
  }
  dropEmptyAnchor();
  mah_ = nv_.capacityMah;
  nv_.fullSeen = 1;
  nv_.sinceFullMah = 0.0f;
}

void Battery::setEmpty() {
  if (nv_.fullSeen) learnCapacity(nv_.sinceFullMah, CAP_WEIGHT);
  mah_ = 0.0f;
  nv_.fullSeen = 0;
  nv_.emptySeen = EMPTY_SEEN;
  sinceEmpty_ = 0.0f;
}

void Battery::limitTo(float socPct) {
  if (!known() || this->socPct() <= socPct) return;
  mah_ = (socPct > 0.0f ? socPct : 0.0f) / 100.0f * nv_.capacityMah;
  nv_.fullSeen = 0;
}

void Battery::dropEmptyAnchor() {
  nv_.emptySeen = 0;
  sinceEmpty_ = 0.0f;
}

void Battery::learnCapacity(float mah, float weight) {
  const float c = clampf(mah, CAP_MIN * NOMINAL_MAH, CAP_MAX * NOMINAL_MAH);
  const float soc = socPct();
  nv_.capacityMah += weight * (c - nv_.capacityMah);
  if (soc >= 0.0f) mah_ = soc / 100.0f * nv_.capacityMah;  // the same state of charge on the new scale
  nv_.fullSeen = 0;
}

void Battery::learnRunCurrent(float currentA, uint32_t dtMs) {
  if (currentA <= 0.0f) return;
  const float a = static_cast<float>(dtMs) / RUN_TAU_MS;
  nv_.runA += (a > 1.0f ? 1.0f : a) * (currentA - nv_.runA);
}

float Battery::socPct() const { return known() ? mah_ / nv_.capacityMah * 100.0f : -1.0f; }

float Battery::remainingMah() const { return known() ? mah_ : 0.0f; }

const BatteryNv& Battery::nv() {
  nv_.socPct = socPct();
  nv_.sinceEmptyMah = static_cast<uint16_t>(sinceEmpty_ + 0.5f);
  return nv_;
}
