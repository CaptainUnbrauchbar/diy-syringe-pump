#include "PowerManager.h"
#include <math.h>
#include "../Config.h"
#include "../hw/Ina226.h"
#include "../hw/PowerMonitor.h"

namespace {

constexpr float AVG_TAU_MS = 120000.0f;       // average discharge current for the runtime
constexpr float BATTERY_PRESENT_V = 5.0f;      // VBAT_SENSE below this: no battery (or BMS off)
// No battery behind a charger that looks for one (found on the first board 2026-10-28): the BQ24133
// keeps its output, and with it BAT_POS and the INA226, at about 12.5 V while STAT blinks. With a
// battery whose BMS holds charging STAT blinks too, but the node stays at or below the recharge
// threshold of 12.3 V (11.7 ... 12.3 V measured). So STAT blinking with the INA226 at ABSENT_MIN_V or
// more for ABSENT_MS: no battery recognized. A charger fault on a battery this full looks the same
// and warns too (the safe side). The board has no signal "battery plugged" (Plan, v3).
constexpr float ABSENT_MIN_V = 12.45f;
constexpr uint32_t ABSENT_MS = 30000;
// A battery found again: its estimate waits this long, so the smoothed ADC and a fresh INA226 value
// (every 282 ms) show the pack and not the voltage still rising.
constexpr uint32_t REESTIMATE_WAIT_MS = 2000;
constexpr float FULL_MIN_V = 12.4f;            // charger done at this pack voltage = full
constexpr float FULL_KEEP_PCT = 95.0f;
constexpr uint32_t INA_STALE_MS = 2000;
constexpr uint32_t BOOT_ADC_MS = 1000;         // without INA226 values the boot estimate uses the ADC
constexpr float LOW_PCT = 20.0f, CRITICAL_PCT = 7.0f;
constexpr uint32_t LOW_S = 30 * 60, CRITICAL_S = 5 * 60;
constexpr float CRITICAL_V = 10.3f, EMPTY_V = 9.9f;  // pack under load: 3.43 / 3.3 V per cell
constexpr uint32_t CRITICAL_V_MS = 5000, EMPTY_MS = 10000;
constexpr uint32_t FAULT_MS = 10000, MAINS_DISCHARGE_MS = 30000, CHARGING_WINDOW_MS = 600000;
constexpr float MISMATCH_V = 0.4f, R_PATH_OHM = 0.03f, FALL_V = 0.05f, MAINS_DISCHARGE_A = 0.1f;
// Below this the BQ24133 must charge (it starts again under 4.1 V per cell): STAT high = not charging.
constexpr float RECHARGE_V = 12.2f;
constexpr uint32_t NOT_CHARGING_MS = 60000;
// A plausibility fault is reported (faults(), service menu and event log) only after it lasted this
// long, and then kept until the restart: the service sees it, nothing flickers. The user screens show
// none of them (decided by the user 2026-10-28).
constexpr uint32_t REPORT_MS = 60000;
// The boot estimate on the adapter (2026-11-15, first board: the adapter plugged without the battery,
// the charger held BAT_POS at 12.52 V and the estimate at 2 s made 97 % of the saved 60 %; "no battery"
// is only known after ABSENT_MS): the voltage counts only when it is the pack's: on the battery; with a
// charging current (the pack takes it); or with STAT steady high (the charger rests; searching a battery
// it blinks). STAT blinking or not known yet: no estimate, it waits.
constexpr float CHARGE_SEEN_A = 0.05f;
constexpr float ESTIMATE_KEEPS_ANCHOR_PCT = 5.0f;  // a raise by more: charged while off, "empty" anchor dropped
// The limit of the charging voltage: at the full charging current (constant-current phase) the pack
// voltage bounds the state from above. Points = the charge curve of the first board's pack at 0.565 A
// (2026-11-15: 10.94 V 25 %, 11.18 V 51 %, 11.53 V 67 %, 11.78 V 76 %, 12.06 V 85 %, 12.35 V 93 %) plus
// 7 ... 25 points; a common LiPo curve lies well below. A counter above it is wrong (a false estimate,
// another pack, a capacity learnt too small) and is lowered to it.
constexpr float CC_MIN_A = 0.4f;
constexpr uint32_t CC_SETTLE_MS = 20000;
constexpr float LIMIT_NOTE_PCT = 3.0f;  // lowered by this much: logged, and the display follows at once
struct LimitPoint {
  float v, pct;
};
constexpr LimitPoint CC_LIMIT[] = {{10.6f, 30.0f}, {11.0f, 55.0f}, {11.2f, 68.0f}, {11.5f, 82.0f},
                                   {11.8f, 91.0f}, {12.1f, 97.0f}, {12.3f, 100.0f}};

float ccLimitPct(float packV) {
  const size_t n = sizeof(CC_LIMIT) / sizeof(CC_LIMIT[0]);
  if (packV <= CC_LIMIT[0].v) return CC_LIMIT[0].pct;
  for (size_t i = 1; i < n; i++) {
    if (packV <= CC_LIMIT[i].v) {
      const LimitPoint& a = CC_LIMIT[i - 1];
      const LimitPoint& b = CC_LIMIT[i];
      return a.pct + (b.pct - a.pct) * (packV - a.v) / (b.v - a.v);
    }
  }
  return 100.0f;
}

bool held(bool cond, uint32_t& since, uint32_t now, uint32_t ms) {
  if (!cond) {
    since = 0;
    return false;
  }
  if (!since) since = now ? now : 1;
  return now - since >= ms;
}

}  // namespace

PowerInputs readPowerInputs(const PowerMonitor& pm, const Ina226& ina, const ChargeStatus& cs, bool infusing) {
  PowerInputs in;
  in.mainsAdc = pm.mains();
  in.adapterOver = pm.overVoltage();
  in.vinV = pm.vinV();
  in.vbatAdcV = pm.vbatV();
  in.inaOnline = ina.online();
  in.inaCurrentA = ina.currentA();
  in.inaBusV = ina.busV();
  in.inaSamples = ina.samples();
  in.inaSampleMs = ina.sampleMs();
  in.charge = cs.state();
  in.infusing = infusing;
  return in;
}

void PowerManager::begin(const PowerInputs& in, const BatteryNv& nv) {
  battery_.begin(nv);
  mains_ = in.mainsAdc;
  wrong_ = in.adapterOver;
  vbatAdcV_ = in.vbatAdcV;
  present_ = in.vbatAdcV >= BATTERY_PRESENT_V;
  packV_ = in.vbatAdcV;
  lastSamples_ = in.inaSamples;
  lastSampleMs_ = in.inaSampleMs;
  avgA_ = battery_.runA();
  bootEstimated_ = false;
  untrustedNoted_ = false;
  ccSince_ = 0;
  beginMs_ = 0;
  shown_ = -1;
}

// From the ADC only: it follows a supply loss within about 0.1 s, the INA226 needs up to 282 ms for a
// new value. VBAT_SENSE sits before the fuse, but without the fuse the system is off anyway.
bool PowerManager::driveSupply() const { return mains_ || vbatAdcV_ >= cfg::VBAT_DRIVE_MIN_V; }

// Only what is certain: "charging" while STAT is low, "full", no battery at VBAT_SENSE. Everything
// else on mains is Idle, whatever the reason (charger fault, BMS hold, timer): that is a diagnosis.
ChargeUi PowerManager::charge() const {
  if (!mains_) return ChargeUi::None;
  if (!present_) return ChargeUi::NoBattery;
  if (full_) return ChargeUi::Full;
  if (charge_ == ChargeStat::Charging) return ChargeUi::Charging;
  return ChargeUi::Idle;
}

// Charge counting with every new INA226 value; without the INA226 the voltage (with the typical load)
// gives a rough state instead.
void PowerManager::count(const PowerInputs& in, uint32_t now) {
  inaOk_ = in.inaOnline && in.inaSamples > 0 && now - in.inaSampleMs < INA_STALE_MS;
  if (inaOk_ && in.inaSamples != lastSamples_) {
    const uint32_t dt = in.inaSampleMs - lastSampleMs_;
    if (lastSamples_ != 0 && dt < 5000) {
      battery_.integrate(in.inaCurrentA, dt);
      if (!mains_) {
        const float a = static_cast<float>(dt) / AVG_TAU_MS;
        avgA_ += (a > 1.0f ? 1.0f : a) * ((in.inaCurrentA > 0.0f ? in.inaCurrentA : 0.0f) - avgA_);
        if (in.infusing) battery_.learnRunCurrent(in.inaCurrentA, dt);
      }
    }
    lastSamples_ = in.inaSamples;
    lastSampleMs_ = in.inaSampleMs;
    lastInaMs_ = now;
  }
  currentA_ = inaOk_ ? in.inaCurrentA : (mains_ ? 0.0f : avgA_);
  packV_ = inaOk_ ? in.inaBusV : in.vbatAdcV;
  if (!present_) return;
  // Every boot estimates again from the voltage (the charger also charges while the pump is off),
  // with the current of the first INA226 value (charging raises the voltage by I * R). The estimate
  // only raises the saved state (decided by the user 2026-10-28): off, the pump cannot discharge its
  // battery (about 35 uA, below 0.1 % a day), so a lower value is a measurement error. With the charge
  // FET of the BMS held off (cells above 4.05 V after the battery was plugged, Plan 3.2) the pump draws
  // its current through the body diode and the pack reads about 0.5 V low (first board: 67 % instead
  // of about 88 %). A battery found again (after "no battery") is estimated both ways: it may be
  // another one. Another, emptier pack swapped while off would be over-estimated until the next
  // "full"; the voltage alarms still work. On the adapter the voltage must be the pack's (CHARGE_SEEN_A).
  const float socBefore = battery_.socPct(), capBefore = battery_.capacityMah();
  const bool due = !bootEstimated_ && static_cast<int32_t>(now - estimateAfterMs_) >= 0 &&
                   (inaOk_ || now - beginMs_ >= BOOT_ADC_MS);
  const bool trusted = !mains_ || currentA_ <= -CHARGE_SEEN_A || charge_ == ChargeStat::NotCharging ||
                       (!inaOk_ && charge_ == ChargeStat::Charging);
  if (due && !trusted) {
    if (!untrustedNoted_) note(7, socBefore, Battery::socFromPack(packV_, currentA_), capBefore);
    untrustedNoted_ = true;
  } else if (due) {
    bootEstimated_ = true;
    const float est = Battery::socFromPack(packV_, currentA_);
    if (foundAgain_ || socBefore < 0.0f || est >= socBefore) {
      // Charged while off (or another battery): what was counted since "empty" is not the whole charge.
      if (foundAgain_ || socBefore < 0.0f || est - socBefore > ESTIMATE_KEEPS_ANCHOR_PCT) battery_.dropEmptyAnchor();
      battery_.estimateFromVoltage(packV_, currentA_, true);
      note(1, socBefore, battery_.socPct(), capBefore);
    } else {
      note(5, socBefore, est, capBefore);  // kept; the log shows the lower estimate
    }
    foundAgain_ = false;
  } else if (bootEstimated_ && !inaOk_) {
    battery_.estimateFromVoltage(packV_, currentA_, false);  // rough, from the voltage only
    if (!roughNoted_) note(2, socBefore, battery_.socPct(), capBefore);
    roughNoted_ = true;
  }
  if (inaOk_) roughNoted_ = false;
}

void PowerManager::note(uint8_t kind, float socBefore, float socAfter, float capBefore) {
  if (!noteHook_) return;
  const BatteryNote n{kind, socBefore, socAfter, packV_, currentA_, capBefore, battery_.capacityMah()};
  noteHook_(n);
}

void PowerManager::update(const PowerInputs& in, uint32_t now) {
  if (!beginMs_) beginMs_ = now ? now : 1;
  if (!lastInaMs_) lastInaMs_ = now ? now : 1;
  lastMs_ = now;
  const bool wasMains = mains_;
  mains_ = in.mainsAdc;
  wrong_ = in.adapterOver;
  vbatAdcV_ = in.vbatAdcV;
  const bool looking = mains_ && in.charge == ChargeStat::Fault && in.inaOnline && in.inaBusV >= ABSENT_MIN_V;
  const bool wasPresent = present_;
  present_ = in.vbatAdcV >= BATTERY_PRESENT_V && !held(looking, absentSince_, now, ABSENT_MS);
  if (present_ && !wasPresent) {  // a battery (again): estimate from its own voltage, once it settled
    bootEstimated_ = false;
    foundAgain_ = true;
    estimateAfterMs_ = now + REESTIMATE_WAIT_MS;
  }
  lastCharge_ = charge_;
  charge_ = in.charge;
  count(in, now);
  // The limit of the charging voltage (CC_LIMIT): a counter above it is lowered.
  const bool cc = mains_ && present_ && inaOk_ && charge_ == ChargeStat::Charging && currentA_ <= -CC_MIN_A;
  if (held(cc, ccSince_, now, CC_SETTLE_MS)) {
    const float limit = ccLimitPct(packV_), soc = battery_.socPct();
    if (soc > limit + 0.5f) {
      const float capBefore = battery_.capacityMah();
      battery_.limitTo(limit);
      if (soc - limit >= LIMIT_NOTE_PCT) {
        note(6, soc, limit, capBefore);
        shown_ = -1;  // the display follows at once (it never falls while charging otherwise)
      }
    }
  }
  // "Full": the charger finished (STAT high again after charging) at a full voltage.
  if (mains_ && present_ && charge_ == ChargeStat::NotCharging && packV_ >= FULL_MIN_V &&
      (lastCharge_ == ChargeStat::Charging || battery_.socPct() >= FULL_KEEP_PCT) && !full_) {
    full_ = true;
    const float socBefore = battery_.socPct(), capBefore = battery_.capacityMah();
    battery_.setFull();
    note(3, socBefore, battery_.socPct(), capBefore);
  }
  if (full_ && (!mains_ || battery_.socPct() < FULL_KEEP_PCT)) full_ = false;
  if (mains_ != wasMains) level_ = BatteryLevel::Ok;
  updateLevel(now);
  updateShown(now);
  updateFaults(in, now);
}

// Whole percent with a half percent of hysteresis; never rising on the battery, never falling while
// charging, 99 % at most until the charger is done.
void PowerManager::updateShown(uint32_t) {
  const float soc = battery_.socPct();
  if (soc < 0.0f || !present_) {
    shown_ = -1;
    return;
  }
  int target = static_cast<int>(floorf(soc + 0.5f));
  if (full_) target = 100;
  else if (mains_ && target > 99) target = 99;
  if (shown_ < 0) {
    shown_ = static_cast<int8_t>(target);
    return;
  }
  // 100 % only with "full", also when 100 % was shown on the battery before the adapter came.
  if (!full_ && mains_ && shown_ > 99) shown_ = 99;
  const bool charging = mains_ && charge_ == ChargeStat::Charging;
  if (target < shown_ && (charging || soc > shown_ - 0.5f)) return;
  if (target > shown_ && !mains_) return;
  shown_ = static_cast<int8_t>(target);
}

void PowerManager::updateLevel(uint32_t now) {
  if (!onBattery()) {
    level_ = BatteryLevel::Ok;
    emptySince_ = criticalVSince_ = 0;
    return;
  }
  BatteryLevel l = BatteryLevel::Ok;
  const bool known = battery_.known();
  const float soc = battery_.socPct();
  const uint32_t rt = runtimeS();
  if (known && (soc <= LOW_PCT || rt <= LOW_S)) l = BatteryLevel::Low;
  const bool vCrit = held(packV_ < CRITICAL_V, criticalVSince_, now, CRITICAL_V_MS);
  if ((known && (soc <= CRITICAL_PCT || rt <= CRITICAL_S)) || vCrit) l = BatteryLevel::Critical;
  if (held(packV_ < EMPTY_V, emptySince_, now, EMPTY_MS)) {
    l = BatteryLevel::Empty;
    if (battery_.socPct() > 0.0f) {
      const float socBefore = battery_.socPct(), capBefore = battery_.capacityMah();
      battery_.setEmpty();
      note(4, socBefore, battery_.socPct(), capBefore);
    }
  }
  if (static_cast<uint8_t>(l) > static_cast<uint8_t>(level_)) level_ = l;
}

uint32_t PowerManager::runtimeS() const {
  if (!present_ || !battery_.known()) return 0;
  const float a = mains_ ? battery_.runA() : (avgA_ > 0.05f ? avgA_ : 0.05f);
  return static_cast<uint32_t>(battery_.remainingMah() / 1000.0f / a * 3600.0f);
}

uint32_t PowerManager::runtimeInfusionS() const {
  if (!present_ || !battery_.known()) return 0;
  const float a = battery_.runA() > 0.05f ? battery_.runA() : 0.05f;
  return static_cast<uint32_t>(battery_.remainingMah() / 1000.0f / a * 3600.0f);
}

bool PowerManager::lastsFor(uint32_t seconds) const { return mains_ || runtimeInfusionS() >= seconds; }

// The missing charge at the present charging current, plus 15 % for the constant-voltage end.
uint32_t PowerManager::secondsToFull() const {
  if (charge() != ChargeUi::Charging || !battery_.known() || currentA_ > -0.05f) return 0;
  const float missing = battery_.capacityMah() - battery_.remainingMah();
  return static_cast<uint32_t>(missing / 1000.0f / -currentA_ * 3600.0f * 1.15f);
}

void PowerManager::updateFaults(const PowerInputs& in, uint32_t now) {
  uint16_t f = 0;
  if (now - lastInaMs_ >= INA_STALE_MS) f |= pwrfault::INA_STALE;
  if (mains_ && !present_) f |= pwrfault::NO_BATTERY;
  if (wrong_) f |= pwrfault::WRONG_ADAPTER;
  // STAT blinks: a charger fault, or the BMS holds charging (cells above 4.05 V, Plan 3.2). With a
  // wrong adapter that is its cause.
  if (charge_ == ChargeStat::Fault && present_ && !wrong_) f |= pwrfault::CHARGER;
  if (held(mains_ && present_ && !full_ && charge_ == ChargeStat::NotCharging && packV_ < RECHARGE_V, idleSince_, now,
           NOT_CHARGING_MS))
    f |= pwrfault::NOT_CHARGING;
  if (inaOk_ && present_) {
    const float diff = fabsf(in.vbatAdcV - in.inaBusV);
    const bool quiet = fabsf(in.inaCurrentA) < 0.02f;
    const bool fuse = in.inaBusV < 3.0f || (mains_ && quiet && diff > MISMATCH_V && charge_ == ChargeStat::Fault);
    if (held(fuse, fuseSince_, now, FAULT_MS)) f |= pwrfault::FUSE;
    if (held(!fuse && diff > MISMATCH_V + fabsf(in.inaCurrentA) * R_PATH_OHM, mismatchSince_, now, FAULT_MS))
      f |= pwrfault::MISMATCH;
    if (held(mains_ && in.inaCurrentA > MAINS_DISCHARGE_A, mainsDischargeSince_, now, MAINS_DISCHARGE_MS))
      f |= pwrfault::MAINS_NOT_SUPPLYING;
  }
  if (mains_ && charge_ == ChargeStat::Charging) {
    if (!chgRefMs_) {
      chgRefMs_ = now ? now : 1;
      chgRefV_ = packV_;
    } else if (now - chgRefMs_ >= CHARGING_WINDOW_MS) {
      if (packV_ < chgRefV_ - FALL_V) f |= pwrfault::CHARGING_FALLS;
      chgRefMs_ = now ? now : 1;
      chgRefV_ = packV_;
    }
    if (raw_ & pwrfault::CHARGING_FALLS) f |= pwrfault::CHARGING_FALLS;  // kept until charging ends
  } else {
    chgRefMs_ = 0;
  }
  raw_ = f;
  for (uint8_t i = 0; i < FAULT_BITS; i++) {
    if (!(f & (1u << i))) {
      rawSince_[i] = 0;
    } else {
      if (!rawSince_[i]) rawSince_[i] = now ? now : 1;
      if (now - rawSince_[i] >= REPORT_MS) faults_ |= static_cast<uint16_t>(1u << i);  // kept until the restart
    }
  }
}
