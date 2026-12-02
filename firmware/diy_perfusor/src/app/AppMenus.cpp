#include "AppInternal.h"
#include "Syringe.h"
#include "../ui/Format.h"

namespace app_detail {

namespace {

// Firmware update from the service menu: reboot into the USB bootloader of the RP2350 (as BOOTSEL).
constexpr uint32_t BOOTLOADER_DELAY_MS = 800;  // the note must reach the display first

const char* const PRESSURE_OPTIONS[] = {"Niedrig", "Mittel", "Hoch", "Aus"};
// "Aus" (2026-11-28): a fallback for a wrong calibration, only the pressure limit stops.
const char* const PRESSURE_NOTE = "Aus: nur Notstopp an Druckgrenze";
const char* const RATE_OPTIONS[] = {"10 Hz", "80 Hz"};
const char* const END_MELODY_OPTIONS[] = {"Fanfare", "Nachtmusik", "Victory"};
const char* const END_MELODY_NOTES[] = {
    "Fröhlicher Dur-Dreiklang",
    "Mozart: Eine kleine Nachtmusik",
    "Kurzer aufsteigender Erfolgston",
};
constexpr uint8_t AUTO = ValueEditScreen::AUTO_DECIMALS;

// --- Helpers ---------------------------------------------------------------------------------

float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// Convert a Newton range to clean PSI editor bounds (I5: PSI everywhere in UI, N stored in SettingsData v8).
ValueEditScreen::Spec psiSpec(const char* title, float valueN, float minN, float maxN, float stepPsi,
                              uint8_t decimals) {
  const SettingsData& s = settings.data();
  const float inv = stepPsi > 0.0f ? 1.0f / stepPsi : 10.0f;
  const float lo = ceilf(syringe::psiFromForce(s, minN) * inv - 1e-4f) / inv;
  float hi = floorf(syringe::psiFromForce(s, maxN) * inv + 1e-4f) / inv;
  if (hi < lo) hi = lo;
  const float cur = clampf(roundf(syringe::psiFromForce(s, valueN) * inv) / inv, lo, hi);
  ValueEditScreen::Spec sp;
  sp.title = title;
  sp.value = cur;
  sp.min = lo;
  sp.max = hi;
  sp.step = stepPsi;
  sp.decimals = decimals;
  sp.unit = "PSI";
  return sp;
}

const char* pressureOptionDetail(uint8_t i, char* buf, size_t n) {
  if (i >= 3) return nullptr;
  const SettingsData& d = settings.data();
  return fmtPressure(buf, n, syringe::psiFromForce(d, d.pressureLevelN[i]));
}

ValueEditScreen::Spec spec(const char* title, float value, float min, float max, float step, uint8_t decimals,
                           const char* unit) {
  ValueEditScreen::Spec s;
  s.title = title;
  s.value = value;
  s.min = min;
  s.max = max;
  s.step = step;
  s.decimals = decimals;
  s.unit = unit;
  return s;
}

// The bolus settings keep Up/Down over the whole value (decided by the user 2026-10-23: every other
// editor goes digit by digit).
ValueEditScreen::Spec wholeValue(ValueEditScreen::Spec s) {
  s.digits = false;
  return s;
}

// The runtime settings that live in the hardware modules. With a syringe loaded the force sensor
// keeps the zero of the loading (tared with the syringe in its holder), not the stored one.
void applySettings() {
  const SettingsData& s = settings.data();
  motor.setCurrent(s.motorCurrentMa);
  motor.setStealthMaxMmS(s.stealthMaxX10 / 10.0f);
  motor.setStealthChop(s.stealthChop != 0);
  motor.setInvertDir(s.invertDir != 0);
  motor.setTune(s.tuneCoilX100 / 100.0f, s.tuneBemfX10000 / 10000.0f);  // factory reset: learned anew
  indicators.setInfoBeeps(s.infoBeeps != 0);
  indicators.setKeyClick(s.keyClick != 0);
  indicators.setOptionalTones(s.optionalTonesOn());
  indicators.setToneVolume(s.toneVolumePct());
  indicators.setClickVolume(s.clickVolumePct());
  indicators.setClickFreq(s.clickFreqHz());
  indicators.setEndMelody(static_cast<EndMelody>(s.endMelody()));
  indicators.setColorsSwapped(ledColorsSwapped(s));
  alarms.setNearEndTone(s.nearEndSilent == 0);
  loadCell.setCalibration(pump.syringeLoaded() ? loadCell.offset() : s.loadCellOffset, s.loadCellCountsPerN);
  loadCell.setRate80(s.loadCellRate80 != 0);
  powerMonitor.setGains(s.vinAdcGain, s.vbatAdcGain);
  ina.setTrim(s.shuntTrim);
}

// Every menu change: clamp the ranges, save now or as soon as the motor stands still.
void settingsChanged() {
  settings.validate();
  ctx.saveSettings();
}

// ADC correction: the editor starts at the shown voltage; the voltage measured with a multimeter sets
// the gain (within ADC_GAIN_MIN/MAX).
ValueEditScreen::Spec measuredSpec(const char* title, float shown) {
  return spec(title, shown, shown * 0.9f, shown * 1.1f, 0.01f, 2, "V");
}

void trimGain(float& gain, float shown, float measured) {
  if (shown < 1.0f) return;
  gain = clampf(gain * measured / shown, cfg::ADC_GAIN_MIN, cfg::ADC_GAIN_MAX);
  settingsChanged();
  applySettings();
}

// New program defaults show up in a program the user has not touched yet.
void refreshDefaultProgram() {
  if (!pump.infusing() && !pump.program().isSet()) pump.resetProgram();
}

// --- Settings shared by the settings menu and the menu while infusing (DESIGN 3.7) --------------

uint8_t pressureLevel() { return settings.data().pressureLevel; }
void setPressureLevel(uint8_t k) {
  settings.data().pressureLevel = k;
  settingsChanged();
}

// Switching off the pressure alarm while an infusion runs requires explicit confirmation (S6).
void setPressureLevelInfusing(uint8_t k) {
  if (k == static_cast<uint8_t>(PressureLevel::Off) &&
      settings.data().pressureLevel != static_cast<uint8_t>(PressureLevel::Off)) {
    ui.clearToast();
    Dialog d;
    d.icon = Icon::Warning;
    d.color = theme::WARN;
    d.title = "Druckalarm aus?";
    d.message = "Verstopfungen werden nicht mehr gemeldet. Nur Notstopp an der Druckgrenze.";
    d.okLabel = "Ausschalten";
    d.backLabel = "Zurück";
    d.backPrimary = true;
    dialog.open(ui, d, [k] { setPressureLevel(k); });
    return;
  }
  setPressureLevel(k);
}

// "Infusion fast beendet": switch (Hinweis vor Ende), its tone (Hinweis mit Ton) and time (Voralarm vor
// Ende), both shown when on.
bool nearEndOn() { return settings.data().nearEndOn != 0; }
void setNearEndOn(bool on) {
  settings.data().nearEndOn = on ? 1 : 0;
  if (!on) alarms.clear(AlarmId::NearEnd);
  settingsChanged();
}
// "Nachtmodus" (2026-10-30): LED dark while an infusion runs normally, display dimmed after 10 s (AppKeys).
bool nightOn() { return settings.data().nightMode != 0; }
void setNightOn(bool on) {
  settings.data().nightMode = on ? 1 : 0;
  settingsChanged();
}

// "Hinweis mit Ton": below the switch, only while it is on (decided by the user 2026-10-28).
bool nearEndTone() { return settings.data().nearEndSilent == 0; }
void setNearEndTone(bool on) {
  settings.data().nearEndSilent = on ? 0 : 1;
  alarms.setNearEndTone(on);
  settingsChanged();
}
ValueEditScreen::Spec nearEndSpec() {
  return spec("Voralarm", settings.data().nearEndMin, 1, cfg::NEAR_END_MAX_MIN, 1, 0, "min");
}
void setNearEndMin(float v) {
  settings.data().nearEndMin = static_cast<uint8_t>(v + 0.5f);
  settingsChanged();
}

// --- Bolus mode "Menge und Zeit" (2026-11-28) ----------------------------------------------------

const char* const BOLUS_MODE_OPTIONS[] = {"Gedrückt halten", "Menge und Zeit"};
const char* const BOLUS_MODE_NOTES[] = {
    "Bolus läuft, solange die Taste gedrückt gehalten wird.",
    "Menge und Abgabezeit einstellen, prüfen, dann läuft der Bolus selbstständig.",
};
uint8_t bolusMode() { return settings.data().bolusMode; }
// Short form for the menu row ("Gedrückt halten" does not fit beside the label).
const char* bolusModeShort() { return settings.data().bolusMode ? "Menge" : "Halten"; }
void setBolusMode(uint8_t i) {
  settings.data().bolusMode = i ? 1 : 0;
  settingsChanged();
}

float lastBolusMl = 0.0f;  // saved only when a timed bolus actually starts (S2)

// Amount editor: 0.05 ml below 1 ml, then 0.1 ml (the 0.01 grid of the volumes is too fine for a bolus).
float bolusAmountStep(float ml, int8_t dir) { return (dir < 0 ? ml - 1e-4f : ml) < 1.0f ? 0.05f : 0.1f; }

// Time editor: seconds formatted unambiguously ("3 s", "1 min 05 s", S2); steps 1 s below 1 min, 5 s below 10 min.
void bolusTimeText(char* buf, size_t n, float s) { fmtDurationSec(buf, n, static_cast<uint32_t>(s + 0.5f)); }
float bolusTimeStep(float s, int8_t dir) {
  const float x = dir < 0 ? s - 1e-3f : s;
  return x < 60.0f ? 1.0f : (x < 600.0f ? 5.0f : 15.0f);
}

void askBolusTime(float ml) {
  // Fastest: the mechanical limit; slowest: the bolus rate minimum, while running at least the infusion
  // rate (a slower bolus would slow the infusion down).
  const float fastest = clampf(syringe::maxBolusRateMlH(settings.data()), cfg::BOLUS_RATE_MIN_ML_H,
                               cfg::BOLUS_RATE_MAX_ML_H);
  float slowest = cfg::BOLUS_RATE_MIN_ML_H;
  if (inState(PumpState::Running) && pump.rateMlH() > slowest) slowest = pump.rateMlH();
  const float minS = ceilf(ml * 3600.0f / fastest);
  const float maxS = floorf(ml * 3600.0f / slowest);
  if (maxS < minS || maxS < 1.0f) {
    ui.toast("Diese Menge geht nicht als Bolus.", theme::WARN, theme::TOAST_MS, Icon::Warning);
    return;
  }
  ValueEditScreen::Spec s = spec("Abgabezeit", roundf(ml * 3600.0f / pump.bolusRateMlH()), minS < 1.0f ? 1.0f : minS,
                                 maxS, 1, 0, "");
  s.stepFn = bolusTimeStep;
  s.format = bolusTimeText;
  s.digits = false;
  s.okLabel = "Weiter";
  bolusCheckScreen.setOnStart([](float startedMl) { lastBolusMl = startedMl; });
  valueEdit.open(ui, s, [ml](float sec) { bolusCheckScreen.open(ml, static_cast<uint32_t>(sec + 0.5f)); });
}

// --- Settings resets -------------------------------------------------------------------------

// Safe state before the reboot into the bootloader: motor stopped and without current, servos limp, LEDs
// off, pending settings written. Only offered without a running infusion (service menu, see buildMainMenu).
void requestBootloader() {
  if (motor.moving()) motor.stopNow();
  motor.setEnabled(false);
  for (uint8_t i = 0; i < Grippers::Count; i++) grippers.detach(i);
  indicators.setLed(Led::Off);
  if (settingsDirty) ctx.saveSettings();
  extWatchdog.disable(expander);  // it would reset the Pico out of the bootloader after 1.6 s
  alarmLatch.setWanted(false);    // no infusion here; the update must stay silent
  ui.toast("USB-Laufwerk RP2350 erscheint ...", theme::INFO, 3000, Icon::Chip);
  bootloaderAt = millis() + BOOTLOADER_DELAY_MS;
  if (bootloaderAt == 0) bootloaderAt = 1;
}

void afterReset(const char* msg) {
  settings.validate();
  applySettings();
  ctx.saveSettings();
  if (!pump.infusing()) pump.resetProgram();
  ui.popToRoot();
  ui.toast(msg, theme::RUN, theme::TOAST_MS, Icon::Check);
}

}  // namespace

void openBolus() {
  if (pump.bolusTimed()) {  // Right / "Bolus" while a timed bolus runs: stop it, the infusion goes on
    pump.bolusStop();
    char v[24], msg[48];
    snprintf(msg, sizeof msg, "Bolus gestoppt: %s", fmtVolume(v, sizeof v, pump.bolusGivenMl()));
    ui.toast(msg, theme::INFO, theme::TOAST_MS, Icon::Bolus);
    return;
  }
  if (settings.data().bolusMode == 0) {
    ui.push(&bolusScreen);
    return;
  }
  const float avail = pump.bolusAvailableMl();
  if (pump.bolusActive() || avail < cfg::BOLUS_TIMED_MIN_ML) {
    ui.toast("Bolus ist gerade nicht möglich.", theme::WARN, theme::TOAST_MS, Icon::Warning);
    return;
  }
  // Conservative default (0.5 ml, never pre-filling the maximum bolus cap, S2); remembers last started amount.
  const float defStart = 0.5f < pump.bolusLimitMl() ? 0.5f : pump.bolusLimitMl();
  const float start = lastBolusMl > 0.0f ? lastBolusMl : defStart;
  ValueEditScreen::Spec s =
      spec("Bolusmenge", clampf(start, cfg::BOLUS_TIMED_MIN_ML, avail), cfg::BOLUS_TIMED_MIN_ML, avail, 0.1f, AUTO, "ml");
  s.stepFn = bolusAmountStep;
  s.digits = false;
  s.okLabel = "Weiter";
  valueEdit.open(ui, s, [](float ml) { askBolusTime(ml); });
}

void bolusDoneUpdate() {
  float ml;
  if (!pump.takeBolusDone(ml)) return;
  char v[24], msg[48];
  snprintf(msg, sizeof msg, "Bolus gegeben: %s", fmtVolume(v, sizeof v, ml));
  ui.toast(msg, theme::RUN, theme::TOAST_MS, Icon::Check);
  if (indicators.optionalTones()) indicators.readyTone();
  else indicators.beep();
}

// --- Menu tree -------------------------------------------------------------------------------

void buildMainMenu() {
  mainMenu
      .action(Icon::Reset, "Erneut versuchen",
              [] {
                pump.retry();
                ui.popToRoot();
              })
      .when([] { return inState(PumpState::Fault); })
      .submenu(Icon::Sliders, "Infusion einstellen", &programScreen)
      .when([] { return inState(PumpState::Ready); })
      .action(Icon::Syringe, "Spritze einlegen", [] { startLoading(); })
      .when([] { return inState(PumpState::NoSyringe); })
      .action(Icon::Syringe, "Spritze entnehmen", [] { askRemove(); })
      .when([] { return inState(PumpState::Ready); })
      .submenu(Icon::Prime, "Leitung füllen", &primeScreen)
      .when([] { return inState(PumpState::Ready); })
      // While infusing (Running / Paused)
      .value(Icon::Rate, "Rate ändern",
             [] {
               static char cap[32];
               char rb[20];
               snprintf(cap, sizeof cap, "Aktuell: %s", fmtRate(rb, sizeof rb, pump.rateMlH()));
               ValueEditScreen::Spec s = spec("Rate ändern", pump.rateMlH(), pump.program().rateMin(),
                                              pump.program().rateMax(), 0.1f, AUTO, "ml/h");
               s.caption = cap;
               s.stepFn = ValueEditScreen::rateStep;
               s.okLabel = "Ändern";
               return s;
             },
             [](float v) {
               const float old = pump.rateMlH();
               // Large live rate jump (>= 2x or <= 0.5x): confirm against 10x digit-entry error (S6).
               if (old > 0.0f && (v >= old * 2.0f - 1e-4f || v <= old * 0.5f + 1e-4f)) {
                 static char msg[96];
                 char a[20], b[20];
                 snprintf(msg, sizeof msg, "Rate von %s auf %s ändern?", fmtRate(a, sizeof a, old),
                          fmtRate(b, sizeof b, v));
                 ui.clearToast();
                 Dialog d;
                 d.icon = Icon::Rate;
                 d.color = theme::WARN;
                 d.title = "Rate ändern?";
                 d.message = msg;
                 d.okLabel = "Ändern";
                 d.backLabel = "Zurück";
                 d.backPrimary = true;
                 dialog.open(ui, d, [v] {
                   if (!pump.changeRate(v)) ui.toast("Die Rate kann nicht geändert werden.", theme::WARN);
                 });
                 return;
               }
               if (!pump.changeRate(v)) ui.toast("Die Rate kann nicht geändert werden.", theme::WARN);
             })
      .when(infusing)
      .action(Icon::Bolus, "Bolus", [] { openBolus(); })
      .when(infusing)
      .action(Icon::Pause, "Pause",
              [] {
                pump.pause();
                ui.popToRoot();
              })
      .when([] { return inState(PumpState::Running); })
      .action(Icon::Play, "Weiter", [] { startInfusion(false); })
      .when([] { return inState(PumpState::Paused); })
      .submenu(Icon::List, "Infusionsdaten", &infoScreen)
      .when(infusing)
      .choice(Icon::Gauge, "Druckalarm", PRESSURE_OPTIONS, 4, pressureLevel, setPressureLevelInfusing)
      .note(PRESSURE_NOTE)
      .optionDetails(pressureOptionDetail)
      .when(infusing)
      .toggle(Icon::Bell, "Voralarm vor Ende", nearEndOn, setNearEndOn)
      .when(infusing)
      .toggle(Icon::Speaker, "Voralarm mit Ton", nearEndTone, setNearEndTone)
      .when([] { return infusing() && nearEndOn(); })
      .value(Icon::Clock, "Voralarm Zeit", nearEndSpec, setNearEndMin)
      .when([] { return infusing() && nearEndOn(); })
      .choice(Icon::Bolus, "Bolusmodus", BOLUS_MODE_OPTIONS, 2, bolusMode, setBolusMode)
      .optionNotes(BOLUS_MODE_NOTES)
      .detail(bolusModeShort)
      .when(infusing)
      .submenu(Icon::Speaker, "Töne", &soundMenu)
      .when(infusing)
      .toggle(Icon::Moon, "Nachtmodus", nightOn, setNightOn)
      .when(infusing)
      .action(Icon::Stop, "Infusion beenden",
              [] {
                pump.endInfusion();
                ui.popToRoot();
                ui.toast("Infusion beendet.", theme::INFO);
              })
      .confirm("Infusion beenden?", "Die Infusion wird beendet. Die Spritze bleibt eingespannt.", Icon::Stop,
               theme::WARN, "Beenden", "Zurück", true)
      .when(infusing)
      // Not infusing
      .submenu(Icon::Gear, "Einstellungen", &settingsMenu)
      .when([] { return !infusing(); })
      .submenu(Icon::Info, "Geräteinfo", &aboutScreen)
      .when([] { return !infusing(); })
      // Always (the service menu has no item: Up + Down held in this menu, see serviceChord())
      .submenu(Icon::Battery, "Akku", &batteryScreen);
}

void buildSettingsMenus() {
  settingsMenu
      .choice(Icon::Gauge, "Druckalarm", PRESSURE_OPTIONS, 4, pressureLevel, setPressureLevel)
      .note(PRESSURE_NOTE)
      .optionDetails(pressureOptionDetail)
      .toggle(Icon::Bell, "Voralarm vor Ende", nearEndOn, setNearEndOn)
      .toggle(Icon::Speaker, "Voralarm mit Ton", nearEndTone, setNearEndTone)
      .when(nearEndOn)
      .value(Icon::Clock, "Voralarm Zeit", nearEndSpec, setNearEndMin)
      .when(nearEndOn)
      .choice(Icon::Bolus, "Bolusmodus", BOLUS_MODE_OPTIONS, 2, bolusMode, setBolusMode)
      .optionNotes(BOLUS_MODE_NOTES)
      .detail(bolusModeShort)
      .value(Icon::Bolus, "Bolusrate",
             [] {
               const float mx = clampf(syringe::maxBolusRateMlH(settings.data()), cfg::BOLUS_RATE_MIN_ML_H,
                                       cfg::BOLUS_RATE_MAX_ML_H);
               return wholeValue(
                   spec("Bolusrate", settings.data().bolusRateMlH, cfg::BOLUS_RATE_MIN_ML_H, mx, 10, 0, "ml/h"));
             },
             [](float v) {
               settings.data().bolusRateMlH = v;
               settingsChanged();
             })
      // The cap holds per bolus (per press of the key), there is no total limit.
      .value(Icon::Volume, "Max. je Bolus",
             [] {
               return wholeValue(spec("Max. je Bolus", settings.data().bolusMaxMl, cfg::BOLUS_MAX_MIN_ML,
                                      cfg::BOLUS_MAX_MAX_ML, 0.1f, 1, "ml"));
             },
             [](float v) {
               settings.data().bolusMaxMl = v;
               settingsChanged();
             })
      .value(Icon::Rate, "Standardrate",
             [] {
               ValueEditScreen::Spec s = spec("Standardrate", settings.data().defaultRateMlH, cfg::RATE_MIN_ML_H,
                                              syringe::maxRateMlH(settings.data()), 0.1f, AUTO, "ml/h");
               s.stepFn = ValueEditScreen::rateStep;
               return s;
             },
             [](float v) {
               settings.data().defaultRateMlH = v;
               settingsChanged();
               refreshDefaultProgram();
             })
      .value(Icon::Volume, "Standardvolumen",
             [] {
               // "Ganze Spritze" (0 in the settings) is the stop above the capacity, as in the program.
               const SettingsData& d = settings.data();
               ValueEditScreen::Spec s = spec("Volumen", d.defaultVolumeMl, 1, d.capacityMl, 1, AUTO, "ml");
               s.stepFn = ValueEditScreen::volumeStep;
               s.offLabel = "Ganze Spritze";
               s.offValue = d.capacityMl + 1.0f;
               if (d.defaultVolumeMl <= 0.0f) s.value = s.offValue;
               return s;
             },
             [](float v) {
               settings.data().defaultVolumeMl = v > settings.data().capacityMl + 0.5f ? 0.0f : v;
               settingsChanged();
               refreshDefaultProgram();
             })
      .submenu(Icon::Speaker, "Töne", &soundMenu)
      .toggle(Icon::Moon, "Nachtmodus", nightOn, setNightOn)
      // Off: the pump switches off where the head stands, without the drive (decided by the user 2026-10-29).
      .toggle(Icon::Power, "Parken beim Aus", [] { return settings.data().parkOff == 0; },
              [](bool on) {
                settings.data().parkOff = on ? 0 : 1;
                settingsChanged();
              });

  auto optionalTonesOn = [] { return settings.data().optionalTonesOn(); };
  soundMenu
      .toggle(Icon::Keypad, "Tastenklick", [] { return settings.data().keyClick != 0; },
              [](bool on) {
                settings.data().keyClick = on ? 1 : 0;
                indicators.setKeyClick(on);
                settingsChanged();
              })
      .toggle(Icon::Bell, "Hinweistöne", [] { return settings.data().infoBeeps != 0; },
              [](bool on) {
                settings.data().infoBeeps = on ? 1 : 0;
                indicators.setInfoBeeps(on);
                settingsChanged();
              })
      .toggle(Icon::Speaker, "Optionale Töne", optionalTonesOn,
              [](bool on) {
                settings.data().setOptionalTonesOn(on);
                indicators.setOptionalTones(on);
                settingsChanged();
              })
      .choice(Icon::Bell, "Endmelodie", END_MELODY_OPTIONS, 3,
              [] { return settings.data().endMelody(); },
              [](uint8_t i) {
                settings.data().setEndMelody(i);
                const EndMelody m = static_cast<EndMelody>(i);
                indicators.setEndMelody(m);
                indicators.previewEndMelody(m);
                settingsChanged();
              })
      .optionNotes(END_MELODY_NOTES)
      .when(optionalTonesOn)
      .action(Icon::Speaker, "Ton testen", [] { indicators.beepAlways(80, 2, 90, true); });
}

void buildServiceMenus() {
  serviceMenu.submenu(Icon::Scale, "Kalibrierung", &calMenu)
      .submenu(Icon::Syringe, "Spritze", &syringeMenu)
      .submenu(Icon::Gauge, "Druck & Sicherheit", &pressureMenu)
      .submenu(Icon::Motor, "Motor & Antrieb", &motorMenu)
      // Open/closed angle of the gripper arms, saved on every change (requested by the user 2026-10-28)
      .submenu(Icon::Gripper, "Servos", &gripperScreen)
      .submenu(Icon::Chip, "Tests", &testsMenu)
      .submenu(Icon::Battery, "Energie", &energyMenu)
      .submenu(Icon::List, "Protokoll", &logScreen)
      .submenu(Icon::Chip, "Diagnose-Log", &diagMenu)
      .submenu(Icon::Info, "Zähler", &countersScreen)
      .action(Icon::Reset, "Einstellungen zurücksetzen",
              [] {
                settings.resetKeepCalibration();
                afterReset("Einstellungen zurückgesetzt.");
              })
      .confirm("Einstellungen zurücksetzen?",
               "Alle Einstellungen gehen auf die Standardwerte. Die Kalibrierung bleibt erhalten.", Icon::Reset,
               theme::WARN, "Ja", "Nein", true)
      .action(Icon::Power, "Werkseinstellungen",
              [] {
                settings.factoryReset();
                afterReset("Werkseinstellungen geladen.");
              })
      .confirm("Werkseinstellungen laden?",
               "Alle Einstellungen und die Kalibrierung gehen verloren. Danach muss die Pumpe neu kalibriert werden.",
               Icon::Warning, theme::ALARM, "Ja", "Nein", true)
      .action(Icon::Chip, "Firmware-Update", [] { requestBootloader(); })
      .confirm("Firmware-Update",
               "Die Pumpe startet als USB-Laufwerk RP2350 neu. Die .uf2-Datei darauf kopieren, dann startet die neue "
               "Firmware.",
               Icon::Chip, theme::INFO, "Starten", "Zurück", true);

  calMenu.submenu(Icon::Scale, "Kraftsensor", &forceCalScreen)
      .submenu(Icon::Volume, "Volumen pro cm", &volumeCalScreen)
      .submenu(Icon::Syringe, "Leerposition", &emptyCalScreen)
      // Sample rate of the HX711: must match the jumper on its board (DESIGN 3.8).
      .choice(Icon::Scale, "Messrate", RATE_OPTIONS, 2, [] { return settings.data().loadCellRate80; },
              [](uint8_t k) {
                settings.data().loadCellRate80 = k;
                loadCell.setRate80(k != 0);
                settingsChanged();
                ui.toast("Jumper am HX711 passend setzen.", theme::INFO);
              })
      // Volume per cm from a weighed filling (2026-10-31; last, the items above keep their places).
      .submenu(Icon::Volume, "Vol./cm aus Füllung", &volumeFillScreen);

  syringeMenu
      .value(Icon::Volume, "Volumen/cm",
             [] {
               return spec("Volumen/cm", settings.data().mlPerCm, cfg::ML_PER_CM_MIN, cfg::ML_PER_CM_MAX, 0.001f, 3,
                           "ml/cm");
             },
             [](float v) {
               settings.data().mlPerCm = v;
               settingsChanged();
             })
      .value(Icon::Syringe, "Spritzengröße",
             [] {
               return spec("Spritzengröße", settings.data().capacityMl, cfg::CAPACITY_MIN_ML, cfg::CAPACITY_MAX_ML, 0.5f,
                           1, "ml");
             },
             [](float v) {
               settings.data().capacityMl = v;
               settingsChanged();
             })
      .value(Icon::Home, "Leerposition",
             [] {
               const SettingsData& d = settings.data();
               ValueEditScreen::Spec s =
                   spec("Leerposition", d.emptyPosValid ? d.emptyPosMm : 1.0f, -cfg::TRAVEL_MAX_MM, 0, 0.1f, 2, "mm");
               s.offLabel = "Nicht gesetzt";
               s.offValue = 1.0f;
               return s;
             },
             [](float v) {
               SettingsData& d = settings.data();
               if (v > 0.5f) {
                 d.emptyPosValid = 0;
               } else {
                 d.emptyPosMm = v;
                 d.emptyPosValid = 1;
               }
               settingsChanged();
             })
      .value(Icon::Gauge, "Anlagedruck",
             [] {
               return psiSpec("Anlagedruck", settings.data().contactForceN, cfg::CONTACT_MIN_N, cfg::CONTACT_MAX_N,
                              0.05f, 2);
             },
             [](float psi) {
               settings.data().contactForceN = syringe::forceFromPsi(settings.data(), psi);
               settingsChanged();
             })
      // The empty-position calibration presses the plunger with this force (2026-11-28, displayed in PSI, I5).
      .value(Icon::Gauge, "Druck Leerpos.",
             [] {
               return psiSpec("Druck Leerpos.", settings.data().emptyPressX10 / 10.0f, cfg::EMPTY_PRESS_MIN_N,
                              cfg::EMPTY_PRESS_MAX_N, 0.1f, 1);
             },
             [](float psi) {
               settings.data().emptyPressX10 =
                   static_cast<uint8_t>(lroundf(syringe::forceFromPsi(settings.data(), psi) * 10.0f));
               settingsChanged();
             });

  // Pressure levels in PSI (I5); stored in N internally, capped PRESSURE_HARD_GAP_N below hardLimitN.
  static const char* const LEVEL_TITLES[] = {"Stufe Niedrig", "Stufe Mittel", "Stufe Hoch"};
  for (uint8_t i = 0; i < 3; i++) {
    pressureMenu.value(Icon::Gauge, LEVEL_TITLES[i],
                       [i] {
                         const SettingsData& d = settings.data();
                         return psiSpec(LEVEL_TITLES[i], d.pressureLevelN[i], cfg::PRESSURE_MIN_N,
                                        d.hardLimitN - cfg::PRESSURE_HARD_GAP_N, 0.1f, 1);
                       },
                       [i](float psi) {
                         settings.data().pressureLevelN[i] = syringe::forceFromPsi(settings.data(), psi);
                         settingsChanged();
                       });
  }
  pressureMenu
      .value(Icon::Clock, "Alarmverzögerung",
             [] {
               return spec("Verzögerung", settings.data().occlusionConfirmS, cfg::OCCLUSION_CONFIRM_MIN_S,
                           cfg::OCCLUSION_CONFIRM_MAX_S, 0.1f, 1, "s");
             },
             [](float v) {
               settings.data().occlusionConfirmS = v;
               settingsChanged();
             })
      .value(Icon::Warning, "Druckanstieg",
             [] {
               const SettingsData& d = settings.data();
               ValueEditScreen::Spec s =
                   psiSpec("Druckanstieg", d.riseWarningN > 0.0f ? d.riseWarningN : 0.5f, 0.5f, cfg::RISE_WARN_MAX_N,
                           0.1f, 1);
               s.offLabel = "Aus";
               s.offValue = 0;
               if (d.riseWarningN <= 0.0f) s.value = 0;
               return s;
             },
             [](float psi) {
               settings.data().riseWarningN = psi <= 0.0f ? 0.0f : syringe::forceFromPsi(settings.data(), psi);
               settingsChanged();
             })
      .value(Icon::Stop, "Druckgrenze",
             [] {
               return psiSpec("Druckgrenze", settings.data().hardLimitN, cfg::HARD_LIMIT_MIN_N, cfg::HARD_LIMIT_MAX_N,
                              0.5f, 1);
             },
             [](float psi) {
               settings.data().hardLimitN = syringe::forceFromPsi(settings.data(), psi);
               settingsChanged();
             });

  motorMenu
      .value(Icon::Motor, "Motorstrom",
             [] {
               return spec("Motorstrom", settings.data().motorCurrentMa, cfg::MOTOR_CURRENT_MIN_MA,
                           cfg::MOTOR_CURRENT_MAX_MA, 10, 0, "mA");
             },
             [](float v) {
               settings.data().motorCurrentMa = static_cast<uint16_t>(v + 0.5f);
               motor.setCurrent(settings.data().motorCurrentMa);
               settingsChanged();
             })
      .toggle(Icon::Speaker, "Leiser Modus", [] { return settings.data().stealthChop != 0; },
              [](bool on) {
                settings.data().stealthChop = on ? 1 : 0;
                motor.setStealthChop(on);
                settingsChanged();
              })
      // StealthChop up to this speed, SpreadCycle above (decided by the user 2026-10-29), while it is on.
      .value(Icon::Rate, "Leise bis",
             [] {
               return spec("Leise bis", settings.data().stealthMaxX10 / 10.0f, cfg::STEALTH_MAX_MIN_MM_S,
                           cfg::STEALTH_MAX_MAX_MM_S, 0.5f, 1, "mm/s");
             },
             [](float v) {
               settings.data().stealthMaxX10 = static_cast<uint8_t>(lroundf(v * 10.0f));
               settingsChanged();
               motor.setStealthMaxMmS(settings.data().stealthMaxX10 / 10.0f);
             })
      .when([] { return settings.data().stealthChop != 0; })
      // Only without a syringe: the pump homes again in the new direction (Pump::changeDirection).
      .toggle(Icon::Reset, "Richtung umkehren", [] { return settings.data().invertDir != 0; },
              [](bool on) {
                if (!pump.changeDirection(on)) {
                  const bool syringe = pump.syringeLoaded() || inState(PumpState::Loading) ||
                                       inState(PumpState::Unloading);
                  ui.toast(syringe ? "Bitte zuerst die Spritze entnehmen." : "Bitte warten, bis der Antrieb steht.",
                           theme::WARN);
                  return;
                }
                settingsChanged();
              })
      .value(Icon::Rate, "Suche schnell",
             [] {
               return spec("Suche schnell", settings.data().approachFastMmS, cfg::APPROACH_FAST_MIN_MM_S,
                           cfg::APPROACH_FAST_MAX_MM_S, 0.1f, 1, "mm/s");
             },
             [](float v) {
               settings.data().approachFastMmS = v;
               settingsChanged();
             })
      .value(Icon::Rate, "Suche fein",
             [] {
               return spec("Suche fein", settings.data().approachSlowMmS, cfg::APPROACH_SLOW_MIN_MM_S,
                           cfg::APPROACH_SLOW_MAX_MM_S, 0.05f, 2, "mm/s");
             },
             [](float v) {
               settings.data().approachSlowMmS = v;
               settingsChanged();
             })
      .submenu(Icon::Chip, "Treiberstatus", &driverScreen);

  testsMenu.submenu(Icon::Keypad, "Tasten & Schalter", &keysTestScreen)
      .submenu(Icon::Motor, "Motor", &motorTestScreen)
      .submenu(Icon::Gauge, "Belastungstest", &stressScreen)
      .submenu(Icon::Scale, "Kraftsensor", &forceLiveScreen)
      .submenu(Icon::Bell, "LED & Summer", &ledMenu)
      .submenu(Icon::Chip, "Treiberstatus", &driverScreen)
      .submenu(Icon::Info, "Systeminfo", &systemInfoScreen)
      .submenu(Icon::Chip, "Geräte", &devicesScreen)
      .action(Icon::Reset, "Watchdog", [] { startWatchdogTest(); })
      .confirm("Watchdog testen?",
               "Die Pumpe füttert den Watchdog nicht mehr. Er muss sie nach 1 bis 2 s neu starten.", Icon::Reset,
               theme::WARN, "Testen", "Zurück", true)
      // Armed until switched off or the service menu is left; a hard switch-off (hold the power key
      // until the pump goes off, 5.3 s; held past the 1 s lockout it switches on again) must then sound.
      .toggle(Icon::Bell, "Stromausfall-Alarm", [] { return latchTest; },
              [](bool on) {
                latchTest = on;
                if (on) ui.toast("Scharf. Ein/Aus halten, bis die Pumpe ausgeht.", theme::INFO, 4000);
              });

  // Energy (pcb/Plan_Carrier_v2.md 4): readouts, the nominal capacity of the pack and the correction of
  // the voltage sensing against a multimeter (enter the measured voltage, the correction follows).
  energyMenu.submenu(Icon::Battery, "Messwerte", &energyScreen)
      // the load test drains the battery (the same screen as Tests > Belastungstest)
      .submenu(Icon::Battery, "Akku entladen", &stressScreen)
      .value(Icon::Battery, "Nennkapazität",
             [] {
               return spec("Nennkapazität", settings.data().batteryNominalMah, cfg::BATTERY_MAH_MIN,
                           cfg::BATTERY_MAH_MAX, 50, 0, "mAh");
             },
             [](float v) {
               settings.data().batteryNominalMah = static_cast<uint16_t>(v + 0.5f);
               settingsChanged();
               power.battery().newPack(settings.data().batteryNominalMah * Battery::USABLE);
             })
      .value(Icon::Battery, "Akku gemessen", [] { return measuredSpec("Akku", powerMonitor.vbatV()); },
             [](float v) {
               trimGain(settings.data().vbatAdcGain, powerMonitor.vbatV(), v);
               logAdcGains();
             })
      .when([] { return powerMonitor.vbatV() > 5.0f; })
      .value(Icon::Plug, "Netzteil gemessen", [] { return measuredSpec("Netzteil", powerMonitor.vinV()); },
             [](float v) {
               trimGain(settings.data().vinAdcGain, powerMonitor.vinV(), v);
               logAdcGains();
             })
      .when([] { return powerMonitor.plugged(); });

  // Diagnostic log in the flash (AppDiag.cpp): read out over USB with tools/log_reader.
  diagMenu.submenu(Icon::Info, "Übersicht", &diagLogScreen)
      .action(Icon::Reset, "Log löschen",
              [] {
                diagLog.clear();
                ui.toast("Das Log wird gelöscht.", theme::INFO, 2500, Icon::Chip);
              })
      .confirm("Log löschen?", "Alle Einträge des Diagnose-Logs gehen verloren.", Icon::Reset, theme::WARN, "Ja",
               "Nein", true);

  ledMenu.toggle(Icon::Power, "LED grün", [] { return indicators.green(); }, [](bool on) { indicators.setGreen(on); })
      .toggle(Icon::Power, "LED rot", [] { return indicators.red(); }, [](bool on) { indicators.setRed(on); })
      // Legs of the duo LED the other way round: "LED grün" must light green (2026-11-28; stored, the
      // default is cfg::LED_COLORS_SWAPPED). The lit colour stays lit, now on the other line.
      .toggle(Icon::Reset, "Rot/Grün tauschen", [] { return indicators.colorsSwapped(); },
              [](bool on) {
                settings.data().ledWiring = on ? 2 : 1;
                indicators.setColorsSwapped(on);
                settingsChanged();
              })
      .toggle(Icon::Speaker, "Summer", [] { return indicators.buzzer(); }, [](bool on) { indicators.setBuzzer(on); })
      .value(Icon::Speaker, "Lautstärke Töne",
             [] {
               ValueEditScreen::Spec s = wholeValue(spec("Lautstärke Töne", settings.data().toneVolumePct(),
                                                         cfg::TONE_VOLUME_MIN_PCT, cfg::TONE_VOLUME_MAX_PCT, 10, 0, "%"));
               s.onChange = [](float v) { indicators.previewToneVolume(static_cast<uint8_t>(lroundf(v))); };
               return s;
             },
             [](float v) {
               const uint8_t pct = static_cast<uint8_t>(lroundf(v));
               settings.data().setToneVolumePct(pct);
               indicators.setToneVolume(pct);
               settingsChanged();
               indicators.readyTone(true);
             })
      .value(Icon::Keypad, "Tastenton",
             [] {
               ValueEditScreen::Spec s = wholeValue(spec("Tastenton", settings.data().clickVolumePct(),
                                                         cfg::CLICK_VOLUME_MIN_PCT, cfg::CLICK_VOLUME_MAX_PCT, 10, 0, "%"));
               s.onChange = [](float v) { indicators.previewClick(static_cast<uint8_t>(lroundf(v))); };
               return s;
             },
             [](float v) {
               const uint8_t pct = static_cast<uint8_t>(lroundf(v));
               settings.data().setClickVolumePct(pct);
               indicators.setClickVolume(pct);
               settingsChanged();
               indicators.previewClick(pct);
             })
      .value(Icon::Keypad, "Tastenton Freq.",
             [] {
               ValueEditScreen::Spec s = wholeValue(spec("Tastenton Freq.", settings.data().clickFreqHz(),
                                                         cfg::CLICK_FREQ_MIN_HZ, cfg::CLICK_FREQ_MAX_HZ, 100, 0, "Hz"));
               s.onChange = [](float v) {
                 indicators.previewClick(settings.data().clickVolumePct(), static_cast<uint16_t>(lroundf(v)));
               };
               return s;
             },
             [](float v) {
               const uint16_t hz = static_cast<uint16_t>(lroundf(v));
               settings.data().setClickFreqHz(hz);
               indicators.setClickFreq(hz);
               settingsChanged();
               indicators.previewClick(settings.data().clickVolumePct(), hz);
             })
      .action(Icon::Bell, "Hinweiston", [] { indicators.beepAlways(60, 1, 0, true); })
      .action(Icon::Bell, "Alarmton", [] { indicators.beepAlways(150, 3, 100); })
      .action(Icon::Speaker, "Startton", [] { indicators.startupTune(); })
      .action(Icon::Speaker, "Aus-Ton", [] { indicators.shutdownTune(); })
      .action(Icon::Speaker, "Eingespannt", [] { indicators.clampedTone(true); })
      .action(Icon::Speaker, "Bereit-Ton", [] { indicators.readyTone(true); })
      .action(Icon::Bell, "Melodie: Fanfare", [] { indicators.previewEndMelody(EndMelody::Fanfare); })
      .action(Icon::Bell, "Melodie: Nachtmusik", [] { indicators.previewEndMelody(EndMelody::Nachtmusik); })
      .action(Icon::Bell, "Melodie: Victory", [] { indicators.previewEndMelody(EndMelody::Victory); });
}

}  // namespace app_detail
