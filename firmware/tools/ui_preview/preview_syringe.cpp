// Tour part 2: the syringe key and the wizard beyond the happy path. Starts with a syringe loaded
// (Ready, main screen) and ends on the main screen without a syringe. See preview_sim.h.
#include "Config.h"
#include "app/App.h"
#include "app/Context.h"
#include "fake_hw.h"
#include "preview_sim.h"
#include "ui/ScreenManager.h"

using namespace pv;

namespace {

Pump& pump() { return ctx().pump; }

bool approaching() { return pump().loadStep() == LoadStep::Approaching; }
bool step(LoadStep s) { return pump().state() == PumpState::Loading && pump().loadStep() == s; }

// From the main screen without a syringe: insert one, SYR; the search starts by itself once the
// syringe was detected. preparing: take a frame while the head runs back to its start position.
void startSearch(double plungerMm, double emptyMm = -140.0, bool preparing = false) {
  insertSyringe(plungerMm, emptyMm);
  run(400);
  press(Key::Syringe);
  if (preparing) {
    waitFor("loading: head moves back", [] { return step(LoadStep::Retracting) && ctx().motor.moving(); }, 3000);
    run(1500);
    snap("load_preparing");
  }
  waitFor("loading: syringe detected", [] { return step(LoadStep::Detected); }, 150000, 5);
  waitFor("loading: plunger search starts by itself", approaching, cfg::LOAD_SETTLE_MS + 500);
}

// Failed step on screen: take the frame.
void failShot(LoadFail f, const char* name, uint32_t timeoutMs) {
  waitFor(name, [f] { return step(LoadStep::Failed) && pump().loadFail() == f; }, timeoutMs, 5);
  run(300);
  expectScreen(scr().syringe, "loading wizard shows the failure");
  snap(name);
}

}  // namespace

void tourSyringe() {
  // --- Remove the syringe (Ready) ---
  // I4: OK opens the menu consistently even when the syringe is empty.
  press(Key::Ok);
  run(300);
  expectScreen(scr().menu, "menu with a syringe");
  snap("menu_ready");
  press(Key::Left);
  press(Key::Syringe);
  expectScreen(scr().dialog, "dialog \"Spritze entnehmen?\"");
  snap("remove_question");
  press(Key::Ok);
  expectScreen(scr().syringe, "unloading wizard");
  run(300);
  expect(pump().unloadStep() == UnloadStep::Releasing, "unloading: grippers open first");
  snap("unload_releasing");
  waitFor("unloading: head moves back", [] { return pump().unloadStep() == UnloadStep::Retracting; }, 3000);
  run(1200);
  snap("unload_retracting");
  waitFor("unloading: take the syringe out", [] { return pump().unloadStep() == UnloadStep::WaitRemoval; }, 20000);
  run(300);
  snap("unload_take_out");
  run(1500);
  snap("unload_take_out_anim");
  removeSyringe();
  waitScreen(scr().main, "main screen after the removal", 3000);
  run(200);
  snap("unload_homing");
  waitFor("pump without a syringe", [] { return pump().state() == PumpState::NoSyringe; }, 120000, 5);
  press(Key::Ok);
  expectScreen(scr().menu, "menu without a syringe");
  snap("menu_no_syringe");
  press(Key::Left);

  // --- Loading with a syringe already in the holder ---
  insertSyringe(-60.0);
  run(500);
  snap("syringe_in_holder");
  press(Key::Syringe);
  waitFor("loading: syringe detected", [] { return pump().loadStep() == LoadStep::Detected; }, 30000);
  // S/S before the automatic start: it is held, nothing moves; OK continues.
  press(Key::StartStop);
  expect(step(LoadStep::Stopped), "S/S holds the automatic search start");
  run(cfg::LOAD_SETTLE_MS * 2);
  expect(step(LoadStep::Stopped) && !ctx().motor.moving(), "a held search does not start by itself");
  snap("load_held");
  press(Key::Ok);
  waitFor("loading: plunger search", approaching, 2000);
  run(1500);

  // SYR during the search: stop at once, ask whether to release the syringe. Back = keep it.
  press(Key::Syringe);
  expectScreen(scr().dialog, "dialog \"Spritze freigeben?\"");
  expect(!ctx().motor.moving(), "SYR stops the motor");
  snap("release_question");
  press(Key::Left);
  waitFor("loading: search stopped", [] { return pump().loadStep() == LoadStep::Stopped; }, 1000);
  run(300);
  snap("load_stopped");

  // S/S during the search: the interrupt stops the moving head, the Press is swallowed.
  press(Key::Ok);
  waitFor("loading: plunger search", approaching, 2000);
  run(1000);
  expect(ctx().motor.moving(), "the head moves during the search");
  press(Key::StartStop);
  expect(!ctx().motor.moving(), "S/S stops the head");
  waitFor("loading: S/S stops the search", [] { return pump().loadStep() == LoadStep::Stopped; }, 1000);
  expectScreen(scr().syringe, "loading wizard after S/S");
  // S/S while the search still tares (head standing): App stops it before any screen sees the key.
  press(Key::Ok);
  expect(approaching() && !ctx().motor.moving(), "search starts with the tare");
  press(Key::StartStop, 40);
  waitFor("loading: S/S during the tare", [] { return pump().loadStep() == LoadStep::Stopped; }, 1000);

  // The syringe leaves the holder during the search: loading fails, OK tries again.
  press(Key::Ok);
  waitFor("loading: plunger search", approaching, 2000);
  run(1000);
  setFlange(false);
  waitFor("loading failed", [] { return pump().loadStep() == LoadStep::Failed; }, 3000);
  run(300);
  snap("load_failed");
  setFlange(true);
  run(400);
  press(Key::Ok);
  waitFor("loading: syringe detected again", [] { return pump().loadStep() == LoadStep::Detected; }, 30000);
  waitFor("loading: gentle touch", [] { return approaching() && pump().approachPhase() == PlungerApproach::Phase::Slow; },
          60000, 5);
  run(400);
  snap("load_touching");
  waitFor("loading: grippers close", [] { return step(LoadStep::Gripping); }, 30000, 2);
  run(250);
  snap("load_gripping");
  waitFor("loading: syringe loaded", [] { return pump().state() == PumpState::Ready; }, 120000, 5);
  press(Key::Ok);   // "Spritze eingespannt" -> program screen
  expectScreen(scr().program, "program screen after loading");
  home();

  // --- Empty position not calibrated: "Volumen unbekannt" on every screen with the content ---
  calibrateEmpty(false);
  run(600);
  press(Key::Ok);
  openItem(scr().menu, 2, scr().prime, "prime screen with an unknown content");
  snap("prime_content_unknown");
  home();
  pump().program().setVolume(1.0f, pump().contentMl());
  pump().program().setRate(60.0f, pump().contentMl());
  startFromReady();
  expect(pump().state() == PumpState::Running, "infusion with an unknown content runs");
  run(1500);
  snap("running_content_unknown");
  press(Key::Ok);
  openItem(scr().menu, 3, scr().infusionInfo, "infusion details with an unknown content");
  snap("infusion_info_content_unknown");
  home();
  pump().endInfusion();
  calibrateEmpty(true);
  pump().resetProgram();
  run(600);

  // --- Start refusals ---
  press(Key::StartStop);
  run(100);
  expectScreen(scr().program, "program screen after S/S without a program");
  snap("start_no_program");
  calibrateForce(false);
  press(Key::StartStop);
  expectScreen(scr().review, "summary with the pressure alarm off");
  snap("review_pressure_off");
  press(Key::StartStop);
  expectScreen(scr().dialog, "dialog \"Druckalarm ist aus\"");
  snap("start_uncalibrated");
  press(Key::Left);
  calibrateForce(true);

  // --- SYR while infusing: stop, then release the syringe ---
  press(Key::StartStop);
  expect(pump().state() == PumpState::Running, "infusion runs");
  run(2000);
  press(Key::Syringe);
  expect(pump().state() == PumpState::Paused, "SYR pauses the infusion");
  expectScreen(scr().dialog, "dialog \"Spritze freigeben?\"");
  snap("running_release_question");
  press(Key::Ok);
  expectScreen(scr().syringe, "unloading wizard");
  waitFor("unloading: take the syringe out", [] { return pump().unloadStep() == UnloadStep::WaitRemoval; }, 20000);

  // The drive stalls while homing after the removal: fault, then retry with Right.
  setDriveStalled(true);
  removeSyringe();
  waitFor("homing fault", [] { return pump().state() == PumpState::Fault; }, cfg::HOMING_TIMEOUT_MS + 20000, 10);
  run(300);
  snap("fault");
  press(Key::Ok);
  expectScreen(scr().menu, "menu in a fault");
  snap("menu_fault");
  press(Key::Left);
  setDriveStalled(false);
  press(Key::Right);
  waitFor("pump without a syringe after the retry", [] { return pump().state() == PumpState::NoSyringe; }, 150000, 5);
  expectScreen(scr().main, "main screen after the retry");
  // --- Loading failures (DESIGN 3.5) ---
  // No plunger: the plunger sits beyond the end of the search (the calibrated empty position).
  startSearch(-150.0, -160.0);
  failShot(LoadFail::NoPlunger, "load_failed_no_plunger", 150000);
  press(Key::Left);
  waitScreen(scr().main, "main screen after the cancel", 1000);
  removeSyringe();
  run(400);

  // Force sensor offline during the search (the head first runs back from the end of the search).
  startSearch(-60.0, -140.0, true);
  run(800);
  setSensorOffline(true);
  failShot(LoadFail::SensorError, "load_failed_sensor", 5000);
  setSensorOffline(false);
  run(500);

  // No 12 V when the search would start by itself.
  press(Key::Ok);  // try again
  waitFor("loading: syringe detected again", [] { return step(LoadStep::Detected); }, 30000);
  setSupply(0.0f);
  failShot(LoadFail::NoPower, "load_failed_power", cfg::LOAD_SETTLE_MS + 1000);

  // 12 V back, but the motor driver does not answer: the drive cannot be prepared.
  simworld::world().driverConnected = false;
  setSupply(12.1f);
  run(1500);
  press(Key::Ok);
  waitFor("loading: syringe detected again", [] { return step(LoadStep::Detected); }, 30000);
  failShot(LoadFail::DriveFault, "load_failed_drive", cfg::LOAD_SETTLE_MS + 5000);
  simworld::world().driverConnected = true;
  run(1500);
  press(Key::Ok);
  waitFor("loading: syringe detected after the driver came back", [] { return step(LoadStep::Detected); }, 30000);
  waitFor("loading: syringe loaded", [] { return pump().state() == PumpState::Ready; }, 120000, 5);
  press(Key::Left);  // "Spritze eingespannt" closed without the prime question
  expectScreen(scr().main, "main screen after Back on the loaded syringe");
  unloadSyringe();
  waitScreen(scr().main, "main screen after the removal", 3000);

  // --- Splash (shown again on top): all checks done, then with failed checks ---
  ctx().ui.push(scr().splash);
  run(1700);
  snap("splash_checks_ok");
  ctx().ui.pop();
  run(200);

  setSupply(0.0f);
  setSensorOffline(true);
  simworld::world().driverConnected = false;
  run(1500);
  ctx().ui.push(scr().splash);
  run(1700);
  snap("splash_checks_failed");
  ctx().ui.pop();
  setSensorOffline(false);
  simworld::world().driverConnected = true;
  setSupply(12.1f);
  run(2000);

  // --- Geräteinfo without calibration ---
  calibrateForce(false);
  calibrateEmpty(false);
  press(Key::Ok);
  openItem(scr().menu, 2, scr().about, "about without calibration");
  snap("about_uncalibrated");
  home();
  calibrateForce(true);
  calibrateEmpty(true);
}
