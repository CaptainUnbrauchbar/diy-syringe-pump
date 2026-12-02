#include "PowerAlarms.h"
#include "Alarms.h"
#include "PowerManager.h"
#include "Pump.h"

namespace {

AlarmId alarmFor(PowerNotice p) {
  switch (p) {
    case PowerNotice::WrongAdapter: return AlarmId::WrongAdapter;
    case PowerNotice::NoBattery: return AlarmId::NoBattery;
    default: return AlarmId::None;
  }
}

}  // namespace

PowerNotice PowerAlarms::problem(const PowerManager& pm) {
  if (pm.adapterWrong()) return PowerNotice::WrongAdapter;
  if (!pm.mains()) return PowerNotice::None;
  return pm.batteryPresent() ? PowerNotice::None : PowerNotice::NoBattery;
}

void PowerAlarms::updateProblem(const PowerManager& pm, bool infusing, Alarms& alarms, uint32_t now) {
  const PowerNotice raw = problem(pm);
  if (raw != candidate_) {
    candidate_ = raw;
    candidateSince_ = now;
  }
  const uint32_t confirm = raw == PowerNotice::WrongAdapter ? ADAPTER_CONFIRM_MS : PROBLEM_CONFIRM_MS;
  // A problem counts once it lasted; until then none (an alarm goes with its cause at once).
  const PowerNotice p = now - candidateSince_ >= confirm ? raw : PowerNotice::None;
  const AlarmId a = alarmFor(p);
  if (infusing && !wasInfusing_) problemAlarm_ = p == PowerNotice::NoBattery ? a : AlarmId::None;
  wasInfusing_ = infusing;
  if (problemAlarm_ != AlarmId::None && problemAlarm_ != a) {  // gone, or another one now
    alarms.clear(problemAlarm_);
    problemAlarm_ = AlarmId::None;
  }
  if (infusing && a != AlarmId::None && problemAlarm_ != a) {
    alarms.raise(a);
    problemAlarm_ = a;
  }
  if (p != problem_) {
    problem_ = p;
    noticeAt_ = now;
    if (p != PowerNotice::None && !infusing) notice_ = p;
  } else if (p != PowerNotice::None && !infusing && now - noticeAt_ >= NOTICE_REPEAT_MS) {
    noticeAt_ = now;
    notice_ = p;
  }
}

void PowerAlarms::update(const PowerManager& pm, Pump& pump, Alarms& alarms, uint32_t now) {
  const bool infusing = pump.infusing();
  updateProblem(pm, infusing, alarms, now);
  if (!init_) {
    init_ = true;
    lastMains_ = pm.mains();
  }
  if (pm.mains() != lastMains_) {
    if (!pm.mains() && infusing) mainsLost_ = true;
    lastMains_ = pm.mains();
  }
  if (!pm.onBattery()) {
    alarms.clear(AlarmId::BatteryLow);
    alarms.clear(AlarmId::BatteryCritical);
    alarms.clear(AlarmId::BatteryEmpty);
    lowRaised_ = criticalRaised_ = emptyRaised_ = false;
    emptySince_ = 0;
    switchOff_ = false;
    return;
  }
  const BatteryLevel level = pm.level();
  if (infusing) {
    if (level >= BatteryLevel::Low && !lowRaised_) {
      lowRaised_ = true;
      alarms.raise(AlarmId::BatteryLow, static_cast<float>(pm.runtimeS()) / 60.0f);
    }
    if (level >= BatteryLevel::Critical && !criticalRaised_) {
      criticalRaised_ = true;
      alarms.clear(AlarmId::BatteryLow);
      alarms.raise(AlarmId::BatteryCritical);
    }
    if (level == BatteryLevel::Empty && !emptyRaised_) {
      emptyRaised_ = true;
      pump.pause();  // stopped in order, the position is kept (Paused)
      alarms.clear(AlarmId::BatteryLow);
      alarms.clear(AlarmId::BatteryCritical);
      alarms.raise(AlarmId::BatteryEmpty);
    }
  }
  if (level != BatteryLevel::Empty) return;
  if (!emptySince_) emptySince_ = now ? now : 1;
  const uint32_t wait = infusing || emptyRaised_ ? SWITCH_OFF_INFUSION_MS : SWITCH_OFF_IDLE_MS;
  if (now - emptySince_ >= wait || pm.packV() < FLOOR_V) switchOff_ = true;
}

PowerNotice PowerAlarms::takeNotice() {
  const PowerNotice n = notice_;
  notice_ = PowerNotice::None;
  return n;
}

bool PowerAlarms::takeMainsLost() {
  const bool m = mainsLost_;
  mainsLost_ = false;
  return m;
}
