#include "AppInternal.h"
#include "../ui/Format.h"

namespace app_detail {

namespace {

Dialog makeDialog(Icon icon, uint16_t color, const char* title, const char* message, const char* ok,
                  const char* back) {
  Dialog d;
  d.icon = icon;
  d.color = color;
  d.title = title;
  d.message = message;
  d.okLabel = ok;
  d.backLabel = back;
  return d;
}

// --- Nachtmodus (2026-10-30, updated I6 2026-11-28) ---
// With the setting on, during an infusion (running or paused) the display dims NIGHT_DIM_AFTER_MS after the
// last key (Display::setDim: the backlight of the carrier v2 is fixed). It brightens at once for any alarm,
// a toast, another screen and at the end of the infusion. While dimmed (key lock), the first press on ANY
// key (including S/S and power) only wakes the display and is functionally ignored down to its release.
volatile bool dimmed = false;
bool swallowing = false;
Key swallowKey = Key::Ok;
uint32_t lastActivityMs = 0;
const Screen* seenScreen = nullptr;

void setDimmed(bool on) {
  if (on == dimmed) return;
  dimmed = on;
  display.setDim(on ? cfg::NIGHT_DIM_LEVEL : 256);
  ui.invalidate();  // the whole picture again, darkened or not
}

// True: the key event only woke the display (or belongs to the key that did).
bool nightKey(const KeyEvent& e) {
  if (swallowing && e.key == swallowKey) {
    if (e.action == KeyAction::Release) swallowing = false;
    return true;
  }
  lastActivityMs = millis();
  if (!dimmed) return false;
  setDimmed(false);
  if (e.action == KeyAction::Press) {
    swallowing = true;
    swallowKey = e.key;
  }
  return true;
}

}  // namespace

void nightUpdate() {
  const uint32_t now = millis();
  const bool night = settings.data().nightMode != 0 && pump.infusing() && flow.mode() == AppMode::Normal;
  const Screen* top = ui.current();
  const bool busy = alarms.current() != AlarmId::None || ui.toastVisible() || top != seenScreen;
  seenScreen = top;
  if (!night || busy) lastActivityMs = now;  // the time starts again afterwards
  setDimmed(night && now - lastActivityMs >= cfg::NIGHT_DIM_AFTER_MS);
}

bool nightDimmed() { return dimmed; }

bool nightWake() {
  lastActivityMs = millis();
  if (!dimmed) return false;
  setDimmed(false);
  return true;
}

// --- Syringe and Start/Stop (DESIGN 1.3, 1.4) --------------------------------------------------

void openSyringeWizard() {
  if (ui.current() == &syringeScreen) return;
  ui.popToRoot();
  ui.push(&syringeScreen);
}

void startLoading() {
  if (!pump.beginLoad()) {
    ui.toast("Die Pumpe ist noch nicht bereit.", theme::WARN);
    return;
  }
  openSyringeWizard();
}

void startUnloading() {
  if (pump.beginUnload()) openSyringeWizard();
}

void askRemove() {
  ui.clearToast();
  Dialog d = makeDialog(Icon::Syringe, infusing() ? theme::WARN : theme::INFO, "Spritze entnehmen?",
                        infusing() ? "Die Infusion wird beendet und die Greifarme öffnen sich."
                                   : "Die Greifarme öffnen sich, dann kann die Spritze entnommen werden.",
                        "Entnehmen", "Zurück");
  d.backPrimary = infusing();  // safe default when an infusion is active/paused (S5)
  dialog.open(ui, d, [] { startUnloading(); });
}

// "OK Ausschalten" on the empty-syringe screen (decided by the user 2026-10-31): the normal unloading,
// but after the removal no homing; the pump switches off in order, with the park move when "Parken beim
// Aus" is on (Pump::beginUnload(true), PowerFlow OffReason::AfterUnload).
void askOffAfterInfusion() {
  ui.clearToast();
  const bool park = settings.data().parkOff == 0;
  dialog.open(ui,
              makeDialog(Icon::Power, theme::INFO, "Ausschalten?",
                         park ? "Die Greifarme öffnen sich. Nach dem Entnehmen fährt der Antrieb in die "
                                "Parkposition und die Pumpe schaltet aus."
                              : "Die Greifarme öffnen sich. Nach dem Entnehmen schaltet die Pumpe aus.",
                         "Ausschalten", "Zurück"),
              [] {
                if (pump.state() == PumpState::Ready && pump.beginUnload(true)) openSyringeWizard();
              });
}

// After the SYR key stopped a motion: open the grippers or keep the syringe clamped. Keeping it is
// the safe answer, so Back is the primary softkey.
void askRelease() {
  ui.clearToast();
  Dialog d = makeDialog(Icon::Syringe, theme::WARN, "Spritze freigeben?",
                        infusing() ? "Die Infusion ist pausiert. Freigeben öffnet die Greifarme."
                                   : "Die Pumpe wurde angehalten. Freigeben öffnet die Greifarme.",
                        "Freigeben", "Behalten");
  d.backPrimary = true;
  dialog.open(ui, d, [] { startUnloading(); });
}

void syringeKey() {
  const PumpState st = pump.state();
  const bool searching = st == PumpState::Loading && pump.loadStep() == LoadStep::Approaching;
  if (pump.motionActive() && (pump.syringeLoaded() || searching)) {
    pump.stopMotion();  // infusion -> Paused, bolus/prime stopped, search -> waiting for OK
    if (motor.moving()) motor.stopNow(StopReason::User);
    askRelease();
    return;
  }
  if (!pump.motionActive() && motor.moving()) {  // a service motion
    motor.stopNow(StopReason::User);
    ui.toast("Motor angehalten.", theme::WARN);
    return;
  }
  switch (st) {
    case PumpState::NoSyringe: startLoading(); break;
    case PumpState::Ready:
    case PumpState::Running:
    case PumpState::Paused: askRemove(); break;
    case PumpState::Loading:
    case PumpState::Unloading: openSyringeWizard(); break;
    default: ui.toast("Die Pumpe ist noch nicht bereit.", theme::WARN); break;
  }
}

// Why a start is refused (the drive with the code of its fault).
const char* refusalText(StartCheck c) {
  return c == StartCheck::DriveFault ? pump.driveFaultText() : Pump::startCheckText(c);
}

// S/S in Ready, "Weiter" on the program screen: the summary "Überprüfen" first (DESIGN 1.3), S/S
// there starts. Without a program the program screen opens; a refusal is named at once (the warnings
// that can be confirmed come with the start).
void openReview() {
  const StartCheck c = pump.checkStart();
  if (c == StartCheck::NoProgram) {
    ui.popToRoot();
    ui.push(&programScreen);
    return;
  }
  if (c != StartCheck::Ok && c != StartCheck::SensorUncalibrated) {
    Serial.printf("start refused: %s\n", Pump::startCheckName(c));
    const char* why = refusalText(c);
    ui.toast(*why ? why : "Start ist gerade nicht möglich.", theme::WARN);
    return;
  }
  ui.clearToast();
  ui.push(&reviewScreen);
}

// Start (Ready) or continue (Paused); the UI returns to the main screen. Refusals get a hint, an
// uncalibrated force sensor a confirmation (no occlusion alarm). A new start on the battery asks when
// the battery will not last for the programmed time, and on mains when there is no battery.
void startInfusion(bool ignoreWarnings, bool batteryAccepted) {
  const bool resume = pump.state() == PumpState::Paused;
  const StartCheck c0 = pump.checkStart();
  if (!resume && !batteryAccepted && (c0 == StartCheck::Ok || c0 == StartCheck::SensorUncalibrated)) {
    const bool noBattery = power.mains() && !power.batteryPresent();
    const uint32_t need = pump.program().timeS();
    if (noBattery || !power.lastsFor(need + need / 5)) {
      static char msg[160];
      char rt[24];
      if (noBattery) {
        snprintf(msg, sizeof msg, "Der Akku wird nicht erkannt. Fällt das Netzteil aus, stoppt die Infusion.");
      } else {
        snprintf(msg, sizeof msg, "Der Akku reicht nur für etwa %s. Netzteil anschließen oder trotzdem starten?",
                 fmtDuration(rt, sizeof rt, power.runtimeInfusionS()));
      }
      ui.clearToast();
      Dialog d = makeDialog(Icon::Battery, theme::WARN, noBattery ? "Akku nicht erkannt" : "Akku reicht nicht", msg,
                            "Start", "Zurück");
      d.backPrimary = true;
      dialog.open(ui, d, [ignoreWarnings] { startInfusion(ignoreWarnings, true); });
      return;
    }
  }
  const bool ok = resume ? pump.resume(ignoreWarnings) : pump.start(ignoreWarnings);
  if (ok) {
    ui.popToRoot();
    return;
  }
  const StartCheck c = pump.checkStart();
  Serial.printf("start refused: %s\n", Pump::startCheckName(c));
  if (c == StartCheck::SensorUncalibrated && !ignoreWarnings) {
    ui.clearToast();
    Dialog d = makeDialog(Icon::Warning, theme::WARN, "Druckalarm ist aus",
                          "Die Druckmessung ist nicht eingerichtet. Eine verstopfte Leitung wird nicht erkannt. "
                          "Trotzdem starten?",
                          "Start", "Zurück");
    d.backPrimary = true;  // safe default (S5)
    dialog.open(ui, d, [batteryAccepted] { startInfusion(true, batteryAccepted); });
    return;
  }
  // No program yet: S/S opens the program screen (no warning, that is the way to set one up).
  if (c == StartCheck::NoProgram && !resume && ui.current() != &programScreen) {
    ui.popToRoot();
    ui.push(&programScreen);
    return;
  }
  const char* why = refusalText(c);
  ui.toast(*why ? why : "Start ist gerade nicht möglich.", theme::WARN);
}

// S/S Press that the interrupt did not use (handleKey already stopped a standing pump motion).
// Not from the service screens: a key test or the force sensor screen must never start an infusion.
void startStopKey() {
  const PumpState st = pump.state();
  if (ui.contains(&serviceMenu)) {
    ui.toast("Bitte zuerst das Service-Menü verlassen.", theme::WARN);
    return;
  }
  if (st == PumpState::Ready && ui.current() != &reviewScreen) {
    openReview();
    return;
  }
  if (st == PumpState::Ready || st == PumpState::Paused) {
    startInfusion(false);
    return;
  }
  if (st == PumpState::Running) return;
  const char* why = refusalText(pump.checkStart());
  ui.toast(*why ? why : "Die Pumpe ist noch nicht bereit.", theme::WARN);
}

// Service access (DESIGN 3.8): Up + Down held together for SERVICE_CHORD_MS in the main menu (without
// an infusion) or in the safe mode, then the warning. The menu has no service item.
void serviceChord() {
  const PumpState s = pump.state();
  const bool idle = s == PumpState::NoSyringe || s == PumpState::Ready || s == PumpState::Fault;
  if (!(flow.mode() == AppMode::SafeMode || (ui.current() == &mainMenu && idle))) return;
  Serial.println("service: key chord");
  ui.clearToast();
  dialog.open(ui,
              makeDialog(Icon::Wrench, theme::WARN, "Service",
                         "Diese Einstellungen sind für Einrichtung und Wartung. Falsche Werte können die Pumpe "
                         "ungenau machen. Fortfahren?",
                         "Weiter", "Zurück"),
              [] { ui.push(&serviceMenu); });
}

// Start/Stop interrupt (DESIGN 6.1): stop any motion at once, unless the night key lock is dimmed (I6:
// the first press on any key wakes the display without acting) or BolusCheckScreen is open (S2: ignore
// S/S on "Bolus prüfen" so it never accidentally stops the running infusion).
bool onStartStopIsr() {
  if (dimmed || bolusCheckScreen.visible() || !motor.moving()) return false;
  motor.emergencyStop(StopReason::StopKey);
  return true;
}

// Key order (Pump.h): the S/S Press after an interrupt stop is swallowed, a pump motion that stood
// still (tare, settle) is stopped, both before any screen sees the key. Then the screens, then the
// global defaults of SYR and S/S.
void handleKey(const KeyEvent& e) {
  switch (flow.mode()) {  // the modes around the power switch (app/PowerFlow)
    case AppMode::ChargeOnly:  // only the power key switches on (App powerKey); a key shows it longer
      if (e.action == KeyAction::Press) flow.chargeKey();
      return;
    case AppMode::ShuttingDown: return;
    case AppMode::OffUsb:
      if (e.action == KeyAction::Press) rp2040.reboot();
      return;
    default: break;
  }
  if (e.action == KeyAction::Press) indicators.click();
  if (nightKey(e)) return;
  if (e.action == KeyAction::Chord) {  // before the screens: a menu would take it for Up
    serviceChord();
    return;
  }
  if (e.key == Key::StartStop && e.action == KeyAction::Press) {
    if (buttons.takeIsrStop()) return;  // must not restart anything
    if (bolusCheckScreen.visible()) return;  // S2: ignore S/S on Bolus prüfen
    // A pump activity whose motor stood still at the interrupt (tare, settle) stops here. A pressure
    // relief is stopped by the interrupt like every motion (Press swallowed above); only when its
    // motor already stood, this Press continues the infusion (resume() ends the relief).
    if (pump.motionActive() && !pump.reliefActive()) {
      pump.stopMotion();
      return;
    }
    // Loading: the syringe was detected and the search is about to start by itself: hold it.
    if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Detected) {
      pump.holdLoad();
      return;
    }
  }
  if (ui.handleKey(e)) return;
  if (e.action != KeyAction::Press) return;
  if (e.key == Key::Syringe) syringeKey();
  else if (e.key == Key::StartStop) startStopKey();
}

}  // namespace app_detail
