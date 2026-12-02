// Tour part 1: the happy path and every alarm. Starts on the main screen without a syringe and
// ends with an empty syringe loaded (Ready). See preview_sim.h.
#include <math.h>
#include "Config.h"
#include "app/App.h"
#include "app/Context.h"
#include "preview_sim.h"
#include "ui/MenuScreen.h"
#include "ui/ScreenManager.h"

using namespace pv;

namespace {

Pump& pump() { return ctx().pump; }
Alarms& alarms() { return ctx().alarms; }

// Waits for the alarm screen showing id, then takes the frame.
void alarmShot(AlarmId id, const char* name, uint32_t timeoutMs, uint32_t slice = 5) {
  waitFor(name, [id] { return alarms().pending() && alarms().current() == id && ctx().ui.current() == scr().alarm; },
          timeoutMs, slice);
  run(300);
  snap(name);
}

void acknowledge() {
  press(Key::Ok);
  run(200);
}

void startStop() {
  press(Key::StartStop);
  run(200);
}

void resumeRunning(const char* what) {
  startStop();
  waitFor(what, [] { return pump().state() == PumpState::Running; }, 2000);
  run(2000);
}

}  // namespace

// Nachtmodus (I6): while running the green LED pulses discreetly every 5 s, the display dims
// NIGHT_DIM_AFTER_MS after the last key; the waking key (ANY key, including S/S) does nothing else;
// an alarm brightens it; off again for the rest of the tour.
static void nightMode() {
  Context& c = ctx();
  c.settings.data().nightMode = 1;
  run(300);
  expect(c.indicators.led() == Led::GreenNight, "night: subtle 5 s green LED pulse pattern");
  bool sawOn = false, sawOff = false;
  for (int i = 0; i < 125; i++) {
    run(40);
    if (c.indicators.green()) sawOn = true;
    else sawOff = true;
  }
  expect(sawOn && sawOff && !c.indicators.red(), "night: green LED flashes briefly every 5 s");
  expect(!app::nightDimmed(), "night: bright right after switching on");
  run(cfg::NIGHT_DIM_AFTER_MS + 300, 5);
  expect(app::nightDimmed(), "night: dimmed after 10 s without a key");
  snap("running_night_dimmed");
  // Key lock in dimmed mode: even Start/Stop wakes the display first without pausing the infusion (I6).
  press(Key::StartStop);
  run(200);
  expect(!app::nightDimmed() && pump().state() == PumpState::Running && c.ui.current() == scr().main,
         "night: S/S while dimmed only wakes the display");
  run(cfg::NIGHT_DIM_AFTER_MS + 300, 5);
  expect(app::nightDimmed(), "night: dimmed again before OK test");
  press(Key::Ok);
  run(200);
  expect(!app::nightDimmed() && c.ui.current() == scr().main, "night: OK only wakes the display");
  run(cfg::NIGHT_DIM_AFTER_MS / 2);
  expect(!app::nightDimmed(), "night: a key starts the 10 s again");
  press(Key::Ok);
  expectScreen(scr().menu, "night: the next OK opens the menu");
  press(Key::Left);
  run(cfg::NIGHT_DIM_AFTER_MS + 300, 5);
  expect(app::nightDimmed(), "night: dimmed again");
  c.alarms.raise(AlarmId::SensorFault);
  run(300);
  expect(!app::nightDimmed(), "night: an alarm brightens the display");
  expect(c.indicators.led() != Led::Off, "night: the LED shows the alarm");
  c.alarms.clear(AlarmId::SensorFault);
  home();
  c.settings.data().nightMode = 0;
  run(300);
  expect(!app::nightDimmed() && c.indicators.led() != Led::Off, "night off: LED (its pattern, it may blink) and display as before");
}

void tourInfusion() {
  // Main screen while unloading with the wizard closed (hold Left): the syringe key reopens it.
  loadSyringe();
  press(Key::Syringe);
  expectScreen(scr().dialog, "dialog \"Spritze entnehmen?\"");
  press(Key::Ok);
  waitFor("unloading: take the syringe out", [] { return pump().unloadStep() == UnloadStep::WaitRemoval; }, 20000);
  home();
  expectScreen(scr().main, "main screen while unloading");
  snap("main_unloading");
  removeSyringe();
  waitFor("pump without a syringe", [] { return pump().state() == PumpState::NoSyringe; }, 150000, 5);
  run(300);

  // --- Loading wizard (DESIGN 3.5) ---
  press(Key::Syringe);
  expectScreen(scr().syringe, "loading wizard");
  waitFor("loading: insert the syringe", [] { return pump().loadStep() == LoadStep::WaitFlange; }, 30000);
  run(300);
  snap("load_insert");   // the spring clamp swings up, the syringe drops in
  run(1300);
  snap("load_insert_clamp");  // the clamp springs back onto the barrel
  // The main screen while loading, should the wizard ever be closed (Left cancels the loading, so
  // only a full screen stack does it): it says how to go on, SYR opens the wizard again.
  ctx().ui.popToRoot();
  run(300);
  snap("main_loading");
  press(Key::Syringe);
  expectScreen(scr().syringe, "SYR reopens the loading wizard");
  expect(pump().loadStep() == LoadStep::WaitFlange, "loading goes on where it was");
  insertSyringe(-70.0);
  waitFor("loading: syringe detected", [] { return pump().loadStep() == LoadStep::Detected; }, 3000);
  run(300);
  snap("load_detected");
  // No key: the spring clamp holds the syringe, the search starts by itself after LOAD_SETTLE_MS.
  waitFor("loading: plunger search starts by itself", [] { return pump().loadStep() == LoadStep::Approaching; },
          cfg::LOAD_SETTLE_MS + 500);
  run(1500);
  snap("load_searching");
  waitFor("loading: syringe loaded", [] { return pump().state() == PumpState::Ready; }, 120000, 5);
  run(300);
  snap("load_done");

  // OK: the wizard goes on with the program (priming the line is only in the menu).
  press(Key::Ok);
  expectScreen(scr().program, "program screen after loading");
  home();

  // --- Prime the line (menu) ---
  press(Key::Ok);
  openItem(scr().menu, 2, scr().prime, "prime screen from the menu");
  snap("prime");
  keyDown(Key::Right);
  run(1500);
  snap("prime_running");
  keyUp(Key::Right);
  run(300);
  expect(!pump().primeActive(), "prime stops on release");
  snap("prime_done");
  // Every fresh press primes again, up to PRIME_MAX_ML per press.
  keyDown(Key::Right);
  run(1000);
  expect(pump().primeActive(), "prime runs again on a new press");
  keyUp(Key::Right);
  run(200);
  press(Key::Ok);
  expectScreen(scr().menu, "menu after priming");
  home();

  // --- Program (DESIGN 3.4): Rate, Volume, Time; Rate selected first ---
  press(Key::Right);
  expectScreen(scr().program, "program screen");
  snap("program");
  press(Key::Ok);
  expectScreen(scr().valueEdit, "rate editor");
  pressN(Key::Up, 5);
  snap("program_rate_editor");
  press(Key::Ok);
  expectScreen(scr().program, "program screen after the editor");
  snap("program_set");
  Program& prog0 = pump().program();
  const float volume0 = prog0.volumeMl(), rate0 = prog0.rateMlH();

  // Time edited: the rate is calculated.
  press(Key::Up);
  press(Key::Ok);
  expectScreen(scr().valueEdit, "time editor");
  pressN(Key::Up, 3);
  snap("program_time_editor");
  press(Key::Ok);
  expect(pump().program().rateCalculated(), "rate calculated after a time edit");
  snap("program_rate_calculated");
  // Whole syringe: above the content (the largest volume) the editor offers "Ganze Spritze".
  press(Key::Up);
  press(Key::Ok);
  expectScreen(scr().valueEdit, "volume editor");
  hold(Key::Up, 4500);
  snap("program_volume_max_editor");
  press(Key::Up);
  snap("program_volume_whole_editor");
  press(Key::Ok);
  expect(pump().program().wholeSyringe(), "whole syringe set");
  snap("program_whole_syringe");
  // A time too short for the volume: the rate is clamped, the time follows, a toast says so.
  press(Key::Down);
  press(Key::Ok);
  expectScreen(scr().valueEdit, "time editor for the clamp");
  hold(Key::Down, 4000);
  press(Key::Ok);
  run(100);
  expect(ctx().ui.toastVisible(), "toast after a clamped rate");
  snap("program_clamped");
  run(2600);
  // Back to the program of the alarm tour below (2 ml more: room for the extra night-mode / S6 steps
  // before the pre-alarm).
  pump().program().setVolume(volume0 + 2.0f, pump().contentMl());
  pump().program().setRate(rate0, pump().contentMl());
  run(1100);

  // --- Last wizard step: "Überprüfen"; Left changes the values ---
  press(Key::Right);
  expectScreen(scr().review, "summary after \"Weiter\"");
  snap("review");
  press(Key::Left);
  expectScreen(scr().program, "\"Ändern\": back to the program screen");
  home();
  expectScreen(scr().main, "main screen with a program");
  snap("ready_program");

  // --- Infusion: S/S in Ready shows the summary, S/S there starts ---
  startStop();
  expectScreen(scr().review, "summary before every new start");
  startStop();
  expectScreen(scr().main, "main screen after the start");
  expect(pump().state() == PumpState::Running, "infusion runs");
  run(3000, 5);
  snap("running");
  // Without a key the whole screen refreshes by itself, not only the status bar animation.
  const uint32_t full0 = ctx().ui.frames();
  run(3000, 5);
  expect(ctx().ui.frames() >= full0 + 2, "running: the screen refreshes by itself");
  nightMode();
  // Rate extremes: long and short times.
  pump().changeRate(0.25f);
  run(600);
  snap("running_low_rate");
  pump().changeRate(0.1f);
  run(600);
  snap("running_lowest_rate");
  // The highest rate is inside the pre-alarm time at once: no pre-alarm for this frame.
  ctx().settings.data().nearEndOn = 0;
  pump().changeRate(pump().program().rateMax());
  run(600);
  snap("running_high_rate");
  pump().changeRate(rate0);
  run(600);
  ctx().settings.data().nearEndOn = 1;
  press(Key::Ok);
  expectScreen(scr().menu, "menu while infusing");
  snap("menu_running");
  openItem(scr().menu, 3, scr().infusionInfo, "infusion details");
  snap("infusion_info");
  press(Key::Left);
  openItem(scr().menu, 0, scr().valueEdit, "rate change editor");
  snap("rate_change");
  press(Key::Right);  // the tenths
  pressN(Key::Up, 5);
  snap("rate_change_digit");
  press(Key::Ok);
  expectScreen(scr().menu, "menu after the rate change");
  expect(fabsf(pump().rateMlH() - (rate0 + 0.5f)) < 0.01f && pump().state() == PumpState::Running,
         "the new rate runs at once");
  pump().changeRate(rate0);
  // Large live rate jump (>= 2x) asks for confirmation with "Zurück" primary (S6).
  openItem(scr().menu, 0, scr().valueEdit, "rate change editor for large jump");
  press(Key::Left);   // tens digit
  press(Key::Left);   // hundreds digit
  press(Key::Up);     // +100 ml/h (>= 2x rate0 = 65 ml/h)
  press(Key::Ok);
  expectScreen(scr().dialog, "S6: confirm large live rate change");
  snap("rate_change_confirm");
  press(Key::Left);   // Zurück cancels
  expectScreen(scr().menu, "S6: back to menu after cancelling rate jump");
  expect(fabsf(pump().rateMlH() - rate0) < 0.01f, "S6: cancelled rate jump keeps old rate");
  home();

  // Bolus: hold Right on the bolus screen.
  press(Key::Right);
  expectScreen(scr().bolus, "bolus screen");
  snap("bolus");
  keyDown(Key::Right);
  run(1500);
  snap("bolus_running");
  keyUp(Key::Right);
  run(300);
  expect(!pump().bolusActive(), "bolus stops on release");
  snap("bolus_done");
  keyDown(Key::Right);
  run(300);
  expect(pump().bolusActive(), "bolus runs again on a new press");
  waitFor("bolus cap", [] { return !pump().bolusActive(); }, 20000);
  run(300);
  snap("bolus_cap");
  keyUp(Key::Right);
  run(200);
  keyDown(Key::Right);
  run(300);
  expect(pump().bolusActive() && pump().state() == PumpState::Running, "bolus during the infusion");
  press(Key::StartStop);  // while Right is still held
  expect(!ctx().motor.moving(), "S/S stops the bolus at once");
  expect(pump().state() == PumpState::Paused && !pump().bolusActive(), "S/S during a bolus pauses the infusion");
  keyUp(Key::Right);
  run(300);
  expect(!ctx().motor.moving(), "releasing Right does not restart anything");
  expectScreen(scr().main, "after the stop the main screen shows the paused infusion");
  startStop();
  expectScreen(scr().main, "S/S continues and shows the main screen");
  expect(pump().state() == PumpState::Running, "infusion runs again after the bolus stop");
  press(Key::Right);
  expectScreen(scr().bolus, "bolus screen again");
  press(Key::Left);
  press(Key::Ok);
  openItem(scr().menu, 3, scr().infusionInfo, "infusion details after the bolus");
  snap("infusion_info_bolus");
  home();

  // Pause with S/S (interrupt stop), the menu adapts.
  startStop();
  expect(pump().state() == PumpState::Paused, "S/S pauses");
  snap("paused");
  press(Key::Right);
  expectScreen(scr().bolus, "bolus screen while paused");
  keyDown(Key::Right);
  run(600);
  expect(pump().bolusActive() && pump().state() == PumpState::Paused, "bolus while paused");
  snap("bolus_paused");
  keyUp(Key::Right);
  run(200);
  expect(!pump().bolusActive() && !ctx().motor.moving(), "the paused bolus stops on release");
  press(Key::Left);
  press(Key::Ok);
  snap("menu_paused");
  openItem(scr().menu, 2, scr().main, "Weiter in the menu");
  expect(pump().state() == PumpState::Running, "the menu continues the infusion");
  run(1000);
  press(Key::Ok);
  openItem(scr().menu, 2, scr().main, "Pause in the menu");
  expect(pump().state() == PumpState::Paused, "the menu pauses the infusion");

  // --- Alarms (DESIGN 3.6) ---
  alarmShot(AlarmId::PausedTooLong, "alarm_paused_too_long", 130000, 10);
  acknowledge();
  resumeRunning("continue after the reminder");

  setBlocked(true);
  alarmShot(AlarmId::Occlusion, "alarm_occlusion", 90000);
  acknowledge();
  snap("paused_relief");
  expect(pump().reliefActive() && pump().checkStart() == StartCheck::NotReady && !pump().resume(),
         "S4: resume blocked while occlusion pressure relief is active");
  run(2000);
  setBlocked(false);
  resumeRunning("continue after the occlusion");

  setFlange(false);
  alarmShot(AlarmId::SyringeOut, "alarm_syringe_out", 3000);
  setFlange(true);
  run(500);
  acknowledge();
  resumeRunning("continue after the syringe was put back");

  setSensorOffline(true);
  alarmShot(AlarmId::SensorFault, "alarm_sensor", 3000);
  setSensorOffline(false);
  run(500);
  acknowledge();
  resumeRunning("continue after the sensor fault");

  ctx().motor.setEnabled(false);  // the motion ends for an unexpected reason
  alarmShot(AlarmId::DriveFault, "alarm_drive", 2000);
  // S1: High alarm cannot be resumed directly via Start/Stop; S7: Right pauses alarm tone for 2 min.
  press(Key::StartStop);
  run(100);
  expectScreen(scr().alarm, "S1: S/S does not dismiss or resume High alarm");
  expect(pump().state() == PumpState::Paused, "S1: pump stays paused on High alarm");
  press(Key::Right);
  run(200);
  expect(alarms().audioPaused(millis()), "S7: Right pauses alarm tone for 2 min");
  snap("alarm_drive_audio_paused");
  acknowledge();
  expect(!alarms().audioPaused(millis()), "S7: audio pause clears on acknowledge");
  resumeRunning("continue after the drive fault");

  setSupply(0.0f);
  alarmShot(AlarmId::PowerLost, "alarm_power", 5000);
  acknowledge();
  snap("paused_usb_power");
  setSupply(12.1f);
  run(800);
  resumeRunning("continue with 12 V again");

  alarmShot(AlarmId::NearEnd, "alarm_near_end", 400000, 10);
  acknowledge();
  expect(pump().state() == PumpState::Running, "running after the pre-alarm");
  snap("running_near_end");
  alarmShot(AlarmId::Complete, "alarm_complete", 400000, 10);
  acknowledge();  // "Fertig": confirmed once, the main screen does not ask again
  expectScreen(scr().main, "main screen after the end");
  expect(pump().state() == PumpState::Ready && !pump().justCompleted(), "the alarm confirmed the completion");
  run(300);
  snap("ready");
  expect(!pump().program().isSet(), "the finished program is cleared");

  // Without a program: S/S opens the program screen (no warning), so does Right ("Einstellen").
  startStop();
  expectScreen(scr().program, "S/S without a program opens the program screen");
  expect(!ctx().ui.toastVisible(), "no warning toast on the way to the program screen");
  home();
  press(Key::Right);
  expectScreen(scr().program, "Right without a program opens the program screen");
  home();
  // A new infusion from the program screen (S/S there opens the summary, S/S starts and shows the
  // main screen), then "Infusion beenden" in the menu.
  press(Key::Ok);
  openItem(scr().menu, 0, scr().program, "program from the menu");
  startFromReady();
  expectScreen(scr().main, "main screen after the start from the program screen");
  expect(pump().state() == PumpState::Running, "the start from the program screen runs");
  run(1500);
  press(Key::Ok);
  expectScreen(scr().menu, "menu while infusing");
  static_cast<MenuScreen*>(scr().menu)->resetSelection();
  pressN(Key::Down, 7);
  snap("menu_running_near_end_items");  // Hinweis vor Ende, Hinweis mit Ton, Voralarm vor Ende, Töne
  press(Key::Ok);
  expectScreen(scr().valueEdit, "pre-alarm time editor while infusing");
  snap("menu_running_near_end_editor");
  cancelEdit();
  // "Hinweis mit Ton" (2026-10-28): off and saved, the alarm module silent for NearEnd; on again.
  openItem(scr().menu, 6, scr().menu, "pre-alarm tone switch while infusing (off)");
  expect(ctx().settings.data().nearEndSilent == 1 && !ctx().alarms.nearEndTone(), "pre-alarm tone off");
  run(600);
  snap("menu_running_near_end_tone_off");
  press(Key::Ok);  // the selection is still on the switch: on again
  expect(ctx().settings.data().nearEndSilent == 0 && ctx().alarms.nearEndTone(), "pre-alarm tone on again");
  openItem(scr().menu, 5, scr().menu, "pre-alarm switch while infusing (off)");
  expect(ctx().settings.data().nearEndOn == 0, "pre-alarm switched off in the menu while infusing");
  run(600);
  snap("menu_running_near_end_off");  // tone and time are hidden while the switch is off
  press(Key::Ok);  // the selection is still on the switch: on again
  expect(ctx().settings.data().nearEndOn == 1, "pre-alarm switched on again");

  // Bolus mode "Menge und Zeit" (2026-11-28): chosen in the menu while infusing, then amount, time,
  // summary; the main screen shows the bolus, Right stops it.
  openItem(scr().menu, 8, scr().choice, "bolus mode choice while infusing");
  snap("bolus_mode_choice");
  press(Key::Down);
  press(Key::Ok);
  expectScreen(scr().menu, "menu after the bolus mode choice");
  expect(ctx().settings.data().bolusMode == 1, "bolus mode amount and time chosen");
  run(600);
  snap("menu_bolus_mode");
  home();
  press(Key::Right);
  expectScreen(scr().valueEdit, "bolus amount editor");
  // S2: conservative default is 0.5 ml (no pre-filled max cap).
  snap("bolus_timed_amount");
  press(Key::Ok);
  expectScreen(scr().valueEdit, "bolus time editor");
  snap("bolus_timed_time");
  pressN(Key::Up, 3);  // 3 s -> 6 s
  press(Key::Ok);
  expectScreen(scr().bolusCheck, "bolus summary");
  snap("bolus_timed_check");
  // S2: Start/Stop is ignored on BolusCheckScreen (neither starts bolus nor pauses infusion).
  press(Key::StartStop);
  run(100);
  expectScreen(scr().bolusCheck, "S2: S/S ignored on BolusCheckScreen");
  expect(pump().state() == PumpState::Running && !pump().bolusActive(), "S2: S/S neither starts bolus nor pauses");
  press(Key::Ok);
  expectScreen(scr().main, "main screen with the timed bolus");
  expect(pump().bolusTimed() && fabsf(pump().bolusTargetMl() - 0.5f) < 0.001f, "timed bolus of 0.5 ml runs");
  run(2500);
  snap("bolus_timed_running");
  waitFor("timed bolus done", [] { return !pump().bolusActive(); }, 20000);
  run(200);
  snap("bolus_timed_done");
  expect(pump().state() == PumpState::Running, "the infusion goes on after the timed bolus");
  press(Key::Right);
  press(Key::Ok);
  press(Key::Ok);
  press(Key::Ok);
  expect(pump().bolusTimed(), "a second timed bolus");
  run(1000);
  press(Key::Right);
  expect(!pump().bolusActive() && pump().state() == PumpState::Running, "Right stops the timed bolus");
  snap("bolus_timed_stopped");
  ctx().settings.data().bolusMode = 0;
  // S6: disabling pressure alarm while infusing asks for confirmation ("Zurück" primary).
  {
    const uint8_t level = ctx().settings.data().pressureLevel;
    press(Key::Ok);
    openItem(scr().menu, 4, scr().choice, "pressure alarm choice while infusing");
    pressN(Key::Down, 2);  // Mittel (1) -> Hoch (2) -> Aus (3)
    press(Key::Ok);
    expectScreen(scr().dialog, "S6: confirm disabling pressure alarm while infusing");
    snap("pressure_off_confirm");
    press(Key::Ok);
    expect(ctx().settings.data().pressureLevel == 3, "S6: pressure alarm disabled after confirm");
    home();
    run(1500);
    snap("running_pressure_off");
    ctx().settings.data().pressureLevel = level;
  }
  run(3000);
  press(Key::Ok);
  openItem(scr().menu, 11, scr().dialog, "dialog \"Infusion beenden?\"");
  snap("end_question");
  press(Key::Ok);
  run(100);
  expectScreen(scr().main, "main screen after ending the infusion");
  expect(pump().state() == PumpState::Ready && !pump().justCompleted(), "ended: ready, no completion card");
  snap("ended");
  run(2600);

  // Whole syringe at the highest rate until the syringe is empty.
  Program& prog = pump().program();
  prog.setVolume(0.0f, pump().contentMl());
  prog.setRate(prog.rateMax(), pump().contentMl());
  run(600);
  snap("ready_whole_syringe");
  startFromReady();
  expect(pump().state() == PumpState::Running, "whole syringe runs");
  run(1500);
  snap("running_whole_syringe");
  alarmShot(AlarmId::SyringeEmpty, "alarm_syringe_empty", 400000, 10);
  acknowledge();
  expectScreen(scr().main, "main screen with the empty syringe");
  snap("ready_empty");
  // I4: OK stays "Menü" even on the empty-syringe screen (hardware power key switches off).
  press(Key::Ok);
  expectScreen(scr().menu, "I4: OK opens menu on the empty syringe");
  press(Key::Left);
  expectScreen(scr().main, "back on the main screen with the empty syringe");
  expect(pump().state() == PumpState::Ready, "nothing unloaded");

  // Without the empty position the content is unknown.
  calibrateEmpty(false);
  run(600);
  snap("ready_content_unknown");
  calibrateEmpty(true);
  run(600);
}
