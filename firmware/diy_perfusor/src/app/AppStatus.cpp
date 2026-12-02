#include "AppInternal.h"

namespace app_detail {

void fillPower(StatusPowerInfo& pw) {
  pw.percent = power.percent();
  pw.tone = PowerTone::Normal;
  if (!power.mains()) {
    pw.badge = power.batteryPresent() ? PowerBadge::Battery : PowerBadge::UsbOnly;
    if (power.level() == BatteryLevel::Low) pw.tone = PowerTone::Low;
    else if (power.level() != BatteryLevel::Ok) pw.tone = PowerTone::Critical;
    return;
  }
  switch (power.charge()) {
    case ChargeUi::Charging: pw.badge = PowerBadge::Charging; break;
    case ChargeUi::Idle: pw.badge = PowerBadge::MainsIdle; break;
    case ChargeUi::NoBattery: pw.badge = PowerBadge::NoBattery; break;
    default: pw.badge = PowerBadge::Mains; break;
  }
}

void fillStatus(StatusInfo& st) {
  fillPower(st.power);
  st.muted = settings.data().infoBeeps == 0;
  st.audioPaused = alarms.audioPaused(millis());
  st.nightMode = settings.data().nightMode != 0 && pump.infusing();
  switch (pump.state()) {
    case PumpState::Starting:
    case PumpState::Homing: st.mode = StatusMode::Busy; break;
    case PumpState::Fault: st.mode = StatusMode::Warning; break;
    case PumpState::NoSyringe: st.mode = StatusMode::None; break;
    case PumpState::Loading:
    case PumpState::Unloading:
      st.mode = pump.motionActive() || motor.moving() ? StatusMode::Busy : StatusMode::None;
      // The grippers are opening (they need the 12 V; without it the pump waits for the user).
      if (pump.state() == PumpState::Unloading && pump.unloadStep() == UnloadStep::Releasing && power.driveSupply())
        st.mode = StatusMode::Busy;
      break;
    case PumpState::Ready: st.mode = pump.primeActive() ? StatusMode::Running : StatusMode::None; break;
    case PumpState::Running: st.mode = StatusMode::Running; break;
    case PumpState::Paused: st.mode = pump.bolusActive() ? StatusMode::Running : StatusMode::Paused; break;
  }
  // Every screen below the service menu (menus, editors, dialogs, tools) shows the wrench; a tool
  // that moves something replaces it with its own indicator (Screen::statusOverride).
  if (ui.contains(&serviceMenu)) st.mode = StatusMode::Service;
  if (!alarms.pending()) return;
  switch (alarms.currentLevel()) {
    case AlarmLevel::High:
      st.alarm = StatusAlarm::High;
      st.mode = StatusMode::Alarm;
      break;
    case AlarmLevel::Medium:
      st.alarm = StatusAlarm::Medium;
      st.mode = StatusMode::Alarm;
      break;
    case AlarmLevel::Info: st.alarm = StatusAlarm::Info; break;
  }
  // Until the alarm screen is on top (one frame), the bar already names the alarm.
  if (ui.current() != &alarmScreen) st.title = Alarms::barTitle(alarms.current());
}

}  // namespace app_detail
