// Tour part: the power modes (app/PowerFlow). The charge display in its other states (on top of the
// stack: the mode itself needs a cold start), the safe mode notice, the question before switching off
// during an infusion, the adapter pulled and plugged during the infusion, the battery levels, switching
// off and "switched off" on USB. The last part of the tour: the pump is off afterwards.
#include <Arduino.h>
#include <stdio.h>
#include <string>
#include "Config.h"
#include "Pins.h"
#include "app/App.h"
#include "app/Context.h"
#include "app/PowerAlarms.h"
#include "fake_hw.h"
#include "fake_power.h"
#include "preview_sim.h"
#include "screens/PowerScreens.h"
#include "sim.h"
#include "ui/MenuScreen.h"
#include "ui/ScreenManager.h"

using namespace pv;

namespace {

void showOnTop(Screen* s, const char* name, uint32_t ms = 300) {
  ctx().ui.push(s);
  run(ms);
  snap(name);
  ctx().ui.pop();
  run(100);
}

PowerBadge badge() { return ctx().ui.status().power.badge; }

void alarmShot(AlarmId id, const char* name, uint32_t timeoutMs) {
  waitFor(name, [id] { return ctx().alarms.pending() && ctx().alarms.current() == id && ctx().ui.current() == scr().alarm; },
          timeoutMs, 20);
  run(300);
  snap(name);
}

// "Akku" is the last item of the main menu (Up from the top wraps to it).
void openBatteryScreen(const char* name) {
  home();
  press(Key::Ok);
  expectScreen(scr().menu, "main menu");
  static_cast<MenuScreen*>(scr().menu)->resetSelection();
  press(Key::Up);
  press(Key::Ok);
  run(300);
  expectScreen(scr().battery, "battery screen");
  snap(name);
  home();
}

void powerKeyPress() {
  simpower::setPowerKey(true);
  run(80);
  simpower::setPowerKey(false);
  run(300);
}

}  // namespace

void tourPower() {
  const app::Screens& s = scr();
  simpower::Power& pw = simpower::power();
  Context& c = ctx();
  home();

  // The serial command "druck" (AppDiag): the header, then lines, "druck aus" ends them.
  {
    uint64_t cur = 0;
    char buf[4096];
    while (sim::serialRead(cur, buf, sizeof buf)) {
    }
    sim::serialInput("druck\n");
    run(1000);
    std::string out;
    for (size_t n; (n = sim::serialRead(cur, buf, sizeof buf)) > 0;) out.append(buf, n);
    sim::serialInput("druck aus\n");
    run(300);
    size_t lines = 0;
    for (size_t p = out.find("\nD,"); p != std::string::npos; p = out.find("\nD,", p + 1)) lines++;
    expect(out.find("#druck an=10") != std::string::npos && out.find("#D,t_s,kraft_n") != std::string::npos,
           "serial druck: header");
    expect(lines >= 8 && lines <= 12, "serial druck: about 10 lines per second");
    std::string after;
    run(500);
    for (size_t n; (n = sim::serialRead(cur, buf, sizeof buf)) > 0;) after.append(buf, n);
    expect(after.find("\nD,") == std::string::npos, "serial druck aus: no more lines");
    if (lines < 8) printf("druck output:\n%s\n", out.c_str());
    // Without a line ending (serial monitor "Kein Zeilenende"): runs after AppDiag LINE_IDLE_MS.
    sim::serialInput("hilfe");
    run(800);
    std::string help;
    for (size_t n; (n = sim::serialRead(cur, buf, sizeof buf)) > 0;) help.append(buf, n);
    expect(help.find("#help") != std::string::npos, "serial command without a line ending");
  }

  // Charge display: full (the charger finished), not charging, charging.
  pw.socPct = 100.0;
  run(4000, 10);
  expect(c.power.charge() == ChargeUi::Full, "charger done: full");
  showOnTop(s.charge, "charge_display_full");
  // The charger does not charge (a fault, or the BMS holds charging): only "not charging" on the
  // screens, no notice; the reason is a diagnosis for the service (E33).
  pw.socPct = 60.0;
  simpower::setAdapter(0.0f);  // "full" ends with the adapter (the counter still says 100 %)
  run(1000, 10);
  simpower::setAdapter(15.0f);
  pw.chargerFault = true;
  run(9000, 10);
  expect(c.power.charge() == ChargeUi::Idle, "charger fault: not charging");
  expect(!c.ui.toastVisible(), "charger fault: no notice");
  showOnTop(s.charge, "charge_display_not_charging");
  pw.chargerFault = false;
  run(3000, 10);
  showOnTop(s.charge, "charge_display_charging");
  showOnTop(s.safeMode, "safe_mode");
  showOnTop(s.park, "shutting_down_park");  // its look (the park itself: testPark)

  // The alarms after a restart during an infusion (raised here for their look; the restart itself is
  // covered by the logic tests): resume after a confirmation, the position lost, a power failure.
  const struct { AlarmId id; float ml; const char* name; } restart[] = {
      {AlarmId::RestartResume, 12.3f, "alarm_restart_resume"},
      {AlarmId::RestartLost, 0.0f, "alarm_restart_lost"},
      {AlarmId::PowerFailure, 8.6f, "alarm_power_failure"},
  };
  for (const auto& a : restart) {
    c.alarms.raise(a.id, a.ml);
    alarmShot(a.id, a.name, 3000);
    c.alarms.clear(a.id);
    run(500);
  }
  home();

  // A wrong adapter (19 V): the charger cuts it off, the pump runs from the battery; the charge display
  // and a notice say so. The alarms of the supply and the drive during an infusion (raised here for
  // their look). A driver fault without an infusion: named on the main screen.
  simpower::setAdapter(19.0f);
  run(1500);
  expect(c.power.adapterWrong() && !c.power.mains(), "wrong adapter: not mains");
  expect(c.ui.toastVisible(), "wrong adapter: notice");
  snap("wrong_adapter_notice");
  run(6500);
  showOnTop(s.charge, "charge_display_wrong_adapter");
  openBatteryScreen("battery_screen_wrong_adapter");
  simpower::setAdapter(15.0f);
  run(PowerAlarms::PROBLEM_CONFIRM_MS + 3000, 10);
  expect(!c.ui.toastVisible(), "right adapter again: no charger notice");
  const struct { AlarmId id; const char* name; } supply[] = {
      {AlarmId::WrongAdapter, "alarm_wrong_adapter"},
      {AlarmId::NoBattery, "alarm_no_battery"},
      {AlarmId::DriverWarm, "alarm_driver_warm"},
  };
  for (const auto& a : supply) {
    c.alarms.raise(a.id);
    alarmShot(a.id, a.name, 3000);
    c.alarms.clear(a.id);
    run(500);
  }
  home();
  simworld::world().driverOvertemp = true;
  run(cfg::DRIVER_CHECK_MS + 500);
  expect(c.pump.driveIssueCode() == 25, "driver over-temperature: E25");
  snap("drive_fault_notice");
  run(6500);
  snap("drive_fault_main");
  simworld::world().driverOvertemp = false;
  run(cfg::DRIVER_RETRY_MS + cfg::DRIVER_CHECK_MS + 500);
  expect(c.pump.driveIssueCode() == 0, "driver cooled down: no fault");

  // During an infusion the power key asks first; "Nein" keeps it running. (The service part ended with
  // the factory reset: calibrate again, so the start needs no confirmation.)
  calibrateForce(true);
  calibrateEmpty(true);
  openBatteryScreen("battery_screen_full");
  if (!loadSyringe()) return;
  // On the battery: the summary says how long it lasts; a program longer than that is named there and
  // the start asks.
  simpower::setAdapter(0.0f);
  run(1500);
  c.pump.program().setVolume(10.0f, c.pump.contentMl());
  c.pump.program().setRate(10.0f, c.pump.contentMl());
  c.pump.program().markSet();
  press(Key::StartStop);
  run(300);
  expectScreen(s.review, "summary on the battery");
  snap("review_battery");
  c.pump.program().setRate(0.5f, c.pump.contentMl());
  run(1100);
  snap("review_battery_short");
  press(Key::StartStop);
  run(200);
  expectScreen(s.dialog, "start on the battery: the battery will not last");
  snap("start_battery_short");
  press(Key::Left);
  run(200);
  expect(c.pump.state() == PumpState::Ready, "\"Zurück\": not started");
  home();
  simpower::setAdapter(15.0f);
  run(3000);
  c.pump.program().setRate(10.0f, c.pump.contentMl());
  startFromReady();
  waitFor("infusion running", [&] { return c.pump.state() == PumpState::Running; }, 3000);
  run(500);
  powerKeyPress();
  expectScreen(s.dialog, "question before switching off");
  snap("power_off_question");
  press(Key::Left);
  expect(c.pump.state() == PumpState::Running && pw.on, "\"Nein\": the infusion goes on");

  // The adapter pulled during the infusion: it goes on from the battery, a notice, the battery badge.
  simpower::setAdapter(0.0f);
  run(800);
  expect(c.pump.state() == PumpState::Running && badge() == PowerBadge::Battery, "adapter pulled: on the battery");
  expect(c.ui.toastVisible(), "adapter pulled: notice");
  snap("adapter_pulled");
  run(3000);
  openBatteryScreen("battery_screen_on_battery");
  press(Key::Ok);
  openItem(scr().menu, 3, scr().infusionInfo, "infusion details on the battery");
  snap("infusion_info_battery");
  home();
  simpower::setAdapter(15.0f);
  run(3000);
  expect(badge() == PowerBadge::Charging, "adapter plugged again: charging");
  expect(c.ui.status().power.percent <= 99, "charging: at most 99 %");
  openBatteryScreen("battery_screen_charging");
  snap("adapter_plugged");

  // The battery levels during the infusion (a heavy load drains it within minutes).
  simpower::setAdapter(0.0f);
  pw.baseLoadW = 25.0;  // about 2 A
  alarmShot(AlarmId::BatteryLow, "alarm_battery_low", 900000);
  press(Key::Ok);
  run(500);
  expect(c.ui.status().power.tone == PowerTone::Low, "battery low: amber badge");
  snap("running_battery_low");
  openBatteryScreen("battery_screen_low");
  alarmShot(AlarmId::BatteryCritical, "alarm_battery_critical", 1800000);
  press(Key::Ok);
  run(500);
  expect(c.ui.status().power.tone == PowerTone::Critical, "battery almost empty: red badge");
  snap("running_battery_critical");
  pw.baseLoadW = 1.5;
  simpower::setAdapter(15.0f);
  run(3000);
  expect(c.pump.state() == PumpState::Running && badge() == PowerBadge::Charging, "adapter back: charging");

  // The port expander stops answering: only Start/Stopp works, a notice says so until it is back.
  sim::i2cSetAbsent(pins::I2C_EXPANDER, true);
  run(1500);
  expect(c.ui.toastVisible(), "expander silent: notice");
  snap("keypad_fault");
  sim::i2cSetAbsent(pins::I2C_EXPANDER, false);
  run(2500);
  expect(!c.ui.toastVisible(), "expander back: notice gone");

  // "Aus" with the adapter: switched off in order, the charge display for CHARGE_SHOW_MS in the same run,
  // then really off (KILL); on USB the Pico stays alive and says so.
  run(800);
  if (c.alarms.pending()) press(Key::Ok);  // the battery is low from the part above
  run(300);
  simpower::setUsb(true);
  const uint32_t beeped = pw.powerFailBeepMs;  // earlier parts cut the supply during infusions
  powerKeyPress();
  expectScreen(s.dialog, "question before switching off (again)");
  press(Key::Ok);
  run(100);
  expectScreen(s.shutdown, "switching off");
  snap("shutting_down");
  waitScreen(s.charge, "switched off with the adapter: the charge display", 3000);
  const uint32_t movesInCharge = simworld::world().moveStarts;
  expect(pw.on, "charge display after the off: still on");
  snap("charge_display_after_off");
  // While the charger charges the display goes dark and the pump counts (2026-10-31); full: off for real.
  run(cfg::CHARGE_SHOW_MS + 500, 10);
  expect(app::chargeDark() && pw.on, "charging after the off: dark, still on");
  snap("charge_display_dark");
  pw.socPct = 99.5;  // nearly full: the charger finishes soon
  waitScreen(s.offUsb, "charging done: switched off, on USB", 30u * 60u * 1000u);
  expect(simworld::world().moveStarts == movesInCharge, "charge display after the off: nothing moved");
  expect(!pw.on, "off in order: switched off");
  expect(!pw.alarmArmed, "off in order: power-fail alarm disarmed");
  expect(pw.powerFailBeepMs == beeped, "off in order: silent");
  snap("off_usb");
}
