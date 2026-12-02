// Helpers of the scripted UI tour, see preview_sim.h.
#include "preview_sim.h"
#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>
#include "Config.h"
#include "Pins.h"
#include "app/App.h"
#include "app/Context.h"
#include "fake_hw.h"
#include "fake_power.h"
#include "sim.h"
#include "ui/MenuScreen.h"
#include "ui/ScreenManager.h"

namespace pv {

namespace {

int g_failures = 0;
int g_frameNo = 0;

const char* topTitle() {
  const Screen* s = ctx().ui.current();
  return s ? s->title() : "(none)";
}

void fail(const char* fmt, ...) {
  g_failures++;
  char msg[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);
  printf("  FAILED: %s [t=%.1f s, pump %s, screen \"%s\"]\n", msg, sim::now() / 1000.0,
         Pump::stateName(ctx().pump.state()), topTitle());
}

}  // namespace

Context& ctx() { return app::context(); }
const app::Screens& scr() { return app::screens(); }

// --- Running the firmware --------------------------------------------------------------------

void boot() {
  for (uint8_t k = 0; k < KEY_COUNT; k++) sim::keyUp(static_cast<Key>(k));
  sim::setPin(pins::START_STOP, HIGH);
  sim::setSupplyVolts(12.1f);
  sim::eepromErase();
  simworld::reset();  // the head starts at -30 mm, so the boot homing is exercised
  sim::setSerialEcho(true);
  app::begin();
  sim::setSerialEcho(false);

  Context& c = ctx();
  simworld::attach(&c.grippers, &c.settings.data());
  // Tour setup: a calibrated pump (force sensor and empty position) and short program defaults
  // (5 ml at 60 ml/h), so the infusion reaches its end within minutes of simulated time.
  calibrateForce(true);
  calibrateEmpty(true);
  SettingsData& s = c.settings.data();
  s.loadCellRate80 = 1;  // the simulated HX711 board has its jumper at 80 Hz (preview_safety: 10 Hz)
  c.loadCell.setRate80(true);
  s.defaultVolumeMl = 5.0f;
  s.defaultRateMlH = 60.0f;
  c.pump.resetProgram();
  simworld::tick();
}

// By the clock: a pass takes its slice plus the bus time of the I2C accesses in it.
// Title check: a title that would be shortened next to the widest power badge fails the tour (once
// per title).
void checkTitles() {
  static uint32_t seen = 0;
  static char last[48] = "";
  const ScreenManager& ui = ctx().ui;
  if (ui.titleCuts() == seen) return;
  seen = ui.titleCuts();
  if (strcmp(last, ui.cutTitle()) == 0) return;
  strncpy(last, ui.cutTitle(), sizeof(last) - 1);
  fail("title too long for the status bar with the power badge: \"%s\"", last);
}

void run(uint32_t ms, uint32_t slice) {
  if (slice == 0) slice = 1;
  const uint32_t end = sim::now() + ms;
  while (static_cast<int32_t>(sim::now() - end) < 0) {
    simworld::tick();
    sim::advance(slice);
    if (simpower::boardPowered()) app::loop();  // a board without supply: the Pico does not run
    checkTitles();
  }
}

bool waitFor(const char* what, const std::function<bool()>& done, uint32_t timeoutMs, uint32_t slice) {
  for (uint32_t t = 0; t < timeoutMs; t += slice) {
    if (done()) return true;
    run(slice, slice);
  }
  if (done()) return true;
  fail("timeout after %u ms waiting for: %s", static_cast<unsigned>(timeoutMs), what);
  return false;
}

bool waitScreen(const Screen* s, const char* what, uint32_t timeoutMs) {
  return waitFor(what, [s] { return ctx().ui.current() == s; }, timeoutMs);
}

// --- Keys ------------------------------------------------------------------------------------

void keyDown(Key k) { sim::keyDown(k); }
void keyUp(Key k) { sim::keyUp(k); }

void press(Key k, uint32_t holdMs) {
  sim::keyDown(k);
  run(holdMs);
  sim::keyUp(k);
  run(60);
}

void startFromReady() {
  press(Key::StartStop);
  run(200);
  expectScreen(scr().review, "summary \"Überprüfen\" before the start");
  press(Key::StartStop);
  run(200);
}

void serviceChord() {
  sim::keyDown(Key::Up);
  run(80);
  sim::keyDown(Key::Down);
  run(cfg::SERVICE_CHORD_MS + 200);
  sim::keyUp(Key::Up);
  sim::keyUp(Key::Down);
  run(100);
  expectScreen(scr().dialog, "service warning after Up + Down");
}

void openServiceMenu() {
  home();
  press(Key::Ok);
  expectScreen(scr().menu, "main menu");
  serviceChord();
  press(Key::Ok);
  expectScreen(scr().serviceMenu, "service menu");
}

void pressN(Key k, int n) {
  for (int i = 0; i < n; i++) press(k);
}

void hold(Key k, uint32_t ms) { press(k, ms); }

void cancelEdit() { hold(Key::Left, cfg::KEY_LONG_MS + 200); }

void home() {
  hold(Key::Left, cfg::KEY_LONG_MS + 200);
  expectScreen(scr().main, "main screen");
}

// --- Checks and navigation -------------------------------------------------------------------

bool expect(bool ok, const char* what) {
  if (!ok) fail("check: %s", what);
  return ok;
}

bool expectScreen(const Screen* s, const char* what) {
  if (ctx().ui.current() == s) return true;
  fail("expected screen: %s", what);
  return false;
}

bool openItem(Screen* menu, int downs, const Screen* expected, const char* what) {
  if (!expectScreen(menu, "the menu to open an item from")) return false;
  static_cast<MenuScreen*>(menu)->resetSelection();
  menu->invalidate();
  pressN(Key::Down, downs);
  press(Key::Ok);
  run(40);
  return expectScreen(expected, what);
}

int failures() { return g_failures; }

// --- Frames ----------------------------------------------------------------------------------

void snap(const char* name) {
  char file[96];
  snprintf(file, sizeof(file), "%02d_%s", ++g_frameNo, name);
  ctx().ui.redraw();
  checkTitles();
  if (!sim::saveFrame(file)) fail("frame %s not written", file);
  printf("  %-34s %-10s %s\n", file, Pump::stateName(ctx().pump.state()), topTitle());
}

// --- World -----------------------------------------------------------------------------------

void insertSyringe(double plungerMm, double emptyMm) { simworld::insertSyringe(plungerMm, emptyMm); }
void removeSyringe() { simworld::removeSyringe(); }

void setFlange(bool inHolder) {
  simworld::world().inserted = inHolder;
  simworld::syncPins();
}

void setBlocked(bool blocked) { simworld::world().blocked = blocked; }
void setExtraForce(double n) { simworld::world().extraForceN = n; }
void setSupply(float volts) { sim::setSupplyVolts(volts); }
void setSensorOffline(bool offline) { simworld::world().sensorOffline = offline; }
void setDriveStalled(bool stalled) { simworld::world().driveStalled = stalled; }

void calibrateForce(bool calibrated) {
  Context& c = ctx();
  SettingsData& s = c.settings.data();
  s.loadCellCountsPerN = calibrated ? simworld::world().countsPerN : 0.0f;
  s.loadCellOffset = simworld::world().rawZero;
  c.loadCell.setCalibration(s.loadCellOffset, s.loadCellCountsPerN);
}

void calibrateEmpty(bool calibrated, float emptyMm) {
  SettingsData& s = ctx().settings.data();
  s.emptyPosMm = emptyMm;
  s.emptyPosValid = calibrated ? 1 : 0;
}

// --- Pump shortcuts --------------------------------------------------------------------------

bool loadSyringe(double plungerMm) {
  Pump& pump = ctx().pump;
  if (!waitFor("pump without a syringe", [&] { return pump.state() == PumpState::NoSyringe; }, 150000, 5)) return false;
  insertSyringe(plungerMm);
  run(400);
  press(Key::Syringe);
  // No confirmation: the plunger search starts by itself once the syringe was detected.
  if (!waitFor("loading: syringe loaded", [&] { return pump.state() == PumpState::Ready; }, 150000, 5)) return false;
  press(Key::Ok);                       // "Spritze eingespannt" -> program screen
  press(Key::Left);                     // back to the main screen
  home();
  return pump.state() == PumpState::Ready;
}

bool unloadSyringe() {
  Pump& pump = ctx().pump;
  press(Key::Syringe);
  if (!expectScreen(scr().dialog, "dialog \"Spritze entnehmen?\"")) return false;
  press(Key::Ok);
  if (!waitFor("unloading: take the syringe out", [&] { return pump.unloadStep() == UnloadStep::WaitRemoval; },
               20000))
    return false;
  removeSyringe();
  return waitFor("pump without a syringe", [&] { return pump.state() == PumpState::NoSyringe; }, 150000, 5);
}

}  // namespace pv
