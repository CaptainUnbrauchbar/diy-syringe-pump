#include "AppInternal.h"
#include "../hw/BootInfo.h"

namespace app_detail {

// --- Modules ---------------------------------------------------------------------------------
Buttons buttons;
Switches switches;
Motor motor;
LoadCell loadCell;
Grippers grippers;
Indicators indicators;
PowerMonitor powerMonitor;
PowerManager power;
PowerAlarms powerAlarms;
Settings settings;
Display display;
ScreenManager ui;
ValueEditScreen valueEdit;
ChoiceScreen choice;
DialogScreen dialog;
LoopStats stats;
Alarms alarms;
Pump pump;
Devices devices{switches, motor, loadCell, grippers, indicators, power};
I2cBus i2c;
PortExpander expander;
Ina226 ina;
Fram fram;
PowerSwitch powerSwitch;
ExtWatchdog extWatchdog;
AlarmLatch alarmLatch;
ChargeStatus chargeStatus;
Board board{i2c, expander, ina, fram, powerSwitch, extWatchdog, alarmLatch, chargeStatus, powerMonitor};
Storage storage;
diag::DiagLog diagLog;
diag::Recorder diagRecorder;
diag::LoadCellWatch diagLoadCell;
PowerFlow flow(
    PowerFlow::Deps{pump, motor, settings, power, expander, powerSwitch, extWatchdog, alarmLatch, storage, indicators});

Context ctx{buttons, switches, motor,    loadCell, grippers, indicators, power, settings, ui,
            valueEdit, choice, dialog, stats,    devices,  pump,       alarms, board,    storage, diagLog};

bool settingsDirty = false;
bool latchTest = false;
uint32_t watchdogTestAt = 0;  // a save waits for the motor to stand still
uint32_t bootloaderAt = 0;

// --- Menus (DESIGN 3.1, 3.7, 3.8) ------------------------------------------------------------
MenuScreen mainMenu("Menü");
MenuScreen settingsMenu("Einstellungen");
MenuScreen soundMenu("Töne");
MenuScreen serviceMenu("Service");
MenuScreen calMenu("Kalibrierung");
MenuScreen syringeMenu("Spritze");
MenuScreen pressureMenu("Druck");
MenuScreen motorMenu("Antrieb");
MenuScreen testsMenu("Tests");
MenuScreen energyMenu("Energie");
MenuScreen diagMenu("Diagnose-Log");
LedTestMenu ledMenu;

// --- Screens ---------------------------------------------------------------------------------
SplashScreen splashScreen(ctx);
ChargeScreen chargeScreen(ctx);
BolusScreen bolusScreen(ctx);
BolusCheckScreen bolusCheckScreen(ctx);
ProgramScreen programScreen(ctx);
ReviewScreen reviewScreen(ctx, &programScreen);
MainScreen mainScreen(ctx, &mainMenu, &bolusScreen, &programScreen);
PrimeScreen primeScreen(ctx);
InfusionInfoScreen infoScreen(ctx);
SyringeScreen syringeScreen(ctx, &programScreen);
AlarmScreen alarmScreen(ctx);
AboutScreen aboutScreen(ctx);
BatteryScreen batteryScreen(ctx);
service::ForceCalScreen forceCalScreen(ctx);
service::VolumeCalScreen volumeCalScreen(ctx);
service::VolumeCalScreen volumeFillScreen(ctx, service::VolumeCalScreen::Mode::Fill);
service::EmptyCalScreen emptyCalScreen(ctx);
service::GripperScreen gripperScreen(ctx);
service::KeysTestScreen keysTestScreen(ctx);
service::MotorTestScreen motorTestScreen(ctx);
service::StressScreen stressScreen(ctx);
service::DriverScreen driverScreen(ctx);
service::ForceLiveScreen forceLiveScreen(ctx, &forceCalScreen);
service::SystemInfoScreen systemInfoScreen(ctx);
service::EnergyScreen energyScreen(ctx);
service::DevicesScreen devicesScreen(ctx);
service::CountersScreen countersScreen(ctx);
service::DiagLogScreen diagLogScreen(ctx);
service::LogScreen logScreen(ctx);

bool infusing() { return pump.infusing(); }
bool inState(PumpState s) { return pump.state() == s; }

}  // namespace app_detail

using namespace app_detail;

namespace {

// Full-screen notices of the power modes (app/PowerFlow).
NoticeScreen shutdownScreen(Icon::Power, theme::INFO, "Wird ausgeschaltet …", "Einen Moment bitte.");
NoticeScreen parkScreen(Icon::Power, theme::INFO, "Wird ausgeschaltet …", "Der Antrieb fährt in die Parkposition.",
                        "Ein/Aus: sofort ausschalten");
NoticeScreen offUsbScreen(Icon::Power, theme::TEXT_DIM, "Ausgeschaltet",
                          "Die Pumpe ist aus und nur noch über das USB-Kabel versorgt.",
                          "Zum Einschalten Taste drücken.");
NoticeScreen safeModeScreen(Icon::Warning, theme::ALARM, "Nicht bereit",
                            "Mehrmals neu gestartet. Bitte Service informieren (E50).",
                            "Ein/Aus: ausschalten");

// Asking before switching off during an infusion; "Nein" by itself after OFF_ASK_MS.
constexpr uint32_t OFF_ASK_MS = 30000;
uint32_t offAskedAt = 0;  // 0 = not asking

// --- Safety and alarms -----------------------------------------------------------------------

// Alarm tones only while the pump is on: not while switching off, off on USB or in the charge display.
bool alarmsAudible() {
  const AppMode m = flow.mode();
  return m != AppMode::ShuttingDown && m != AppMode::OffUsb && m != AppMode::ChargeOnly;
}

// Global force limit (DESIGN 6.2). Pump::forceLimitHit() never reports a motion that lowers the
// force, so the pressure relief after an occlusion keeps running.
void safety() {
  if (!pump.forceLimitHit()) return;
  const bool pumpMotion = pump.motionActive();
  motor.emergencyStop(StopReason::ForceLimit);
  Serial.printf("safety: force limit %.1f N, motor stopped\n", static_cast<double>(loadCell.forceN()));
  if (!pumpMotion) ui.toast("Druckgrenze erreicht. Motor gestoppt.", theme::ALARM, 2500, Icon::Warning);
}

void presentAlarms() {
  if (!alarms.pending() || ui.root() == &splashScreen || ui.current() == &alarmScreen) return;
  if (ui.contains(&alarmScreen)) {
    ui.popTo(&alarmScreen);
    return;
  }
  ui.push(&alarmScreen);
  if (ui.current() != &alarmScreen) {  // stack full
    ui.popToRoot();
    ui.push(&alarmScreen);
  }
}

// --- Loop helpers ----------------------------------------------------------------------------

// Supply of the motor driver (VM, VSYS_SW): the adapter, else the battery.
float driveSupplyV() {
  if (powerMonitor.mains()) return powerMonitor.vinV();
  if (ina.online() && ina.busV() > 6.0f) return ina.busV();
  return powerMonitor.vbatV();
}

// StealthChop values the driver learned on a long move (Motor::takeTune): into the settings when they
// differ noticeably from the stored ones, so the next start of the driver begins tuned.
void motorTuneUpdate() {
  float coil = 0.0f, bemf = 0.0f;
  if (!motor.takeTune(coil, bemf)) return;
  SettingsData& s = settings.data();
  const float oldCoil = s.tuneCoilX100 / 100.0f, oldBemf = s.tuneBemfX10000 / 10000.0f;
  Serial.printf("motor tune: coil %.2f ohm, back-EMF %.4f V s/rad (stored %.2f / %.4f)\n", static_cast<double>(coil),
                static_cast<double>(bemf), static_cast<double>(oldCoil), static_cast<double>(oldBemf));
  const float k = cfg::TUNE_SAVE_CHANGE;
  if (oldCoil > 0.0f && oldBemf > 0.0f && fabsf(coil - oldCoil) <= k * oldCoil && fabsf(bemf - oldBemf) <= k * oldBemf) {
    return;
  }
  s.tuneCoilX100 = static_cast<uint16_t>(constrain(lroundf(coil * 100.0f), 0L, 65535L));
  s.tuneBemfX10000 = static_cast<uint16_t>(constrain(lroundf(bemf * 10000.0f), 0L, 65535L));
  settings.validate();  // implausible: both 0 again
  motor.setTune(s.tuneCoilX100 / 100.0f, s.tuneBemfX10000 / 10000.0f);
  ctx.saveSettings();
}

void saveIfDue() {
  if (!settingsDirty || motor.moving()) return;
  settings.saveFlash();
  settingsDirty = false;
  Serial.printf("settings saved (deferred)\n");
}

// State and alarm changes on the serial port (English ids) and in the event ring.
void logChanges() {
  static PumpState lastState = PumpState::Starting;
  static AlarmId lastAlarm = AlarmId::None;
  static PlungerApproach::Phase lastPhase = PlungerApproach::Phase::Idle;
  if (pump.state() != lastState) {
    const PumpState before = lastState;
    lastState = pump.state();
    Serial.printf("pump: %s\n", Pump::stateName(lastState));
    if (lastState == PumpState::Running && before == PumpState::Ready) {
      storage.counters().infusionsStarted++;
      storage.saveCounters();
      storage.log(Event::InfusionStart);
    }
    if (lastState == PumpState::Ready && (before == PumpState::Running || before == PumpState::Paused)) {
      if (pump.justCompleted()) storage.counters().infusionsCompleted++;
      storage.saveCounters();
      storage.log(Event::InfusionEnd, static_cast<int32_t>(pump.deliveredMl() * 100.0f + 0.5f));
    }
  }
  const PlungerApproach::Phase phase =
      pump.state() == PumpState::Loading ? pump.approachPhase() : PlungerApproach::Phase::Idle;
  if (phase != lastPhase) {
    lastPhase = phase;
    Serial.printf("plunger search: %s\n", PlungerApproach::phaseName(phase));
  }
  const AlarmId a = alarms.pending() ? alarms.current() : AlarmId::None;
  if (a != lastAlarm) {
    if (lastAlarm != AlarmId::None) diagAlarm(lastAlarm, false);  // no longer the current one
    lastAlarm = a;
    Serial.printf("alarm: %s\n", a == AlarmId::None ? "none" : Alarms::name(a));
    if (a != AlarmId::None) storage.log(Event::AlarmRaised, static_cast<int32_t>(a));
  }
}

}  // namespace

void app_detail::leaveChargeDisplay() {
  if (!flow.leaveCharge()) return;  // after a switch-off in this run PowerFlow reboots the Pico instead
  pump.startUp();
  ui.setRoot(&splashScreen);  // the normal start from here
}

namespace {

const char* settingsSourceId(SettingsSource s) {
  switch (s) {
    case SettingsSource::Fram: return "fram";
    case SettingsSource::Flash: return "flash";
    case SettingsSource::Migrated: return "migrated from an older version";
    default: return "defaults";
  }
}

// Feeds the external watchdog during the boot, before the main loop runs (between the boot steps and
// while waiting for the serial monitor): after a watchdog reset it is still on (the expander keeps
// WDT_EN), and a boot step can take longer than its 1.12 s.
void bootKick() { extWatchdog.kick(); }

// Between the bands of a frame (Display::setBandHook): the inputs of the expander (power key, keys)
// and the watchdog keep their pace while the 27 ms of a full frame go out.
void bandHook() {
  expander.pollSoon();
  if (!watchdogTestAt) extWatchdog.kick();
}

// End of the service test of the external watchdog (app_detail::startWatchdogTest).
void watchdogTestUpdate() {
  if (!watchdogTestAt || millis() - watchdogTestAt < 3000) return;
  watchdogTestAt = 0;
  Serial.println("service: watchdog test, no restart");
  ui.toast("Kein Neustart: Watchdog und Jumper JP_WDT prüfen.", theme::WARN, 4000);
}

// Power management: inputs from the sensing drivers, alarms, the notice "Akkubetrieb" and the switch-off
// with an empty battery (the orderly shutdown with the journal follows with the FRAM).
void powerUpdate() {
  const uint32_t now = millis();
  const bool wasMains = power.mains();
  const bool wasPlugged = power.adapterPlugged();
  power.update(readPowerInputs(powerMonitor, ina, chargeStatus, pump.infusing()), now);
  powerAlarms.update(power, pump, alarms, now);
  if (alarmsAudible()) alarms.update(indicators);
  if (power.adapterPlugged() && !wasPlugged && flow.mode() != AppMode::ShuttingDown && flow.mode() != AppMode::OffUsb) {
    indicators.plugBeep();
  }
  if (power.mains() != wasMains) storage.log(power.mains() ? Event::MainsBack : Event::MainsLost);
  // Battery state to the FRAM: every minute and with every percent.
  static uint32_t savedAt = 0;
  static int8_t savedPct = -1;
  if (power.percent() >= 0 && (now - savedAt >= 60000 || power.percent() != savedPct)) {
    savedAt = now;
    savedPct = power.percent();
    storage.saveBattery(power.battery().nv());
  }
  static uint16_t lastFaults = 0;
  if (power.faults() != lastFaults) {
    if (power.faults() & ~lastFaults & ~pwrfault::INA_STALE) storage.log(Event::PowerFault, power.faults());
    lastFaults = power.faults();
  }
  if (powerAlarms.takeMainsLost()) {
    indicators.beep(60, 1);
    ui.toast("Akkubetrieb", theme::INFO, theme::TOAST_MS, Icon::Power);
  }
  // Problems of the supply without an infusion: a silent notice (the charge display says it itself).
  const PowerNotice notice = powerAlarms.takeNotice();
  if (flow.mode() == AppMode::Normal) {
    switch (notice) {
      case PowerNotice::WrongAdapter:
        ui.toast("Falsches Netzteil (E36). Läuft aus dem Akku.", theme::WARN, 6000, Icon::PlugOff);
        break;
      case PowerNotice::NoBattery: ui.toast("Akku nicht erkannt (E40).", theme::WARN, 6000, Icon::Battery); break;
      default: break;
    }
  }
  if (powerAlarms.switchOffDue() && flow.mode() == AppMode::Normal) {
    Serial.println("battery empty: switching off");
    flow.requestOff(OffReason::BatteryEmpty);
  }
}

// The power key (~INT of the LTC2955). The full on/off handling follows with the power management;
// for now the press is only logged, holding the key 5.3 s switches off in the hardware.
void askPowerOff() {
  ui.clearToast();
  Dialog d;
  d.icon = Icon::Power;
  d.color = theme::WARN;
  d.title = "Ausschalten?";
  d.message = pump.state() == PumpState::Paused ? "Die Infusion ist pausiert. Gerät wirklich ausschalten?"
                                                : "Die Infusion läuft. Gerät wirklich ausschalten?";
  d.okLabel = "Aus";
  d.backLabel = "Nein";
  d.backPrimary = true;
  offAskedAt = millis() ? millis() : 1;
  dialog.open(
      ui, d,
      [] {
        offAskedAt = 0;
        flow.requestOff(OffReason::PowerKey);
      },
      [] { offAskedAt = 0; });
}

// The power key (~INT of the LTC2955): off at once, or asking first during an infusion. Held 5.3 s the
// LTC2955 switches off by itself (PowerFlow saves the journal before).
// The keys sit behind the port expander: without it only Start/Stopp (on the Pico) works. A notice
// says so (E60) and comes back while the expander stays silent; it goes when the expander answers.
void panelUpdate() {
  static bool down = false;
  static uint32_t shownAt = 0;
  const uint32_t now = millis();
  if (!expander.ok()) {
    if (!down) {
      down = true;
      Serial.println("expander: no reply, keys off");
      storage.log(Event::I2cFault, pins::I2C_EXPANDER);
    }
    if (!ui.toastVisible() && (shownAt == 0 || now - shownAt >= 30000)) {
      shownAt = now;
      ui.toast("Tasten gestört (E60). Start/Stopp geht weiter.", theme::WARN, 0, Icon::Keypad);
    }
  } else if (down) {
    down = false;
    shownAt = 0;
    Serial.println("expander: back");
    ui.clearToast();
  }
}

// A fault of the motor driver while no infusion runs: a silent notice when it appears; the main
// screen and the start refusal name it as long as it lasts.
void driveUpdate() {
  static uint8_t shown = 0;
  const uint8_t code = pump.driveIssueCode();
  if (code == shown) return;
  shown = code;
  if (!code || flow.mode() != AppMode::Normal || pump.infusing()) return;
  Serial.printf("drive fault E%u\n", code);
  ui.toast(pump.driveFaultText(), theme::WARN, 6000, Icon::Motor);
}

void powerKey() {
  if (offAskedAt && millis() - offAskedAt >= OFF_ASK_MS) {
    offAskedAt = 0;
    if (ui.current() == &dialog) ui.pop();
  }
  if (!expander.takePowerKeyPress()) return;
  Serial.println("power key pressed");
  if (flow.mode() == AppMode::OffUsb) {
    rp2040.reboot();
    return;
  }
  if (flow.mode() == AppMode::ChargeOnly) {  // only the power key switches the pump on
    leaveChargeDisplay();
    return;
  }
  if (nightWake()) return;  // dimmed key lock (I6): first press wakes without acting
  if (flow.powerKey() && !offAskedAt) askPowerOff();
}

// The root screen follows the mode; on USB a key restarts, with JP_AUTOON also the adapter (the real
// pump would switch on then).
void modeUpdate() {
  static AppMode shown = AppMode::Normal;
  static bool lastPlugged = true;
  static bool dark = false;
  flow.update(millis());
  const AppMode m = flow.mode();
  // The charge display goes dark while the pump only counts the charge (the backlight of v2 is fixed:
  // a black picture); a key shows it again.
  if (flow.chargeDark() != dark) {
    dark = flow.chargeDark();
    display.setDim(dark ? 0 : 256);
    ui.invalidate();
  }
  if (cfg::AUTO_ON_FITTED && m == AppMode::OffUsb && power.adapterPlugged() && !lastPlugged) {
    bootinfo::requestChargeDisplay();
    rp2040.reboot();
  }
  lastPlugged = power.adapterPlugged();
  // While switching off: the park notice as long as the head drives to the park position.
  if (m == AppMode::ShuttingDown && shown == AppMode::ShuttingDown) {
    if (flow.parking() && ui.root() == &shutdownScreen) ui.setRoot(&parkScreen);
    if (!flow.parking() && ui.root() == &parkScreen) ui.setRoot(&shutdownScreen);
  }
  if (m == shown) return;
  const AppMode before = shown;
  shown = m;
  offAskedAt = 0;
  switch (m) {
    case AppMode::ShuttingDown:  // the end of the charge display: it stays until the power goes
      if (before != AppMode::ChargeOnly) ui.setRoot(&shutdownScreen);
      break;
    case AppMode::OffUsb: ui.setRoot(&offUsbScreen); break;
    case AppMode::SafeMode: ui.setRoot(&safeModeScreen); break;
    case AppMode::ChargeOnly: ui.setRoot(&chargeScreen); break;
    default: break;
  }
}

// Counters and the event of this boot (FRAM).
void countBoot() {
  Counters& c = storage.counters();
  const int r = bootinfo::resetReason();
  c.boots++;
  if (bootinfo::warmStart()) c.warmBoots++;
  if (r == RP2040::RUN_PIN_RESET || r == RP2040::WDT_RESET) c.watchdogResets++;
  if (r == RP2040::BROWNOUT_RESET || r == RP2040::GLITCH_RESET) c.brownouts++;
  storage.saveCounters();
  storage.log(Event::Boot, r);
}

// Boot progress: printed to the serial port (115200 baud) and shown on the onboard LED, so a hang
// can be located without a working display. The LED blinks once per finished step and goes dark after
// the last one (app::begin).
void bootStep(const char* name) {
  bootKick();
  Serial.printf("boot: %s\n", name);
  digitalWrite(LED_BUILTIN, LOW);
  delay(60);
  digitalWrite(LED_BUILTIN, HIGH);
}

}  // namespace

// Service test of the external watchdog: the pump stops feeding it, the STWD100 must restart the Pico
// through RUN within 1.12-2.24 s. After 3 s without a restart the test ends with a notice.
void app_detail::startWatchdogTest() {
  if (!extWatchdog.enabled(expander)) {
    ui.toast("Der Watchdog ist aus.", theme::WARN);
    return;
  }
  Serial.println("service: watchdog test, feeding stopped");
  watchdogTestAt = millis() ? millis() : 1;
}

// --- Context and stats -----------------------------------------------------------------------

void LoopStats::tick() {
  count++;
  const uint32_t now = millis();
  if (now - windowStart >= 1000) {
    loopHz = count * 1000.0f / (now - windowStart);
    count = 0;
    windowStart = now;
  }
}

bool Context::saveSettings() {
  const bool fram = settings.saveFram();
  if (motor.moving()) {  // flash writes pause the interrupts: wait for standstill (DESIGN 6.7)
    settingsDirty = true;
    return fram;
  }
  settings.saveFlash();
  settingsDirty = false;
  return true;
}

// --- App -------------------------------------------------------------------------------------

Context& app::context() { return ctx; }
bool app::nightDimmed() { return app_detail::nightDimmed(); }
bool app::chargeDark() { return app_detail::flow.chargeDark(); }

const app::Screens& app::screens() {
  static app::Screens s;
  static bool init = false;
  if (!init) {
    init = true;
    s.splash = &splashScreen;
    s.charge = &chargeScreen;
    s.shutdown = &shutdownScreen;
    s.park = &parkScreen;
    s.offUsb = &offUsbScreen;
    s.safeMode = &safeModeScreen;
    s.main = &mainScreen;
    s.program = &programScreen;
    s.review = &reviewScreen;
    s.bolus = &bolusScreen;
    s.bolusCheck = &bolusCheckScreen;
    s.prime = &primeScreen;
    s.infusionInfo = &infoScreen;
    s.syringe = &syringeScreen;
    s.alarm = &alarmScreen;
    s.about = &aboutScreen;
    s.battery = &batteryScreen;
    s.forceCal = &forceCalScreen;
    s.volumeCal = &volumeCalScreen;
    s.volumeFill = &volumeFillScreen;
    s.emptyCal = &emptyCalScreen;
    s.gripper = &gripperScreen;
    s.keysTest = &keysTestScreen;
    s.motorTest = &motorTestScreen;
    s.stress = &stressScreen;
    s.driver = &driverScreen;
    s.forceLive = &forceLiveScreen;
    s.systemInfo = &systemInfoScreen;
    s.menu = &mainMenu;
    s.settingsMenu = &settingsMenu;
    s.soundMenu = &soundMenu;
    s.serviceMenu = &serviceMenu;
    s.calMenu = &calMenu;
    s.syringeMenu = &syringeMenu;
    s.pressureMenu = &pressureMenu;
    s.motorMenu = &motorMenu;
    s.testsMenu = &testsMenu;
    s.ledMenu = &ledMenu;
    s.energyMenu = &energyMenu;
    s.diagMenu = &diagMenu;
    s.energy = &energyScreen;
    s.devices = &devicesScreen;
    s.counters = &countersScreen;
    s.diagLog = &diagLogScreen;
    s.log = &logScreen;
    s.valueEdit = &valueEdit;
    s.choice = &choice;
    s.dialog = &dialog;
  }
  return s;
}

void app::begin() {
  // First: the watchdog edge (a warm start may have it running) and KILL high.
  extWatchdog.begin();
  powerSwitch.begin();
  powerMonitor.prepare();  // the sense nodes charge during the boot steps (cfg::SENSE_SETTLE_MS)
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // on = firmware started
  Serial.begin(115200);
  for (uint32_t t = millis(); !Serial && millis() - t < cfg::SERIAL_WAIT_MS;) {
    digitalWrite(LED_BUILTIN, (millis() / 100) % 2);  // fast blink: waiting for the serial monitor
    bootKick();
  }
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.printf("%s %s\n", cfg::FW_NAME, cfg::FW_VERSION);
  bootinfo::begin();
  Serial.printf("reset reason: %s%s\n", bootinfo::resetReasonName(),
                bootinfo::infusionInterrupted() ? ", infusion interrupted" : "");
  bootStep("start");
  // I2C: the expander first, in the order output register -> configuration (Plan 3.10).
  i2c.begin();
  const bool xpOk = expander.begin(i2c);
  Serial.printf("expander: %s%s\n", xpOk ? "ok" : "NO REPLY", expander.warmStart() ? ", warm (kept its state)" : "");
  if (expander.watchdogWasOn()) Serial.println("external watchdog still on: kicked from the start");
  fram.begin(i2c);
  ina.begin(i2c);
  Serial.printf("fram: %s, ina226: %s\n", fram.present() ? "ok" : "NO REPLY", ina.online() ? "ok" : "NO REPLY");
  alarmLatch.begin(expander);
  storage.begin(fram);
  countBoot();
  diagBegin();
  bootStep("i2c");
  settings.begin(&fram);
  Serial.printf("settings: %s\n", settingsSourceId(settings.source()));
  bootStep("settings");
  const SettingsData& s = settings.data();
  // A syringe gripped at the restart: the grippers hold from now on (app/Recovery).
  JournalState journal;
  JournalProgress progress;
  const bool haveJournal = storage.bootJournal(journal, progress);
  recovery::holdEarly(grippers, s, journal, haveJournal);

  indicators.begin();
  indicators.setRedWriter([](bool on) { expander.setOutput(pins::xp::LED_RED, on); });
  indicators.setInfoBeeps(s.infoBeeps != 0);
  indicators.setKeyClick(s.keyClick != 0);
  indicators.setOptionalTones(s.optionalTonesOn());
  indicators.setToneVolume(s.toneVolumePct());
  indicators.setClickVolume(s.clickVolumePct());
  indicators.setClickFreq(s.clickFreqHz());
  indicators.setEndMelody(static_cast<EndMelody>(s.endMelody()));
  indicators.setColorsSwapped(ledColorsSwapped(s));

  switches.begin();  // before the motor: the step IRQ reads the limit pins
  buttons.begin(onStartStopIsr);
  buttons.setMatrixSource([] { return expander.keyMask(); });
  powerMonitor.setGains(s.vinAdcGain, s.vbatAdcGain);
  powerMonitor.begin();
  ina.setTrim(s.shuntTrim);
  loadCell.begin();
  loadCell.setCalibration(s.loadCellOffset, s.loadCellCountsPerN);
  loadCell.setRate80(s.loadCellRate80 != 0);
  grippers.begin();
  bootStep("inputs");
  motor.setStealthMaxMmS(s.stealthMaxX10 / 10.0f);  // written with the driver setup in begin()
  motor.setSupplyV(driveSupplyV());                  // with the tuning: the start values of the StealthChop
  motor.setTune(s.tuneCoilX100 / 100.0f, s.tuneBemfX10000 / 10000.0f);
  motor.begin(s.motorCurrentMa, s.stealthChop != 0, s.invertDir != 0);
  bootStep(motor.driverConnected() ? "motor driver ok" : "motor driver no reply");

  Serial.printf("free heap before canvas: %d bytes\n", rp2040.getFreeHeap());
  const bool canvasOk = display.begin();
  display.setBandHook(bandHook);
  Serial.printf("canvas %s, free heap now: %d bytes\n", canvasOk ? "allocated" : "FAILED", rp2040.getFreeHeap());
  bootStep("display");

  ui.begin(display);
  ui.setStatusProvider(fillStatus);
  MenuScreen::setShared(&valueEdit, &choice, &dialog);
  buildMainMenu();
  // I4: OK stays "Menü" on the empty-syringe screen (no offAction override; hardware power key turns off).
  mainScreen.setBolusAction(openBolus);
  buildSettingsMenus();
  buildServiceMenus();
  buttons.setChord(Key::Up, Key::Down, cfg::SERVICE_CHORD_MS);
  programScreen.setNext(openReview);
  BatteryNv batteryNv;
  if (!storage.loadBattery(batteryNv)) batteryNv.capacityMah = s.batteryNominalMah * Battery::USABLE;
  power.begin(readPowerInputs(powerMonitor, ina, chargeStatus, false), batteryNv);
  pump.begin(devices, settings, alarms);
  recovery::BootFacts facts;
  facts.haveJournal = haveJournal;
  facts.flange = pump.flangePresent();
  facts.warm = bootinfo::warmStart();
  facts.driverReset = pump.driverResetAtBoot();
  facts.driverOnline = motor.driverConnected();
  const recovery::Plan plan = recovery::plan(journal, progress, facts, s);
  // Mode: safe mode after a reset loop; a restart with a gripped syringe; the charge display after a
  // cold start with the adapter when JP_AUTOON is fitted (the key and the plug cannot be told apart,
  // Plan 4), or after plugging the adapter while off on USB (modeUpdate); else normal.
  const int reason = bootinfo::resetReason();
  const bool resetLoop = PowerFlow::resetLoop(storage, reason == RP2040::RUN_PIN_RESET || reason == RP2040::WDT_RESET);
  AppMode mode = AppMode::Normal;
  if (resetLoop) {
    mode = AppMode::SafeMode;
    storage.log(Event::SafeMode);
    Serial.println("safe mode: restarted again and again");
  } else if (plan.restore) {
    Serial.printf("restart with a gripped syringe: %s (refusal 0x%02x, +%.3f ml)\n",
                  plan.trusted ? "position trusted" : "position lost", plan.refusal,
                  static_cast<double>(plan.extraMl));
    recovery::apply(pump, alarms, storage, plan, journal, progress, facts.warm);
  } else if (((cfg::AUTO_ON_FITTED && !facts.warm) || bootinfo::chargeDisplayRequested()) &&
             powerMonitor.plugged()) {  // also a wrong adapter
    mode = AppMode::ChargeOnly;
  } else {
    pump.startUp();
  }
  flow.begin(mode);
  diagBootEvent(static_cast<uint8_t>(mode), reason, bootinfo::warmStart());
  // Without a FRAM the marker in the watchdog scratch register is all there is.
  if (!storage.present() && bootinfo::infusionInterrupted()) alarms.raise(AlarmId::Restarted);
  ui.setRoot(mode == AppMode::ChargeOnly ? static_cast<Screen*>(&chargeScreen)
             : mode == AppMode::SafeMode ? static_cast<Screen*>(&safeModeScreen)
                                         : static_cast<Screen*>(&splashScreen));

  if (cfg::WATCHDOG_MS) rp2040.wdt_begin(cfg::WATCHDOG_MS);
  if (mode == AppMode::SafeMode) {
    extWatchdog.disable(expander);  // the expander may still hold it on from before the restart
  } else if (cfg::EXT_WATCHDOG_ENABLE) {
    extWatchdog.enable(expander);
  }
  bootStep("ready");
  // The onboard LED only shows the start (on, a blink per step); in operation it stays dark (wish of the
  // user, 2026-10-30). Dark with a lit display = started; on and steady = hung during the start.
  digitalWrite(LED_BUILTIN, LOW);
  // Boot sound after the boot steps (so their delays do not swallow it): the startup tune when switched
  // on into Normal (also the piezo self test, Plan 3.10), a short plug beep when plugging the adapter
  // started the charge display.
  if (mode == AppMode::ChargeOnly) {
    indicators.plugBeep();
  } else if (mode == AppMode::Normal && !plan.restore) {
    indicators.startupTune();
  } else if (mode == AppMode::SafeMode) {
    indicators.selfTestBeep();
  }
}

void app::loop() {
  if (cfg::WATCHDOG_MS) rp2040.wdt_reset();
  if (!watchdogTestAt) extWatchdog.kick();
  watchdogTestUpdate();
  expander.update();
  buttons.scan();
  switches.update();
  loadCell.update();
  powerMonitor.update();
  ina.update();
  chargeStatus.update(expander);
  powerUpdate();
  indicators.update();
  motor.setSupplyV(driveSupplyV());
  motor.update();
  motorTuneUpdate();
  if (flow.mode() != AppMode::ChargeOnly) pump.update();  // in the charge display the pump is off
  bolusDoneUpdate();
  bootinfo::setInfusing(pump.infusing());  // a reboot from here on raises AlarmId::Restarted
  // Power-fail alarm armed while an infusion runs or pauses (not while switching off in order).
  if (latchTest && !ui.contains(&serviceMenu)) latchTest = false;  // the test ends with the service menu
  alarmLatch.setWanted(flow.latchAllowed() && (pump.infusing() || latchTest));
  alarmLatch.update();
  storage.updateJournal(pump.journalState(), pump.journalProgress(), millis());
  powerSwitch.update();
  if (alarmsAudible()) alarms.update(indicators);
  safety();
  powerKey();
  modeUpdate();
  panelUpdate();
  driveUpdate();

  KeyEvent e;
  while (buttons.poll(e)) handleKey(e);

  if (ui.root() == &splashScreen && splashScreen.finished()) ui.setRoot(&mainScreen);
  if (flow.mode() == AppMode::Normal) presentAlarms();
  nightUpdate();
  ui.update();
  if (bootloaderAt != 0 && static_cast<int32_t>(millis() - bootloaderAt) >= 0) {
    bootloaderAt = 0;
    Serial.println("reboot into the USB bootloader (firmware update)");
    Serial.flush();
    diagFlush();
    rp2040.rebootToBootloader();  // does not return on the hardware
  }
  saveIfDue();
  logChanges();
  diagUpdate();
  stats.tick();

  // Heartbeat: shows that the main loop runs and that frames really reach the panel.
  static uint32_t lastBeat = 0;
  if (!diagDumping() && millis() - lastBeat >= 2000) {
    lastBeat = millis();
    Serial.printf("alive: %.0f loops/s, %lu frames drawn\n", static_cast<double>(stats.loopHz),
                  static_cast<unsigned long>(ui.frames()));
  }
}
