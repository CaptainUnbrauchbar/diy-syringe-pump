// Tour part 3: user settings and the service menus with every service screen and wizard step.
// Starts and ends on the main screen without a syringe (the main menu then shows: Spritze
// einlegen, Einstellungen, Service & Kalibrierung, Geräteinfo). The screens that need a loaded
// syringe (volume per cm, the refusals) come last, then the syringe is removed again. See
// preview_sim.h.
#include <math.h>
#include <string>
#include "Config.h"
#include "app/App.h"
#include "app/Context.h"
#include "fake_hw.h"
#include "fake_power.h"
#include "preview_sim.h"
#include "sim.h"
#include "ui/MenuScreen.h"
#include "ui/ScreenManager.h"

using namespace pv;

namespace {

constexpr uint32_t TOAST_WAIT = 2000;  // a toast is gone after this

// Opens item `downs` of menu, takes a frame, goes back (Left) to the menu.
void visit(Screen* menu, int downs, const Screen* expected, const char* name) {
  if (openItem(menu, downs, expected, name)) {
    run(300);
    snap(name);
  }
  if (ctx().ui.current() == scr().valueEdit) cancelEdit();
  else press(Key::Left);
  expectScreen(menu, "back in the menu");
}

// The motor stood still for stableMs (a plunger search pauses between its phases).
bool waitStill(const char* what, uint32_t stableMs, uint32_t timeoutMs) {
  uint32_t still = 0;
  return waitFor(
      what,
      [&still, stableMs] {
        if (ctx().motor.moving()) still = 0;
        else still += 5;
        return still >= stableMs;
      },
      timeoutMs, 5);
}

void setForkLoad(double n) { simworld::world().forkLoadN = n; }

// The bottom of a long menu: Down from the top, then a frame.
void snapScrolled(Screen* menu, int downs, const char* name) {
  static_cast<MenuScreen*>(menu)->resetSelection();
  menu->invalidate();
  pressN(Key::Down, downs);
  run(100);
  snap(name);
}

bool menuItems(const Screen* menu, uint8_t n) { return static_cast<const MenuScreen*>(menu)->itemCount() == n; }

// What the flash holds now (a fresh Settings loads it like at the next boot).
SettingsData stored() {
  Settings s;
  s.load();
  return s.data();
}

// --- Calibration without a syringe ---------------------------------------------------------------

void forceCalibration() {
  const app::Screens& s = scr();
  Context& c = ctx();
  // An older calibration, so the result shows a change.
  c.settings.data().loadCellCountsPerN = 3925.0f;
  c.loadCell.setCalibration(c.settings.data().loadCellOffset, 3925.0f);

  if (!openItem(s.calMenu, 0, s.forceCal, "force calibration")) return;
  run(300);
  snap("cal_force_zero");
  setFlange(true);  // a syringe in the holder: the fork is not free
  run(200);
  snap("cal_force_fork_busy");
  press(Key::Ok);
  expect(!ctx().loadCell.averaging(), "no zero measurement with a syringe in the holder");
  setFlange(false);
  run(TOAST_WAIT);

  press(Key::Ok);
  run(150);
  snap("cal_force_zeroing");
  waitFor("force calibration: mass step", [] { return !ctx().loadCell.averaging(); }, 3000);
  run(100);
  pressN(Key::Up, 2);
  pressN(Key::Down, 2);  // back to 1000 g
  snap("cal_force_mass");
  setForkLoad(1.0 * cfg::GRAVITY);  // 1000 g on the fork
  run(600);
  press(Key::Ok);
  run(150);
  snap("cal_force_measuring");
  waitFor("force calibration: result", [] { return !ctx().loadCell.averaging(); }, 3000);
  run(100);
  snap("cal_force_result");
  press(Key::Ok);
  expectScreen(s.calMenu, "calibration menu after saving the force calibration");
  run(200);
  snap("cal_force_saved");
  const float cpn = c.settings.data().loadCellCountsPerN;
  expect(fabsf(cpn - simworld::world().countsPerN) < 40.0f, "force calibration saved about 4000 counts/N");
  setForkLoad(0.0);
  run(TOAST_WAIT);

  // No load at the measurement: too little signal.
  if (openItem(s.calMenu, 0, s.forceCal, "force calibration again")) {
    press(Key::Ok);
    waitFor("force calibration: mass step", [] { return !ctx().loadCell.averaging(); }, 3000);
    run(100);
    press(Key::Ok);
    waitFor("force calibration: measured", [] { return !ctx().loadCell.averaging(); }, 3000);
    run(200);
    snap("cal_force_failed");
    press(Key::Left);
    expectScreen(s.calMenu, "calibration menu after the failed force calibration");
  }

  // The sensor stops answering during the zero measurement.
  if (openItem(s.calMenu, 0, s.forceCal, "force calibration, sensor lost")) {
    press(Key::Ok);
    run(150);
    setSensorOffline(true);
    run(1500);
    snap("cal_force_lost");
    expectScreen(s.forceCal, "force calibration shows the lost sensor");
    setSensorOffline(false);
    run(500);
    press(Key::Left);
    expectScreen(s.calMenu, "calibration menu after the lost sensor");
  }

  // Sensor offline: nothing to do.
  setSensorOffline(true);
  run(500);
  visit(s.calMenu, 0, s.forceCal, "cal_force_offline");
  setSensorOffline(false);
  run(500);
  calibrateForce(true);
}

void emptyCalibration() {
  const app::Screens& s = scr();
  Context& c = ctx();
  // The head is somewhere left of home (e.g. after a motor test): the wizard homes first.
  simworld::setHeadMm(-25.0);
  simworld::syncPins();
  if (!openItem(s.calMenu, 2, s.emptyCal, "empty position calibration")) return;
  run(1500);
  snap("cal_empty_prepare");
  waitStill("empty position: homed", 300, 20000);
  snap("cal_empty_insert");
  insertSyringe(-139.6, -139.6);  // empty syringe: the plunger is at the bottom
  run(500);
  snap("cal_empty_detected");

  // Stopped with S/S during the search.
  press(Key::Ok);
  run(3000);
  press(Key::StartStop);
  run(300);
  snap("cal_empty_stopped");
  run(TOAST_WAIT);

  press(Key::Ok);
  run(5000);
  snap("cal_empty_searching");
  waitFor("empty position: head near the plunger", [] { return simworld::headMm() < -139.0; }, 150000, 5);
  run(400);
  snap("cal_empty_touching");
  waitStill("empty position: contact", 400, 30000);
  snap("cal_empty_result");
  press(Key::Ok);  // save, the head returns home
  run(2500);
  snap("cal_empty_returning");
  waitScreen(s.calMenu, "calibration menu after the empty position", 150000);
  run(100);
  snap("cal_empty_saved");
  const SettingsData& d = c.settings.data();
  expect(d.emptyPosValid && fabsf(d.emptyPosMm + 139.6f) < 0.3f, "empty position saved at about -139,6 mm");
  expect(!c.motor.moving() && c.motor.homed(), "head back home after the empty position");
  expect(simworld::world().grippersOpen, "grippers stayed open");
  run(TOAST_WAIT);

  // Force sensor offline when OK starts the search.
  if (openItem(s.calMenu, 2, s.emptyCal, "empty position again")) {
    waitStill("empty position: homed", 300, 5000);
    setSensorOffline(true);
    run(500);
    press(Key::Ok);
    run(300);
    snap("cal_empty_failed");
    setSensorOffline(false);
    run(500);
    press(Key::Left);  // the head returns (already home), the wizard closes
    waitScreen(s.calMenu, "calibration menu after the failed search", 3000);
  }

  // The zero drifts by -5 N while the head travels: the search ends with the measured force shown.
  if (openItem(s.calMenu, 2, s.emptyCal, "empty position: negative force")) {
    waitStill("empty position: homed", 300, 5000);
    press(Key::Ok);
    run(1500);  // tared, fast approach under way
    simworld::World& w = simworld::world();
    const int32_t zero = w.rawZero;
    w.rawZero = zero - static_cast<int32_t>(5.0f * w.countsPerN);
    run(500);
    expect(!c.motor.moving(), "empty position: the head stops at the negative force");
    snap("cal_empty_failed_sign");
    w.rawZero = zero;
    press(Key::Left);
    waitStill("empty position: back home after the negative force", 300, 8000);
    waitScreen(s.calMenu, "calibration menu after the negative force", 8000);
  }

  // The syringe leaves the holder during the search, then no 12 V during the next search.
  if (openItem(s.calMenu, 2, s.emptyCal, "empty position: syringe left")) {
    waitStill("empty position: homed", 300, 5000);
    press(Key::Ok);
    run(2000);
    setFlange(false);
    run(800);
    snap("cal_empty_syringe_left");
    expect(!c.motor.moving(), "the search stops when the syringe leaves");
    setFlange(true);
    run(300);
    press(Key::Ok);  // try again: home, then the clamp question
    waitStill("empty position: homed again", 300, 30000);
    press(Key::Ok);
    run(2000);
    setSupply(0.0f);
    run(1500);
    snap("cal_empty_no_power");
    expect(!c.motor.moving(), "the search stops without 12 V");
    setSupply(12.1f);
    run(1500);
    press(Key::Left);
    waitScreen(s.calMenu, "calibration menu after the search without 12 V", 30000);
  }

  // No plunger within the travel (the plunger sits beyond the left end).
  removeSyringe();
  insertSyringe(-250.0, -255.0);
  if (openItem(s.calMenu, 2, s.emptyCal, "empty position: no plunger")) {
    waitStill("empty position: homed", 300, 5000);
    press(Key::Ok);
    waitStill("empty position: search ends", 1500, 120000);
    snap("cal_empty_no_plunger");
    press(Key::Left);
    waitScreen(s.calMenu, "calibration menu after no plunger", 150000);
  }
  removeSyringe();
  run(500);

  // Opened without 12 V: the wizard explains and does not move.
  setSupply(0.0f);
  run(1500);
  visit(s.calMenu, 2, s.emptyCal, "cal_empty_blocked_power");
  setSupply(12.1f);
  run(1500);

  // The head never reaches its start position (stalled drive): the homing times out.
  simworld::setHeadMm(-25.0);
  simworld::syncPins();
  setDriveStalled(true);
  if (openItem(s.calMenu, 2, s.emptyCal, "empty position: homing fails")) {
    run(cfg::HOMING_TIMEOUT_MS + 2000, 10);
    snap("cal_empty_home_failed");
    expect(!c.motor.moving() && !c.motor.homed(), "homing gave up after the timeout");
    setDriveStalled(false);
    press(Key::Left);  // the head returns home, the wizard closes
    waitScreen(s.calMenu, "calibration menu after the homing failure", 150000);
    expect(c.motor.homed(), "homed again after the stall");
  }
  setDriveStalled(false);
  calibrateEmpty(true);
}

// Service > Servos: every change is saved on the release of the key (flash checked with stored()), angles
// closer than SERVO_MIN_SPAN_DEG stay unsaved and are dropped on leaving.
void gripperScreen() {
  const app::Screens& s = scr();
  Context& c = ctx();
  // The rear arm starts 22 degrees apart, so three steps down reach the limit.
  const uint8_t rearOpen = c.settings.data().servoOpen[1];
  c.settings.data().servoOpen[1] = static_cast<uint8_t>(c.settings.data().servoClosed[1] + 22);
  c.saveSettings();
  if (!openItem(s.serviceMenu, 4, s.gripper, "servos")) return;
  run(300);
  snap("service_servos");
  const uint8_t before = c.settings.data().servoOpen[0];
  pressN(Key::Right, 3);  // front open, saved on every release
  run(100);
  snap("service_servos_saved");
  expect(c.settings.data().servoOpen[0] == before + 3 && stored().servoOpen[0] == before + 3,
         "front open angle saved at once (also in the flash)");
  expect(c.grippers.attached(0) && c.grippers.angle(0) == before + 3, "front arm follows the edited angle");
  pressN(Key::Left, 3);
  expect(stored().servoOpen[0] == before, "front open angle back and saved");
  pressN(Key::Down, 2);   // rear open
  pressN(Key::Left, 3);   // 21, 20 saved; 19 is too close to closed
  run(100);
  snap("service_servos_too_close");
  const uint8_t limit = static_cast<uint8_t>(c.settings.data().servoClosed[1] + cfg::SERVO_MIN_SPAN_DEG);
  expect(c.settings.data().servoOpen[1] == limit && stored().servoOpen[1] == limit,
         "rear open angle saved down to the minimum span, not below");
  pressN(Key::Down, 2);   // both
  press(Key::Left);       // close both
  run(TOAST_WAIT);
  snap("service_servos_test");
  hold(Key::Ok, cfg::KEY_LONG_MS + 200);  // hold OK = back, the unsaved 19 degrees are dropped
  expectScreen(s.serviceMenu, "service menu after the servos");
  expect(c.settings.data().servoOpen[1] == limit, "too close angle dropped on leaving");
  expect(simworld::world().grippersOpen, "grippers open again after the servo screen");
  c.settings.data().servoOpen[1] = rearOpen;  // the old angle again, and the arm there
  c.saveSettings();
  c.grippers.setAngle(Grippers::Rear, rearOpen);
  run(cfg::SERVO_MOVE_MS + 100);
}

// --- Tests -----------------------------------------------------------------------------------

void keysTest() {
  const app::Screens& s = scr();
  if (!openItem(s.testsMenu, 0, s.keysTest, "keys and switches test")) return;
  pressN(Key::Up, 2);
  press(Key::StartStop);
  press(Key::Syringe);
  setFlange(true);
  keyDown(Key::Right);
  run(200);
  snap("test_keys");
  keyUp(Key::Right);
  setFlange(false);
  run(100);
  expectScreen(s.keysTest, "keys test takes S/S and SYR");
  hold(Key::Left, cfg::KEY_LONG_MS + 200);  // hold Left = back
  expectScreen(s.testsMenu, "tests menu after the keys test");
}

void motorTest() {
  const app::Screens& s = scr();
  Context& c = ctx();
  if (!openItem(s.testsMenu, 1, s.motorTest, "motor test")) return;
  run(300);
  snap("test_motor");
  keyDown(Key::Left);
  run(1500);
  snap("test_motor_jog");
  keyUp(Key::Left);
  run(400);
  expect(!c.motor.moving() && c.motor.positionMm() < -1.0f, "jog left stopped on release");
  press(Key::Up);  // 2 mm/s
  press(Key::Syringe);  // home
  run(300);
  snap("test_motor_homing");
  waitStill("motor test: homed", 200, 10000);
  expect(c.motor.homed(), "motor test: homed again");
  press(Key::Ok);  // driver off
  run(100);
  snap("test_motor_driver_off");
  expect(!c.motor.enabled(), "driver switched off");
  press(Key::Ok);  // and on again
  hold(Key::Ok, cfg::KEY_LONG_MS + 200);  // hold OK = back
  expectScreen(s.testsMenu, "tests menu after the motor test");
}

// Load test (2026-11-28): quiet on the battery, then loud (arm cycle), stop; a short travel of 90 mm.
void stressTest() {
  const app::Screens& s = scr();
  Context& c = ctx();
  simworld::World& w = simworld::world();
  const double left = w.leftLimitMm;
  w.leftLimitMm = -90.0;
  simpower::setAdapter(0.0f);
  run(1500);
  if (!openItem(s.testsMenu, 2, s.stress, "load test")) return;
  run(300);
  snap("test_stress");
  press(Key::Ok);  // start, quiet
  run(1500);
  snap("test_stress_start");
  expect(c.motor.moving(), "load test: the head moves");
  run(60000);
  snap("test_stress_quiet");
  press(Key::Up);  // loud
  run(60000);
  snap("test_stress_loud");
  press(Key::Ok);  // stop
  run(500);
  expect(!c.motor.moving(), "load test: stopped");
  snap("test_stress_stopped");
  press(Key::Left);
  expectScreen(s.testsMenu, "tests menu after the load test");
  simpower::setAdapter(15.0f);
  run(1500);
  waitStill("load test: still", 200, 5000);
  w.leftLimitMm = left;
}

void forceLive() {
  const app::Screens& s = scr();
  if (!openItem(s.testsMenu, 3, s.forceLive, "force sensor live")) return;
  setForkLoad(12.5);
  run(800);
  snap("test_force_live");
  press(Key::Ok);  // tare (not saved)
  run(400);
  snap("test_force_live_tared");
  setForkLoad(0.0);
  run(TOAST_WAIT);
  calibrateForce(false);
  run(300);
  snap("test_force_live_uncalibrated");
  calibrateForce(true);
  press(Key::Right);
  expectScreen(s.forceCal, "Right opens the force calibration");
  press(Key::Left);
  expectScreen(s.forceLive, "back on the live force");
  press(Key::Left);
  expectScreen(s.testsMenu, "tests menu after the force sensor");
}

void driverStatus() {
  const app::Screens& s = scr();
  if (!openItem(s.testsMenu, 5, s.driver, "driver status")) return;
  run(600);
  snap("test_driver");
  simworld::world().driverConnected = false;
  press(Key::Ok);  // connect again: no answer
  run(600);
  snap("test_driver_offline");
  simworld::world().driverConnected = true;
  run(TOAST_WAIT);
  press(Key::Ok);
  run(600);
  expect(ctx().motor.driverConnected(), "driver connected again");
  press(Key::Left);
  expectScreen(s.testsMenu, "tests menu after the driver status");
}

// --- With a loaded syringe -------------------------------------------------------------------

void volumeCalibration() {
  const app::Screens& s = scr();
  Context& c = ctx();
  if (!openItem(s.calMenu, 1, s.volumeCal, "volume calibration")) return;
  run(TOAST_WAIT);  // the notice of the refusals before
  snap("cal_volume_prepare");
  // The volume: 10/15/20 ml (2026-10-31), Up/Down before the start.
  press(Key::Up);
  run(100);
  snap("cal_volume_prepare_15ml");
  pressN(Key::Up, 2);  // 20 ml, then nothing beyond
  press(Key::Down);
  press(Key::Down);    // back to 10 ml for the rest of the tour
  run(100);
  press(Key::Ok);
  run(4000);
  snap("cal_volume_dispensing");
  press(Key::StartStop);
  run(300);
  snap("cal_volume_stopped");
  expect(!c.pump.serviceBusy(), "S/S stopped the dispense");
  press(Key::StartStop);  // S/S continues (it must not start an infusion here)
  run(200);
  expect(c.pump.serviceBusy() && c.pump.state() == PumpState::Ready, "S/S continued the dispense");
  waitFor("volume calibration: dispense done", [&c] { return !c.pump.serviceBusy(); }, 90000, 5);
  run(300);
  snap("cal_volume_weigh");
  pressN(Key::Down, 13);  // the scale shows 9,85 g (start value 9,98 g: 10 ml at 0,998 g/ml)
  press(Key::Right);
  expectScreen(s.valueEdit, "weight editor");
  run(100);
  snap("cal_volume_editor");
  cancelEdit();  // keep 9,87 g
  expectScreen(s.volumeCal, "back in the volume calibration");
  press(Key::Ok);
  run(100);
  snap("cal_volume_result");
  press(Key::Left);  // back to the weight
  hold(Key::Down, 2600);
  press(Key::Ok);
  run(100);
  snap("cal_volume_large_deviation");
  press(Key::Left);
  hold(Key::Up, 2600);
  press(Key::Ok);
  press(Key::Ok);  // save
  expectScreen(s.calMenu, "calibration menu after the volume calibration");
  run(100);
  snap("cal_volume_saved");
  const float v = c.settings.data().mlPerCm;
  expect(v > 5.6f && v < 6.6f && fabsf(v - cfg::DEF_ML_PER_CM) > 0.001f, "volume per cm saved");
  c.settings.data().mlPerCm = cfg::DEF_ML_PER_CM;
  run(TOAST_WAIT);

  // A weight far too small gives an impossible value: it cannot be saved.
  if (openItem(s.calMenu, 1, s.volumeCal, "volume calibration again")) {
    press(Key::Ok);
    waitFor("volume calibration: second dispense done", [&c] { return !c.pump.serviceBusy(); }, 90000, 5);
    run(300);
    hold(Key::Down, 6000);
    press(Key::Ok);
    run(100);
    snap("cal_volume_invalid");
    press(Key::Ok);  // no save
    expectScreen(s.volumeCal, "an invalid result is not saved");
    expect(fabsf(c.settings.data().mlPerCm - cfg::DEF_ML_PER_CM) < 1e-6f, "volume per cm unchanged");
    press(Key::Left);  // back to the weight
    press(Key::Left);  // leave without saving
    expectScreen(s.calMenu, "calibration menu after the invalid result");
  }
}

// Volume per cm from the weighed filling (2026-10-31): nothing moves, the weight over the travel from the
// contact to the empty position.
void volumeFromFilling() {
  const app::Screens& s = scr();
  Context& c = ctx();
  if (!openItem(s.calMenu, 4, s.volumeFill, "volume per cm from the filling")) return;
  run(300);
  snap("cal_fill_prepare");
  const uint32_t moves = simworld::world().moveStarts;
  press(Key::Ok);
  run(100);
  snap("cal_fill_weigh");
  pressN(Key::Down, 30);  // 0,30 g less than the old calibration says
  press(Key::Ok);
  run(100);
  snap("cal_fill_result");
  expect(simworld::world().moveStarts == moves, "from the filling: nothing moved");
  const float before = c.settings.data().mlPerCm;
  press(Key::Ok);  // save
  expectScreen(s.calMenu, "calibration menu after the volume from the filling");
  const float v = c.settings.data().mlPerCm;
  expect(v < before && v > before * 0.98f, "volume per cm from the filling saved (a little smaller)");
  c.settings.data().mlPerCm = cfg::DEF_ML_PER_CM;
  run(TOAST_WAIT);
}

// The volume calibration refuses to start without 12 V and without a ready driver.
void volumeCalRefusals() {
  const app::Screens& s = scr();
  setSupply(0.0f);
  run(1500);
  visit(s.calMenu, 1, s.volumeCal, "cal_volume_no_power");
  setSupply(12.1f);
  run(1500);
  // 12 V comes back, but the driver does not answer: it cannot be set up again.
  setSupply(0.0f);
  run(1500);
  simworld::world().driverConnected = false;
  setSupply(12.1f);
  run(1500);
  expect(!ctx().pump.driverReady(), "driver not ready after the supply loss");
  visit(s.calMenu, 1, s.volumeCal, "cal_volume_driver");
  simworld::world().driverConnected = true;
  run(1500);
}

// Geräteinfo, OK: the arms wave in turn to a tune, the LED green with the front arm and red with the rear
// one; the show ends by itself (arms open, the pump sets the LED again). OK again ends it at once.
void aboutEasterEgg() {
  const app::Screens& s = scr();
  if (!openItem(s.menu, 2, s.about, "about easter egg")) return;
  const SettingsData& d = ctx().settings.data();
  Grippers& g = ctx().grippers;
  Indicators& led = ctx().indicators;
  const auto wave = [&d](uint8_t arm) { return d.servoOpen[arm] + (d.servoClosed[arm] - d.servoOpen[arm]) / 2; };
  press(Key::Ok);
  run(100);
  expect(led.melody(), "easter egg: the tune plays");
  expect(g.angle(0) == wave(0) && g.angle(1) == d.servoOpen[1], "easter egg: the front arm waves first");
  expect(led.green() && !led.red(), "easter egg: green with the front arm");
  run(450);
  expect(g.angle(0) == d.servoOpen[0] && g.angle(1) == wave(1), "easter egg: then the rear arm");
  expect(!led.green() && led.red(), "easter egg: red with the rear arm");
  expect(!ctx().motor.moving(), "easter egg: the head stands still");
  run(7500);
  expect(!led.melody(), "easter egg: the tune ends");
  expect(g.angle(0) == d.servoOpen[0] && g.angle(1) == d.servoOpen[1], "easter egg: the arms are open again");
  expect(led.green() && !led.red(), "easter egg: the pump sets the LED again");
  press(Key::Ok);
  run(1000);
  expect(led.melody(), "easter egg: again");
  press(Key::Ok);
  run(100);
  expect(!led.melody() && g.angle(0) == d.servoOpen[0] && g.angle(1) == d.servoOpen[1], "easter egg: OK ends it");
  press(Key::Left);
  expectScreen(s.menu, "back in the menu");
}

void withSyringe() {
  const app::Screens& s = scr();
  if (!loadSyringe()) return;
  openServiceMenu();
  openItem(s.serviceMenu, 0, s.calMenu, "calibration menu");
  volumeCalRefusals();
  volumeCalibration();
  volumeFromFilling();
  visit(s.calMenu, 2, s.emptyCal, "cal_empty_syringe_loaded");
  visit(s.calMenu, 0, s.forceCal, "cal_force_syringe_loaded");
  press(Key::Left);
  openItem(s.serviceMenu, 5, s.testsMenu, "tests menu");
  visit(s.testsMenu, 1, s.motorTest, "test_motor_syringe_loaded");
  visit(s.testsMenu, 2, s.stress, "test_stress_syringe_loaded");
  if (openItem(s.testsMenu, 3, s.forceLive, "force sensor live with a syringe")) {
    const int32_t offset = ctx().loadCell.offset();
    press(Key::Ok);  // tare refused
    run(400);
    snap("test_force_live_syringe_loaded");
    expect(ctx().loadCell.offset() == offset && !ctx().loadCell.taring(), "no tare with a gripped syringe");
    // S/S on a service screen never starts an infusion, even with a valid program.
    ctx().pump.program().markSet();
    press(Key::StartStop);
    run(200);
    expect(ctx().pump.state() == PumpState::Ready && ctx().ui.current() == s.forceLive,
           "S/S on a service screen does not start the infusion");
    snap("test_force_live_start_refused");
    ctx().pump.program().clearSet();
    run(TOAST_WAIT);
  }
  home();
  // "Richtung umkehren" is refused with a syringe loaded.
  openServiceMenu();
  if (openItem(s.serviceMenu, 3, s.motorMenu, "motor menu with a syringe")) {
    const uint8_t dir = ctx().settings.data().invertDir;
    static_cast<MenuScreen*>(s.motorMenu)->resetSelection();
    pressN(Key::Down, 3);  // Richtung umkehren (after Leiser Modus, Leise bis)
    press(Key::Ok);
    run(100);
    expect(ctx().settings.data().invertDir == dir && ctx().motor.invertDir() == (dir != 0),
           "direction unchanged with a syringe loaded");
    snap("service_direction_refused");
    run(TOAST_WAIT);
    press(Key::Left);
  }
  // A settings reset with a syringe keeps the zero of the loading (the stored zero has no syringe).
  {
    Context& c = ctx();
    const int32_t tare = c.loadCell.offset();
    c.settings.data().loadCellOffset = tare + 5000;
    openItem(s.serviceMenu, 10, s.dialog, "reset settings question with a syringe");
    press(Key::Ok);
    run(100);
    expect(c.loadCell.offset() == tare, "settings reset keeps the tare of the loading");
    c.settings.data().loadCellOffset = tare;  // back to the tour setup
    c.settings.data().defaultVolumeMl = 5.0f;
    c.settings.data().defaultRateMlH = 60.0f;
    c.saveSettings();
    c.pump.resetProgram();
    run(TOAST_WAIT);
  }
  home();
  unloadSyringe();
  waitScreen(s.main, "main screen after the removal", 3000);

  // Too little content for the 10 ml of the volume calibration.
  if (!loadSyringe(-125.0)) return;
  openServiceMenu();
  openItem(s.serviceMenu, 0, s.calMenu, "calibration menu");
  visit(s.calMenu, 1, s.volumeCal, "cal_volume_low_content");
  visit(s.calMenu, 4, s.volumeFill, "cal_fill_low_content");
  home();
  unloadSyringe();
  waitScreen(s.main, "main screen after the removal", 3000);
}

// Both resets, executed: the settings go back, the calibration stays (or not, factory reset).
void resets() {
  const app::Screens& s = scr();
  Context& c = ctx();
  c.settings.data().pressureLevel = 0;
  c.saveSettings();
  openServiceMenu();
  openItem(s.serviceMenu, 10, s.dialog, "reset settings question");
  press(Key::Ok);
  run(100);
  expectScreen(s.main, "main screen after the reset");
  snap("service_reset_done");
  const SettingsData def = Settings::defaults();
  const SettingsData now = stored();
  expect(now.pressureLevel == def.pressureLevel, "reset: settings back to the defaults");
  expect(now.loadCellCountsPerN != 0.0f && now.emptyPosValid, "reset: calibration kept");
  run(TOAST_WAIT);
  openServiceMenu();
  openItem(s.serviceMenu, 11, s.dialog, "factory reset question");
  press(Key::Ok);
  run(100);
  expectScreen(s.main, "main screen after the factory reset");
  snap("service_factory_done");
  expect(stored().loadCellCountsPerN == def.loadCellCountsPerN && !stored().emptyPosValid,
         "factory reset: calibration gone");
  expect(!c.loadCell.calibrated(), "factory reset applied to the force sensor");
  run(TOAST_WAIT);
}

// Firmware-Update: the question, "Zurück" leaves it alone, "Starten" reboots into the USB bootloader
// after the toast (the stub only counts the request).
void firmwareUpdate() {
  const app::Screens& s = scr();
  Context& c = ctx();
  openItem(s.serviceMenu, 12, s.dialog, "firmware update question");
  snap("service_firmware_update_question");
  press(Key::Left);
  expect(rp2040.bootloaderRequests == 0, "firmware update: Zurück does not reboot");
  openItem(s.serviceMenu, 12, s.dialog, "firmware update question");
  press(Key::Ok);
  run(100);
  snap("service_firmware_update_toast");
  expect(rp2040.bootloaderRequests == 0, "firmware update: the toast is shown before the reboot");
  expect(!c.motor.enabled(), "firmware update: motor off before the reboot");
  expect(!simpower::power().wdtEnabled, "firmware update: external watchdog off before the reboot");
  run(1000);
  expect(rp2040.bootloaderRequests == 1, "firmware update: reboot into the bootloader");
  rp2040.bootloaderRequests = 0;
  c.board.watchdog.enable(c.board.expander);  // the stub does not reboot: the tour goes on as before
  run(TOAST_WAIT);
}

}  // namespace

void tourService() {
  const app::Screens& s = scr();

  // --- Einstellungen (DESIGN 3.7) ---
  press(Key::Ok);
  openItem(s.menu, 1, s.settingsMenu, "settings menu");
  snap("settings");
  openItem(s.settingsMenu, 0, s.choice, "pressure alarm choice");
  snap("settings_pressure_choice");
  press(Key::Down);
  press(Key::Ok);  // Hoch
  expectScreen(s.settingsMenu, "settings menu after the choice");
  expect(ctx().settings.data().pressureLevel == 2, "pressure level High chosen");
  expect(stored().pressureLevel == 2, "pressure level saved in the flash");
  expect(fabsf(ctx().pump.pressureLimitN() - ctx().settings.data().pressureLevelN[2]) < 0.01f,
         "the pump uses the new pressure level");
  expect(menuItems(s.settingsMenu, 12) && menuItems(s.soundMenu, 5), "every user setting of DESIGN 3.7");
  visit(s.settingsMenu, 3, s.valueEdit, "settings_near_end_editor");
  // "Hinweis vor Ende" off: no pre-alarm, the rows of its tone and time are hidden; on again.
  openItem(s.settingsMenu, 1, s.settingsMenu, "pre-alarm switch");
  expect(ctx().settings.data().nearEndOn == 0 && stored().nearEndOn == 0, "pre-alarm off and saved");
  run(600);
  snap("settings_near_end_off");
  press(Key::Ok);
  expect(ctx().settings.data().nearEndOn == 1 && stored().nearEndOn == 1, "pre-alarm on again");
  // Default volume: the untouched program follows at once.
  if (openItem(s.settingsMenu, 8, s.valueEdit, "default volume editor")) {
    pressN(Key::Up, 2);
    snap("settings_default_volume_editor");
    press(Key::Ok);
    const float dv = ctx().settings.data().defaultVolumeMl;
    expect(dv > 5.1f && stored().defaultVolumeMl == dv, "default volume changed and saved");
    expect(fabsf(ctx().pump.program().volumeMl() - dv) < 0.01f, "the program uses the new default volume");
    ctx().settings.data().defaultVolumeMl = 5.0f;  // back to the tour setup
    ctx().pump.resetProgram();
  }
  snapScrolled(s.settingsMenu, 11, "settings_bottom");  // Töne, Nachtmodus, Parken beim Aus
  openItem(s.settingsMenu, 9, s.soundMenu, "sound menu");
  press(Key::Ok);  // Tastenklick on
  expect(ctx().indicators.keyClick() && stored().keyClick == 1, "key click on, applied and saved");
  snap("settings_sound");
  press(Key::Ok);  // and off again
  press(Key::Down);
  press(Key::Ok);  // Hinweistöne off: crossed speaker in the status bar
  expect(!ctx().indicators.infoBeeps() && ctx().ui.status().muted, "info beeps off, shown in the status bar");
  snap("settings_sound_muted");
  press(Key::Ok);  // on again
  expect(ctx().indicators.infoBeeps() && stored().infoBeeps == 1, "info beeps on again");
  press(Key::Down);  // Optionale Töne
  press(Key::Ok);    // off -> hides "Endmelodie"
  expect(!ctx().indicators.optionalTones() && !stored().optionalTonesOn(),
         "optional tones off and saved");
  press(Key::Ok);    // on again
  expect(ctx().indicators.optionalTones() && stored().optionalTonesOn(),
         "optional tones on again");
  press(Key::Down);  // Endmelodie
  press(Key::Ok);
  expectScreen(s.choice, "end-of-infusion melody choice");
  snap("settings_end_melody");
  press(Key::Down);
  press(Key::Ok);    // Nachtmusik
  expect(ctx().settings.data().endMelody() == 1 && stored().endMelody() == 1, "end melody saved");
  press(Key::Ok);    // back to Fanfare
  press(Key::Up);
  press(Key::Ok);
  press(Key::Left);
  press(Key::Left);

  // --- Service & Kalibrierung (DESIGN 3.8): no menu item, Up + Down held in the menu ---
  expectScreen(s.menu, "main menu before the key chord");
  serviceChord();
  snap("service_warning");
  press(Key::Ok);
  expectScreen(s.serviceMenu, "service menu");
  snap("service");
  expect(menuItems(s.serviceMenu, 13) && menuItems(s.calMenu, 5) && menuItems(s.syringeMenu, 5) &&
             menuItems(s.pressureMenu, 6) && menuItems(s.motorMenu, 7) && menuItems(s.testsMenu, 10),
         "every service item of DESIGN 3.8");

  openItem(s.serviceMenu, 0, s.calMenu, "calibration menu");
  snap("service_calibration");
  forceCalibration();
  visit(s.calMenu, 1, s.volumeCal, "cal_volume_no_syringe");
  visit(s.calMenu, 4, s.volumeFill, "cal_fill_no_syringe");
  emptyCalibration();
  press(Key::Left);

  openItem(s.serviceMenu, 1, s.syringeMenu, "service syringe menu");
  snap("service_syringe");
  visit(s.syringeMenu, 0, s.valueEdit, "service_ml_per_cm_editor");
  press(Key::Left);

  openItem(s.serviceMenu, 2, s.pressureMenu, "pressure and safety menu");
  snap("service_pressure");
  visit(s.pressureMenu, 4, s.valueEdit, "service_rise_warning_editor");
  snapScrolled(s.pressureMenu, 5, "service_pressure_bottom");
  press(Key::Left);

  openItem(s.serviceMenu, 3, s.motorMenu, "motor and drive menu");
  snap("service_motor");
  visit(s.motorMenu, 0, s.valueEdit, "service_motor_current_editor");
  visit(s.motorMenu, 2, s.valueEdit, "service_stealth_max_editor");
  snapScrolled(s.motorMenu, 6, "service_motor_bottom");
  press(Key::Left);

  gripperScreen();

  openItem(s.serviceMenu, 5, s.testsMenu, "tests menu");
  snap("service_tests");
  snapScrolled(s.testsMenu, 9, "service_tests_bottom");
  keysTest();
  motorTest();
  stressTest();
  forceLive();
  if (openItem(s.testsMenu, 4, s.ledMenu, "LED and buzzer test")) {
    press(Key::Ok);  // LED grün on
    run(200);
    snap("test_led");
    press(Key::Ok);
    press(Key::Left);
  }
  driverStatus();
  visit(s.testsMenu, 6, s.systemInfo, "test_system_info");
  visit(s.testsMenu, 7, s.devices, "test_devices");
  visit(s.testsMenu, 8, s.dialog, "test_watchdog_question");  // Back: the test itself restarts the Pico
  // The power-fail alarm armed for a test (and off again when the service menu is left).
  if (openItem(s.testsMenu, 9, s.testsMenu, "power-fail alarm toggle")) {
    run(300);
    expect(simpower::power().alarmArmed, "service: power-fail alarm armed for the test");
    snap("test_power_fail_alarm");
    press(Key::Ok);
    run(300);
    expect(!simpower::power().alarmArmed, "service: power-fail alarm off again");
    run(TOAST_WAIT);
  }
  press(Key::Left);

  // Energy readouts, the protocol and the counters.
  openItem(s.serviceMenu, 6, s.energyMenu, "energy menu");
  snap("service_energy_menu");
  visit(s.energyMenu, 0, s.energy, "service_energy");
  visit(s.energyMenu, 1, s.stress, "service_energy_discharge");
  visit(s.energyMenu, 3, s.valueEdit, "service_energy_trim_battery");
  press(Key::Left);
  visit(s.serviceMenu, 7, s.log, "service_log");
  // The diagnostic log in the flash: overview, and the question before clearing it.
  openItem(s.serviceMenu, 8, s.diagMenu, "diagnostic log menu");
  visit(s.diagMenu, 0, s.diagLog, "service_diag_log");
  expect(ctx().diag.enabled() && ctx().diag.used() > 0, "diagnostic log: records written");
  openItem(s.diagMenu, 1, s.dialog, "clear the diagnostic log question");
  snap("service_diag_log_clear_question");
  press(Key::Left);
  press(Key::Left);
  // Read out over USB (AppDiag): the whole log as CSV lines up to "#end", and the status line.
  {
    uint64_t cur = 0;
    char buf[4096];
    while (sim::serialRead(cur, buf, sizeof buf)) {
    }
    std::string out;
    const auto take = [&] {
      size_t n;
      while ((n = sim::serialRead(cur, buf, sizeof buf)) > 0) out.append(buf, n);
      return out;
    };
    sim::serialInput("log\n");
    waitFor("diagnostic log dump", [&] { return take().find("#end count=") != std::string::npos; }, 20000);
    expect(out.find("#info enabled=1") != std::string::npos && out.find("\nS,") != std::string::npos &&
               out.find(",boot,") != std::string::npos && out.find(",battery,kind=boot_estimate") != std::string::npos,
           "diagnostic log dump: info, samples, the boot estimate");
    out.clear();
    sim::serialInput("status\n");
    run(200);
    take();
    expect(out.find("#status vin=") != std::string::npos, "diagnostic log: status line");
  }
  visit(s.serviceMenu, 9, s.counters, "service_counters");

  openItem(s.serviceMenu, 10, s.dialog, "reset settings question");
  snap("service_reset_question");
  press(Key::Left);
  openItem(s.serviceMenu, 11, s.dialog, "factory reset question");
  snap("service_factory_question");
  press(Key::Left);
  firmwareUpdate();
  press(Key::Left);

  // --- Geräteinfo ---
  visit(s.menu, 2, s.about, "about");
  aboutEasterEgg();
  home();

  // --- Service screens with a loaded syringe ---
  withSyringe();

  // --- Resets, last: they undo the tour setup ---
  resets();
}
