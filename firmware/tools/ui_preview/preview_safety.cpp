// Tour part 3: the safety functions of the review of 2026-10-05 on screen: driver failure while
// infusing (position lost), unloading without 12 V, a motor that turns the wrong way (loading and
// homing) and its fix in the service menu, the load cell rate (HX711 jumper 10 / 80 Hz), the restart
// alarm. Starts and ends on the main screen without a syringe. See preview_sim.h.
#include "app/App.h"
#include "app/Context.h"
#include "fake_hw.h"
#include "preview_sim.h"
#include "ui/MenuScreen.h"
#include "ui/ScreenManager.h"

using namespace pv;

namespace {

Pump& pump() { return ctx().pump; }
Alarms& alarms() { return ctx().alarms; }

void alarmShot(AlarmId id, const char* name, uint32_t timeoutMs) {
  waitFor(name, [id] { return alarms().pending() && alarms().current() == id && ctx().ui.current() == scr().alarm; },
          timeoutMs, 5);
  run(300);
  snap(name);
}

// Main menu -> Up + Down -> service warning -> service menu -> Antrieb -> "Richtung umkehren" (toggle).
void toggleDirection(const char* name) {
  openServiceMenu();
  openItem(scr().serviceMenu, 3, scr().motorMenu, "motor and drive menu");
  static_cast<MenuScreen*>(scr().motorMenu)->resetSelection();
  pressN(Key::Down, 3);  // after Motorstrom, Leiser Modus, Leise bis
  press(Key::Ok);
  run(100);
  snap(name);
  home();
}

// Main menu (no syringe) -> service -> Kalibrierung -> Messrate: choose 10 Hz (up) or 80 Hz.
void chooseRate(bool rate80, const char* name) {
  openServiceMenu();
  openItem(scr().serviceMenu, 0, scr().calMenu, "calibration menu");
  if (openItem(scr().calMenu, 3, scr().choice, "load cell rate choice")) {
    if (!rate80) snap("cal_rate_choice");
    press(rate80 ? Key::Down : Key::Up);
    press(Key::Ok);
    run(100);
    expect(ctx().settings.data().loadCellRate80 == (rate80 ? 1 : 0) && ctx().loadCell.rate80() == rate80,
           "load cell rate set and applied");
    snap(name);
  }
  home();
}

}  // namespace

void tourSafety() {
  // --- The motor driver fails while infusing: the position is lost, continue is refused ---
  loadSyringe();
  pump().program().markSet();
  startFromReady();
  expect(pump().state() == PumpState::Running, "infusion runs");
  run(2000);
  simworld::resetDriver();  // a short supply dip resets the TMC2209 (1/8 microstepping)
  alarmShot(AlarmId::PositionLost, "alarm_position_lost", 2000);
  press(Key::Ok);
  run(300);
  expectScreen(scr().main, "main screen after the alarm");
  snap("paused_position_lost");
  press(Key::StartStop);
  run(200);
  expect(pump().state() == PumpState::Paused && pump().positionLost(), "continue refused, the syringe must be reloaded");
  snap("paused_position_lost_refused");
  unloadSyringe();
  waitScreen(scr().main, "main screen after the removal", 3000);
  expect(!pump().positionLost(), "homed again: the position is known");

  // --- Unloading without 12 V: the arms cannot open, the pump waits ---
  loadSyringe();
  setSupply(0.0f);
  run(1500);
  press(Key::Syringe);
  expectScreen(scr().dialog, "dialog \"Spritze entnehmen?\"");
  press(Key::Ok);
  run(1500);
  expect(pump().unloadStep() == UnloadStep::Releasing && !ctx().motor.moving(), "unloading waits for the 12 V");
  snap("unload_waiting_power");
  setSupply(12.1f);
  waitFor("unloading: take the syringe out", [] { return pump().unloadStep() == UnloadStep::WaitRemoval; }, 10000);
  expect(simworld::world().aspiratedMm == 0.0, "nothing aspirated");
  removeSyringe();
  waitFor("pump without a syringe", [] { return pump().state() == PumpState::NoSyringe; }, 120000, 5);
  waitScreen(scr().main, "main screen after the removal", 3000);

  // --- Wrong motor direction: the search stops at the switch, the homing at the other one ---
  simworld::world().motorReversed = true;  // e.g. a motor cable swapped
  insertSyringe(-70.0);
  run(400);
  press(Key::Syringe);
  waitFor("loading: syringe detected", [] { return pump().loadStep() == LoadStep::Detected; }, 30000);
  waitFor("loading: wrong direction", [] { return pump().loadStep() == LoadStep::Failed; }, 5000);
  expect(pump().loadFail() == LoadFail::WrongDirection, "loading failed: wrong direction");
  run(300);
  snap("load_failed_direction");
  press(Key::Left);
  waitScreen(scr().main, "main screen after the cancel", 1000);
  removeSyringe();
  run(400);

  simworld::setHeadMm(-150.0);  // away from the right switch: the homing of the next load runs left
  simworld::syncPins();
  press(Key::Syringe);
  waitFor("homing fault: wrong direction", [] { return pump().state() == PumpState::Fault; }, 120000, 5);
  expect(pump().fault() == PumpFault::WrongDirection, "fault: wrong direction");
  run(300);
  snap("fault_direction");
  toggleDirection("service_direction_inverted");  // from the fault state
  waitFor("homed in the new direction", [] { return pump().state() == PumpState::NoSyringe; }, 150000, 5);
  expect(ctx().settings.data().invertDir == 1 && ctx().motor.homed(), "direction inverted and homed");
  simworld::world().motorReversed = false;  // cable fixed: invert back
  toggleDirection("service_direction_normal");  // without a syringe
  waitFor("homed again", [] { return pump().state() == PumpState::NoSyringe; }, 150000, 5);
  expect(ctx().settings.data().invertDir == 0, "direction back to normal");

  // --- Load cell rate: the board runs at 10 Hz, the setting says 80 Hz ---
  simworld::world().hxRateHz = 10.0f;
  run(1500);
  ctx().ui.push(scr().splash);
  run(1700);
  snap("splash_rate_mismatch");
  ctx().ui.pop();
  run(200);
  insertSyringe(-70.0);
  run(400);
  press(Key::Syringe);
  waitFor("loading: syringe detected", [] { return pump().loadStep() == LoadStep::Detected; }, 30000);
  waitFor("loading refused: rate", [] { return pump().loadStep() == LoadStep::Failed; }, 3000);
  expect(pump().loadFail() == LoadFail::SensorRate, "loading refused: the board is slower than the setting");
  run(300);
  snap("load_failed_rate");
  press(Key::Left);
  waitScreen(scr().main, "main screen after the cancel", 1000);
  removeSyringe();
  run(400);
  chooseRate(false, "cal_rate_10hz");
  expect(loadSyringe(), "loading at 10 Hz (slower search)");
  unloadSyringe();
  waitScreen(scr().main, "main screen after the removal", 3000);
  simworld::world().hxRateHz = 80.0f;  // jumper back to 80 Hz
  chooseRate(true, "cal_rate_80hz");

  // --- Restart during an infusion (raised at boot, see sim_tests) ---
  alarms().raise(AlarmId::Restarted);
  alarmShot(AlarmId::Restarted, "alarm_restarted", 2000);
  press(Key::Ok);
  run(300);
  alarms().raise(AlarmId::WrongDirection);
  alarmShot(AlarmId::WrongDirection, "alarm_wrong_direction", 2000);
  press(Key::Ok);
  run(300);
  expectScreen(scr().main, "main screen at the end of the safety part");
}
