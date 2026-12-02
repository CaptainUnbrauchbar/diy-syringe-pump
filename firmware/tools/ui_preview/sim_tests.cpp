// Logic tests of the pump modules on the PC: Program math, conversions, settings and migration,
// alarms and tones, the Start/Stop edge guard, the real step timer of hw/Motor.cpp and the pump state
// machine with the simulated devices of fake_hw.cpp. Build and run: python build.py --test (exit
// code != 0 on failure). The pump tests run with 2 ms loop passes and again with a slow loop
// (python build.py --test, then out/test.exe --slice 30: 20-40 ms per pass, as on the hardware while
// a frame is drawn). The "sim:" tests check the device models of the carrier v2 themselves.
#include <EEPROM.h>
#include <Wire.h>
#include <stdio.h>
#include <stdlib.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Config.h"
#include "Pins.h"
#include "app/Alarms.h"
#include "app/Context.h"  // must compile with the UI types only forward-declared
#include "app/Devices.h"
#include "app/PlungerApproach.h"
#include "app/PowerAlarms.h"
#include "app/PowerFlow.h"
#include "app/PowerManager.h"
#include "app/Recovery.h"
#include "app/NvStore.h"
#include "app/Storage.h"
#include "app/DiagLoadCell.h"
#include "app/DiagLog.h"
#include "app/DiagRecorder.h"
#include "app/Program.h"
#include "app/Pump.h"
#include "app/Settings.h"
#include "app/StressTest.h"
#include "app/Syringe.h"
#include "fake_hw.h"
#include "fake_i2c.h"
#include "fake_power.h"
#include "hw/BootInfo.h"
#include "hw/Fram.h"
#include "hw/I2cBus.h"
#include "hw/Ina226.h"
#include "hw/PortExpander.h"
#include "hw/PowerControl.h"
#include "sim.h"

// --- Mini test framework -----------------------------------------------------------------------

namespace {

int g_checks = 0;
int g_failures = 0;
int g_testsFailed = 0;
bool g_currentFailed = false;
const char* g_currentTest = "";

void reportFail(const char* file, int line) {
  if (!g_currentFailed) printf("[FAIL] %s\n", g_currentTest);
  g_currentFailed = true;
  g_failures++;
  const char* base = file;
  for (const char* p = file; *p; p++) {
    if (*p == '/' || *p == '\\') base = p + 1;
  }
  printf("    %s:%d: ", base, line);
}

void check(bool ok, const char* expr, const char* file, int line) {
  g_checks++;
  if (ok) return;
  reportFail(file, line);
  printf("%s\n", expr);
}

void checkNear(double a, double b, double tol, const char* ea, const char* eb, const char* file, int line) {
  g_checks++;
  const double d = a - b;
  if (d <= tol && d >= -tol) return;
  reportFail(file, line);
  printf("%s = %.6f, expected %s = %.6f (+-%.6f)\n", ea, a, eb, b, tol);
}

void checkEq(long long a, long long b, const char* ea, const char* eb, const char* file, int line) {
  g_checks++;
  if (a == b) return;
  reportFail(file, line);
  printf("%s = %lld, expected %s = %lld\n", ea, a, eb, b);
}

#define CHECK(c) check((c), #c, __FILE__, __LINE__)
#define CHECK_NEAR(a, b, tol) checkNear((a), (b), (tol), #a, #b, __FILE__, __LINE__)
#define CHECK_EQ(a, b) checkEq(static_cast<long long>(a), static_cast<long long>(b), #a, #b, __FILE__, __LINE__)

// --- Rig: the firmware modules wired like App.cpp, main loop order as in app::loop() -----------

struct Rig;
Rig* g_rig = nullptr;
bool onStartStopIsr();
// Default length of one main loop pass in ms. 2 ms is a fast loop; --slice 30 runs the whole suite
// as on the hardware while frames are drawn (testSlowLoop always checks 20-40 ms).
uint32_t g_slice = 2;

struct Rig {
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
  Storage storage;
  recovery::Plan recoveryPlan;   // what the boot decided

  PowerFlow flow{
      PowerFlow::Deps{pump, motor, settings, power, expander, powerSwitch, extWatchdog, alarmLatch, storage, indicators}};
  bool allowChargeMode = false;  // JP_AUTOON fitted (cfg::AUTO_ON_FITTED): the charge display after a cold start with the adapter

  std::vector<KeyEvent> events;  // every key event the loop saw
  uint32_t powerPresses = 0;     // power key presses (~INT of the LTC2955)
  uint32_t powerAsks = 0;        // of which the App would have asked (an infusion runs)
  uint32_t mainsLostNotices = 0; // "Akkubetrieb" notices (adapter pulled during an infusion)
  uint32_t powerNotices = 0;     // silent notices of a supply problem without an infusion
  PowerNotice lastNotice = PowerNotice::None;

  uint32_t ssPresses = 0;   // debounced Press events of Start/Stop
  uint32_t ssSwallowed = 0; // of which swallowed after an interrupt stop
  uint32_t ssStopped = 0;   // of which stopped a still pump activity (tare, settle)
  bool keyStartsPump = true;

  ~Rig() { sim::clearTimers(); }  // the step timer points into this Motor

  // As app::begin(): watchdog edge and KILL first, then I2C (expander output register before its
  // configuration), FRAM (storage, settings, journal), the self test of the piezo, the drivers, the
  // restart decision; the external watchdog on at the end. prep: settings of the simulated pump,
  // applied after loading and saved (so a reboot finds them).
  void begin(const std::function<void(SettingsData&)>& prep = nullptr) {
    extWatchdog.begin();
    powerSwitch.begin();
    powerMonitor.prepare();
    bootinfo::begin();
    i2c.begin();
    expander.begin(i2c);
    fram.begin(i2c);
    ina.begin(i2c);
    alarmLatch.begin(expander);
    storage.begin(fram);
    settings.begin(&fram);
    if (prep) {
      prep(settings.data());
      settings.save();
    }
    JournalState journal;
    JournalProgress progress;
    const bool haveJournal = storage.bootJournal(journal, progress);
    recovery::holdEarly(grippers, settings.data(), journal, haveJournal);
    const SettingsData& s = settings.data();
    indicators.begin();
    indicators.setRedWriter([](bool on) {
      if (g_rig) g_rig->expander.setOutput(pins::xp::LED_RED, on);
    });
    indicators.setInfoBeeps(s.infoBeeps != 0);
    indicators.setKeyClick(s.keyClick != 0);
    switches.begin();
    buttons.begin(onStartStopIsr);
    buttons.setMatrixSource([] { return g_rig ? g_rig->expander.keyMask() : static_cast<uint8_t>(0); });
    powerMonitor.begin();
    loadCell.begin();
    loadCell.setCalibration(s.loadCellOffset, s.loadCellCountsPerN);
    loadCell.setRate80(s.loadCellRate80 != 0);
    grippers.begin();
    motor.begin(s.motorCurrentMa, s.stealthChop != 0, s.invertDir != 0);
    simworld::attach(&grippers, &settings.data());
    BatteryNv nv;
    if (!storage.loadBattery(nv)) nv.capacityMah = s.batteryNominalMah * 0.91f;
    power.begin(readPowerInputs(powerMonitor, ina, chargeStatus, false), nv);
    pump.begin(devices, settings, alarms);
    recovery::BootFacts facts;
    facts.haveJournal = haveJournal;
    facts.flange = pump.flangePresent();
    facts.warm = bootinfo::warmStart();
    facts.driverReset = pump.driverResetAtBoot();
    facts.driverOnline = motor.driverConnected();
    recoveryPlan = recovery::plan(journal, progress, facts, s);
    const int reason = bootinfo::resetReason();
    const bool loop = PowerFlow::resetLoop(storage, reason == RP2040::RUN_PIN_RESET || reason == RP2040::WDT_RESET);
    AppMode mode = AppMode::Normal;
    if (loop) {
      mode = AppMode::SafeMode;
    } else if (recoveryPlan.restore) {
      recovery::apply(pump, alarms, storage, recoveryPlan, journal, progress, facts.warm);
    } else if (allowChargeMode && (!facts.warm || bootinfo::chargeDisplayRequested()) && powerMonitor.plugged()) {
      mode = AppMode::ChargeOnly;
    } else {
      pump.startUp();
    }
    flow.begin(mode);
    if (!storage.present() && bootinfo::infusionInterrupted()) alarms.raise(AlarmId::Restarted);
    if (mode == AppMode::SafeMode) {
      extWatchdog.disable(expander);
    } else if (cfg::EXT_WATCHDOG_ENABLE) {
      extWatchdog.enable(expander);
    }
    if (mode == AppMode::ChargeOnly) {
      indicators.plugBeep();
    } else if (mode == AppMode::Normal && !recoveryPlan.restore) {
      indicators.startupTune();
    } else if (mode == AppMode::SafeMode) {
      indicators.selfTestBeep();
    }
    simworld::tick();
  }

  // As App: alarm tones only while the pump is on.
  bool alarmsAudible() const {
    const AppMode m = flow.mode();
    return m != AppMode::ShuttingDown && m != AppMode::OffUsb && m != AppMode::ChargeOnly;
  }

  // Global safety of App: the hard force limit stops every motion that pushes the force further
  // (a pressure relief is never stopped by it).
  void safety() {
    if (pump.forceLimitHit()) motor.emergencyStop(StopReason::ForceLimit);
  }

  // S/S as App handles it: takeIsrStop() first (before any screen sees the Press), then stop a
  // pump activity whose motor stood still at the interrupt, only then start or resume.
  void handleKey(const KeyEvent& e) {
    events.push_back(e);
    if (flow.mode() == AppMode::ChargeOnly) {  // a key shows the charge display longer (App handleKey)
      if (e.action == KeyAction::Press) flow.chargeKey();
      return;
    }
    if (e.key != Key::StartStop || e.action != KeyAction::Press) return;
    ssPresses++;
    if (buttons.takeIsrStop()) {
      ssSwallowed++;
      return;
    }
    if (pump.motionActive()) {
      pump.stopMotion();
      ssStopped++;
      return;
    }
    if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Detected) {
      pump.holdLoad();  // the automatic search start is held (App::handleKey)
      ssStopped++;
      return;
    }
    if (!keyStartsPump) return;
    if (pump.state() == PumpState::Paused) {
      pump.resume();
    } else if (pump.state() == PumpState::Ready) {
      pump.start();
    }
  }

  void loopOnce() {
    extWatchdog.kick();
    expander.update();
    buttons.scan();
    switches.update();
    loadCell.update();
    powerMonitor.update();
    ina.update();
    chargeStatus.update(expander);
    const bool wasPlugged = power.adapterPlugged();
    power.update(readPowerInputs(powerMonitor, ina, chargeStatus, pump.infusing()), sim::now());
    powerAlarms.update(power, pump, alarms, sim::now());
    if (alarmsAudible()) alarms.update(indicators);
    if (power.adapterPlugged() && !wasPlugged && flow.mode() != AppMode::ShuttingDown && flow.mode() != AppMode::OffUsb) {
      indicators.plugBeep();
    }
    if (powerAlarms.takeMainsLost()) mainsLostNotices++;
    const PowerNotice notice = powerAlarms.takeNotice();
    if (notice != PowerNotice::None) {
      powerNotices++;
      lastNotice = notice;
    }
    if (powerAlarms.switchOffDue() && flow.mode() == AppMode::Normal) flow.requestOff(OffReason::BatteryEmpty);
    indicators.update();
    motor.update();
    if (flow.mode() != AppMode::ChargeOnly) pump.update();  // in the charge display the pump is off
    bootinfo::setInfusing(pump.infusing());
    alarmLatch.setWanted(flow.latchAllowed() && pump.infusing());
    alarmLatch.update();
    storage.updateJournal(pump.journalState(), pump.journalProgress(), sim::now());
    powerSwitch.update();
    if (alarmsAudible()) alarms.update(indicators);
    safety();
    if (expander.takePowerKeyPress()) {
      powerPresses++;
      if (flow.mode() == AppMode::ChargeOnly) {  // only the power key switches on (App leaveChargeDisplay)
        if (flow.leaveCharge()) pump.startUp();  // after a switch-off: a reboot request instead
      } else if (flow.powerKey()) {
        powerAsks++;
      }
    }
    flow.update(sim::now());
    KeyEvent e;
    while (buttons.poll(e)) handleKey(e);
    simworld::tick();
  }

  // The time of one loop pass. A long pass in the firmware is mostly the push of a frame, during
  // which the display calls the band hook (expander poll at most every EXP_POLL_MIN_MS, watchdog
  // kick): emulated in steps of 3 ms.
  void advanceSlice(uint32_t slice) {
    while (slice > 3) {
      sim::advance(3);
      slice -= 3;
      if (!simpower::boardPowered()) continue;
      expander.pollSoon();
      extWatchdog.kick();
    }
    sim::advance(slice);
  }

  // The world sees commands of the test code (between passes) at the time they were given. Both run
  // by the clock: a pass takes its slice plus the bus time of the I2C accesses in it.
  void step(uint32_t ms, uint32_t slice = g_slice) {
    const uint32_t end = sim::now() + ms;
    while (static_cast<int32_t>(sim::now() - end) < 0) {
      simworld::tick();
      advanceSlice(slice);
      if (simpower::boardPowered()) loopOnce();  // a board without supply: the Pico does not run
    }
  }

  bool runUntil(const std::function<bool()>& done, uint32_t timeoutMs, uint32_t slice = g_slice) {
    const uint32_t end = sim::now() + timeoutMs;
    while (static_cast<int32_t>(sim::now() - end) < 0) {
      if (done()) return true;
      simworld::tick();
      advanceSlice(slice);
      if (simpower::boardPowered()) loopOnce();  // a board without supply: the Pico does not run
    }
    return done();
  }

  void pressStartStop(uint32_t holdMs = 120) {
    sim::keyDown(Key::StartStop);
    step(holdMs);
    sim::keyUp(Key::StartStop);
    step(60);
  }
};

bool onStartStopIsr() {
  if (g_rig && g_rig->motor.moving()) {
    g_rig->motor.emergencyStop(StopReason::StopKey);
    return true;
  }
  return false;
}

struct RigOptions {
  bool rate80 = true;  // HX711 jumper and setting at 80 Hz (testRate10Hz runs the 10 Hz board)
  bool forceCalibrated = true;
  bool driverConnected = true;
  bool emptyCalibrated = true;
  float emptyPosMm = -140.0f;
  double headMm = -30.0;
  std::function<void(SettingsData&)> tweak;
  std::function<void()> beforeBegin;  // after the reset of the world, before the firmware starts
  bool chargeMode = false;            // allow the charge display (cold start with the adapter)
  // Park position on the power key (the device default is on; off here so the other tests keep their
  // timing: the simulated travel is 200 mm, testPark switches it on).
  bool park = false;
};

// A new board: everything at its power-on state, the memories (flash and FRAM) blank.
void resetSim() {
  for (uint8_t k = 0; k < KEY_COUNT; k++) sim::keyUp(static_cast<Key>(k));
  sim::resetGpio();
  simi2c::framErase();
  sim::setPin(pins::START_STOP, HIGH);
  sim::setSupplyVolts(12.1f);
  sim::eepromErase();
  sim::powerOnReset();
  simworld::reset();
}

std::unique_ptr<Rig> makeRig(const RigOptions& o = RigOptions()) {
  resetSim();
  simworld::setHeadMm(o.headMm);
  simworld::world().driverConnected = o.driverConnected;
  simworld::world().hxRateHz = o.rate80 ? 80.0f : 10.0f;
  simworld::syncPins();
  std::unique_ptr<Rig> r(new Rig());
  g_rig = r.get();
  if (o.beforeBegin) o.beforeBegin();
  r->allowChargeMode = o.chargeMode;
  r->begin([&o](SettingsData& s) {
    s.loadCellRate80 = o.rate80 ? 1 : 0;
    if (o.forceCalibrated) {
      s.loadCellCountsPerN = simworld::world().countsPerN;
      s.loadCellOffset = simworld::world().rawZero;
    }
    if (o.emptyCalibrated) {
      s.emptyPosMm = o.emptyPosMm;
      s.emptyPosValid = 1;
    }
    s.parkOff = o.park ? 0 : 1;
    if (o.tweak) o.tweak(s);
  });
  return r;
}

bool boot(Rig& r) {
  return r.runUntil([&] { return r.pump.state() == PumpState::NoSyringe; }, 70000);  // homing at 2 mm/s
}

// Insert a syringe (plunger thumb plate at plungerMm, barrel bottom at -140 mm) and load it.
bool loadSyringe(Rig& r, double plungerMm = -70.0, uint32_t slice = g_slice) {
  if (r.pump.state() != PumpState::NoSyringe && !boot(r)) return false;
  simworld::insertSyringe(plungerMm, -140.0);
  r.step(400, slice);
  if (!r.pump.beginLoad()) return false;
  // The plunger search starts by itself LOAD_SETTLE_MS after the syringe was detected.
  if (!r.runUntil([&] { return r.pump.loadStep() == LoadStep::Approaching; }, 20000, slice)) return false;
  if (!r.runUntil([&] { return r.pump.state() == PumpState::Ready || r.pump.loadStep() == LoadStep::Failed; },
                  90000, slice)) {
    return false;
  }
  if (r.pump.state() != PumpState::Ready) return false;
  r.pump.finishLoad();
  return true;
}

// Loading after beginLoad(): the syringe is detected and the plunger search starts by itself (no
// confirmation, the spring clamp holds the syringe). True when the search runs.
bool waitSearch(Rig& r, uint32_t timeoutMs, uint32_t slice = g_slice) {
  if (!r.runUntil([&] { return r.pump.loadStep() == LoadStep::Approaching || r.pump.loadStep() == LoadStep::Failed; },
                  timeoutMs, slice)) {
    return false;
  }
  return r.pump.loadStep() == LoadStep::Approaching;
}

// The same, when the automatic start is refused (no 12 V, driver, load cell rate): true at Failed.
bool waitLoadFailed(Rig& r, uint32_t timeoutMs) {
  if (!r.runUntil([&] { return r.pump.loadStep() == LoadStep::Approaching || r.pump.loadStep() == LoadStep::Failed; },
                  timeoutMs)) {
    return false;
  }
  return r.pump.loadStep() == LoadStep::Failed;
}

void setProgram(Rig& r, float volumeMl, float rateMlH) {
  r.pump.program().setVolume(volumeMl, r.pump.contentMl());
  r.pump.program().setRate(rateMlH, r.pump.contentMl());
}

float mlPerMm(const Rig& r) { return r.settings.data().mlPerCm / 10.0f; }

// How far the fast plunger search may push the plunger before a slow loop sees the contact: one
// loop pass plus about two HX711 samples at the fast speed (2 ms: 0.09 mm, 40 ms: 0.24 mm).
double searchPushMm() { return cfg::DEF_APPROACH_FAST_MM_S * (g_slice + 20.0) / 1000.0; }

// Loop passes are g_slice long: a wait of ms needs this much more until the loop has seen it.
uint32_t passes(uint32_t ms) { return ms + 2 * g_slice; }

// Deliverable content for a thumb plate at plungerMm (the motion stops EMPTY_MARGIN_MM before -140).
double contentFor(const Rig& r, double plungerMm) {
  return (plungerMm - (-140.0 + cfg::EMPTY_MARGIN_MM)) * mlPerMm(r);
}

// --- Pure modules ------------------------------------------------------------------------------

void testProgram() {
  Program p;
  p.setLimits(999.9f, 50.0f);
  p.reset(20.0f, 20.0f, -1.0f);
  CHECK_NEAR(p.volumeMl(), 20.0, 1e-6);
  CHECK_NEAR(p.rateMlH(), 20.0, 1e-6);
  CHECK_EQ(p.timeS(), 3600);
  CHECK(!p.isSet());
  CHECK(p.timeCalculated());

  // rate -> time, time -> rate, volume keeps the last edited one
  CHECK(!p.setRate(40.0f, -1.0f));
  CHECK(p.isSet());
  CHECK_EQ(p.timeS(), 1800);
  CHECK(!p.setTime(7200, -1.0f));
  CHECK_NEAR(p.rateMlH(), 10.0, 1e-4);
  CHECK(p.rateCalculated());
  CHECK(!p.setVolume(30.0f, -1.0f));
  CHECK_EQ(p.timeS(), 7200);
  CHECK_NEAR(p.rateMlH(), 15.0, 1e-4);
  CHECK(!p.setRate(60.0f, -1.0f));
  CHECK(!p.setVolume(10.0f, -1.0f));
  CHECK_NEAR(p.rateMlH(), 60.0, 1e-4);
  CHECK_EQ(p.timeS(), 600);

  // clamps
  p.setLimits(100.0f, 50.0f);
  CHECK(p.setTime(60, -1.0f));               // 600 ml/h needed -> clamped, the time follows
  CHECK_NEAR(p.rateMlH(), 100.0, 1e-4);
  CHECK_EQ(p.timeS(), 360);
  CHECK(p.setRate(5000.0f, -1.0f));
  CHECK_NEAR(p.rateMlH(), 100.0, 1e-4);
  CHECK(p.setRate(0.01f, -1.0f));            // below the minimum, and 100 h is too long
  CHECK_EQ(p.timeS(), Program::timeMaxS());
  CHECK_NEAR(p.rateMlH(), 10.0f * 3600.0f / Program::timeMaxS(), 1e-4);
  CHECK(p.setTime(10, -1.0f));               // 1 min minimum, then 600 ml/h > 100: the time follows
  CHECK_EQ(p.timeS(), 360);
  p.setLimits(999.9f, 50.0f);
  CHECK(p.setTime(10, -1.0f));
  CHECK_EQ(p.timeS(), Program::timeMinS());
  CHECK_NEAR(p.rateMlH(), 600.0, 1e-3);
  CHECK(p.setTime(100000000u, -1.0f));
  CHECK_EQ(p.timeS(), Program::timeMaxS());
  CHECK(p.setVolume(80.0f, -1.0f));          // capacity
  CHECK_NEAR(p.volumeMl(), 50.0, 1e-6);
  CHECK(p.setVolume(80.0f, 35.0f));          // content
  CHECK_NEAR(p.volumeMl(), 35.0, 1e-6);
  CHECK(p.setVolume(0.01f, 35.0f));
  CHECK_NEAR(p.volumeMl(), cfg::VOLUME_MIN_ML, 1e-6);

  // whole syringe
  p.setLimits(999.9f, 50.0f);
  CHECK(!p.setRate(10.0f, 35.0f));
  CHECK(p.setVolume(0.0f, -1.0f));           // refused: content unknown
  CHECK(!p.wholeSyringe());
  CHECK(!p.setVolume(0.0f, 35.0f));
  CHECK(p.wholeSyringe());
  CHECK_NEAR(p.effectiveVolume(35.0f), 35.0, 1e-6);
  CHECK_EQ(p.timeS(), 35 * 360);
  CHECK(p.valid(35.0f));
  CHECK(!p.valid(0.0f));
  CHECK(!p.valid(-1.0f));
  p.reset(0.0f, 20.0f, -1.0f);               // default "whole syringe" without a known content
  CHECK(!p.wholeSyringe());
  p.reset(0.0f, 20.0f, 12.0f);
  CHECK(p.wholeSyringe());
  CHECK_EQ(p.timeS(), 12 * 180);
}

void testConversions() {
  SettingsData s = Settings::defaults();
  CHECK_NEAR(syringe::mmPerMl(s), 1.616, 1e-4);
  CHECK_NEAR(syringe::stepsPerMl(s), 25856.0, 0.1);  // 16000 steps/mm (16-tooth pulley)
  CHECK_EQ(syringe::stepsFromMl(s, 1.0f), 25856);
  CHECK_NEAR(syringe::mlFromSteps(s, 25856), 1.0, 1e-4);
  CHECK_NEAR(syringe::mlFromMm(s, 10.0f), 6.188, 1e-3);
  CHECK_NEAR(syringe::mmFromMl(s, 6.188f), 10.0, 1e-3);
  CHECK_EQ(syringe::stepsFromMm(-1.5f), -24000);
  CHECK_NEAR(syringe::speedMmS(s, 60.0f), 0.026933, 1e-5);
  CHECK_NEAR(syringe::rateFromSpeed(s, syringe::speedMmS(s, 60.0f)), 60.0, 1e-3);
  CHECK_NEAR(syringe::maxRateMlH(s), cfg::RATE_MAX_ML_H, 1e-3);   // mechanics allow 4455 ml/h
  CHECK_NEAR(syringe::forceFromBar(s, 1.0f), 61.88, 0.01);
  CHECK_NEAR(syringe::barFromForce(s, 61.88f), 1.0, 1e-3);
  // PSI conversions (I5): 1 bar = 14.5037738 PSI; 50 ml defaults (20/35/55 N -> 4.7/8.2/12.9 PSI)
  CHECK_NEAR(syringe::psiFromForce(s, 20.0f), 4.6876, 0.01);
  CHECK_NEAR(syringe::psiFromForce(s, 35.0f), 8.2034, 0.01);
  CHECK_NEAR(syringe::psiFromForce(s, 55.0f), 12.8910, 0.01);
  CHECK_NEAR(syringe::forceFromPsi(s, syringe::psiFromForce(s, 35.0f)), 35.0, 1e-3);
  s.mlPerCm = 0.5f;                                                 // small syringe
  CHECK_NEAR(syringe::maxRateMlH(s), 360.0, 0.01);
  CHECK_NEAR(syringe::maxBolusRateMlH(s), 360.0, 0.01);
  s.mlPerCm = 0.0f;                                                 // never divide by 0
  CHECK_NEAR(syringe::mmPerMl(s), 10.0f / cfg::DEF_ML_PER_CM, 1e-4);
  CHECK_NEAR(syringe::psiFromForce(s, 35.0f), 8.2034, 0.01);
}

void testAlarms() {
  resetSim();
  Alarms a;
  CHECK(!a.pending());
  CHECK_EQ(a.current(), AlarmId::None);
  a.raise(AlarmId::NearEnd, 3.0f);
  a.raise(AlarmId::Complete, 20.0f);
  CHECK_EQ(a.current(), AlarmId::NearEnd);   // medium before info
  a.raise(AlarmId::SyringeOut);
  a.raise(AlarmId::Occlusion);
  CHECK_EQ(a.current(), AlarmId::SyringeOut);  // high, oldest first
  CHECK_EQ(a.count(), 4);
  a.raise(AlarmId::SyringeOut);                // still pending: keeps its place
  a.acknowledge();
  CHECK_EQ(a.current(), AlarmId::Occlusion);
  a.acknowledge();
  CHECK_EQ(a.current(), AlarmId::NearEnd);
  CHECK_EQ(a.currentLevel(), AlarmLevel::Medium);
  char buf[64];
  a.formatMessage(AlarmId::NearEnd, buf, sizeof buf);
  CHECK(strcmp(buf, "Noch etwa 3 min.") == 0);
  a.formatMessage(AlarmId::NearEnd, buf, sizeof buf, "2 h 05 min");  // formatted by the screen
  CHECK(strcmp(buf, "Noch etwa 2 h 05 min.") == 0);
  a.formatMessage(AlarmId::Complete, buf, sizeof buf);
  CHECK(strcmp(buf, "20,0 ml abgegeben.") == 0);
  a.formatMessage(AlarmId::Complete, buf, sizeof buf, "20,0 ml");
  CHECK(strcmp(buf, "20,0 ml abgegeben.") == 0);
  a.raise(AlarmId::Complete, 0.25f);
  a.formatMessage(AlarmId::Complete, buf, sizeof buf);
  CHECK(strcmp(buf, "0,3 ml abgegeben.") == 0);
  a.raise(AlarmId::Complete, 20.0f);
  char small[8];
  CHECK_EQ(a.formatMessage(AlarmId::Complete, small, sizeof small), sizeof small - 1);  // truncated, terminated
  CHECK(strlen(small) == sizeof small - 1);
  a.formatMessage(AlarmId::SyringeOut, buf, sizeof buf);
  CHECK(strcmp(buf, Alarms::text(AlarmId::SyringeOut).message) == 0);
  CHECK(strcmp(Alarms::text(AlarmId::Occlusion).title, "Druckalarm") == 0);
  // German texts exactly as the table in DESIGN 3.6 (message and action joined by a space).
  struct Expected { AlarmId id; const char* title; const char* text; };
  const Expected table[] = {
      {AlarmId::Occlusion, "Druckalarm",
       "Die Leitung ist vermutlich verstopft. Schlauch prüfen, dann Start drücken."},
      {AlarmId::SyringeEmpty, "Spritze leer", "Die Spritze ist leer. Bitte entnehmen und eine neue einlegen."},
      {AlarmId::SyringeOut, "Spritze nicht in der Halterung",
       "Der Rand der Spritze sitzt nicht mehr im Schlitz. Wieder einsetzen, dann Start drücken."},
      {AlarmId::SensorFault, "Druckmessung gestört",
       "Die Pumpe kann den Druck nicht messen. Bitte Service informieren (E10)."},
      {AlarmId::DriveFault, "Antriebsfehler", "Der Antrieb hat unerwartet angehalten. Spritze prüfen, dann Start drücken."},
      {AlarmId::PositionLost, "Antrieb gestört",
       "Der Antrieb ist ausgefallen. Die abgegebene Menge ist unsicher. "
       "Leitung abklemmen, Spritze neu einlegen (E21)."},
      {AlarmId::WrongDirection, "Falsche Richtung",
       "Der Antrieb fuhr in die falsche Richtung. Spritze entnehmen und Service informieren (E22)."},
      {AlarmId::PowerLost, "Keine Stromversorgung",
       "Der Antrieb hat keinen Strom. Bitte das Netzteil anschließen, dann Start drücken."},
      {AlarmId::Restarted, "Neustart",
       "Die Pumpe wurde unerwartet neu gestartet. Eine laufende Infusion wurde beendet. Spritze und Infusion prüfen."},
      {AlarmId::NearEnd, "Infusion fast beendet", "Noch etwa %s."},
      {AlarmId::PausedTooLong, "Pumpe pausiert", "Die Infusion ist seit 2 min pausiert. Zum Fortsetzen Start drücken."},
      {AlarmId::Complete, "Infusion beendet", "%s abgegeben."},
      {AlarmId::BatteryLow, "Akku schwach", "Der Akku reicht noch etwa %s. Bitte das Netzteil anschließen."},
      {AlarmId::BatteryCritical, "Akku fast leer",
       "Die Infusion stoppt in wenigen Minuten. Jetzt das Netzteil anschließen."},
      {AlarmId::BatteryEmpty, "Akku leer", "Die Infusion ist angehalten. Netzteil anschließen, dann Start drücken."},
      {AlarmId::RestartResume, "Neustart",
       "Die Pumpe wurde während der Infusion neu gestartet. Bisher %s abgegeben. "
       "Mit Start fortsetzen oder die Infusion beenden."},
      {AlarmId::RestartLost, "Neustart",
       "Neustart während der Infusion. Die abgegebene Menge ist unsicher. "
       "Leitung abklemmen, Spritze neu einlegen."},
      {AlarmId::PowerFailure, "Stromausfall",
       "Stromausfall während der Infusion. Bisher etwa %s abgegeben. "
       "Leitung abklemmen, Spritze neu einlegen."},
      {AlarmId::WrongAdapter, "Falsches Netzteil",
       "Die Spannung ist zu hoch. Die Pumpe läuft aus dem Akku. Bitte das mitgelieferte Netzteil anschließen (E36)."},
      {AlarmId::ChargerFault, "Akku lädt nicht",
       "Der Akku wird am Netzteil nicht geladen. Die Infusion läuft weiter. Bitte Service informieren (E33)."},
      {AlarmId::NoBattery, "Akku nicht erkannt", "Fällt das Netzteil aus, stoppt die Infusion. Akku und Stecker prüfen (E40)."},
      {AlarmId::DriverWarm, "Antrieb wird warm",
       "Die Infusion läuft weiter. Pumpe nicht abdecken, für Luft sorgen (E25)."},
  };
  CHECK_EQ(sizeof table / sizeof table[0], static_cast<size_t>(AlarmId::Count) - 1);  // every alarm
  for (const Expected& e : table) {
    const AlarmText t = Alarms::text(e.id);
    char joined[200];
    snprintf(joined, sizeof joined, "%s%s%s", t.message, *t.action ? " " : "", t.action);
    CHECK(strcmp(t.title, e.title) == 0);
    CHECK(strcmp(joined, e.text) == 0);
  }
  a.clear(AlarmId::NearEnd);
  CHECK_EQ(a.current(), AlarmId::Complete);
  a.acknowledge();
  CHECK(!a.pending());
  a.raise(AlarmId::PausedTooLong);
  a.clearAll();
  CHECK(!a.pending());
  CHECK_EQ(Alarms::level(AlarmId::PowerLost), AlarmLevel::High);
  CHECK(strlen(Alarms::text(AlarmId::Occlusion).title) > 0);

  // Tone patterns: count buzzer beeps
  Indicators ind;
  ind.begin();
  auto countBeeps = [&](uint32_t ms) {
    int beeps = 0;
    int last = sim::outputLevel(pins::BUZZER);
    for (uint32_t t = 0; t < ms; t++) {
      sim::advance(1);
      a.update(ind);
      ind.update();
      const int lvl = sim::outputLevel(pins::BUZZER);
      if (lvl && !last) beeps++;
      last = lvl;
    }
    return beeps;
  };
  a.raise(AlarmId::Occlusion);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::High);
  CHECK_EQ(countBeeps(3990) + 1, 6);  // 3 beeps at 0 s (first already on) and 3 at 2 s
  a.acknowledge();
  a.raise(AlarmId::PausedTooLong);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::Medium);
  CHECK_EQ(countBeeps(11990) + 1, 4);  // 2 beeps every 6 s
  a.acknowledge();
  a.raise(AlarmId::Complete, 1.0f);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::CompleteJingle);
  CHECK_EQ(countBeeps(3000) + 1, 6);  // Fanfare: 6 PWM notes, no repeat
  CHECK_EQ(countBeeps(5000), 0);
  a.acknowledge();
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::Off);
  // Optional tones off: Complete reverts to classic 3-beep Info chord; whole-syringe SyringeEmpty reverts to High.
  ind.setOptionalTones(false);
  a.raise(AlarmId::Complete, 1.0f);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::Info);
  CHECK_EQ(countBeeps(8000) + 1, 3);  // one chord, no repeat
  a.acknowledge();
  a.raise(AlarmId::SyringeEmpty, 1.0f);  // whole syringe end
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::High);
  a.acknowledge();
  // Optional tones on again: whole-syringe SyringeEmpty plays selected melody, premature SyringeEmpty stays High.
  ind.setOptionalTones(true);
  ind.setEndMelody(EndMelody::Nachtmusik);
  a.raise(AlarmId::SyringeEmpty, 1.0f);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::CompleteJingle);
  CHECK_EQ(countBeeps(3000) + 1, 7);  // Nachtmusik: 7 PWM notes
  a.acknowledge();
  ind.setEndMelody(EndMelody::Victory);
  a.raise(AlarmId::Complete, 2.0f);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::CompleteJingle);
  CHECK_EQ(countBeeps(3000) + 1, 5);  // Victory: 5 PWM notes
  a.acknowledge();
  a.raise(AlarmId::SyringeEmpty, 0.0f);  // premature empty during limited-volume infusion: always High alarm
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::High);
  a.acknowledge();
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::Off);
  // Clamped & ready feedback tones: 2 PWM notes each, gated by both optionalTones and infoBeeps.
  ind.clampedTone();
  CHECK_EQ(countBeeps(600) + 1, 2);
  ind.readyTone();
  CHECK_EQ(countBeeps(600) + 1, 2);
  ind.setInfoBeeps(false);
  ind.clampedTone();
  CHECK_EQ(countBeeps(400), 0);
  ind.readyTone();
  CHECK_EQ(countBeeps(400), 0);
  ind.setInfoBeeps(true);
  ind.setOptionalTones(false);
  ind.clampedTone();
  CHECK_EQ(countBeeps(400), 0);
  ind.readyTone();
  CHECK_EQ(countBeeps(400), 0);
  ind.setOptionalTones(true);
  ind.setEndMelody(EndMelody::Fanfare);
  // One long tone (supply and drive warnings), three long tones (restart with an infusion), then quiet
  // until acknowledged; a second alarm of the same kind plays its tone again.
  a.raise(AlarmId::WrongAdapter);
  a.raise(AlarmId::ChargerFault);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::LongOnce);
  CHECK_EQ(sim::outputLevel(pins::BUZZER), 1);
  {
    uint32_t on = 0;
    for (int t = 0; t < 3000; t++) {
      sim::advance(1);
      a.update(ind);
      ind.update();
      if (sim::outputLevel(pins::BUZZER)) on++;
    }
    CHECK(on >= 1000 && on <= 1300);  // a long tone, about 1.2 s
  }
  CHECK_EQ(countBeeps(20000), 0);
  a.acknowledge();
  CHECK_EQ(countBeeps(3000) + 0, 1);  // ChargerFault: its own long tone
  CHECK_EQ(countBeeps(20000), 0);
  a.acknowledge();
  a.raise(AlarmId::PowerFailure, 2.0f);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::LongThree);
  CHECK_EQ(countBeeps(30000) + 1, 3);  // three long tones, no endless series
  a.acknowledge();
  a.update(ind);

  // Info beeps off: beep() silent, alarms still audible
  ind.setInfoBeeps(false);
  ind.beep(60, 2);
  CHECK_EQ(countBeeps(1000), 0);
  ind.beepAlways(60, 2);
  CHECK_EQ(countBeeps(1000) + 1, 2);
  a.raise(AlarmId::SensorFault);
  a.update(ind);
  CHECK_EQ(countBeeps(1990) + 1, 3);
  ind.setInfoBeeps(true);
  CHECK_EQ(sim::outputLevel(pins::BUZZER), 0);  // between two bursts
  ind.beep(60, 1);  // suppressed while a high alarm tone is on
  CHECK_EQ(sim::outputLevel(pins::BUZZER), 0);
  CHECK_EQ(countBeeps(4000), 6);  // only the alarm pattern: 3 beeps at 2 s and 3 at 4 s
  ind.click();      // the key click too
  CHECK_EQ(sim::outputLevel(pins::BUZZER), 0);
  a.clearAll();
  a.update(ind);

  // Key click is its own setting: audible with the info beeps off
  Indicators k;
  k.begin();
  k.setInfoBeeps(false);
  k.setKeyClick(true);
  k.click();
  CHECK(sim::outputLevel(pins::BUZZER) > 0);
  sim::advance(10);
  k.update();
  CHECK_EQ(sim::outputLevel(pins::BUZZER), 0);
  k.setClickVolume(20);
  CHECK_EQ(k.clickVolume(), 20);
  k.setClickFreq(1500);
  CHECK_EQ(k.clickFreq(), 1500);
  k.click();
  const int quietDuty = sim::outputLevel(pins::BUZZER);
  sim::advance(10);
  k.update();
  k.setClickVolume(100);
  k.click();
  const int loudDuty = sim::outputLevel(pins::BUZZER);
  CHECK(quietDuty > 0 && loudDuty > quietDuty);
  sim::advance(10);
  k.update();
  SettingsData sd{};
  sd.setToneVolumePct(90);
  sd.setClickVolumePct(40);
  sd.setClickFreqHz(2300);
  sd.setEndMelody(2);
  sd.setOptionalTonesOn(false);
  CHECK_EQ(sd.toneVolumePct(), 90);
  CHECK_EQ(sd.clickVolumePct(), 40);
  CHECK_EQ(sd.clickFreqHz(), 2300);
  CHECK_EQ(sd.endMelody(), 2);
  CHECK(!sd.optionalTonesOn());
  k.setKeyClick(false);
  k.click();
  CHECK_EQ(sim::outputLevel(pins::BUZZER), 0);

  // Audio Pause (S7): silences alarm tone for 2 min, resumes on expiry, auto-cancels on new alarm or ack.
  a.clearAll();
  a.raise(AlarmId::Occlusion);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::High);
  CHECK(!a.audioPaused(sim::now()));
  a.pauseAudio(sim::now());
  CHECK(a.audioPaused(sim::now()));
  CHECK(a.audioPauseLeftS(sim::now()) >= 119 && a.audioPauseLeftS(sim::now()) <= 120);
  a.update(ind);
  CHECK_EQ(ind.alarmTone(), AlarmTone::Off);
  sim::advance(Alarms::AUDIO_PAUSE_MS + 100);
  a.update(ind);
  CHECK(!a.audioPaused(sim::now()));
  CHECK_EQ(ind.alarmTone(), AlarmTone::High);
  // New alarm cancels audio pause immediately.
  a.pauseAudio(sim::now());
  CHECK(a.audioPaused(sim::now()));
  a.raise(AlarmId::SyringeOut);
  CHECK(!a.audioPaused(sim::now()));
  // Acknowledge cancels audio pause.
  a.pauseAudio(sim::now());
  CHECK(a.audioPaused(sim::now()));
  a.acknowledge();
  CHECK(!a.audioPaused(sim::now()));
  a.clearAll();
  a.update(ind);
}

void testSettings() {
  resetSim();
  const uint32_t commits0 = sim::eepromCommits();
  {
    Settings s;
    s.begin();
    CHECK_EQ(s.source(), SettingsSource::Defaults);
    CHECK(!s.loadedFromFlash());
    CHECK_EQ(sim::eepromCommits(), commits0);  // defaults are not written by themselves
    const SettingsData& d = s.data();
    CHECK_EQ(d.version, Settings::VERSION);
    CHECK_EQ(d.loadCellRate80, 0);  // 10 Hz: the safe default
    CHECK_EQ(d.pressureLevel, 1);
    CHECK_NEAR(d.pressureLevelN[0], 20.0, 1e-6);
    CHECK_NEAR(d.pressureLevelN[1], 35.0, 1e-6);
    CHECK_NEAR(d.pressureLevelN[2], 55.0, 1e-6);
    CHECK_NEAR(s.pressureLimitN(), 35.0, 1e-6);
    CHECK_EQ(d.nearEndMin, 3);
    CHECK_EQ(d.nearEndOn, 1);  // "Infusion fast beendet" on by default
    CHECK_EQ(d.nearEndSilent, 0);  // with its tone
    CHECK_EQ(d.infoBeeps, 1);
    CHECK_EQ(d.emptyPosValid, 0);
    CHECK_NEAR(d.bolusRateMlH, cfg::DEF_BOLUS_RATE_ML_H, 1e-6);
    CHECK(!s.validate());  // defaults are inside every range
  }
  {  // roundtrip
    Settings s;
    s.begin();
    SettingsData& d = s.data();
    d.mlPerCm = 2.5f;
    d.emptyPosMm = -123.4f;
    d.emptyPosValid = 1;
    d.pressureLevel = 2;
    d.bolusMaxMl = 2.5f;
    d.servoClosed[1] = 7;
    d.infoBeeps = 0;
    d.loadCellCountsPerN = -1234.5f;
    s.save();
    Settings t;
    t.begin();
    CHECK_EQ(t.source(), SettingsSource::Flash);
    CHECK(memcmp(&t.data(), &s.data(), sizeof(SettingsData)) == 0);
    CHECK_NEAR(t.pressureLimitN(), 55.0, 1e-6);
  }
  {  // corrupt block -> defaults, flash not touched
    sim::eepromData()[20] ^= 0x5A;
    uint8_t before[512];
    memcpy(before, sim::eepromData(), sizeof before);
    Settings s;
    s.begin();
    CHECK_EQ(s.source(), SettingsSource::Defaults);
    CHECK(memcmp(before, sim::eepromData(), sizeof before) == 0);
  }
  {  // validate
    SettingsData d = Settings::defaults();
    d.mlPerCm = NAN;
    d.capacityMl = 1000.0f;
    d.pressureLevel = 7;
    d.pressureLevelN[2] = 0.0f;
    d.servoOpen[0] = 200;
    d.nearEndMin = 99;
    d.nearEndOn = 7;
    d.emptyPosMm = 5.0f;
    d.emptyPosValid = 1;
    d.motorCurrentMa = 5000;
    d.infoBeeps = 9;
    d.defaultVolumeMl = 0.0f;  // whole syringe stays allowed
    d.loadCellCountsPerN = INFINITY;
    CHECK(Settings::validate(d));
    CHECK_NEAR(d.mlPerCm, cfg::DEF_ML_PER_CM, 1e-6);
    CHECK_NEAR(d.capacityMl, cfg::CAPACITY_MAX_ML, 1e-6);
    CHECK_EQ(d.pressureLevel, 1);
    CHECK_NEAR(d.pressureLevelN[2], cfg::PRESSURE_MIN_N, 1e-6);
    CHECK_EQ(d.servoOpen[0], cfg::DEF_SERVO_OPEN_DEG);
    CHECK_EQ(d.nearEndMin, cfg::DEF_NEAR_END_MIN);
    CHECK_EQ(d.nearEndOn, 1);
    CHECK_EQ(d.emptyPosValid, 0);
    CHECK_EQ(d.motorCurrentMa, cfg::MOTOR_CURRENT_MAX_MA);
    CHECK_EQ(d.infoBeeps, 1);
    CHECK_NEAR(d.defaultVolumeMl, 0.0, 1e-6);
    CHECK_NEAR(d.loadCellCountsPerN, 0.0, 1e-6);
    CHECK(!Settings::validate(d));

    // pressure levels stay below the hard limit
    d = Settings::defaults();
    d.hardLimitN = 40.0f;
    CHECK(Settings::validate(d));
    CHECK_NEAR(d.pressureLevelN[0], 20.0, 1e-6);
    CHECK_NEAR(d.pressureLevelN[1], 35.0, 1e-6);
    CHECK_NEAR(d.pressureLevelN[2], 40.0 - cfg::PRESSURE_HARD_GAP_N, 1e-6);
    CHECK(!Settings::validate(d));
  }
  {  // v4 image byte by byte as 0.2.0 (ARM GCC) wrote it: catches a layout mismatch of SettingsDataV4
    sim::eepromErase();
    uint8_t img[76];
    memset(img, 0, sizeof img);
    auto put32 = [&](size_t off, uint32_t v) {
      for (int i = 0; i < 4; i++) img[off + i] = static_cast<uint8_t>(v >> (8 * i));
    };
    auto put16 = [&](size_t off, uint16_t v) {
      img[off] = static_cast<uint8_t>(v);
      img[off + 1] = static_cast<uint8_t>(v >> 8);
    };
    auto putF = [&](size_t off, float f) {
      uint32_t v;
      memcpy(&v, &f, 4);
      put32(off, v);
    };
    put32(0, Settings::MAGIC);
    put16(4, 4);
    put16(6, 76);
    putF(8, 6.25f);     // mlPerCm
    putF(12, 30.0f);    // syringeCapacityMl
    putF(16, 30.0f);    // defaultVolumeMl
    put16(20, 90);      // defaultDurationMin
    putF(24, 42.0f);    // occlusionLimitN
    putF(28, 3.5f);     // occlusionConfirmS
    putF(32, 6.5f);     // riseWarningN
    putF(36, 90.0f);    // hardLimitN
    putF(40, 2.5f);     // contactForceN
    put16(44, 550);     // motorCurrentMa
    img[46] = 0;        // stealthChop
    img[47] = 1;        // invertDir
    putF(48, 3.5f);     // approachFastMmS
    putF(52, 0.25f);    // approachSlowMmS
    put32(56, static_cast<uint32_t>(-98765));  // loadCellOffset
    putF(60, 4321.5f);  // loadCellCountsPerN
    img[64] = 5;        // servoClosed
    img[65] = 8;
    img[66] = 110;      // servoOpen
    img[67] = 125;
    img[68] = 1;        // soundMuted
    img[69] = 1;        // keyClick
    put32(72, Settings::checksum(img, 72));
    memcpy(sim::eepromData(), img, sizeof img);
    Settings s;
    s.begin();
    CHECK_EQ(s.source(), SettingsSource::Migrated);
    const SettingsData& d = s.data();
    CHECK_NEAR(d.mlPerCm, 6.25, 1e-6);
    CHECK_NEAR(d.capacityMl, 30.0, 1e-6);
    CHECK_NEAR(d.defaultVolumeMl, 30.0, 1e-6);
    CHECK_NEAR(d.defaultRateMlH, 20.0, 1e-4);
    CHECK_NEAR(d.pressureLevelN[1], 42.0, 1e-6);
    CHECK_NEAR(d.occlusionConfirmS, 3.5, 1e-6);
    CHECK_NEAR(d.riseWarningN, 6.5, 1e-6);
    CHECK_NEAR(d.hardLimitN, 90.0, 1e-6);
    CHECK_NEAR(d.contactForceN, 2.5, 1e-6);
    CHECK_EQ(d.motorCurrentMa, 550);
    CHECK_EQ(d.stealthChop, 0);
    CHECK_EQ(d.invertDir, 1);
    CHECK_NEAR(d.approachFastMmS, 3.5, 1e-6);
    CHECK_NEAR(d.approachSlowMmS, 0.25, 1e-6);
    CHECK_EQ(d.loadCellOffset, -98765);
    CHECK_NEAR(d.loadCellCountsPerN, 4321.5, 1e-6);
    CHECK_EQ(d.servoClosed[0], 5);
    CHECK_EQ(d.servoClosed[1], 8);
    CHECK_EQ(d.servoOpen[0], 110);
    CHECK_EQ(d.servoOpen[1], 125);
    CHECK_EQ(d.infoBeeps, 0);
    CHECK_EQ(d.keyClick, 1);
  }
  {  // v4 -> v5 migration from a crafted 0.2.0 block
    sim::eepromErase();
    SettingsDataV4 v4;
    memset(&v4, 0, sizeof v4);
    v4.magic = Settings::MAGIC;
    v4.version = 4;
    v4.size = sizeof(SettingsDataV4);
    v4.mlPerCm = 6.25f;
    v4.syringeCapacityMl = 30.0f;
    v4.defaultVolumeMl = 30.0f;
    v4.defaultDurationMin = 90;
    v4.occlusionLimitN = 42.0f;
    v4.occlusionConfirmS = 3.5f;
    v4.riseWarningN = 6.5f;
    v4.hardLimitN = 90.0f;
    v4.contactForceN = 2.5f;
    v4.motorCurrentMa = 550;
    v4.stealthChop = 0;
    v4.invertDir = 1;
    v4.approachFastMmS = 3.5f;
    v4.approachSlowMmS = 0.25f;
    v4.loadCellOffset = -98765;
    v4.loadCellCountsPerN = 4321.5f;
    v4.servoClosed[0] = 5;
    v4.servoClosed[1] = 8;
    v4.servoOpen[0] = 110;
    v4.servoOpen[1] = 125;
    v4.soundMuted = 1;
    v4.keyClick = 1;
    v4.checksum = Settings::checksum(reinterpret_cast<const uint8_t*>(&v4), offsetof(SettingsDataV4, checksum));
    memcpy(sim::eepromData(), &v4, sizeof v4);
    const uint32_t commits = sim::eepromCommits();

    Settings s;
    s.begin();
    CHECK_EQ(s.source(), SettingsSource::Migrated);
    CHECK(s.loadedFromFlash());
    CHECK_EQ(sim::eepromCommits(), commits + 1);
    const SettingsData& d = s.data();
    CHECK_EQ(d.version, Settings::VERSION);
    CHECK_EQ(d.loadCellRate80, 0);
    CHECK_NEAR(d.mlPerCm, 6.25, 1e-6);
    CHECK_NEAR(d.capacityMl, 30.0, 1e-6);
    CHECK_NEAR(d.contactForceN, 2.5, 1e-6);
    CHECK_EQ(d.pressureLevel, 1);
    CHECK_NEAR(d.pressureLevelN[1], 42.0, 1e-6);
    CHECK_NEAR(d.pressureLevelN[0], cfg::DEF_PRESSURE_LOW_N, 1e-6);
    CHECK_NEAR(d.pressureLevelN[2], cfg::DEF_PRESSURE_HIGH_N, 1e-6);
    CHECK_NEAR(d.occlusionConfirmS, 3.5, 1e-6);
    CHECK_NEAR(d.riseWarningN, 6.5, 1e-6);
    CHECK_NEAR(d.hardLimitN, 90.0, 1e-6);
    CHECK_EQ(d.motorCurrentMa, 550);
    CHECK_EQ(d.stealthChop, 0);
    CHECK_EQ(d.invertDir, 1);
    CHECK_NEAR(d.approachFastMmS, 3.5, 1e-6);
    CHECK_NEAR(d.approachSlowMmS, 0.25, 1e-6);
    CHECK_EQ(d.loadCellOffset, -98765);
    CHECK_NEAR(d.loadCellCountsPerN, 4321.5, 1e-6);
    CHECK_EQ(d.servoClosed[0], 5);
    CHECK_EQ(d.servoClosed[1], 8);
    CHECK_EQ(d.servoOpen[0], 110);
    CHECK_EQ(d.servoOpen[1], 125);
    CHECK_EQ(d.keyClick, 1);
    CHECK_EQ(d.infoBeeps, 0);  // soundMuted = 1
    CHECK_NEAR(d.defaultVolumeMl, 30.0, 1e-6);
    CHECK_NEAR(d.defaultRateMlH, 20.0, 1e-4);  // 30 ml in 90 min
    CHECK_EQ(d.emptyPosValid, 0);
    CHECK_NEAR(d.bolusMaxMl, cfg::DEF_BOLUS_MAX_ML, 1e-6);

    Settings t;  // the flash now holds v5
    t.begin();
    CHECK_EQ(t.source(), SettingsSource::Flash);
    CHECK(memcmp(&t.data(), &s.data(), sizeof(SettingsData)) == 0);
  }
  {  // v4 block with a bad checksum: defaults, the block stays untouched
    sim::eepromErase();
    SettingsDataV4 v4 = {};
    v4.magic = Settings::MAGIC;
    v4.version = 4;
    v4.size = sizeof(SettingsDataV4);
    v4.mlPerCm = 6.0f;
    v4.checksum = 1;
    memcpy(sim::eepromData(), &v4, sizeof v4);
    Settings s;
    s.begin();
    CHECK_EQ(s.source(), SettingsSource::Defaults);
    CHECK(memcmp(sim::eepromData(), &v4, sizeof v4) == 0);
  }
  {  // resets
    Settings s;
    s.begin();
    SettingsData& d = s.data();
    d.mlPerCm = 3.3f;
    d.emptyPosMm = -100.0f;
    d.emptyPosValid = 1;
    d.loadCellOffset = 77;
    d.loadCellCountsPerN = 99.0f;
    d.servoClosed[0] = 11;
    d.servoOpen[1] = 99;
    d.bolusMaxMl = 7.0f;
    d.pressureLevel = 0;
    d.keyClick = 1;
    s.resetKeepCalibration();
    CHECK_NEAR(d.mlPerCm, 3.3, 1e-6);
    CHECK_NEAR(d.emptyPosMm, -100.0, 1e-6);
    CHECK_EQ(d.emptyPosValid, 1);
    CHECK_EQ(d.loadCellOffset, 77);
    CHECK_NEAR(d.loadCellCountsPerN, 99.0, 1e-6);
    CHECK_EQ(d.servoClosed[0], 11);
    CHECK_EQ(d.servoOpen[1], 99);
    CHECK_NEAR(d.bolusMaxMl, cfg::DEF_BOLUS_MAX_ML, 1e-6);
    CHECK_EQ(d.pressureLevel, 1);
    CHECK_EQ(d.keyClick, 0);
    s.factoryReset();
    CHECK_NEAR(d.mlPerCm, cfg::DEF_ML_PER_CM, 1e-6);
    CHECK_EQ(d.emptyPosValid, 0);
    CHECK_NEAR(d.loadCellCountsPerN, 0.0, 1e-6);
  }
}

// --- Start/Stop interrupt edge guard -----------------------------------------------------------

int g_isrCalls = 0;
bool countingIsr() {
  g_isrCalls++;
  return true;
}

void testStopKeyGuard() {
  resetSim();
  Buttons b;
  b.begin(countingIsr);
  g_isrCalls = 0;
  sim::advance(500);

  // press bounce: exactly one callback
  sim::setPin(pins::START_STOP, LOW);
  sim::advance(1);
  sim::setPin(pins::START_STOP, HIGH);
  sim::advance(1);
  sim::setPin(pins::START_STOP, LOW);
  sim::advance(2);
  sim::setPin(pins::START_STOP, HIGH);
  sim::advance(1);
  sim::setPin(pins::START_STOP, LOW);
  CHECK_EQ(g_isrCalls, 1);
  sim::advance(300);

  // release bounce: none
  sim::setPin(pins::START_STOP, HIGH);
  sim::advance(1);
  sim::setPin(pins::START_STOP, LOW);
  sim::advance(1);
  sim::setPin(pins::START_STOP, HIGH);
  sim::advance(3);
  sim::setPin(pins::START_STOP, LOW);
  sim::advance(1);
  sim::setPin(pins::START_STOP, HIGH);
  CHECK_EQ(g_isrCalls, 1);

  // too soon after the release (< guard): ignored; after a quiet high phase: counts again
  sim::advance(cfg::STOP_KEY_GUARD_MS / 2);
  sim::setPin(pins::START_STOP, LOW);
  CHECK_EQ(g_isrCalls, 1);
  sim::setPin(pins::START_STOP, HIGH);
  sim::advance(cfg::STOP_KEY_GUARD_MS + 5);
  sim::keyDown(Key::StartStop);
  CHECK_EQ(g_isrCalls, 2);
  sim::advance(100);
  sim::keyUp(Key::StartStop);
  CHECK_EQ(g_isrCalls, 2);

  // takeIsrStop: once, and only for a recent stop
  CHECK(b.takeIsrStop());
  CHECK(!b.takeIsrStop());
  sim::advance(200);
  sim::keyDown(Key::StartStop);
  sim::advance(1500);
  CHECK(!b.takeIsrStop());  // stale: the Press event never came
  sim::keyUp(Key::StartStop);
  CHECK(b.isrEdges() >= 3);
}

// --- Pump state machine ------------------------------------------------------------------------

void testBoot() {
  {
    std::unique_ptr<Rig> r = makeRig();
    CHECK_EQ(r->pump.state(), PumpState::Starting);
    CHECK_EQ(simworld::world().moveStarts, 0);
    CHECK(boot(*r));
    const simworld::World& w = simworld::world();
    CHECK(w.firstMoveOpenForMs >= static_cast<int32_t>(cfg::SERVO_MOVE_MS));
    CHECK(w.lastMoveDir > 0);
    CHECK(r->motor.homed());
    CHECK_NEAR(simworld::headMm(), 0.0, 1e-9);
    CHECK_EQ(r->motor.positionSteps(), 0);
    CHECK_EQ(r->indicators.led(), Led::Green);
  }
  {  // homing timeout -> Fault, retry
    RigOptions o;
    std::unique_ptr<Rig> r = makeRig(o);
    simworld::world().driveStalled = true;
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Fault; }, cfg::HOMING_TIMEOUT_MS + 5000, 5));
    CHECK_EQ(r->pump.fault(), PumpFault::HomingTimeout);
    CHECK(!r->motor.moving());
    CHECK(strlen(r->pump.faultText()) > 0);
    CHECK_EQ(r->indicators.led(), Led::Red);
    simworld::world().driveStalled = false;
    r->pump.retry();
    CHECK_EQ(r->pump.state(), PumpState::Starting);
    CHECK(boot(*r));
  }
  {  // no 12 V at boot -> Fault, retries by itself when the supply is back
    resetSim();
    std::unique_ptr<Rig> r = makeRig();
    sim::setSupplyVolts(0.0f);
    r->step(1500);
    CHECK_EQ(r->pump.state(), PumpState::Fault);
    CHECK_EQ(r->pump.fault(), PumpFault::NoPower);
    CHECK_EQ(simworld::world().moveStarts, 0);
    sim::setSupplyVolts(12.1f);
    CHECK(boot(*r));
  }
  {  // Start/Stop during homing stops it -> Fault (retry)
    std::unique_ptr<Rig> r = makeRig();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Homing; }, 2000));
    r->step(500);
    r->pressStartStop();
    CHECK_EQ(r->pump.state(), PumpState::Fault);
    CHECK_EQ(r->pump.fault(), PumpFault::HomingStopped);
    CHECK_EQ(r->ssSwallowed, 1);
  }
}

void testLoading() {
  {  // happy path
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.flangePresent());
    CHECK(r->pump.beginLoad());
    CHECK_EQ(r->pump.state(), PumpState::Loading);
    CHECK(waitSearch(*r, 20000));
    CHECK_EQ(r->pump.loadStep(), LoadStep::Approaching);
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Gripping; }, 60000));
    const double contact = r->motor.positionMm();
    CHECK_NEAR(contact, simworld::world().plungerMm, 0.1);
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 2000));
    CHECK_EQ(r->pump.loadStep(), LoadStep::Done);
    CHECK(simworld::world().grippersClosed);
    CHECK(simworld::world().gripped);
    CHECK(r->pump.contentKnown());
    const double expected = contentFor(*r, simworld::world().plungerMm);
    CHECK_NEAR(r->pump.contentMl(), expected, 0.05);
    CHECK_NEAR(r->pump.fillFraction(), expected / 50.0, 0.01);
    CHECK(!r->pump.program().isSet());
    r->pump.finishLoad();
    CHECK(r->pump.loadStep() != LoadStep::Done);
    CHECK_EQ(r->indicators.led(), Led::Green);
  }
  {  // cancel while waiting, and stop during the search
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    CHECK(r->pump.beginLoad());
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::WaitFlange; }, 20000));
    CHECK(!r->pump.continueLoad());
    simworld::insertSyringe(-70.0, -140.0);
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Detected; }, 1000));
    r->pump.cancelLoad();  // back key while detected: cancel
    CHECK_EQ(r->pump.state(), PumpState::NoSyringe);
    CHECK(simworld::world().grippersOpen);

    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    r->step(2000);
    CHECK(r->motor.moving());
    CHECK(r->pump.motionActive());
    r->pump.cancelLoad();  // back key: stop -> Stopped
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK(!r->motor.moving());
    r->step(cfg::LOAD_SETTLE_MS * 3);  // a stopped search waits for OK, it does not restart by itself
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK(r->pump.continueLoad());
    r->step(1000);
    r->pressStartStop();  // Start/Stop: stop -> Stopped, the press does not start anything
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK_EQ(r->ssSwallowed, 1);
    CHECK(!r->motor.moving());
    CHECK(r->pump.continueLoad());
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 60000));
  }
  {  // automatic start: LOAD_SETTLE_MS with a steady flange switch, S/S holds it, removal waits again
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    CHECK(r->pump.beginLoad());
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::WaitFlange; }, 20000));
    simworld::insertSyringe(-70.0, -140.0);
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Detected; }, 1000));
    const uint32_t t0 = millis();
    r->step(cfg::LOAD_SETTLE_MS / 2);
    CHECK_EQ(r->pump.loadStep(), LoadStep::Detected);
    CHECK(!r->motor.moving());
    // The hand still touches the syringe: the switch bounces once, the wait starts again.
    simworld::world().inserted = false;
    simworld::syncPins();
    r->step(60);  // shorter than FLANGE_LOST_CONFIRM_MS: still detected
    simworld::world().inserted = true;
    simworld::syncPins();
    CHECK_EQ(r->pump.loadStep(), LoadStep::Detected);
    CHECK(r->runUntil([&] { return r->pump.loadStep() != LoadStep::Detected; }, cfg::LOAD_SETTLE_MS * 3));
    CHECK_EQ(r->pump.loadStep(), LoadStep::Approaching);
    const uint32_t bounceEnd = cfg::LOAD_SETTLE_MS / 2 + 60;  // the wait counts from here
    CHECK(millis() - t0 >= bounceEnd + cfg::LOAD_SETTLE_MS);
    CHECK(millis() - t0 <= bounceEnd + cfg::LOAD_SETTLE_MS + 20 + 3 * g_slice);
    r->pump.cancelLoad();  // stop -> Stopped
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    simworld::removeSyringe();  // taken out while stopped: wait for it again, then start by itself
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::WaitFlange; }, 1000));
    simworld::insertSyringe(-70.0, -140.0);
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Detected; }, 1000));
    r->pressStartStop();  // S/S before the start: hold, nothing moves
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK_EQ(r->ssStopped, 1);
    r->step(cfg::LOAD_SETTLE_MS * 3);
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK(!r->motor.moving());
    CHECK(r->pump.continueLoad());
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 60000));
  }
  {  // S/S while the search stands still (tare, settle): the Press stops it -> Stopped
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK_EQ(r->pump.approachPhase(), PlungerApproach::Phase::Taring);
    r->pressStartStop();
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK_EQ(r->ssSwallowed, 0);
    CHECK_EQ(r->ssStopped, 1);
    r->step(1000);
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK(!r->motor.moving());
    CHECK(!r->loadCell.taring());

    CHECK(r->pump.continueLoad());
    CHECK(r->runUntil([&] { return r->pump.approachPhase() == PlungerApproach::Phase::Settle; }, 60000, 1));
    r->pressStartStop();
    CHECK_EQ(r->pump.loadStep(), LoadStep::Stopped);
    CHECK_EQ(r->ssStopped, 2);
    r->step(1000);
    CHECK(!r->motor.moving());
    CHECK_EQ(r->pump.state(), PumpState::Loading);
  }
  {  // a real loop is slower (10-30 ms per pass): contact is still exact
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r, -70.0, 25));
    CHECK_NEAR(r->motor.positionMm(), simworld::world().plungerMm, 0.1);
    CHECK(simworld::world().gripped);
  }
  {  // wrong calibration sign: the force reads negative while pushing -> sensor error, plunger stays
    RigOptions o;
    o.tweak = [](SettingsData& s) { s.loadCellCountsPerN = -s.loadCellCountsPerN; };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 60000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::SensorError);
    CHECK_NEAR(simworld::world().plungerMm, -70.0, searchPushMm());
    CHECK(!r->motor.moving());
  }
  {  // drag in the force path (first board 2026-10-31: -0.6 N moving left, +0.6 N right, noise +-0.3 N)
     // with a contact force of 1 N: no sensor error, the contact still exact
    RigOptions o;
    o.tweak = [](SettingsData& s) { s.contactForceN = 1.0f; };
    std::unique_ptr<Rig> r = makeRig(o);
    simworld::world().dragN = 0.8;
    simworld::world().noiseCounts = 1200;  // 4000 counts/N
    for (const double plunger : {-70.0, -20.0, -3.0}) {  // -3: the contact before the moving tare
      CHECK(loadSyringe(*r, plunger));
      CHECK_EQ(r->pump.state(), PumpState::Ready);
      CHECK_NEAR(r->motor.positionMm(), simworld::world().plungerMm, 0.1);
      CHECK_NEAR(simworld::world().plungerMm, plunger, 0.1);
      CHECK(simworld::world().gripped);
      CHECK(r->pump.beginUnload());
      CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
      simworld::removeSyringe();
      CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 70000));
    }
  }
  {  // no plunger within the search range
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simworld::insertSyringe(-160.0, -170.0);  // beyond the calibrated empty position (-140) - margin
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 90000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::NoPlunger);
    CHECK_NEAR(r->motor.positionMm(), -140.0 - cfg::SEARCH_MARGIN_MM, 0.001);
    CHECK(strlen(r->pump.loadFailText()) > 0);
    r->pump.retryLoad();
    CHECK_EQ(r->pump.loadStep(), LoadStep::Retracting);
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Detected; }, 90000));
    CHECK_NEAR(r->motor.positionMm(), 0.0, 1e-6);
    r->pump.cancelLoad();
    CHECK_EQ(r->pump.state(), PumpState::NoSyringe);
  }
  {  // flange lost during the search
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    r->step(1500);
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, cfg::FLANGE_LOST_CONFIRM_MS + 100));
    CHECK_EQ(r->pump.loadFail(), LoadFail::SyringeLeft);
    CHECK(!r->motor.moving());
    r->pump.cancelLoad();
    CHECK_EQ(r->pump.state(), PumpState::NoSyringe);
  }
}

void testInfusionAccuracy() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 1.0f, 60.0f);
  CHECK_EQ(r->pump.program().timeS(), 60);
  CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
  const float content0 = r->pump.contentMl();
  const double plunger0 = simworld::world().plungerMm;
  CHECK(r->pump.start());
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK(r->pump.hasVolumeLimit());
  const uint32_t t0 = sim::now();
  r->step(1000);
  CHECK_EQ(r->indicators.led(), Led::GreenBlink);
  CHECK_NEAR(r->pump.secondsLeft(), 59.0, 1.0);
  CHECK(r->runUntil([&] { return r->pump.state() != PumpState::Running; }, 70000));
  const double elapsed = (sim::now() - t0) / 1000.0;
  CHECK_NEAR(elapsed, 60.0, 0.6);
  CHECK_EQ(r->pump.state(), PumpState::Ready);
  CHECK_NEAR(r->pump.deliveredMl(), 1.0, 0.01);
  CHECK_NEAR(r->pump.contentMl(), content0 - 1.0, 0.01);
  CHECK_NEAR((plunger0 - simworld::world().plungerMm) * mlPerMm(*r), 1.0, 0.05);  // the world moved too
  CHECK_NEAR(r->pump.runningSeconds(), 60.0, 1.0);
  CHECK(r->pump.justCompleted());
  CHECK_EQ(r->alarms.current(), AlarmId::Complete);
  CHECK_NEAR(r->alarms.value(AlarmId::Complete), 1.0, 0.01);
  CHECK(!r->pump.program().isSet());  // the program ended
  r->step(20);
  CHECK_EQ(r->indicators.alarmTone(), AlarmTone::CompleteJingle);
  r->alarms.acknowledge();
  r->pump.clearCompleted();
  CHECK(!r->alarms.pending());
  CHECK_EQ(r->pump.checkStart(), StartCheck::NoProgram);
}

void testPauseResumeStopKey() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 0.5f, 60.0f);
  r->pressStartStop();  // nothing moves: the Press event starts the infusion
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK_EQ(r->ssSwallowed, 0);
  r->step(10000);
  r->pressStartStop();  // interrupt stop -> Paused, the Press event is swallowed
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK_EQ(r->motor.lastStop(), StopReason::StopKey);
  CHECK_EQ(r->ssSwallowed, 1);
  CHECK(!r->motor.moving());
  CHECK_EQ(r->indicators.led(), Led::Amber);
  const float d = r->pump.deliveredMl();
  CHECK_NEAR(d, 10.2 / 60.0, 0.01);
  r->step(3000);
  CHECK_NEAR(r->pump.deliveredMl(), d, 1e-6);
  r->pressStartStop();  // continue
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 40000));
  CHECK_NEAR(r->pump.deliveredMl(), 0.5, 0.01);
  CHECK_EQ(r->alarms.current(), AlarmId::Complete);

  // pause()/resume() and the SYR path
  r->alarms.acknowledge();
  setProgram(*r, 2.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(2000);
  r->pump.pause();
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(r->pump.resume());
  r->step(1000);
  CHECK(r->pump.motionActive());
  r->pump.stopMotion();
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(!r->motor.moving());
  r->pump.endInfusion();
  CHECK_EQ(r->pump.state(), PumpState::Ready);
  CHECK(!r->pump.justCompleted());
  CHECK(!r->alarms.pending());
}

void testPausedTooLong() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(1000);
  r->pump.pause();
  r->step(cfg::PAUSE_REMINDER_MS - 1000, 5);
  CHECK(!r->alarms.active(AlarmId::PausedTooLong));
  r->step(2000, 5);
  CHECK(r->alarms.active(AlarmId::PausedTooLong));
  CHECK_EQ(r->alarms.currentLevel(), AlarmLevel::Medium);
  CHECK_EQ(r->indicators.alarmTone(), AlarmTone::Medium);
  CHECK_EQ(r->indicators.led(), Led::AmberBlink);
  r->alarms.acknowledge();
  CHECK(!r->alarms.pending());
  r->step(cfg::PAUSE_REMINDER_MS + 100, 5);  // repeats every 2 min
  CHECK(r->alarms.active(AlarmId::PausedTooLong));
  CHECK(r->pump.resume());
  CHECK(!r->alarms.active(AlarmId::PausedTooLong));
}

void testOcclusion() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 10.0f, 120.0f);
  CHECK(r->pump.start());
  r->step(8000);
  CHECK_EQ(r->pump.pressureState(), OcclusionState::Normal);
  CHECK(r->pump.forceN() > 3.0f && r->pump.forceN() < 10.0f);  // plunger friction
  simworld::world().blocked = true;
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::Occlusion); }, 60000));
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(r->pump.forceN() >= r->pump.pressureLimitN() * 0.9f);
  const int32_t posAlarm = r->motor.positionSteps();
  const float deliveredAlarm = r->pump.deliveredMl();
  CHECK(r->pump.reliefActive());
  CHECK(r->pump.motionActive());
  // S4: resume must stay blocked while occlusion pressure relief is running.
  CHECK_EQ(r->pump.checkStart(), StartCheck::NotReady);
  CHECK(!r->pump.resume());
  CHECK(r->runUntil([&] { return !r->pump.reliefActive(); }, 5000));
  const float retract = (r->motor.positionSteps() - posAlarm) / cfg::STEPS_PER_MM;
  CHECK(retract > 0.05f && retract <= cfg::RELIEF_MAX_MM + 0.001f);
  CHECK(r->pump.deliveredMl() < deliveredAlarm);  // net: relief counts back
  r->step(500);
  CHECK(simworld::forceN() < r->pump.pressureLimitN() * 0.5);  // pressure released
  CHECK_EQ(r->indicators.led(), Led::RedBlink);
  CHECK_EQ(r->indicators.alarmTone(), AlarmTone::High);
  CHECK(!r->pump.bolusStart());  // no bolus into a blocked line before the alarm is acknowledged
  r->alarms.acknowledge();
  simworld::world().blocked = false;
  CHECK(r->pump.resume());
  r->step(5000);
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK(!r->alarms.pending());

  // the hard force limit also ends in an occlusion stop with relief, and the safety rule does not
  // stop the relief although the force is still above the hard limit
  simworld::world().extraForceN = 90.0;
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 2000));
  CHECK(r->alarms.active(AlarmId::Occlusion));
  CHECK(r->pump.reliefActive());
  const int32_t posHard = r->motor.positionSteps();
  float reliefMaxN = 0.0f;  // the smoothed force the old rule (|F| > hard limit) would have stopped at
  CHECK(r->runUntil([&] {
    if (r->loadCell.forceN() > reliefMaxN) reliefMaxN = r->loadCell.forceN();
    return !r->pump.reliefActive();
  }, 5000));
  CHECK(reliefMaxN > r->settings.data().hardLimitN);
  CHECK(r->motor.lastStop() != StopReason::ForceLimit);
  const float retractHard = (r->motor.positionSteps() - posHard) / cfg::STEPS_PER_MM;
  CHECK(retractHard > 0.05f && retractHard <= cfg::RELIEF_MAX_MM + 0.001f);
  CHECK(r->loadCell.forceFastN() <= r->settings.data().contactForceN);
  simworld::world().extraForceN = 0.0;
}

void testFlangeLost() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(2000);
  simworld::world().inserted = false;  // the barrel left its slot (plunger still gripped)
  simworld::syncPins();
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, cfg::FLANGE_LOST_CONFIRM_MS + 100));
  CHECK(r->alarms.active(AlarmId::SyringeOut));
  CHECK(!r->motor.moving());
  CHECK_EQ(r->pump.checkStart(), StartCheck::SyringeOut);
  CHECK(!r->pump.resume());
  r->alarms.acknowledge();
  r->step(1000);
  CHECK(!r->alarms.pending());  // raised once per loss
  simworld::world().inserted = true;
  simworld::syncPins();
  r->step(passes(cfg::FLANGE_LOST_CONFIRM_MS + 50));
  CHECK(r->pump.resume());
  CHECK_EQ(r->pump.state(), PumpState::Running);

  // also while paused
  r->pump.pause();
  simworld::world().inserted = false;
  simworld::syncPins();
  r->step(passes(cfg::FLANGE_LOST_CONFIRM_MS + 50));
  CHECK(r->alarms.active(AlarmId::SyringeOut));
}

void testSensorOffline() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(2000);
  simworld::world().sensorOffline = true;
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, cfg::LOAD_CELL_OFFLINE_MS + 100));
  CHECK(r->alarms.active(AlarmId::SensorFault));
  CHECK_EQ(r->pump.checkStart(), StartCheck::SensorOffline);
  CHECK_EQ(r->pump.pressureState(), OcclusionState::SensorFault);
  CHECK(!r->pump.resume());
  simworld::world().sensorOffline = false;
  r->step(100);
  CHECK(r->pump.resume());
}

void testWholeSyringe() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r, -136.0));
  const float content = r->pump.contentMl();
  CHECK_NEAR(content, contentFor(*r, -136.0), 0.02 + searchPushMm() * mlPerMm(*r));
  CHECK(!r->pump.program().setVolume(0.0f, content));
  CHECK(r->pump.program().wholeSyringe());
  r->pump.program().setRate(600.0f, content);
  CHECK(r->pump.start());
  CHECK(!r->pump.hasVolumeLimit());
  r->step(1000);
  CHECK_NEAR(r->pump.volumeLeftMl(), r->pump.contentMl(), 0.01);
  CHECK(r->runUntil([&] { return r->pump.state() != PumpState::Running; }, 60000));
  CHECK_EQ(r->pump.state(), PumpState::Ready);
  CHECK(r->alarms.active(AlarmId::SyringeEmpty));
  CHECK(!r->pump.justCompleted());
  CHECK_NEAR(r->motor.positionMm(), -140.0 + cfg::EMPTY_MARGIN_MM, 1e-3);
  CHECK_NEAR(r->pump.deliveredMl(), content, 0.01);
  CHECK_NEAR(r->pump.contentMl(), 0.0, 1e-6);
  CHECK(simworld::world().plungerMm > simworld::world().emptyMm);  // never pushed to the bottom
}

// The largest volume the program allows (= the content) completes normally, not as "empty".
void testVolumeEqualsContent() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r, -134.0));
  const float content = r->pump.contentMl();
  CHECK(!r->pump.program().setVolume(content, content));
  CHECK(r->pump.program().setVolume(content + 1.0f, content));  // clamped to the content
  CHECK_NEAR(r->pump.program().volumeMl(), content, 1e-6);
  r->pump.program().setRate(900.0f, content);
  CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
  CHECK(r->pump.start());
  CHECK(r->pump.hasVolumeLimit());
  CHECK(r->runUntil([&] { return r->pump.state() != PumpState::Running; }, 60000));
  CHECK_EQ(r->pump.state(), PumpState::Ready);
  CHECK(r->alarms.active(AlarmId::Complete));
  CHECK(!r->alarms.active(AlarmId::SyringeEmpty));
  CHECK(r->pump.justCompleted());
  CHECK_NEAR(r->pump.deliveredMl(), content, 0.01);
  CHECK(simworld::world().plungerMm > simworld::world().emptyMm);
}

// "Hinweis mit Ton" (decided by the user 2026-10-28): the notice "Infusion fast beendet" without a tone
// when switched off; every other alarm keeps its tone. An unknown value of the setting = with tone.
// The 16-tooth motor pulley (2026-10-29): 0.8 mm per revolution. An empty position stored in mm by an
// older firmware (1 mm per revolution) is converted once, so the head stops at the same place.
// Driver mode by speed (decided by the user 2026-10-29): StealthChop up to "Leise bis" (default 3 mm/s),
// SpreadCycle above (TPWMTHRS); "Leiser Modus" off = SpreadCycle always; older settings get the default.
void testStealthThreshold() {
  Motor m;
  CHECK_NEAR(m.stealthMaxMmS(), 3.0, 1e-6);
  CHECK_EQ(m.tpwmthrs(), 63u);  // 12 MHz / (3 mm/s * 16000 * 4) = 62.5
  m.setStealthMaxMmS(4.0f);
  CHECK_EQ(m.tpwmthrs(), 47u);
  m.setStealthMaxMmS(5.0f);
  CHECK_EQ(m.tpwmthrs(), 38u);  // 37.5 rounded
  m.setStealthMaxMmS(0.2f);     // clamped
  CHECK_NEAR(m.stealthMaxMmS(), cfg::STEALTH_MAX_MIN_MM_S, 1e-6);
  m.setStealthMaxMmS(4.0f);
  m.setStealthChop(false);
  CHECK(m.driver().spreadCycle);
  CHECK_EQ(m.driver().tpwmthrs, 0u);
  m.setStealthChop(true);
  CHECK(!m.driver().spreadCycle);
  CHECK_EQ(m.driver().tpwmthrs, 47u);
  SettingsData d = Settings::defaults();
  CHECK_EQ(d.stealthMaxX10, 30);
  d.stealthMaxX10 = 0;  // an older block
  CHECK(Settings::validate(d));
  CHECK_EQ(d.stealthMaxX10, 30);
  d.stealthMaxX10 = 250;
  CHECK(Settings::validate(d));
  CHECK_EQ(d.stealthMaxX10, 100);
  CHECK_NEAR(cfg::APPROACH_FAST_MAX_MM_S, cfg::MOTOR_MAX_SPEED_MM_S, 1e-6);  // 5 mm/s since 2026-10-29
  CHECK_NEAR(cfg::APPROACH_SLOW_MAX_MM_S, cfg::MOTOR_MAX_SPEED_MM_S, 1e-6);
  // On the simulated driver: the mode follows the speed (DRV_STATUS.stealth, shown in the motor test).
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  const auto stealthAt = [&](float mmS) {
    r->motor.jog(-mmS);
    r->step(600);
    const bool s = (r->motor.driverStatus() & Motor::DRV_STEALTH) != 0;
    r->motor.stopNow(StopReason::User);
    r->step(100);
    return s;
  };
  CHECK(stealthAt(2.0f));
  CHECK(!stealthAt(6.0f));
  r->motor.setStealthMaxMmS(8.0f);
  CHECK(stealthAt(6.0f));
  r->motor.setStealthChop(false);
  CHECK(!stealthAt(2.0f));
}

void testDriveRatio() {
  CHECK_NEAR(cfg::MM_PER_MOTOR_REV, 0.8, 1e-6);
  CHECK_NEAR(cfg::STEPS_PER_MM, 16000.0, 1e-3);
  CHECK_NEAR(cfg::MOTOR_MAX_SPEED_MM_S, 5.0, 1e-4);  // 7 mm/s starved the main loop (2026-10-29)
  SettingsData d = Settings::defaults();
  CHECK_EQ(d.mmPerRevX100, 80);
  CHECK(!Settings::validate(d));
  d.emptyPosMm = -100.0f;  // calibrated with 1 mm per revolution
  d.emptyPosValid = 1;
  d.mmPerRevX100 = 0;
  CHECK(Settings::validate(d));
  CHECK_NEAR(d.emptyPosMm, -80.0, 1e-4);
  CHECK_EQ(d.mmPerRevX100, 80);
  CHECK(!Settings::validate(d));  // once
  CHECK_NEAR(d.emptyPosMm, -80.0, 1e-4);
  d.mmPerRevX100 = 100;  // a 20-tooth pulley stored it
  d.emptyPosMm = -50.0f;
  CHECK(Settings::validate(d));
  CHECK_NEAR(d.emptyPosMm, -40.0, 1e-4);
  d.mmPerRevX100 = 0;  // not calibrated: nothing to convert
  d.emptyPosValid = 0;
  d.emptyPosMm = 0.0f;
  CHECK(Settings::validate(d));
  CHECK_NEAR(d.emptyPosMm, 0.0, 1e-6);
}

void testNearEndTone() {
  resetSim();
  Indicators ind;
  ind.begin();
  Alarms a;
  CHECK(a.nearEndTone());
  a.raise(AlarmId::NearEnd, 3.0f);
  a.update(ind);
  CHECK(ind.alarmTone() == AlarmTone::Medium);
  a.setNearEndTone(false);
  a.update(ind);
  CHECK(ind.alarmTone() == AlarmTone::Off);
  CHECK(a.pending() && a.current() == AlarmId::NearEnd);  // still shown
  a.raise(AlarmId::Occlusion);
  a.update(ind);
  CHECK(ind.alarmTone() == AlarmTone::High);
  a.acknowledge();
  a.update(ind);
  CHECK(ind.alarmTone() == AlarmTone::Off);
  a.setNearEndTone(true);
  a.update(ind);
  CHECK(ind.alarmTone() == AlarmTone::Medium);
  SettingsData d = Settings::defaults();
  d.nearEndSilent = 9;
  CHECK(Settings::validate(d));
  CHECK_EQ(d.nearEndSilent, 0);
}

void testNearEnd() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 4.0f, 60.0f);  // 4 min, pre-alarm 3 min before the end
  CHECK(r->pump.start());
  const uint32_t t0 = sim::now();
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::NearEnd); }, 90000, 5));
  CHECK_NEAR((sim::now() - t0) / 1000.0, 60.0, 1.0);
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK_NEAR(r->alarms.value(AlarmId::NearEnd), 3.0, 1e-6);
  CHECK_EQ(r->alarms.currentLevel(), AlarmLevel::Medium);
  r->alarms.acknowledge();
  CHECK(r->pump.changeRate(20.0f));  // 3 ml left = 9 min: far from the end again, re-armed
  r->step(1000);
  CHECK(!r->alarms.pending());
  const uint32_t t1 = sim::now();
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::NearEnd); }, 400000, 5));
  CHECK_NEAR((sim::now() - t1) / 1000.0, 359.0, 2.0);  // 1 ml left after 2 ml at 20 ml/h
  CHECK_NEAR(r->alarms.value(AlarmId::NearEnd), 3.0, 1e-6);
  CHECK_EQ(r->pump.state(), PumpState::Running);
  r->alarms.acknowledge();
  r->pump.endInfusion();

  // a program shorter than the pre-alarm time gets none
  setProgram(*r, 1.0f, 60.0f);
  CHECK(r->pump.start());
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 70000, 5));
  CHECK(!r->alarms.active(AlarmId::NearEnd));

  // switched off (Settings "Hinweis vor Ende"): no alarm, the time stays stored
  r->settings.data().nearEndOn = 0;
  CHECK(!r->pump.nearEndEnabled());
  setProgram(*r, 4.0f, 60.0f);
  CHECK(r->pump.start());
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 300000, 5));
  CHECK(r->pump.justCompleted());
  CHECK(!r->alarms.active(AlarmId::NearEnd));
  CHECK_EQ(r->settings.data().nearEndMin, 3);
  r->alarms.clearAll();

  // switched off while the alarm is pending: it goes away; on again later: re-armed
  r->settings.data().nearEndOn = 1;
  CHECK(r->pump.nearEndEnabled());
  setProgram(*r, 4.0f, 60.0f);
  CHECK(r->pump.start());
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::NearEnd); }, 90000, 5));
  r->settings.data().nearEndOn = 0;
  r->step(100);
  CHECK(!r->alarms.active(AlarmId::NearEnd));
  CHECK_EQ(r->pump.state(), PumpState::Running);
  r->pump.endInfusion();
  r->settings.data().nearEndOn = 1;
}

void testBolus() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  CHECK(!r->pump.bolusStart());  // not infusing
  setProgram(*r, 10.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(2000);
  const float d0 = r->pump.deliveredMl();
  CHECK(r->pump.bolusStart());
  CHECK(r->pump.bolusActive());
  r->step(1000);
  r->pump.bolusStop();
  CHECK(!r->pump.bolusActive());
  CHECK_NEAR(r->pump.bolusGivenMl(), 600.0 / 3600.0, 0.005);
  r->step(500);
  CHECK(r->motor.moving());
  CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 60.0f), 1e-4);  // back to the rate

  // cap: held longer than bolusMaxMl needs
  CHECK(r->pump.bolusStart());
  r->step(10000);
  CHECK(!r->pump.bolusActive());
  CHECK_NEAR(r->pump.bolusGivenMl(), cfg::DEF_BOLUS_MAX_ML, 0.002);
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK(r->motor.moving());
  CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 60.0f), 1e-4);
  r->pump.bolusStop();  // released late: nothing happens
  CHECK_NEAR(r->pump.bolusTotalMl(), 600.0 / 3600.0 + cfg::DEF_BOLUS_MAX_ML, 0.006);
  CHECK(r->pump.deliveredMl() > d0 + r->pump.bolusTotalMl());  // counted as delivered

  // while paused: back to Paused
  r->pump.pause();
  const float dp = r->pump.deliveredMl();
  CHECK(r->pump.bolusStart());
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  r->step(2000);
  r->pump.bolusStop();
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(!r->motor.moving());
  CHECK_NEAR(r->pump.deliveredMl() - dp, 2.0 * 600.0 / 3600.0, 0.006);
  CHECK_NEAR(r->pump.bolusTotalMl(), 2.0 * 600.0 / 3600.0 + 600.0 / 3600.0 + cfg::DEF_BOLUS_MAX_ML, 0.01);

  // Start/Stop during a bolus while running -> Paused
  CHECK(r->pump.resume());
  CHECK(r->pump.bolusStart());
  r->step(500);
  r->pressStartStop();
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(!r->pump.bolusActive());
}

// Bolus mode "Menge und Zeit" (2026-11-28): amount and rate, runs on its own, the infusion goes on.
// The preselected volume is the detected content (2026-11-28): a program set for the previous syringe does
// not survive unloading, and a default at or above the content is the whole syringe.
void testProgramVolumeOnLoad() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK_NEAR(r->settings.data().defaultVolumeMl, 0.0, 1e-6);  // default: whole syringe
  CHECK(loadSyringe(*r));
  CHECK(r->pump.program().wholeSyringe());
  CHECK_NEAR(r->pump.program().effectiveVolume(r->pump.contentMl()), r->pump.contentMl(), 1e-4);
  const float c1 = r->pump.contentMl();
  setProgram(*r, c1 - 0.3f, 60.0f);  // set by the user for this syringe
  CHECK(r->pump.program().isSet());
  CHECK(r->pump.beginUnload());
  CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
  simworld::removeSyringe();
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 20000));
  CHECK(loadSyringe(*r, -60.0));  // another syringe, a different content
  const float c2 = r->pump.contentMl();
  CHECK(fabsf(c2 - c1) > 0.5f);
  CHECK(!r->pump.program().isSet());
  CHECK(r->pump.program().wholeSyringe());
  CHECK_NEAR(r->pump.program().effectiveVolume(c2), c2, 1e-4);

  // A fixed default above the content is the whole syringe; below it stays a number.
  Program& prog = r->pump.program();
  prog.reset(r->settings.data().capacityMl, 60.0f, c2);
  CHECK(prog.wholeSyringe());
  prog.reset(5.0f, 60.0f, c2);
  CHECK(!prog.wholeSyringe());
  CHECK_NEAR(prog.volumeMl(), 5.0, 1e-6);
  prog.reset(0.0f, 60.0f, -1.0f);  // content unknown: a number
  CHECK_NEAR(prog.volumeMl(), cfg::PROGRAM_VOLUME_UNKNOWN_ML, 1e-6);
}

// A stiff spot of the guide (2026-11-28): the moving tare takes its drag as zero, after the spot the drag
// drops and reads as a push (false contact in the fast phase). The slow touch finds nothing within
// APPROACH_FALSE_CONTACT_MM and the search goes on fast; the contact is still exact. Every phase change
// is kept for the diagnostic log.
void testApproachFalseContact() {
  RigOptions o;
  o.tweak = [](SettingsData& s) { s.contactForceN = 0.8f; };
  std::unique_ptr<Rig> r = makeRig(o);
  simworld::World& w = simworld::world();
  w.dragN = 0.5;
  w.dragBuildMm = 0.5;
  w.dragSpotFromMm = -8.0;  // the moving tare (2 mm after the start) lands in the spot
  w.dragSpotToMm = -0.5;
  w.dragSpotN = 0.95;  // the moving tare takes it (within APPROACH_RETARE_MAX_N)
  CHECK(boot(*r));
  simworld::insertSyringe(-70.0, -140.0);
  r->step(400);
  const uint32_t seq0 = r->pump.approach().eventSeq();
  CHECK(r->pump.beginLoad());
  uint32_t seen = seq0;
  int backOffs = 0, slowStarts = 0;
  float firstBackOffMm = 0.0f;
  uint32_t t = 0;
  while (r->pump.state() == PumpState::Loading && r->pump.loadStep() != LoadStep::Failed && t < 120000) {
    r->step(5);
    t += 5;
    const PlungerApproach& a = r->pump.approach();
    if (a.eventSeq() != seen) {
      seen = a.eventSeq();
      const PlungerApproach::Event& e = a.lastEvent();
      if (e.phase == PlungerApproach::Phase::BackOff && backOffs++ == 0) firstBackOffMm = e.posMm;
      if (e.phase == PlungerApproach::Phase::Slow) slowStarts++;
    }
  }
  CHECK_EQ(r->pump.state(), PumpState::Ready);
  CHECK(r->pump.approach().falseContacts() >= 1);
  CHECK(firstBackOffMm > -10.0f);       // the false contact far before the plunger
  CHECK(backOffs >= 2 && slowStarts >= 2);
  CHECK_NEAR(r->motor.positionMm(), w.plungerMm, 0.1);
  CHECK_NEAR(w.plungerMm, -70.0, 0.1);
  CHECK(t < 60000);                      // fast again: well below the 230 s of a slow crawl over 68 mm
  CHECK(r->pump.approach().lastEvent().phase == PlungerApproach::Phase::Done);
  CHECK(r->pump.approach().lastEvent().result == PlungerApproach::Result::Contact);
}

std::unique_ptr<Rig> powerRig(double socPct, bool adapter, const std::function<void()>& more);

// Load test (2026-11-28): drains the battery, stress test of motor, driver, switches and arms.
void testStressTest() {
  const auto runTest = [](Rig& r, StressTest& t, uint32_t ms) {
    const uint32_t end = sim::now() + ms;
    while (static_cast<int32_t>(sim::now() - end) < 0 && t.active()) {
      r.step(10);
      t.update(millis());
    }
  };
  {  // quiet, then loud, then stopped; on the battery
    std::unique_ptr<Rig> r = powerRig(90.0, false, nullptr);
    simworld::World& w = simworld::world();
    w.leftLimitMm = -90.0;
    CHECK(boot(*r));
    StressTest t(r->devices, r->pump, r->settings);
    const SettingsData& s = r->settings.data();
    CHECK(t.start(StressTest::Variant::Quiet, millis()));
    CHECK(t.active());
    CHECK(r->motor.stealthChop());
    CHECK_NEAR(t.speedMmS(), r->motor.stealthMaxMmS() * cfg::STRESS_QUIET_SHARE, 1e-4);
    runTest(*r, t, 60000);
    CHECK(t.travelKnown());
    CHECK_NEAR(t.leftSwitchMm(), -90.0, 0.1);
    CHECK_EQ(t.phase(), StressTest::Phase::Shuttle);
    // never at a switch while shuttling, never past the turning points
    double lo = 0.0, hi = -200.0;
    for (int i = 0; i < 100000 / 10; i++) {
      r->step(10);
      t.update(millis());
      const double h = simworld::headMm();
      if (t.phase() == StressTest::Phase::Shuttle) {
        lo = h < lo ? h : lo;
        hi = h > hi ? h : hi;
      }
    }
    CHECK(lo > -90.0 + cfg::STRESS_GUARD_MM && hi < -cfg::STRESS_GUARD_MM);
    CHECK(lo < -90.0 + cfg::STRESS_END_MARGIN_MM + 1.0 && hi > -cfg::STRESS_END_MARGIN_MM - 1.0);
    // up to the first step check (10 cycles)
    runTest(*r, t, 900000);  // not ended: runs on
    CHECK(t.active());
    CHECK(t.stats().cycles >= cfg::STRESS_CHECK_EVERY);
    CHECK(t.stats().checks >= 1);
    CHECK(std::abs(t.stats().lastLossMm) < 0.05f);
    CHECK(t.stats().mah > 1.0f);
    CHECK(t.stats().minV > 10.0f);
    CHECK(t.stats().travelMm > 10.0f * 2.0f * 80.0f);
    // loud: SpreadCycle at the cap, the arms close and open at the right turn
    t.setVariant(StressTest::Variant::Loud);
    CHECK(!r->motor.stealthChop());
    CHECK_NEAR(t.speedMmS(), cfg::MOTOR_MAX_SPEED_MM_S, 1e-4);
    bool closedSeen = false;
    for (int i = 0; i < 120000 / 10; i++) {
      r->step(10);
      t.update(millis());
      if (r->grippers.angle(0) == s.servoClosed[0]) {
        closedSeen = true;
        CHECK(!r->motor.moving());  // never moving with closed arms
      }
    }
    CHECK(closedSeen);
    CHECK(t.stats().armCycles >= 2);
    t.stop();
    CHECK_EQ(t.phase(), StressTest::Phase::Stopped);
    r->step(200);
    CHECK(!r->motor.moving());
    CHECK_EQ(r->motor.stealthChop(), s.stealthChop != 0);
    for (uint8_t i = 0; i < 2; i++) CHECK_EQ(r->grippers.angle(i), s.servoOpen[i]);
    // a switch inside the travel (lost steps): stops with a fault
    CHECK(t.start(StressTest::Variant::Loud, millis()));
    w.leftLimitMm = -60.0;
    runTest(*r, t, 120000);
    CHECK_EQ(t.phase(), StressTest::Phase::Failed);
    CHECK(t.fail() == StressTest::Fail::SwitchEarly);
    CHECK(!r->motor.moving());
    w.leftLimitMm = -90.0;
    // S/S stops it like the user
    CHECK(t.start(StressTest::Variant::Quiet, millis()));
    r->step(3000);
    t.update(millis());
    CHECK(r->motor.moving());
    r->motor.emergencyStop(StopReason::StopKey);
    runTest(*r, t, 1000);
    CHECK_EQ(t.phase(), StressTest::Phase::Stopped);
  }
  {  // refused with a syringe
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    StressTest t(r->devices, r->pump, r->settings);
    CHECK(!t.start(StressTest::Variant::Loud, millis()));
    CHECK(t.fail() == StressTest::Fail::Syringe);
    CHECK(!t.active());
  }
  {  // until the battery is empty: halt, the "empty" anchor
    std::unique_ptr<Rig> r = powerRig(4.0, false, nullptr);
    simworld::world().leftLimitMm = -90.0;
    simpower::power().baseLoadW = 12.0;
    CHECK(boot(*r));
    StressTest t(r->devices, r->pump, r->settings);
    CHECK(t.start(StressTest::Variant::Loud, millis()));
    runTest(*r, t, 1800000);
    CHECK_EQ(t.phase(), StressTest::Phase::Empty);
    CHECK(!r->motor.moving());
    CHECK(r->power.level() == BatteryLevel::Empty);
    CHECK_NEAR(r->power.battery().socPct(), 0.0, 0.5);
    CHECK(t.stats().mah > 5.0f);
  }
}

// Pressure alarm "Aus" (2026-11-28): no occlusion alarm and no rise warning above every level, the gauge
// spans 0 ... force limit; only the force limit stops.
void testPressureOff() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  SettingsData& d = r->settings.data();
  d.pressureLevel = static_cast<uint8_t>(PressureLevel::Off);
  CHECK(!Settings::validate(d));  // a valid level
  CHECK_EQ(d.pressureLevel, 3);
  const float hard = Settings::hardLimitN(d);
  CHECK_NEAR(r->pump.pressureLimitN(), hard, 1e-4);
  setProgram(*r, 10.0f, 120.0f);
  CHECK(r->pump.start());
  r->step(8000);
  // Well above the highest level, below the force limit: the infusion goes on.
  simworld::world().extraForceN = d.pressureLevelN[2] + 0.5f * (hard - d.pressureLevelN[2]);
  r->step(static_cast<uint32_t>(d.occlusionConfirmS * 1000.0f) + 10000);
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK(!r->alarms.pending());
  CHECK(r->pump.pressureFraction() > 0.5f && r->pump.pressureFraction() < 1.0f);  // of the force limit
  // Above the force limit: the emergency stop.
  simworld::world().extraForceN = hard + 5.0f;
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 5000));
  CHECK(!r->motor.moving() || r->pump.reliefActive());  // stopped, at most the pressure relief moves back
  CHECK(r->alarms.active(AlarmId::Occlusion));
  simworld::world().extraForceN = 0.0f;
  // An unknown level still falls back to the default.
  d.pressureLevel = 9;
  CHECK(Settings::validate(d));
  CHECK_EQ(d.pressureLevel, cfg::DEF_PRESSURE_LEVEL);
}

void testTimedBolus() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  CHECK(!r->pump.bolusStart(0.5f, 300.0f));  // not infusing
  CHECK_NEAR(r->pump.bolusAvailableMl(), 0.0, 1e-6);
  setProgram(*r, 10.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(1000);
  CHECK_NEAR(r->pump.bolusAvailableMl(), cfg::DEF_BOLUS_MAX_ML, 1e-4);  // capped by "Max. je Bolus"
  CHECK(r->pump.bolusStart(0.5f, 300.0f));  // 0.5 ml in 6 s
  CHECK(r->pump.bolusTimed());
  CHECK_NEAR(r->pump.bolusTargetMl(), 0.5, 1e-6);
  CHECK(r->pump.bolusSecondsLeft() >= 5 && r->pump.bolusSecondsLeft() <= 7);
  r->step(200);  // after the ramp
  CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 300.0f), 1e-4);
  float ml = 0.0f;
  CHECK(!r->pump.takeBolusDone(ml));
  r->step(3000);
  CHECK(r->pump.bolusTimed());
  CHECK(r->pump.bolusSecondsLeft() <= 4);
  r->step(5000);
  CHECK(!r->pump.bolusActive());
  CHECK(r->pump.takeBolusDone(ml));
  CHECK_NEAR(ml, 0.5, 0.003);
  CHECK(!r->pump.takeBolusDone(ml));  // once
  CHECK_EQ(r->pump.state(), PumpState::Running);
  CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 60.0f), 1e-4);  // back to the rate

  // More than "Max. je Bolus": the cap; a rate above the mechanical limit is clamped.
  CHECK(r->pump.bolusStart(5.0f, 1e6f));
  CHECK_NEAR(r->pump.bolusTargetMl(), cfg::DEF_BOLUS_MAX_ML, 1e-6);
  CHECK_NEAR(r->pump.bolusRunRateMlH(), syringe::maxBolusRateMlH(r->settings.data()), 1e-3);
  // Stopped early: no "done", the infusion goes on.
  r->step(500);
  r->pump.bolusStop();
  CHECK(!r->pump.bolusActive());
  CHECK(!r->pump.takeBolusDone(ml));
  CHECK_EQ(r->pump.state(), PumpState::Running);

  // While paused: back to Paused after the amount.
  r->pump.pause();
  CHECK(r->pump.bolusStart(0.2f, 600.0f));
  r->step(3000);
  CHECK(!r->pump.bolusActive());
  CHECK(r->pump.takeBolusDone(ml));
  CHECK_NEAR(ml, 0.2, 0.003);
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(!r->motor.moving());

  // S/S during a timed bolus while running -> Paused, no "done".
  CHECK(r->pump.resume());
  CHECK(r->pump.bolusStart(0.5f, 300.0f));
  r->step(500);
  r->pressStartStop();
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(!r->pump.bolusActive());
  CHECK(!r->pump.takeBolusDone(ml));

  // Settings: an unknown mode falls back to hold.
  SettingsData d = r->settings.data();
  d.bolusMode = 7;
  CHECK(Settings::validate(d));
  CHECK_EQ(d.bolusMode, 0);
}

void testPrime() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  const float content0 = r->pump.contentMl();
  CHECK(!r->pump.program().setVolume(0.0f, content0));  // whole syringe: the time follows the content
  r->pump.program().setRate(60.0f, content0);
  CHECK_NEAR(r->pump.program().timeS(), content0 * 60.0, 1.0);
  CHECK(r->pump.primeStart());
  CHECK(r->pump.primeActive());
  r->step(15000);  // held: the cap ends it (2 ml at 0.3 mm/s = 10.8 s)
  CHECK(!r->pump.primeActive());
  CHECK_NEAR(r->pump.primedMl(), cfg::PRIME_MAX_ML, 0.002);
  CHECK_NEAR(r->pump.contentMl(), content0 - cfg::PRIME_MAX_ML, 0.01);
  CHECK_NEAR(r->pump.deliveredMl(), 0.0, 1e-6);
  r->step(20);
  CHECK_NEAR(r->pump.program().timeS(), r->pump.contentMl() * 60.0, 1.0);
  CHECK(r->pump.primeStart());
  r->step(500);
  r->pump.primeStop();
  CHECK(!r->motor.moving());
  CHECK_NEAR(r->pump.primedMl(), cfg::PRIME_MAX_ML + 0.5 * cfg::PRIME_SPEED_MM_S * mlPerMm(*r), 0.03);  // ramp
  setProgram(*r, 1.0f, 60.0f);
  CHECK(r->pump.start());
  CHECK(!r->pump.primeStart());  // Ready only
  r->step(1000);
  CHECK_NEAR(r->pump.deliveredMl(), 1.0 / 60.0, 0.003);
  r->pump.endInfusion();

  // Start/Stop stops the prime
  CHECK(r->pump.primeStart());
  r->step(300);
  r->pressStartStop();
  CHECK(!r->pump.primeActive());
  CHECK_EQ(r->pump.state(), PumpState::Ready);
  CHECK_EQ(r->ssSwallowed, 1);
}

void testUnloading() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  CHECK(simworld::world().gripped);
  const uint32_t starts = simworld::world().moveStarts;
  CHECK(r->pump.beginUnload());
  CHECK_EQ(r->pump.state(), PumpState::Unloading);
  CHECK_EQ(r->pump.unloadStep(), UnloadStep::Releasing);
  r->step(20);
  CHECK(simworld::world().grippersOpen);
  CHECK(simworld::world().gripped);  // the arms need a moment
  r->step(cfg::SERVO_MOVE_MS / 2);
  CHECK(!simworld::world().gripped);
  CHECK_EQ(simworld::world().moveStarts, starts);  // nothing moves before the grippers are open
  CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
  const simworld::World& w = simworld::world();
  CHECK_EQ(w.moveStarts, starts + 1);
  CHECK(w.lastMoveDir > 0);
  CHECK(w.lastMoveOpenForMs >= static_cast<int32_t>(cfg::SERVO_MOVE_MS));
  CHECK_EQ(w.retractStartsGripped, 0);
  CHECK_NEAR(w.aspiratedMm, 0.0, 1e-9);
  r->step(3000);
  CHECK_EQ(r->pump.unloadStep(), UnloadStep::WaitRemoval);  // waits for the syringe to come out
  simworld::removeSyringe();
  r->step(cfg::UNLOAD_REMOVED_MS / 2);
  CHECK_EQ(r->pump.unloadStep(), UnloadStep::WaitRemoval);
  CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::Homing; }, cfg::UNLOAD_REMOVED_MS));
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 60000));
  CHECK(r->motor.homed());
  CHECK_NEAR(simworld::headMm(), 0.0, 1e-9);

  // unloading a paused infusion ends it
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(1000);
  r->pump.stopMotion();  // SYR during the infusion: stop first
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(r->pump.beginUnload());
  CHECK_EQ(r->pump.state(), PumpState::Unloading);
  CHECK(r->pump.deliveredMl() > 0.0f);
  CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
  CHECK_EQ(simworld::world().retractStartsGripped, 0);
  simworld::removeSyringe();
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 60000));
}

void testUnloadingMore() {
  {  // straight from Running: stop, grippers open, then retract
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(1000);
    const uint32_t starts = simworld::world().moveStarts;
    CHECK(r->pump.beginUnload());
    CHECK_EQ(r->pump.state(), PumpState::Unloading);
    CHECK(!r->motor.moving());
    r->step(cfg::SERVO_MOVE_MS / 2);
    CHECK_EQ(simworld::world().moveStarts, starts);
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    const simworld::World& w = simworld::world();
    CHECK(w.lastMoveDir > 0);
    CHECK(w.lastMoveOpenForMs >= static_cast<int32_t>(cfg::SERVO_MOVE_MS));
    CHECK_EQ(w.retractStartsGripped, 0);
    CHECK_NEAR(w.aspiratedMm, 0.0, 1e-9);
    CHECK(!r->alarms.pending());
  }
  {  // during the plunger search
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    r->step(1500);
    CHECK(r->motor.moving());
    CHECK(r->pump.beginUnload());
    CHECK_EQ(r->pump.state(), PumpState::Unloading);
    CHECK(!r->pump.motionActive() || r->pump.unloadStep() != UnloadStep::Releasing);
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    CHECK(!simworld::world().gripped);
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 60000));
    CHECK(r->motor.homed());
  }
  {  // S/S during the retract -> wait for the removal; S/S during the homing -> NoSyringe
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    CHECK(r->pump.beginUnload());
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::Retracting && r->motor.moving(); }, 5000));
    r->step(300);
    r->pressStartStop();
    CHECK_EQ(r->ssSwallowed, 1);
    CHECK_EQ(r->pump.unloadStep(), UnloadStep::WaitRemoval);
    CHECK(!r->motor.moving());
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::Homing; }, 3000));
    r->step(500);
    CHECK(r->motor.moving());
    r->pressStartStop();
    CHECK_EQ(r->ssSwallowed, 2);
    CHECK_EQ(r->pump.state(), PumpState::NoSyringe);
    CHECK(!r->motor.homed());
    CHECK(r->pump.beginLoad());  // the next load homes again
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::WaitFlange; }, 70000));
    CHECK(r->motor.homed());
  }
}

void testPowerLost() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 10.0f, 600.0f);
  CHECK(r->pump.start());
  r->step(2000);
  const simworld::World& w = simworld::world();
  const int64_t head0 = w.headSteps;
  const int32_t pos0 = r->motor.positionSteps();
  sim::setSupplyVolts(0.0f);  // the drive stops at once, the pump within the supply filter time
  CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 300));
  CHECK(r->alarms.active(AlarmId::PowerLost));
  CHECK(!r->motor.moving());
  CHECK(!w.driverConfigured);  // the TMC2209 lost its registers
  const double headMoved = static_cast<double>(w.headSteps - head0) / cfg::STEPS_PER_MM;
  const double counted = static_cast<double>(r->motor.positionSteps() - pos0) / cfg::STEPS_PER_MM;
  CHECK_NEAR(counted, headMoved, 0.03);  // the counter did not run far ahead of the head
  CHECK_EQ(r->pump.checkStart(), StartCheck::NoPower);
  CHECK(!r->pump.resume());
  CHECK(!r->pump.bolusStart());

  sim::setSupplyVolts(12.1f);
  r->step(100);
  CHECK(!r->pump.driverReady());  // not set up yet: the driver needs DRIVER_POWERUP_MS
  CHECK_EQ(r->pump.checkStart(), StartCheck::DriveFault);
  r->step(cfg::DRIVER_POWERUP_MS + 100);
  CHECK(r->pump.driverReady());  // set up again in the background
  CHECK(w.driverConfigured);
  CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
  CHECK(r->pump.resume());
  const int64_t head1 = w.headSteps;
  const int32_t pos1 = r->motor.positionSteps();
  r->step(5000);
  CHECK_EQ(w.headSteps - head1, r->motor.positionSteps() - pos1);  // the right microstepping
  r->pump.endInfusion();

  // without 12 V nothing starts: prime, loading search
  r->alarms.clearAll();
  sim::setSupplyVolts(0.0f);
  r->step(200);
  CHECK(!r->pump.primeStart());
  CHECK(!r->pump.serviceDispense(1.0f, 1.0f));
  sim::setSupplyVolts(12.1f);
  r->step(500);
  CHECK(r->pump.primeStart());
  r->pump.primeStop();
}

// The driver reports a reset without a visible supply loss (short dip), or does not answer at all.
void testDriver() {
  {
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    CHECK(r->pump.driverReady());
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(2000);
    simworld::resetDriver();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, cfg::DRIVER_CHECK_DOSING_MS + 20));
    CHECK(r->alarms.active(AlarmId::PositionLost));
    r->step(20);
    CHECK(r->pump.driverReady());  // set up again as soon as the motor stood still
    CHECK(simworld::world().driverConfigured);
    r->alarms.acknowledge();
    // The head moved 8x for up to DRIVER_CHECK_DOSING_MS: continuing needs a new load (homing).
    CHECK(r->pump.positionLost());
    CHECK_EQ(r->pump.checkStart(), StartCheck::PositionLost);
    CHECK(!r->pump.resume());
    CHECK(!r->pump.bolusStart());
    CHECK(strlen(Pump::startCheckText(StartCheck::PositionLost)) > 0);
    CHECK(r->pump.beginUnload());
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 60000));
    CHECK(!r->pump.positionLost());  // homed again
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(3000);
    CHECK(!r->alarms.pending());  // the cleared reset flag does not trip again
    CHECK_EQ(r->pump.state(), PumpState::Running);
  }
  {  // no UART answer at all: homing works (STEP/DIR), dosing motions are refused
    RigOptions o;
    o.driverConnected = false;
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    CHECK(!r->pump.driverReady());
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitLoadFailed(*r, 20000));
    CHECK_EQ(r->pump.loadStep(), LoadStep::Failed);
    CHECK_EQ(r->pump.loadFail(), LoadFail::DriveFault);
    CHECK(strlen(r->pump.loadFailText()) > 0);
    simworld::world().driverConnected = true;  // the cable is fixed: the next retry sets it up
    r->step(cfg::DRIVER_RETRY_MS + 100);
    CHECK(r->pump.driverReady());
    r->pump.retryLoad();
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 60000));
    simworld::world().driverConnected = false;  // lost again after a supply dip
    sim::setSupplyVolts(0.0f);
    r->step(200);
    sim::setSupplyVolts(12.1f);
    r->step(1000);
    r->pump.program().markSet();
    CHECK_EQ(r->pump.checkStart(), StartCheck::DriveFault);
    CHECK(!r->pump.start(true));
    CHECK(!r->pump.primeStart());
    CHECK(strlen(Pump::startCheckText(StartCheck::DriveFault)) > 0);
  }
}

void testStartRefusals() {
  {
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    CHECK_EQ(r->pump.checkStart(), StartCheck::NoSyringe);
    CHECK(!r->pump.start());
    CHECK(loadSyringe(*r));
    CHECK_EQ(r->pump.checkStart(), StartCheck::NoProgram);  // defaults not confirmed yet
    CHECK(!r->pump.start());
    r->pressStartStop();
    CHECK_EQ(r->pump.state(), PumpState::Ready);
    r->pump.program().markSet();
    CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
    sim::setSupplyVolts(0.0f);
    r->step(100);
    CHECK_EQ(r->pump.checkStart(), StartCheck::NoPower);
    CHECK(!r->pump.start());
    sim::setSupplyVolts(12.1f);
    r->step(150);  // the supply is seen (ADC smoothing about 0.1 s), the driver needs DRIVER_POWERUP_MS more
    CHECK_EQ(r->pump.checkStart(), StartCheck::DriveFault);  // driver not set up again yet
    r->step(cfg::DRIVER_POWERUP_MS + 100);
    CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
    simworld::world().inserted = false;
    simworld::syncPins();
    r->step(50);
    CHECK_EQ(r->pump.checkStart(), StartCheck::SyringeOut);
    simworld::world().inserted = true;
    simworld::syncPins();
    r->step(cfg::FLANGE_LOST_CONFIRM_MS + 50);
    simworld::world().sensorOffline = true;
    r->step(cfg::LOAD_CELL_OFFLINE_MS + 50);
    CHECK_EQ(r->pump.checkStart(), StartCheck::SensorOffline);
    simworld::world().sensorOffline = false;
    r->step(100);
    CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
    // volume larger than the content (the content dropped after the program was set)
    const float content = r->pump.contentMl();
    r->pump.program().setVolume(content, content);
    CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
    CHECK(r->pump.primeStart());
    r->step(500);
    r->pump.primeStop();
    CHECK_EQ(r->pump.checkStart(), StartCheck::VolumeTooLarge);
    CHECK(!r->pump.start(true));
    CHECK(r->pump.primeStart());
    CHECK_EQ(r->pump.checkStart(), StartCheck::NotReady);  // something moves
    r->pump.primeStop();
  }
  {  // uncalibrated force sensor: loading with raw counts, start needs the confirmation
    RigOptions o;
    o.forceCalibrated = false;
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(loadSyringe(*r));
    CHECK_NEAR(r->motor.positionMm(), simworld::world().plungerMm, 0.2);
    setProgram(*r, 1.0f, 60.0f);
    CHECK_EQ(r->pump.checkStart(), StartCheck::SensorUncalibrated);
    CHECK(!r->pump.start());
    CHECK(r->pump.start(true));
    CHECK_EQ(r->pump.state(), PumpState::Running);
    CHECK_NEAR(r->pump.forceN(), 0.0, 1e-6);
  }
  {  // loading without 12 V: the wizard says why
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Detected; }, 20000));
    sim::setSupplyVolts(0.0f);  // gone before the automatic start
    CHECK(waitLoadFailed(*r, cfg::LOAD_SETTLE_MS + 200));
    CHECK_EQ(r->pump.loadFail(), LoadFail::NoPower);
    CHECK(!r->motor.moving());
    sim::setSupplyVolts(12.1f);
    r->step(500);
    r->pump.retryLoad();
    CHECK(waitSearch(*r, 20000));
    r->step(1000);
    sim::setSupplyVolts(0.0f);  // lost during the search
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 300));
    CHECK_EQ(r->pump.loadFail(), LoadFail::NoPower);
    CHECK(!r->motor.moving());
    sim::setSupplyVolts(12.1f);
  }
  {  // content unknown (empty position not calibrated)
    RigOptions o;
    o.emptyCalibrated = false;
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(loadSyringe(*r));
    CHECK(!r->pump.contentKnown());
    CHECK(r->pump.contentMl() < 0.0f);
    CHECK(r->pump.fillFraction() < 0.0f);
    CHECK(r->pump.program().setVolume(0.0f, r->pump.contentMl()));  // whole syringe refused
    setProgram(*r, 2.0f, 120.0f);
    CHECK(r->pump.start());
  }
}

void testChangeRate() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  CHECK(!r->pump.changeRate(30.0f));  // not infusing
  setProgram(*r, 10.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(6000);
  CHECK(r->pump.changeRate(120.0f));
  r->step(500);
  CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 120.0f), 1e-4);
  CHECK_NEAR(r->pump.rateMlH(), 120.0, 1e-4);
  CHECK_NEAR(r->pump.program().rateMlH(), 120.0, 1e-4);
  const float left = r->pump.volumeLeftMl();
  CHECK_NEAR(left, 10.0 - 0.1 - 0.5 * 120.0 / 3600.0, 0.01);
  CHECK_NEAR(r->pump.secondsLeft(), left / 120.0 * 3600.0, 1.0);
  CHECK(!r->pump.changeRate(5000.0f));
  CHECK(!r->pump.changeRate(0.01f));
  r->pump.pause();
  CHECK(r->pump.changeRate(30.0f));
  CHECK(!r->motor.moving());
  CHECK(r->pump.resume());
  r->step(500);
  CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 30.0f), 1e-4);
}

void testDriveFault() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(1000);
  r->motor.setEnabled(false);  // the motion ends for an unexpected reason
  r->step(20);
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK(r->alarms.active(AlarmId::DriveFault));
  CHECK(r->pump.resume());
  CHECK(r->motor.enabled());
}

// --- Safety review 2026-10-05 ------------------------------------------------------------------

// A watchdog/soft reboot (or a brown-out): the old firmware is gone, EEPROM, scratch registers and
// the world stay.
std::unique_ptr<Rig> rebootRig(std::unique_ptr<Rig>& old, int reason) {
  const bool chargeMode = old->allowChargeMode;
  g_rig = nullptr;
  old.reset();
  sim::resetGpio();
  sim::setResetReason(reason);
  std::unique_ptr<Rig> r(new Rig());
  g_rig = r.get();
  r->allowChargeMode = chargeMode;
  r->begin();
  return r;
}

// The real step timer of hw/Motor.cpp on the simulated clock: below the ramp start speed a faster
// speed, a reversal or a stop takes effect at once (not at the next step of a slow rate), an
// emergency stop lets no step out, and the mean step rate is exact.
void testMotorTimer() {
  {
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    Motor& m = r->motor;
    const SettingsData& s = r->settings.data();
    const float slow = syringe::speedMmS(s, 0.1f);  // one step every 1.74 s
    const float bolus = syringe::speedMmS(s, 600.0f);
    simworld::setHeadMm(-50.0);  // free travel in both directions
    r->step(10);

    m.jog(-slow);
    r->step(500);
    const int32_t p0 = m.positionSteps();
    m.jog(-bolus);  // what bolusStart() does while a slow infusion runs
    r->step(20);
    CHECK(p0 - m.positionSteps() > 10);  // old timer: the first fast step 1.24 s later
    m.jog(-slow);
    r->step(100);
    m.stopNow();

    m.jog(-slow);  // a 0.8 s bolus press at 0.1 ml/h
    r->step(200);
    const int32_t pb = m.positionSteps();
    m.jog(-bolus);
    r->step(800);
    m.jog(-slow);
    r->step(1000);
    const double expected = bolus * cfg::STEPS_PER_MM * 0.8;  // about 2758 steps (old timer: 2)
    CHECK_NEAR(pb - m.positionSteps(), expected, 0.03 * expected);
    m.stopNow();

    m.jog(-slow);  // stop() at a slow rate: at once, no extra step
    r->step(300);
    int32_t ps = m.positionSteps();
    m.stop();
    CHECK(!m.moving());
    CHECK_EQ(m.lastStop(), StopReason::User);
    r->step(3000);
    CHECK_EQ(m.positionSteps(), ps);

    m.jog(-slow);  // emergency stop with the main loop blocked: no further step
    r->step(300);
    ps = m.positionSteps();
    m.emergencyStop(StopReason::StopKey);
    sim::advance(4000);  // no loop pass
    CHECK_EQ(m.positionSteps(), ps);
    r->step(2);
    CHECK(!m.moving());
    CHECK_EQ(m.lastStop(), StopReason::StopKey);

    m.jog(-slow);  // reversal at a slow rate: at once, no extra step the old way
    r->step(300);
    ps = m.positionSteps();
    m.jog(bolus);
    int32_t lowest = ps;
    for (int i = 0; i < 30; i++) {
      sim::advance(1);
      if (m.positionSteps() < lowest) lowest = m.positionSteps();
      r->loopOnce();
    }
    CHECK_EQ(lowest, ps);
    CHECK(m.positionSteps() > ps + 10);
    m.stopNow();

    // mean rate: the fraction of a microsecond is carried (truncation ran 0.03 % fast at 999.9 ml/h)
    const float rates[] = {999.9f, 60.0f, 1200.0f};
    for (float rate : rates) {
      simworld::setHeadMm(-50.0);
      r->step(10);
      const float v = syringe::speedMmS(s, rate);
      m.jog(-v);
      r->step(1000);  // past the ramp
      const int32_t a = m.positionSteps();
      const uint64_t ta = sim::nowUs();
      r->step(60000, 20);  // the key scan's settle waits add a little time per pass
      const double steps = a - m.positionSteps();
      const double seconds = (sim::nowUs() - ta) / 1e6;
      CHECK_NEAR(steps, static_cast<double>(v) * cfg::STEPS_PER_MM * seconds, 2.0);
      m.stopNow();
    }
  }
  {  // through the pump: a bolus and a rate change at 0.1 ml/h apply at once
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r, -40.0));
    setProgram(*r, 5.0f, 0.1f);
    CHECK(r->pump.start());
    r->step(3000);
    CHECK(r->pump.bolusStart());
    r->step(1000);
    r->pump.bolusStop();
    CHECK_NEAR(r->pump.bolusGivenMl(), 600.0 / 3600.0, 0.01);
    r->step(500);
    CHECK_NEAR(r->motor.speedMmS(), -syringe::speedMmS(r->settings.data(), 0.1f), 1e-6);
    const int32_t p = r->motor.positionSteps();
    CHECK(r->pump.changeRate(100.0f));
    r->step(100);
    CHECK(p - r->motor.positionSteps() > 50);  // 100 ml/h: about 57 steps per 100 ms
    r->pressStartStop();
    CHECK_EQ(r->pump.state(), PumpState::Paused);
  }
}

// Quiet motor (2026-10-29): the S-curve towards fast speeds, no step while StealthChop measures the coil
// after switching the driver on, the learned StealthChop values and their start values.
// Closing approaches the closed angle from beyond (hw/Grippers, 2026-10-30): SERVO_SETTLE_DEG past it, back
// after SERVO_SETTLE_HOLD_MS; angle() is the closed angle at once. Also from the other side, not past 0 or
// 180, not again when closed already, again when the servo supply returns, and a plain angle cancels it.
void testGripperSettle() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  Grippers& g = r->grippers;
  const int16_t D = cfg::SERVO_SETTLE_DEG;
  g.setAngle(0, 30);
  g.close(0, 150, 30);
  CHECK_EQ(g.angle(0), 150);
  CHECK_EQ(g.outputDeg(0), 150 + D);
  CHECK(g.settling(0));
  r->step(cfg::SERVO_SETTLE_HOLD_MS - 30);
  CHECK_EQ(g.outputDeg(0), 150 + D);
  r->step(60);
  CHECK_EQ(g.outputDeg(0), 150);
  CHECK(!g.settling(0));
  g.close(0, 150, 30);  // closed already: no new overshoot
  CHECK_EQ(g.outputDeg(0), 150);
  CHECK(!g.settling(0));

  g.setAngle(1, 120);
  g.close(1, 10, 120);  // closing towards smaller angles
  CHECK_EQ(g.outputDeg(1), 10 - D);
  r->step(cfg::SERVO_SETTLE_HOLD_MS + 30);
  CHECK_EQ(g.outputDeg(1), 10);
  g.setAngle(1, 120);
  g.close(1, 0, 120);  // nothing beyond 0
  CHECK_EQ(g.outputDeg(1), 0);
  CHECK(!g.settling(1));

  g.resettle(millis());  // the servo supply returned: the closed arms come from beyond again
  CHECK_EQ(g.outputDeg(0), 150 + D);
  CHECK_EQ(g.outputDeg(1), 0);
  g.setAngle(0, 90);  // a plain angle cancels the way back
  r->step(cfg::SERVO_SETTLE_HOLD_MS + 30);
  CHECK_EQ(g.outputDeg(0), 90);
  CHECK_EQ(g.angle(0), 90);
  g.close(0, 150, 30);
  g.detach(0);
  r->step(cfg::SERVO_SETTLE_HOLD_MS + 30);
  CHECK(!g.attached(0));  // limp stays limp
}

void testMotorSoft() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  Motor& m = r->motor;
  const float FAST = 3.5f;  // an S-curve speed (the homing ran at 3.5 mm/s until 2026-10-29)
  simworld::setHeadMm(-10.0);
  r->step(1000);

  m.setEnabled(false);  // coils off: the next start waits TMC_SETTLE_MS
  const int32_t p0 = m.positionSteps();
  m.jog(-FAST);
  CHECK(m.moving());
  sim::advance(cfg::TMC_SETTLE_MS - 20);
  CHECK_EQ(m.positionSteps(), p0);
  sim::advance(25);
  CHECK(m.positionSteps() < p0);

  // S-curve: gentle start, the acceleration never above its limit (from the counted steps over 10 ms; the
  // planned speed runs two segments ahead), the speed reached in about 0.45 s
  float vPrev = 0.0f;
  float maxAcc = 0.0f;
  double reachedS = -1.0;
  int32_t pPrev = m.positionSteps();
  for (int i = 1; i <= 1000; i++) {
    sim::advance(1);
    const float v = fabsf(m.speedMmS());
    if (i == 20) CHECK(v < 0.1f);  // linear ramp: 0.4 mm/s after 20 ms
    if (reachedS < 0.0 && v >= FAST - 1e-3f) reachedS = i / 1000.0;
    if (i % 10 == 0) {
      const int32_t p = m.positionSteps();
      const float vReal = fabsf(static_cast<float>(p - pPrev)) / cfg::STEPS_PER_MM / 0.01f;
      if (i > 10) maxAcc = fmaxf(maxAcc, fabsf(vReal - vPrev) / 0.01f);
      vPrev = vReal;
      pPrev = p;
    }
  }
  CHECK(maxAcc <= 1.15f * cfg::MOTOR_SOFT_ACCEL_MM_S2);
  CHECK(reachedS > 0.35 && reachedS < 0.6);
  m.stopNow();
  r->step(200);

  // Below MOTOR_SOFT_FROM_MM_S the linear ramp as before (dosing speeds): 0.3 mm/s within 20 ms
  m.jog(-cfg::PRIME_SPEED_MM_S);
  r->step(40);  // the first step 10 ms after the start, then 15 ms of ramp
  CHECK_NEAR(fabsf(m.speedMmS()), cfg::PRIME_SPEED_MM_S, 1e-3);
  m.stopNow();
  r->step(1000);

  const float QUIET = 2.5f;  // in StealthChop (below "Leise bis")
  // Tuning: a short move teaches nothing, a long one in StealthChop gives coil and back-EMF from
  // PWM_OFS_AUTO 30 / PWM_GRAD_AUTO 20 of the simulated chip, read after the stop.
  float coil = 0.0f, bemf = 0.0f;
  m.takeTune(coil, bemf);  // the homing at the boot may have measured already (the Rig keeps nothing)
  m.jog(-QUIET);
  r->step(2000);  // about 5 mm
  m.stopNow();
  r->step(cfg::TUNE_READ_MS + 200);
  CHECK(!m.takeTune(coil, bemf));
  m.jog(-QUIET);
  r->step(7000);  // with the 5 mm before: more than TUNE_MIN_TRAVEL_MM
  m.stopNow();
  r->step(100);
  CHECK(!m.takeTune(coil, bemf));  // not yet: AT#1 needs the standstill first
  r->step(cfg::TUNE_READ_MS + 100);
  CHECK(m.takeTune(coil, bemf));
  CHECK(!m.takeTune(coil, bemf));  // once per measurement
  const float vm = m.supplyV();
  const float i = m.actualCurrentA();
  CHECK_NEAR(i, 0.612, 0.002);  // 620 mA (pancake motor 2026-10-29): CS 19 with VSENSE
  CHECK_NEAR(Motor::currentScale(400).rmsA, 0.398, 0.002);  // CS 12 with VSENSE
  CHECK_NEAR(coil, cfg::TMC_PWM_FACTOR * 30.0 * vm / (374.0 * i), 1e-3);
  CHECK_EQ(Motor::gradFor(bemf, vm), 20);
  // out of voltage during the move (PWM_SCALE_SUM 255): the move teaches nothing
  m.driver().pwmScaleSum = 255;
  m.jog(QUIET);
  r->step(9000);
  m.stopNow();
  r->step(cfg::TUNE_READ_MS + 300);
  CHECK(!m.takeTune(coil, bemf));
  m.driver().pwmScaleSum = 40;
  m.jog(-QUIET);
  r->step(9000);
  m.stopNow();
  r->step(cfg::TUNE_READ_MS + 300);
  CHECK(m.takeTune(coil, bemf));  // with voltage to spare again
  // stored and handed back: the next set-up of the driver starts from the learned values
  m.setTune(coil, bemf);
  CHECK(m.reinitDriver());
  CHECK_EQ(m.driver().pwmOfs, 30);
  CHECK_EQ(m.driver().pwmGrad, 20);
  m.setSupplyV(2.0f * vm);  // twice the supply: half the start values
  CHECK(m.reinitDriver());
  CHECK_EQ(m.driver().pwmOfs, 15);
  CHECK_EQ(m.driver().pwmGrad, 10);
  m.setTune(0.0f, 0.0f);  // unknown motor: the defaults
  CHECK(m.reinitDriver());
  CHECK_EQ(m.driver().pwmOfs, cfg::TMC_PWM_OFS_START);
  CHECK_EQ(m.driver().pwmGrad, cfg::TMC_PWM_GRAD_START);

  // Settings: implausible values are dropped as a pair, the reset keeps the measured motor
  Settings st;
  st.data() = Settings::defaults();
  CHECK_EQ(st.data().tuneCoilX100, 0);
  st.data().tuneCoilX100 = 242;
  st.data().tuneBemfX10000 = 1116;
  CHECK(!st.validate());
  st.resetKeepCalibration();
  CHECK_EQ(st.data().tuneCoilX100, 242);
  CHECK_EQ(st.data().tuneBemfX10000, 1116);
  st.data().tuneBemfX10000 = 9000;  // out of range
  CHECK(st.validate());
  CHECK_EQ(st.data().tuneCoilX100, 0);
  CHECK_EQ(st.data().tuneBemfX10000, 0);
  st.data().tuneCoilX100 = 242;
  st.data().tuneBemfX10000 = 1116;
  st.factoryReset();
  CHECK_EQ(st.data().tuneCoilX100, 0);
}

// A motor that turns the wrong way (wiring, "invert direction") stops at the switch behind the head.
void testWrongDirection() {
  {  // boot: the homing runs left; the left switch stops it -> fault; inverting the direction fixes it
    std::unique_ptr<Rig> r = makeRig();
    simworld::world().motorReversed = true;
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Fault; }, cfg::HOMING_TIMEOUT_MS, 5));
    CHECK_EQ(r->pump.fault(), PumpFault::WrongDirection);
    CHECK_EQ(r->motor.lastStop(), StopReason::WrongDirection);
    CHECK_NEAR(simworld::headMm(), simworld::world().leftLimitMm, 0.01);  // at the switch, not at the frame
    CHECK(strlen(r->pump.faultText()) > 0 && strlen(r->pump.faultHint()) > 0);
    CHECK(!r->alarms.pending());  // the fault card says it
    CHECK(r->pump.changeDirection(true));
    CHECK_EQ(r->settings.data().invertDir, 1);
    CHECK_EQ(r->pump.state(), PumpState::Starting);
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, cfg::HOMING_TIMEOUT_MS, 5));
    CHECK(r->motor.homed());
    CHECK_NEAR(simworld::headMm(), 0.0, 1e-6);
    CHECK(loadSyringe(*r));
    CHECK(!r->pump.changeDirection(false));  // never with a syringe loaded
    CHECK_EQ(r->settings.data().invertDir, 1);
    CHECK(r->motor.invertDir());
  }
  {  // the head starts on the right switch: the homing ends at once, the search pushes into the switch
    RigOptions o;
    o.headMm = 0.0;
    std::unique_ptr<Rig> r = makeRig(o);
    simworld::world().motorReversed = true;
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 5000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::WrongDirection);
    CHECK(strlen(r->pump.loadFailText()) > 0);
    CHECK(simworld::headMm() > 0.5 && simworld::headMm() <= cfg::WRONG_DIR_RELEASE_MM + 0.01);
    CHECK(!r->motor.moving());
    CHECK_NEAR(simworld::world().plungerMm, -70.0, 1e-9);
  }
  {  // loaded close to the right switch, then the direction flips: the infusion stops at the switch
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r, -3.0));
    setProgram(*r, 5.0f, 600.0f);
    simworld::world().motorReversed = true;  // e.g. a motor cable swapped
    CHECK(r->pump.start());
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 20000));
    CHECK(r->alarms.active(AlarmId::WrongDirection));
    CHECK_EQ(r->alarms.currentLevel(), AlarmLevel::High);
    CHECK(r->pump.positionLost());
    CHECK_EQ(r->pump.checkStart(), StartCheck::PositionLost);
    CHECK(!r->pump.resume());
    CHECK_NEAR(simworld::headMm(), 0.0, 0.01);
  }
}

// The right switch frees only some mm after the head leaves it (first board 2026-10-31: "falsche Richtung"
// while loading). The homing reached it by moving: the search may take WRONG_DIR_RELEASE_PROVEN_MM to free
// it; the travel is reported (Motor::lastRelease(), diagnostic log switch_release). Without a proof (the
// homing started on the pressed switch and did not move) the 1 mm stays.
void testSwitchRelease() {
  for (const double releaseMm : {1.5, 3.0}) {  // proven by the homing: loads, the travel is reported
    RigOptions o;
    o.beforeBegin = [releaseMm] { simworld::world().rightReleaseMm = releaseMm; };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));  // the homing from -30 mm reaches the switch
    const uint32_t seq = r->motor.releaseSeq();
    CHECK(loadSyringe(*r));
    CHECK_EQ(r->pump.state(), PumpState::Ready);
    CHECK(r->motor.releaseSeq() > seq);
    const Motor::ReleaseInfo ri = r->motor.lastRelease();
    CHECK(ri.freed && ri.proven);
    CHECK_EQ(ri.dir, -1);
    CHECK_NEAR(ri.steps / cfg::STEPS_PER_MM, releaseMm, 0.05);
    CHECK_NEAR(ri.limitSteps / cfg::STEPS_PER_MM, cfg::WRONG_DIR_RELEASE_PROVEN_MM, 0.01);
    // unloading homes again, the next loading still works
    CHECK(r->pump.beginUnload());
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 70000));
    CHECK(loadSyringe(*r));
    CHECK(r->motor.lastRelease().freed && r->motor.lastRelease().proven);
  }
  {  // a lever slower than the larger limit: still stopped, reported as not freed
    RigOptions o;
    o.beforeBegin = [] { simworld::world().rightReleaseMm = cfg::WRONG_DIR_RELEASE_PROVEN_MM + 1.0; };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 10000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::WrongDirection);
    CHECK(!r->motor.lastRelease().freed);
    CHECK_NEAR(simworld::headMm(), -cfg::WRONG_DIR_RELEASE_PROVEN_MM, 0.05);
  }
  {  // the lever chatters after it freed (pressed again 0.8-0.9 mm left of the switch): ignored within the
     // grace travel, counted
    RigOptions o;
    o.beforeBegin = [] {
      simworld::world().rightReleaseMm = 0.2;
      simworld::world().rightChatterFromMm = 0.8;
      simworld::world().rightChatterToMm = 0.9;
    };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    CHECK(loadSyringe(*r));
    const Motor::ReleaseInfo ri = r->motor.lastRelease();
    CHECK(ri.freed && ri.proven);
    CHECK_EQ(ri.bounces, 1);
    CHECK_NEAR(ri.steps / cfg::STEPS_PER_MM, 0.2, 0.05);
  }
  {  // the homed zero without a proof (the boot homing started on the pressed switch), the lever chatters
     // 0.6-0.8 mm after it freed: the 1 mm grace covers it (before: E22 at the first activation)
    RigOptions o;
    o.headMm = 0.0;
    o.beforeBegin = [] {
      simworld::world().rightReleaseMm = 0.2;
      simworld::world().rightChatterFromMm = 0.6;
      simworld::world().rightChatterToMm = 0.8;
    };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    CHECK(loadSyringe(*r));
    const Motor::ReleaseInfo ri = r->motor.lastRelease();
    CHECK(ri.freed && !ri.proven);
    CHECK_EQ(ri.bounces, 1);
  }
  {  // not proven: the head starts on the switch, the homing does not move -> the 1 mm applies
    RigOptions o;
    o.headMm = 0.0;
    o.beforeBegin = [] { simworld::world().rightReleaseMm = 1.5; };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 10000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::WrongDirection);
    CHECK(!r->motor.lastRelease().proven);
    CHECK_NEAR(r->motor.lastRelease().limitSteps / cfg::STEPS_PER_MM, cfg::WRONG_DIR_RELEASE_MM, 0.01);
  }
}

// The servos run from the 12 V supply: without it they do not move, so nothing may retract.
void testServoPower() {
  {  // unloading without 12 V waits; the retract starts SERVO_MOVE_MS after the 12 V came back
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 10.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(1000);
    sim::setSupplyVolts(0.0f);
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 500));
    r->step(2000);
    r->alarms.clearAll();
    const uint32_t starts = simworld::world().moveStarts;
    CHECK(r->pump.beginUnload());
    r->step(3000);
    CHECK_EQ(r->pump.unloadStep(), UnloadStep::Releasing);  // waits for the 12 V
    CHECK_EQ(simworld::world().moveStarts, starts);
    CHECK(simworld::world().gripped);  // the unpowered arms stay closed
    sim::setSupplyVolts(12.1f);
    const uint32_t back = sim::now();
    const double head0 = simworld::headMm();
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    const simworld::World& w = simworld::world();
    CHECK_EQ(w.moveStarts, starts + 1);
    CHECK(w.lastMoveMs - back >= cfg::SERVO_MOVE_MS);
    CHECK(w.lastMoveOpenForMs >= static_cast<int32_t>(cfg::SERVO_MOVE_MS));
    CHECK_EQ(w.retractStartsGripped, 0);
    CHECK_NEAR(w.aspiratedMm, 0.0, 1e-9);
    CHECK(w.driverConfigured);  // set up again first: 5 mm, not 8 x 5 mm
    CHECK_NEAR(simworld::headMm() - head0, cfg::UNLOAD_RETRACT_MM, 0.01);
  }
  {  // 12 V lost during the retract: the head stops at once and moves back again later
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    CHECK(r->pump.beginUnload());
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::Retracting && r->motor.moving(); }, 5000));
    r->step(500);
    sim::setSupplyVolts(0.0f);
    CHECK(r->runUntil([&] { return !r->motor.moving(); }, 200));
    CHECK_EQ(r->pump.unloadStep(), UnloadStep::Releasing);
    r->step(1000);
    sim::setSupplyVolts(12.1f);
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    CHECK_NEAR(simworld::world().aspiratedMm, 0.0, 1e-9);
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 60000));
  }
  {  // boot from USB, the 12 V come late: the homing starts SERVO_MOVE_MS after them
    std::unique_ptr<Rig> r = makeRig();
    sim::setSupplyVolts(0.0f);
    r->step(cfg::SERVO_MOVE_MS - 200);
    CHECK_EQ(r->pump.state(), PumpState::Starting);
    sim::setSupplyVolts(12.1f);
    const uint32_t back = sim::now();
    CHECK(boot(*r));
    const simworld::World& w = simworld::world();
    CHECK(w.lastMoveMs - back >= cfg::SERVO_MOVE_MS);
    CHECK(w.firstMoveOpenForMs >= static_cast<int32_t>(cfg::SERVO_MOVE_MS));
  }
  {  // the homing stops at once without 12 V
    std::unique_ptr<Rig> r = makeRig();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Homing; }, 3000));
    r->step(500);
    sim::setSupplyVolts(0.0f);
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Fault; }, 200));
    CHECK_EQ(r->pump.fault(), PumpFault::NoPower);
    CHECK(!r->motor.moving());
    sim::setSupplyVolts(12.1f);
    CHECK(boot(*r));
  }
}

// HX711 wiring faults: an open data line has no samples, a stuck-low line delivers "samples" of 0.
void testLoadCellWiring() {
  {
    std::unique_ptr<Rig> r = makeRig();
    CHECK_EQ(sim::pinMode(pins::HX_DOUT), INPUT_PULLUP);
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(2000);
    simworld::world().sensorStuckLow = true;  // e.g. the HX711 lost its supply
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, passes(cfg::LOAD_CELL_OFFLINE_MS + 50)));
    CHECK(r->alarms.active(AlarmId::SensorFault));
    CHECK(r->loadCell.stuck());
    CHECK(!r->loadCell.online());
    CHECK_EQ(r->pump.checkStart(), StartCheck::SensorOffline);
    CHECK(!r->pump.resume());
    simworld::world().sensorStuckLow = false;
    r->step(200);
    CHECK(r->loadCell.online());
    CHECK(!r->loadCell.stuck());
    r->alarms.acknowledge();
    CHECK(r->pump.resume());
  }
  {  // a constant value (no noise at all) is no real measurement either
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    CHECK(r->loadCell.online());
    simworld::world().noiseCounts = 0;
    // 16 repeats (a slow loop reads one sample per pass, up to 40 ms), then the offline time
    r->step(cfg::LOAD_CELL_STUCK_SAMPLES * 40 + cfg::LOAD_CELL_OFFLINE_MS + 100);
    CHECK(r->loadCell.stuck());
    CHECK(!r->loadCell.online());
    simworld::world().noiseCounts = 20;
    r->step(200);
    CHECK(r->loadCell.online());
  }
  {  // stuck from the start: the search refuses
    std::unique_ptr<Rig> r = makeRig();
    simworld::world().sensorStuckLow = true;
    CHECK(boot(*r));
    CHECK(!r->loadCell.online());
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.loadStep() == LoadStep::Failed; }, 1000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::SensorError);
    CHECK_NEAR(simworld::world().plungerMm, -70.0, 1e-9);
  }
  {  // 80 Hz set, but the board runs at 10 Hz (jumper): loading is refused, the 10 Hz setting loads
    std::unique_ptr<Rig> r = makeRig();
    simworld::world().hxRateHz = 10.0f;
    CHECK(boot(*r));
    r->step(1200);
    CHECK(r->loadCell.online());
    CHECK(r->loadCell.rateMismatch() && r->loadCell.slowerThanSet());
    simworld::insertSyringe(-70.0, -140.0);
    r->step(400);
    CHECK(r->pump.beginLoad());
    CHECK(waitLoadFailed(*r, 20000));
    CHECK_EQ(r->pump.loadFail(), LoadFail::SensorRate);
    CHECK(strlen(r->pump.loadFailText()) > 0);
    r->settings.data().loadCellRate80 = 0;  // Service > Kalibrierung > Kraftsensor-Rate: 10 Hz
    r->loadCell.setRate80(false);
    CHECK(!r->loadCell.rateMismatch());
    r->pump.retryLoad();
    CHECK(waitSearch(*r, 20000));
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Ready; }, 120000));
  }
  {  // 10 Hz set, the board runs at 80 Hz: safe (slower search), only reported
    std::unique_ptr<Rig> r = makeRig();
    r->settings.data().loadCellRate80 = 0;
    r->loadCell.setRate80(false);
    CHECK(boot(*r));
    r->step(1200);
    CHECK(r->loadCell.rateMismatch() && !r->loadCell.slowerThanSet());
    CHECK(loadSyringe(*r));
  }
}

// Prime and the service dispense need the force sensor that guards them.
void testPrimeNeedsSensor() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  simworld::world().sensorOffline = true;
  r->step(passes(cfg::LOAD_CELL_OFFLINE_MS + 50));
  CHECK(!r->pump.primeStart());
  CHECK(!r->pump.serviceDispense(1.0f, 1.0f));
  simworld::world().sensorOffline = false;
  r->step(200);
  CHECK(r->pump.primeStart());
  r->step(300);
  simworld::world().sensorStuckLow = true;
  CHECK(r->runUntil([&] { return !r->pump.primeActive(); }, passes(cfg::LOAD_CELL_OFFLINE_MS + 100)));
  CHECK(!r->motor.moving());
  simworld::world().sensorStuckLow = false;
  r->step(200);
  CHECK(r->pump.serviceDispense(1.0f, 1.0f));
  r->step(300);
  simworld::world().sensorOffline = true;
  CHECK(r->runUntil([&] { return !r->pump.serviceBusy(); }, passes(cfg::LOAD_CELL_OFFLINE_MS + 100)));
  CHECK(!r->motor.moving());
  simworld::world().sensorOffline = false;
}

// Driver faults while dosing: polled every DRIVER_CHECK_DOSING_MS, the position then counts as lost.
void testDriverFaultsDosing() {
  {  // reset during a bolus: 8x travel for at most about 0.1 s (before: 1 s, 0.69 ml error)
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r, -40.0));
    setProgram(*r, 20.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(1500);
    CHECK(r->pump.bolusStart());
    r->step(50);
    const double plunger0 = simworld::world().plungerMm;
    const float del0 = r->pump.deliveredMl();
    simworld::resetDriver();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 300));
    r->step(50);
    const double realMl = (plunger0 - simworld::world().plungerMm) * mlPerMm(*r);
    const double countedMl = r->pump.deliveredMl() - del0;
    CHECK(realMl - countedMl < 0.15);
    CHECK(r->alarms.active(AlarmId::PositionLost));
    CHECK(!r->pump.resume());
    CHECK_EQ(r->pump.checkStart(), StartCheck::PositionLost);
  }
  {  // drv_err (over-temperature, short): outputs off, the counter would run on
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(1000);
    simworld::world().driverError = true;
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, 300));
    CHECK(r->alarms.active(AlarmId::PositionLost));
    r->step(cfg::DRIVER_RETRY_MS + 500);
    CHECK(!r->pump.driverReady());  // stays off while the error lasts
    simworld::world().driverError = false;
    r->step(cfg::DRIVER_RETRY_MS + 200);
    CHECK(r->pump.driverReady());
    CHECK(!simworld::world().driverShutdown);
  }
  {  // drv_err while idle: no alarm, but nothing starts until it is gone
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    r->pump.program().markSet();
    simworld::world().driverError = true;
    r->step(cfg::DRIVER_CHECK_MS + 100);
    CHECK_EQ(r->pump.checkStart(), StartCheck::DriveFault);
    r->step(cfg::DRIVER_RETRY_MS + 200);
    CHECK_EQ(r->pump.checkStart(), StartCheck::DriveFault);
    CHECK(!r->pump.start());
    CHECK(!r->pump.positionLost());
    CHECK(!r->alarms.pending());
    simworld::world().driverError = false;
    r->step(cfg::DRIVER_RETRY_MS + 200);
    CHECK_EQ(r->pump.checkStart(), StartCheck::Ok);
  }
}

// A restart of the Pico during an infusion. Without a FRAM (as in 0.3): the marker in the watchdog
// scratch register raises "Neustart", the pump starts normally (grippers open first, then homing).
void testRestartAlarm() {
  RigOptions noFram;
  noFram.beforeBegin = [] { sim::i2cSetAbsent(pins::I2C_FRAM, true); };
  {
    std::unique_ptr<Rig> r = makeRig(noFram);
    CHECK(!r->fram.present());
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(2000);
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::WDT_RESET);
    CHECK(r2->alarms.active(AlarmId::Restarted));
    CHECK_EQ(Alarms::level(AlarmId::Restarted), AlarmLevel::High);
    CHECK(bootinfo::infusionInterrupted());
    CHECK(boot(*r2));  // grippers open first, then homing (the plunger is not pulled)
    CHECK_EQ(simworld::world().retractStartsGripped, 0);
    CHECK_EQ(r2->indicators.alarmTone(), AlarmTone::High);
    r2->alarms.acknowledge();
    std::unique_ptr<Rig> r3 = rebootRig(r2, RP2040::WDT_RESET);  // not infusing any more
    CHECK(!r3->alarms.pending());
    std::unique_ptr<Rig> r4 = rebootRig(r3, RP2040::BROWNOUT_RESET);  // the marker is lost: assume the worst
    CHECK(r4->alarms.active(AlarmId::Restarted));
    sim::powerOnReset();
    std::unique_ptr<Rig> r5 = rebootRig(r4, RP2040::PWRON_RESET);
    CHECK(!r5->alarms.pending());
  }
  {  // paused counts as infusing too
    std::unique_ptr<Rig> r = makeRig(noFram);
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 60.0f);
    CHECK(r->pump.start());
    r->step(500);
    r->pump.pause();
    r->step(100);
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::SOFT_RESET);
    CHECK(r2->alarms.active(AlarmId::Restarted));
  }
}

// With the FRAM (app/Recovery): the grippers never open after a restart with a gripped syringe; the
// infusion continues after a confirmation when the position is trusted, else the syringe must be
// unloaded.
void testRecovery() {
  const simworld::World& w = simworld::world();
  {  // watchdog at a low rate: trusted, continued to the exact end
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    const double plunger0 = w.plungerMm;
    setProgram(*r, 2.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(60000, 20);
    const float delivered0 = r->pump.deliveredMl();
    CHECK(delivered0 > 0.2f);
    const uint32_t moves0 = w.moveStarts;
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::RUN_PIN_RESET);
    CHECK(r2->recoveryPlan.restore);
    CHECK(r2->recoveryPlan.trusted);
    CHECK(r2->recoveryPlan.extraMl <= recovery::RESUME_MAX_ML);
    CHECK(r2->pump.state() == PumpState::Paused);
    CHECK(!r2->pump.positionLost());
    CHECK(r2->alarms.active(AlarmId::RestartResume));
    CHECK_NEAR(r2->alarms.value(AlarmId::RestartResume), r2->pump.deliveredMl(), 1e-4);
    CHECK(r2->pump.deliveredMl() >= delivered0);
    CHECK(r2->pump.deliveredMl() <= delivered0 + recovery::RESUME_MAX_ML);
    r2->step(2000);
    CHECK(w.gripped);                 // the grippers never opened
    CHECK_EQ(w.moveStarts, moves0);   // no homing
    CHECK_EQ(w.retractStartsGripped, 0);
    CHECK(r2->grippers.attached(0) && r2->grippers.attached(1));
    CHECK_EQ(r2->grippers.angle(0), r2->settings.data().servoClosed[0]);
    CHECK_EQ(r2->storage.counters().recoveries, 1);
    // S/S on the alarm: acknowledge and continue (AlarmScreen); here directly
    r2->alarms.acknowledge();
    CHECK(r2->pump.resume());
    CHECK(r2->runUntil([&] { return r2->pump.state() == PumpState::Ready; }, 600000, 20));
    CHECK(r2->alarms.active(AlarmId::Complete));
    const double given = (plunger0 - w.plungerMm) * mlPerMm(*r2);
    CHECK(given <= 2.0 + 0.02);                       // never more
    CHECK(given >= 2.0 - recovery::RESUME_MAX_ML - 0.02);  // at most the worst-end assumption less
  }
  {  // a fast rate: too uncertain -> position lost, unload
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 10.0f, 600.0f);
    CHECK(r->pump.start());
    r->step(3000);
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::RUN_PIN_RESET);
    CHECK(r2->recoveryPlan.restore);
    CHECK(!r2->recoveryPlan.trusted);
    CHECK(r2->recoveryPlan.refusal & recovery::UNCERTAIN);
    CHECK(r2->alarms.active(AlarmId::RestartLost));
    CHECK(r2->pump.positionLost());
    CHECK_EQ(r2->pump.checkStart(), StartCheck::PositionLost);
    CHECK(!r2->pump.resume());
    CHECK(w.gripped);
    // unloading: grippers open first, then the head moves back
    r2->alarms.acknowledge();
    CHECK(r2->pump.beginUnload());
    CHECK(r2->runUntil([&] { return r2->pump.unloadStep() == UnloadStep::WaitRemoval; }, 20000));
    CHECK_EQ(w.retractStartsGripped, 0);
  }
  {  // power failure (cold start, the driver restarted): position lost, "Stromausfall"
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(5000);
    simworld::resetDriver();
    sim::powerOnReset();
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::PWRON_RESET);
    CHECK(r2->recoveryPlan.restore);
    CHECK(r2->recoveryPlan.refusal & recovery::COLD);
    CHECK(r2->recoveryPlan.refusal & recovery::DRIVER_RESET);
    CHECK(r2->alarms.active(AlarmId::PowerFailure));
    CHECK(r2->pump.positionLost());
    CHECK_EQ(w.retractStartsGripped, 0);
  }
  {  // warm, but the driver lost its supply (reset flag): refused
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(5000);
    simworld::resetDriver();
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::RUN_PIN_RESET);
    CHECK_EQ(r2->recoveryPlan.refusal, recovery::DRIVER_RESET);
    CHECK(r2->alarms.active(AlarmId::RestartLost));
  }
  {  // a gripped syringe without an infusion: kept, trusted, no alarm, no homing
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    const int32_t pos = r->motor.positionSteps();
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::SOFT_RESET);
    CHECK(r2->recoveryPlan.restore && r2->recoveryPlan.trusted && !r2->recoveryPlan.infusion);
    CHECK(r2->pump.state() == PumpState::Ready);
    CHECK_EQ(r2->motor.positionSteps(), pos);
    CHECK(!r2->alarms.pending());
    CHECK(w.gripped);
  }
  {  // syringe taken out while the pump was off: a normal start
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(2000);
    r->pump.pause();
    r->step(300);
    std::unique_ptr<Rig> keep = std::move(r);
    keep.reset();
    simworld::removeSyringe();
    sim::resetGpio();
    sim::setResetReason(RP2040::RUN_PIN_RESET);
    std::unique_ptr<Rig> r2(new Rig());
    g_rig = r2.get();
    r2->begin();
    CHECK(!r2->recoveryPlan.restore);
    CHECK(boot(*r2));
    CHECK(!r2->alarms.pending());
  }
  {  // clean switch-off: a normal start even with a syringe
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    r->storage.markCleanOff(r->pump.journalState(), r->pump.journalProgress());
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::PWRON_RESET);
    CHECK(!r2->recoveryPlan.restore);
  }
  {  // RESUME switched off or settings changed: refused
    std::unique_ptr<Rig> r = makeRig();
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(2000);
    r->settings.data().mlPerCm += 0.5f;  // a different calibration on the next boot
    r->settings.save();
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::RUN_PIN_RESET);
    CHECK(r2->recoveryPlan.refusal & recovery::SETTINGS_CHANGED);
    CHECK(r2->pump.positionLost());
  }
}

// FRAM records: two copies, a cut write keeps the older one; settings v8, migration, event ring,
// counters, battery data.
void testStorage() {
  resetSim();
  I2cBus bus;
  bus.begin();
  Fram fram;
  CHECK(fram.begin(bus));
  {  // record with two slots
    nv::Record rec(nv::BATTERY, nv::BATTERY_SLOT, nv::Type::Battery, 1);
    BatteryNv a, b, x;
    a.capacityMah = 900.0f;
    b.capacityMah = 950.0f;
    CHECK(!rec.load(fram, &x, sizeof x));
    CHECK(rec.save(fram, &a, sizeof a));
    CHECK(rec.save(fram, &b, sizeof b));
    nv::Record again(nv::BATTERY, nv::BATTERY_SLOT, nv::Type::Battery, 1);
    CHECK(again.load(fram, &x, sizeof x));
    CHECK_NEAR(x.capacityMah, 950.0, 1e-6);
    // the newest copy (slot 1) cut in the middle: the older one counts
    simi2c::fram()[nv::BATTERY + nv::BATTERY_SLOT + nv::HEADER + 2] ^= 0x55;
    nv::Record third(nv::BATTERY, nv::BATTERY_SLOT, nv::Type::Battery, 1);
    CHECK(third.load(fram, &x, sizeof x));
    CHECK_NEAR(x.capacityMah, 900.0, 1e-6);
    // the next save goes to the broken slot, the good one stays
    BatteryNv c;
    c.capacityMah = 990.0f;
    CHECK(third.save(fram, &c, sizeof c));
    nv::Record fourth(nv::BATTERY, nv::BATTERY_SLOT, nv::Type::Battery, 1);
    CHECK(fourth.load(fram, &x, sizeof x));
    CHECK_NEAR(x.capacityMah, 990.0, 1e-6);
    // another version or type is not taken
    nv::Record other(nv::BATTERY, nv::BATTERY_SLOT, nv::Type::Battery, 2);
    CHECK(!other.load(fram, &x, sizeof x));
  }
  {  // settings v8: FRAM first, flash copy; a v7 block in the flash is migrated into the FRAM
    resetSim();
    bus.begin();
    CHECK(fram.begin(bus));
    SettingsDataV7 v7;
    {
      SettingsData d = Settings::defaults();
      memcpy(&v7, &d, offsetof(SettingsDataV7, nearEndOn) + 1);
    }
    v7.magic = Settings::MAGIC;
    v7.version = Settings::VERSION_V7;
    v7.size = sizeof(SettingsDataV7);
    v7.mlPerCm = 5.55f;
    v7.loadCellCountsPerN = 3210.0f;
    v7.emptyPosMm = -131.0f;
    v7.emptyPosValid = 1;
    v7.checksum = Settings::checksum(reinterpret_cast<const uint8_t*>(&v7), offsetof(SettingsDataV7, checksum));
    memcpy(sim::eepromData(), &v7, sizeof v7);
    Settings m;
    m.begin(&fram);
    CHECK_EQ(m.source(), SettingsSource::Migrated);
    CHECK_NEAR(m.data().mlPerCm, 5.55, 1e-6);
    CHECK_NEAR(m.data().loadCellCountsPerN, 3210.0, 1e-3);
    CHECK_NEAR(m.data().vbatAdcGain, 1.0, 1e-6);
    CHECK_EQ(m.data().batteryNominalMah, cfg::DEF_BATTERY_MAH);
    Settings n;
    n.begin(&fram);
    CHECK_EQ(n.source(), SettingsSource::Fram);
    CHECK(memcmp(&n.data(), &m.data(), sizeof(SettingsData)) == 0);
    // a change goes to the FRAM at once, no flash write needed
    const uint32_t commits = sim::eepromCommits();
    n.data().bolusMaxMl = 3.5f;
    CHECK(n.saveFram());
    CHECK_EQ(sim::eepromCommits(), commits);
    Settings o;
    o.begin(&fram);
    CHECK_NEAR(o.data().bolusMaxMl, 3.5, 1e-6);
    // FRAM lost: the flash copy (older) is used
    sim::i2cSetAbsent(pins::I2C_FRAM, true);
    Fram gone;
    CHECK(!gone.begin(bus));
    Settings f;
    f.begin(&gone);
    CHECK_EQ(f.source(), SettingsSource::Flash);
    CHECK_NEAR(f.data().mlPerCm, 5.55, 1e-6);
    sim::i2cSetAbsent(pins::I2C_FRAM, false);
  }
  {  // event ring: wraps after 431 entries, the newest first
    resetSim();
    bus.begin();
    CHECK(fram.begin(bus));
    Storage st;
    st.begin(fram);
    for (int i = 0; i < 500; i++) st.log(Event::AlarmRaised, i);
    CHECK_EQ(st.eventCount(), nv::EVENT_COUNT);
    EventEntry e;
    CHECK(st.event(0, e));
    CHECK_EQ(e.arg, 499);
    CHECK(st.event(nv::EVENT_COUNT - 1, e));
    CHECK_EQ(e.arg, 500 - nv::EVENT_COUNT);
    Storage again;  // found again after a restart
    again.begin(fram);
    CHECK_EQ(again.eventCount(), nv::EVENT_COUNT);
    CHECK(again.event(0, e));
    CHECK_EQ(e.arg, 499);
    again.log(Event::Boot, 7);
    CHECK(again.event(0, e));
    CHECK_EQ(e.code, static_cast<uint16_t>(Event::Boot));
    CHECK(again.event(1, e));
    CHECK_EQ(e.arg, 499);
  }
  {  // counters and battery data over reboots of the pump
    std::unique_ptr<Rig> r = makeRig();
    r->storage.counters().boots++;
    r->storage.saveCounters();
    BatteryNv nv;
    nv.capacityMah = 870.0f;
    nv.socPct = 42.0f;
    r->storage.saveBattery(nv);
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::RUN_PIN_RESET);
    CHECK_EQ(r2->storage.counters().boots, 1);
    BatteryNv back;
    CHECK(r2->storage.loadBattery(back));
    CHECK_NEAR(back.capacityMah, 870.0, 1e-6);
    CHECK_NEAR(r2->power.battery().capacityMah(), 870.0, 1e-3);
  }
}

// micros() wraps after 71.6 min: the Start/Stop edge guard uses 64-bit time.
void testClockWrap() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  const uint64_t wrap = ((sim::nowUs() >> 32) + 1) << 32;
  sim::setNowUs(wrap - 2500000u);  // 2.5 s before the wrap
  CHECK(sim::nowUs() == wrap - 2500000u);
  r->step(500);
  CHECK(r->pump.start());
  r->step(1500);
  sim::keyDown(Key::StartStop);
  r->step(800);  // the wrap passes while the key is down
  sim::keyUp(Key::StartStop);
  r->step(200);
  CHECK(sim::nowUs() > wrap);
  CHECK_EQ(r->pump.state(), PumpState::Paused);
  CHECK_EQ(r->ssSwallowed, 1);
}

// The HX711 at 10 Hz (jumper and setting): every timing follows the sample period, loading stays
// accurate (slower search), occlusion and offline detection keep working, also with a slow loop.
void testRate10Hz() {
  {
    LoadCell lc;
    lc.setRate80(true);
    CHECK_EQ(lc.offlineMs(), cfg::LOAD_CELL_OFFLINE_MS);
    CHECK_EQ(lc.confirmMs(cfg::HARD_LIMIT_CONFIRM_MS), cfg::HARD_LIMIT_CONFIRM_MS);
    CHECK_EQ(lc.tareSamples(), 16);
    lc.setRate80(false);
    CHECK_EQ(lc.offlineMs(), 800);  // 8 periods
    CHECK_EQ(lc.gapMs(), 300);      // 3 periods
    CHECK_EQ(lc.confirmMs(cfg::HARD_LIMIT_CONFIRM_MS), 200);  // 2 periods
    CHECK_EQ(lc.tareSamples(), 5);
    CHECK(cfg::APPROACH_OVERSHOOT_FAST_MM / lc.contactLatencyS() < 1.1f);  // fast search about 1 mm/s
  }
  const uint32_t saved = g_slice;
  const uint32_t slices[] = {2, 20, 40};
  for (uint32_t s : slices) {
    g_slice = s;
    RigOptions o;
    o.rate80 = false;
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(boot(*r));
    r->step(1200);
    CHECK_NEAR(r->loadCell.rateHz(), 10.0, 1.5);
    CHECK(!r->loadCell.rateMismatch());
    const double plunger0 = -70.0;
    CHECK(loadSyringe(*r, plunger0));
    CHECK(simworld::world().gripped);
    CHECK_NEAR(r->motor.positionMm(), simworld::world().plungerMm, 0.1);
    CHECK(plunger0 - simworld::world().plungerMm <= 0.25);  // overshoot 0.3 mm minus the slip of the plunger
    setProgram(*r, 1.0f, 120.0f);
    CHECK(r->pump.start());
    CHECK(r->runUntil([&] { return r->pump.state() != PumpState::Running; }, 60000));
    CHECK_NEAR(r->pump.deliveredMl(), 1.0, 0.002);
    CHECK(!r->alarms.active(AlarmId::SensorFault));  // no false offline at 10 Hz
    r->alarms.acknowledge();
    // occlusion: the alarm follows the level crossing after the confirm time, as at 80 Hz
    setProgram(*r, 10.0f, 120.0f);
    CHECK(r->pump.start());
    r->step(6000);
    simworld::world().blocked = true;
    uint32_t cross = 0;
    CHECK(r->runUntil([&] {
      if (!cross && simworld::forceN() >= r->pump.pressureLimitN()) cross = sim::now();
      return r->alarms.active(AlarmId::Occlusion);
    }, 120000));
    const double confirmMs = r->settings.data().occlusionConfirmS * 1000.0;
    CHECK(cross != 0 && sim::now() - cross <= confirmMs + 600.0);
    CHECK(sim::now() - cross >= confirmMs - 300.0);
    CHECK(r->runUntil([&] { return !r->pump.reliefActive(); }, 5000));
    simworld::world().blocked = false;
    r->alarms.acknowledge();
    // offline detection at 10 Hz
    CHECK(r->pump.resume());
    r->step(2000);
    simworld::world().sensorOffline = true;
    const uint32_t t0 = sim::now();
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::Paused; }, passes(r->loadCell.offlineMs() + 100)));
    CHECK(sim::now() - t0 + 100 + 2 * s >= r->loadCell.offlineMs());  // the last sample came up to a period before
    CHECK(r->alarms.active(AlarmId::SensorFault));
    simworld::world().sensorOffline = false;
  }
  g_slice = saved;
}

// Gripper angles and both resets.
void testSettingsSafety() {
  Settings st;
  st.data() = Settings::defaults();
  st.data().servoOpen[0] = 50;
  st.data().servoClosed[0] = 40;  // would never release the plunger
  st.data().servoOpen[1] = 30;
  st.data().servoClosed[1] = 10;  // 20 deg apart: fine
  CHECK(st.validate());
  CHECK_EQ(st.data().servoOpen[0], cfg::DEF_SERVO_OPEN_DEG);
  CHECK_EQ(st.data().servoClosed[0], cfg::DEF_SERVO_CLOSED_DEG);
  CHECK_EQ(st.data().servoOpen[1], 30);
  CHECK_EQ(st.data().servoClosed[1], 10);
  st.data().servoOpen[1] = st.data().servoClosed[1];
  CHECK(st.validate());
  CHECK_EQ(st.data().servoOpen[1], cfg::DEF_SERVO_OPEN_DEG);
  st.data().invertDir = 1;  // wiring: kept by both resets
  st.data().loadCellRate80 = 1;
  st.resetKeepCalibration();
  CHECK_EQ(st.data().invertDir, 1);
  CHECK_EQ(st.data().loadCellRate80, 1);  // the jumper stays as it is
  st.factoryReset();
  CHECK_EQ(st.data().invertDir, 1);
  CHECK_EQ(st.data().loadCellRate80, 0);  // back to the safe 10 Hz
}

// A real main loop pass takes 20-40 ms while a frame is drawn: the safety functions still hold.
void testSlowLoop() {
  const uint32_t saved = g_slice;
  const uint32_t slices[] = {20, 30, 40};
  for (uint32_t s : slices) {
    g_slice = s;
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    const double plunger0 = -70.0;
    CHECK(loadSyringe(*r, plunger0));
    CHECK(simworld::world().gripped);
    CHECK_NEAR(r->motor.positionMm(), simworld::world().plungerMm, 0.1);  // contact found
    // At most the overshoot the search speed is capped for (PlungerApproach): where in the sample period the
    // contact falls decides the rest (S-curve 2026-10-29: 0.02 / 0.17 / 0.26 mm at 20 / 30 / 40 ms, the
    // linear ramp before 0.09 / 0.11 / 0.16 mm).
    CHECK(plunger0 - simworld::world().plungerMm <= cfg::APPROACH_OVERSHOOT_FAST_MM);
    setProgram(*r, 1.0f, 600.0f);
    CHECK(r->pump.start());
    CHECK(r->runUntil([&] { return r->pump.state() != PumpState::Running; }, 20000));
    CHECK_NEAR(r->pump.deliveredMl(), 1.0, 0.002);  // the window ends it on the step
    r->alarms.acknowledge();
    setProgram(*r, 5.0f, 600.0f);
    CHECK(r->pump.start());
    r->step(3000);
    CHECK(r->pump.bolusStart());
    r->step(10000);
    CHECK_NEAR(r->pump.bolusGivenMl(), cfg::DEF_BOLUS_MAX_ML, 0.002);  // capped by the window
    r->pressStartStop();
    CHECK_EQ(r->pump.state(), PumpState::Paused);
    CHECK_EQ(r->ssSwallowed, 1);
    CHECK(r->pump.resume());
    r->step(6000);
    simworld::world().blocked = true;
    double peak = 0.0;
    CHECK(r->runUntil([&] {
      if (simworld::forceN() > peak) peak = simworld::forceN();
      return r->alarms.active(AlarmId::Occlusion);
    }, 60000));
    CHECK_EQ(r->pump.state(), PumpState::Paused);
    CHECK(peak < r->settings.data().hardLimitN);
    CHECK(r->runUntil([&] { return !r->pump.reliefActive(); }, 5000));
    CHECK(simworld::forceN() < r->pump.pressureLimitN());
    simworld::world().blocked = false;
  }
  g_slice = saved;
}

// --- Device models of the carrier v2 (fake_power.cpp, fake_i2c.cpp) ---------------------------

// Moves the clock and the power model (in the firmware loop simworld::tick() does the latter).
void adv(uint32_t ms) {
  sim::advance(ms);
  simpower::update();
}

void wireUp() {
  Wire.end();
  Wire.setSDA(16);
  Wire.setSCL(17);
  Wire.begin();
  Wire.setClock(400000);
  Wire.setTimeout(5, true);
}

uint8_t i2cWrite(uint8_t addr, std::initializer_list<uint8_t> bytes) {
  Wire.beginTransmission(addr);
  for (uint8_t b : bytes) Wire.write(b);
  return Wire.endTransmission();
}

// Register pointer, repeated start, n bytes; returns them big-endian packed (n <= 4), -1 on failure.
long i2cRead(uint8_t addr, uint8_t reg, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(addr, n) != n) return -1;
  long v = 0;
  for (size_t i = 0; i < n; i++) v = (v << 8) | Wire.read();
  return v;
}

// Expander register pair (low byte = port 0 register).
void xpWrite(uint8_t reg, uint8_t p0, uint8_t p1) { CHECK_EQ(i2cWrite(0x20, {reg, p0, p1}), 0); }
uint16_t xpRead(uint8_t reg) {
  const long v = i2cRead(0x20, reg, 2);
  return static_cast<uint16_t>(((v >> 8) & 0xFF) | ((v & 0xFF) << 8));
}

void testSimExpander() {
  resetSim();
  wireUp();
  simi2c::Expander& x = simi2c::expander();
  CHECK_EQ(xpRead(6), 0xFFFF);  // power-on: all inputs
  CHECK_EQ(xpRead(2), 0xFFFF);
  // Wrong start order: configuration first while the output register still holds 1 -> ALM_SET high
  // for a moment, the latch arms (Plan 3.10).
  xpWrite(6, 0xF8, 0x63);
  CHECK_EQ(simpower::power().almSetRises, 1);
  CHECK(simpower::power().alarmArmed);
  CHECK(!(simi2c::levels() & (1u << 13)));  // ALM_STATE low = armed
  // Right order on a fresh board: outputs first, then the configuration.
  resetSim();
  wireUp();
  xpWrite(2, 0x00, 0x04);
  xpWrite(6, 0xF8, 0x63);
  CHECK_EQ(simpower::power().almSetRises, 0);
  CHECK(!simpower::power().alarmArmed);
  CHECK((xpRead(0) >> 10) & 1u);  // WDT_EN high: watchdog off
  // Key matrix, all three columns driving low: a key pulls its row low.
  CHECK_EQ(xpRead(0) & 0x18, 0x18);
  sim::keyDown(Key::Up);  // row 0, column 0
  CHECK_EQ(xpRead(0) & 0x18, 0x10);
  // Column scan: only column 1 drives low, the others are high-Z.
  xpWrite(6, 0xFD, 0x63);
  CHECK_EQ(xpRead(0) & 0x18, 0x18);  // Up is in column 0
  sim::keyDown(Key::Down);           // row 0, column 1
  CHECK_EQ(xpRead(0) & 0x18, 0x10);
  sim::keyDown(Key::Ok);  // row 1, column 1
  CHECK_EQ(xpRead(0) & 0x18, 0x00);
  CHECK_EQ(x.shorts, 0);
  // Two outputs at different levels joined by two keys of a row: a short (must never happen).
  xpWrite(2, 0x01, 0x04);
  xpWrite(6, 0xF8, 0x63);
  CHECK(x.shorts > 0);
  sim::keyUp(Key::Up);
  sim::keyUp(Key::Down);
  sim::keyUp(Key::Ok);
  // Panel diodes in the v1 direction: a low column cannot pull its row, a low row pulls its column.
  x.panelDiodes = true;
  xpWrite(2, 0x00, 0x04);
  xpWrite(6, 0xF8, 0x63);
  sim::keyDown(Key::Right);  // row 1, column 0
  CHECK_EQ(xpRead(0) & 0x18, 0x18);
  xpWrite(6, 0xEF, 0x63);    // row 1 drives low, columns read
  CHECK_EQ(xpRead(0) & 0x07, 0x06);
  sim::keyUp(Key::Right);
  x.panelDiodes = false;
  // Port 1 inputs: charging (STAT low), power key (INT low >= 32 ms and while held).
  CHECK(!((xpRead(0) >> 8) & 1u));
  simpower::setPowerKey(true);
  adv(20);
  CHECK((xpRead(0) >> 9) & 1u);  // still debouncing
  adv(20);
  CHECK(!((xpRead(0) >> 9) & 1u));
  simpower::setPowerKey(false);
  adv(10);
  CHECK(!((xpRead(0) >> 9) & 1u));  // at least 32 ms low
  adv(40);
  CHECK((xpRead(0) >> 9) & 1u);
  // Red LED on P17.
  xpWrite(2, 0x00, 0x84);
  CHECK(simi2c::redLedOn());
  // A board power loss resets the expander to its power-on state.
  simpower::compatSupply(0.0f);
  simpower::setUsb(false);
  CHECK(!simpower::boardPowered());
  simpower::compatSupply(12.1f);
  CHECK(simpower::boardPowered());
  CHECK_EQ(xpRead(6), 0xFFFF);
}

void testSimInaFramBus() {
  resetSim();
  wireUp();
  CHECK_EQ(i2cRead(0x40, 0xFE, 2), 0x5449);
  CHECK_EQ(i2cRead(0x40, 0xFF, 2), 0x2260);
  CHECK_EQ(i2cRead(0x40, 0x00, 2), 0x4127);  // default CONFIG
  CHECK_EQ(i2cWrite(0x40, {0x05, 0x08, 0x00}), 0);  // CAL 2048: 125 uA per LSB with 20 mOhm
  CHECK_EQ(i2cWrite(0x40, {0x00, 0x49, 0x27}), 0);  // AVG 128, 1.1 ms + 1.1 ms: 282 ms per value
  adv(250);
  CHECK(!(i2cRead(0x40, 0x06, 2) & 0x08));  // no conversion yet
  adv(50);
  CHECK(i2cRead(0x40, 0x06, 2) & 0x08);     // CVRF
  CHECK(!(i2cRead(0x40, 0x06, 2) & 0x08));  // cleared by the read
  // Charging at 0.58 A: negative current (Vin+ on the battery side), bus = VBAT_CHG.
  const int16_t chg = static_cast<int16_t>(i2cRead(0x40, 0x04, 2));
  CHECK_NEAR(chg * 125e-6, -0.58, 0.002);
  CHECK_NEAR(i2cRead(0x40, 0x02, 2) * 1.25e-3, simpower::vbatChgV(), 0.01);
  // On the battery: discharge, positive.
  simpower::setAdapter(0.0f);
  adv(300);
  const int16_t dis = static_cast<int16_t>(i2cRead(0x40, 0x04, 2));
  CHECK(dis > 0);
  CHECK_NEAR(dis * 125e-6, simpower::shuntA(), 0.002);
  // Alert: bus under-voltage limit above the bus voltage, latched until MASK/ENABLE is read.
  CHECK_EQ(i2cWrite(0x40, {0x07, 0x2E, 0xE0}), 0);  // 15 V
  CHECK_EQ(i2cWrite(0x40, {0x06, 0x10, 0x01}), 0);  // BUL, LEN
  adv(300);
  CHECK(simi2c::inaAlertLow());
  CHECK(!((simi2c::levels() >> 14) & 1u));  // P16 low
  CHECK(i2cRead(0x40, 0x06, 2) & 0x10);     // AFF
  CHECK(!simi2c::inaAlertLow());
  // FRAM: sequential write with wrap at the end, read back.
  CHECK_EQ(i2cWrite(0x50, {0x1F, 0xFE, 1, 2, 3, 4}), 0);
  Wire.beginTransmission(0x50);
  Wire.write(0x1F);
  Wire.write(0xFE);
  CHECK_EQ(Wire.endTransmission(false), 0);
  CHECK_EQ(Wire.requestFrom(static_cast<uint8_t>(0x50), static_cast<size_t>(4)), 4);
  CHECK_EQ(Wire.read(), 1);
  CHECK_EQ(Wire.read(), 2);
  CHECK_EQ(Wire.read(), 3);
  CHECK_EQ(Wire.read(), 4);
  CHECK_EQ(simi2c::fram()[0x0001], 4);
  simworld::reset();  // a power cycle of the board: non-volatile
  CHECK_EQ(simi2c::fram()[0x1FFF], 2);
  // Faults: absent device, stuck bus with recovery, bus time at 400 kHz.
  wireUp();
  sim::i2cSetAbsent(0x50, true);
  Wire.beginTransmission(0x50);
  CHECK_EQ(Wire.endTransmission(), 2);  // probe without ACK
  CHECK_EQ(i2cWrite(0x50, {0, 0, 9}), 4);
  sim::i2cSetAbsent(0x50, false);
  sim::i2cSetStuck(true, true);
  const uint32_t t0 = sim::now();
  CHECK_EQ(i2cWrite(0x20, {2, 0, 4}), 5);
  CHECK(sim::now() - t0 >= 5);  // waited the timeout
  CHECK_EQ(sim::i2cStats().recoveries, 1);
  CHECK_EQ(i2cWrite(0x20, {2, 0, 4}), 0);  // released by the 9 clocks
  sim::i2cResetStats();
  const uint64_t u0 = sim::nowUs();
  CHECK(i2cRead(0x20, 0, 2) >= 0);
  CHECK(sim::nowUs() - u0 >= 2 * 23 + 3 * 23);  // pointer write (2 bytes) + read (3 bytes)
  simi2c::framErase();
}

void testSimPower() {
  resetSim();
  simpower::Power& p = simpower::power();
  // Charging: CC 0.58 A, STAT low; done near full, recharge below 4.1 V per cell.
  p.socPct = 50.0;
  adv(10);
  simpower::update();
  CHECK(p.charger == simpower::Charger::Charging);
  CHECK(!simpower::statHigh());
  CHECK_NEAR(p.batteryA, -0.58, 1e-9);
  p.socPct = 99.9;
  adv(1000);
  simpower::update();
  CHECK(p.charger == simpower::Charger::Done);
  CHECK(simpower::statHigh());
  p.socPct = 85.0;  // 12.24 V
  adv(10);
  simpower::update();
  CHECK(p.charger == simpower::Charger::Charging);
  // Adapter pulled: the battery supplies the system, the drive stays supplied, STAT high (sleep).
  simpower::setAdapter(0.0f);
  adv(10);
  CHECK(simpower::driveSupply());
  CHECK(simpower::shuntA() > 0.1);
  CHECK(simpower::statHigh());
  // The sense pins: held at a quarter by the pad pull-down until the core switches them to the ADC,
  // then the 100 nF charges (tau 18 ms).
  CHECK_NEAR(simpower::analog(26) / 4095.0 * 3.3 * 1220.0 / 220.0, simpower::batPosV() * 0.25, 0.02);
  (void)analogRead(26);
  CHECK_NEAR(simpower::analog(26) / 4095.0 * 3.3 * 1220.0 / 220.0, simpower::batPosV() * 0.25, 0.02);
  adv(18);
  CHECK_NEAR(simpower::analog(26) / 4095.0 * 3.3 * 1220.0 / 220.0, simpower::batPosV() * (1.0 - 0.75 * 0.3679), 0.03);
  adv(100);
  CHECK_NEAR(simpower::analog(26) / 4095.0 * 3.3 * 1220.0 / 220.0, simpower::batPosV(), 0.02);
  CHECK_EQ(simpower::analog(27), 0);
  // Charger fault: STAT blinks at 0.5 Hz.
  simpower::setAdapter(15.0f);
  p.chargerFault = true;
  int changes = 0;
  bool last = simpower::statHigh();
  for (int i = 0; i < 40; i++) {
    adv(100);
    if (simpower::statHigh() != last) changes++;
    last = simpower::statHigh();
  }
  CHECK(changes >= 3 && changes <= 5);
  p.chargerFault = false;
  // LTC2955: INT on a short press, hard off after 5.3 s, on again with the button.
  simpower::setPowerKey(true);
  adv(200);
  CHECK(!simpower::intHigh());
  simpower::setPowerKey(false);
  adv(100);
  CHECK(simpower::intHigh());
  CHECK(p.on);
  simpower::setPowerKey(true);
  adv(5200);
  CHECK(p.on);
  adv(200);
  CHECK(!p.on);
  CHECK(p.lastOff == simpower::OffReason::HardOff);
  CHECK(!simpower::driveSupply());
  CHECK(!simpower::boardPowered());
  simpower::setPowerKey(false);
  adv(500);
  simpower::setPowerKey(true);  // within the 1 s lockout: ignored
  adv(100);
  simpower::setPowerKey(false);
  adv(10);
  CHECK(!p.on);
  adv(600);
  simpower::setPowerKey(true);
  adv(50);
  CHECK(p.on);
  simpower::setPowerKey(false);
  // KILL: ignored for 512 ms after turn-on, then it switches off.
  pinMode(12, OUTPUT);
  digitalWrite(12, LOW);
  adv(300);
  CHECK(p.on);
  adv(300);
  CHECK(!p.on);
  CHECK(p.lastOff == simpower::OffReason::Kill);
  pinMode(12, INPUT);
  // Auto-on: unplug and plug the adapter.
  adv(1100);
  simpower::setAdapter(0.0f);
  CHECK(!p.on);
  simpower::setAdapter(15.0f);
  CHECK(p.on);
  // USB keeps the Pico alive without +5 V; VBUS sense on WL_GPIO2.
  simpower::compatSupply(0.0f);
  CHECK(!simpower::driveSupply());
  CHECK(simpower::boardPowered());
  CHECK_EQ(digitalRead(66), HIGH);
  simpower::compatSupply(12.1f);
  CHECK(simpower::driveSupply());
  CHECK_EQ(digitalRead(66), LOW);
  // Blown fuse: VBAT_SENSE before the fuse still sees the pack, the charger reports "no battery".
  p.fuseBlown = true;
  adv(10);
  CHECK(simpower::batPosV() > 10.0);
  CHECK(p.charger == simpower::Charger::Fault);
}

void testSimWatchdogLatch() {
  resetSim();
  wireUp();
  simpower::Power& p = simpower::power();
  xpWrite(2, 0x00, 0x04);
  xpWrite(6, 0xF8, 0x63);
  // Watchdog: off with WDT_EN high; on with P12 low, kicked by any edge on GP20.
  adv(3000);
  CHECK_EQ(p.runResets, 0);
  pinMode(20, OUTPUT);
  xpWrite(2, 0x00, 0x00);
  CHECK(p.wdtEnabled);
  int level = 0;
  for (int i = 0; i < 10; i++) {
    adv(500);
    level ^= 1;
    digitalWrite(20, static_cast<uint8_t>(level));
  }
  CHECK_EQ(p.runResets, 0);
  adv(1599);
  CHECK(!simpower::takeRunReset());
  adv(2);
  CHECK(simpower::takeRunReset());
  CHECK(!simpower::takeRunReset());
  xpWrite(2, 0x00, 0x04);
  CHECK(!p.wdtEnabled);
  // Latch: ALM_SET arms, ALM_CLR needs >= 10 ms.
  xpWrite(2, 0x00, 0x0C);  // P13 high
  xpWrite(2, 0x00, 0x04);
  CHECK(p.alarmArmed);
  CHECK(!simpower::almStateHigh());
  xpWrite(2, 0x00, 0x14);  // P14 high for 5 ms
  adv(5);
  xpWrite(2, 0x00, 0x04);
  CHECK(p.alarmArmed);
  xpWrite(2, 0x00, 0x14);
  adv(15);
  xpWrite(2, 0x00, 0x04);
  CHECK(!p.alarmArmed);
  // Armed and +5 V gone: the piezo sounds from the storage capacitors for a few seconds.
  xpWrite(2, 0x00, 0x0C);
  xpWrite(2, 0x00, 0x04);
  CHECK(p.alarmArmed);
  simpower::compatSupply(0.0f);  // on USB: the Pico runs, +5 V is gone
  for (int i = 0; i < 60; i++) {
    adv(100);
    simpower::update();
  }
  CHECK(p.powerFailBeepMs > 2500 && p.powerFailBeepMs < 3500);
  // Buzzer recorder.
  resetSim();
  pinMode(28, OUTPUT);
  digitalWrite(28, HIGH);
  adv(100);
  digitalWrite(28, LOW);
  CHECK_EQ(simpower::power().buzzerPulses, 1);
  CHECK_EQ(simpower::power().buzzerFirstLenMs, 100);
}

// --- Hardware layer of the carrier v2 (expander, keys, INA226, FRAM, watchdog, latch, power key) ---

// Key events of one type since the last clear.
int countEvents(const Rig& r, Key k, KeyAction a) {
  int n = 0;
  for (const KeyEvent& e : r.events) n += e.key == k && e.action == a ? 1 : 0;
  return n;
}

// A reset of the Pico without a power cycle (watchdog, RUN): the expander, the FRAM, the latch and
// the world keep their state, the Pico starts from scratch.
std::unique_ptr<Rig> rebootWarm(std::unique_ptr<Rig>& old, int reason = RP2040::RUN_PIN_RESET) {
  return rebootRig(old, reason);
}

void testV2Boot() {
  {
    std::unique_ptr<Rig> r = makeRig();
    const simpower::Power& p = simpower::power();
    CHECK_EQ(p.almSetRises, 0);  // output register before the configuration
    CHECK(!p.alarmArmed);
    CHECK(r->expander.ok());
    CHECK(!r->expander.warmStart());
    CHECK(r->fram.present());
    CHECK(r->ina.online());
    r->step(450);
    CHECK_EQ(p.buzzerPulses, 3);  // ascending doorbell startup chime (also the piezo self test)
    CHECK(p.buzzerFirstLenMs >= cfg::TUNE_SHORT_MS && p.buzzerFirstLenMs <= cfg::TUNE_SHORT_MS + 2 * g_slice);
    CHECK(p.buzzerLastLenMs >= cfg::TUNE_LONG_MS && p.buzzerLastLenMs <= cfg::TUNE_LONG_MS + 2 * g_slice);
    CHECK_EQ(p.buzzerFirstFreqHz, cfg::TUNE_FREQ_LOW);
    CHECK_EQ(p.buzzerLastFreqHz, cfg::TUNE_FREQ_HIGH);
    CHECK(!sim::inputBufferEnabled(pins::VBAT_SENSE));  // erratum E9
    CHECK(!sim::inputBufferEnabled(pins::VIN_SENSE));
    CHECK_EQ(p.wdtEnabled, cfg::EXT_WATCHDOG_ENABLE);
    CHECK(r->power.mains());
    CHECK(r->power.driveSupply());
    CHECK(boot(*r));
    r->step(5000);
    CHECK_EQ(p.runResets, 0);  // kicked by every loop pass
    CHECK_EQ(sim::pinMode(pins::PWR_KILL), OUTPUT);
    CHECK_EQ(sim::outputLevel(pins::PWR_KILL), HIGH);
    CHECK(simpower::power().on);
  }
  {  // the startup tune sounds also with the info beeps off
    RigOptions o;
    o.tweak = [](SettingsData& s) { s.infoBeeps = 0; };
    std::unique_ptr<Rig> r = makeRig(o);
    r->step(450);
    CHECK_EQ(simpower::power().buzzerPulses, 3);
  }
  {  // without the FRAM and the INA226 the pump still starts
    RigOptions o;
    o.beforeBegin = [] {
      sim::i2cSetAbsent(pins::I2C_FRAM, true);
      sim::i2cSetAbsent(pins::I2C_INA226, true);
    };
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(!r->fram.present());
    CHECK(!r->ina.online());
    CHECK(r->expander.ok());
    CHECK(boot(*r));
  }
}

void testV2Keys() {
  std::unique_ptr<Rig> r = makeRig();
  r->step(200);
  r->events.clear();
  // every matrix key alone
  for (uint8_t k = 0; k < 6; k++) {
    const Key key = static_cast<Key>(k);
    sim::keyDown(key);
    r->step(60);
    CHECK_EQ(countEvents(*r, key, KeyAction::Press), 1);
    CHECK(r->buttons.isDown(key));
    sim::keyUp(key);
    r->step(60);
    CHECK_EQ(countEvents(*r, key, KeyAction::Release), 1);
  }
  // every pair: both seen, no two outputs against each other
  for (uint8_t a = 0; a < 6; a++) {
    for (uint8_t b = static_cast<uint8_t>(a + 1); b < 6; b++) {
      r->events.clear();
      sim::keyDown(static_cast<Key>(a));
      sim::keyDown(static_cast<Key>(b));
      r->step(60);
      CHECK(r->buttons.isDown(static_cast<Key>(a)) && r->buttons.isDown(static_cast<Key>(b)));
      sim::keyUp(static_cast<Key>(a));
      sim::keyUp(static_cast<Key>(b));
      r->step(60);
    }
  }
  CHECK_EQ(simi2c::expander().shorts, 0);
  // chord Up + Down held 3 s: one Chord event, no Long / Repeat, no Release afterwards
  r->buttons.setChord(Key::Up, Key::Down, cfg::SERVICE_CHORD_MS);
  r->events.clear();
  sim::keyDown(Key::Up);
  r->step(100);
  sim::keyDown(Key::Down);
  r->step(cfg::SERVICE_CHORD_MS + 200);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Chord), 1);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Long) + countEvents(*r, Key::Down, KeyAction::Long), 0);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Repeat) + countEvents(*r, Key::Down, KeyAction::Repeat), 0);
  sim::keyUp(Key::Up);
  sim::keyUp(Key::Down);
  r->step(100);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Release) + countEvents(*r, Key::Down, KeyAction::Release), 0);
  // chord given up after 1 s: both released normally, the key still held gives no Long
  r->events.clear();
  sim::keyDown(Key::Up);
  sim::keyDown(Key::Down);
  r->step(1000);
  sim::keyUp(Key::Down);
  r->step(1500);
  CHECK_EQ(countEvents(*r, Key::Down, KeyAction::Release), 1);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Long), 0);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Chord), 0);
  sim::keyUp(Key::Up);
  r->step(100);
  CHECK_EQ(countEvents(*r, Key::Up, KeyAction::Release), 1);
  // a single key held: Long and Repeat as before
  r->events.clear();
  sim::keyDown(Key::Left);
  r->step(cfg::KEY_LONG_MS + 300);
  CHECK_EQ(countEvents(*r, Key::Left, KeyAction::Long), 1);
  CHECK(countEvents(*r, Key::Left, KeyAction::Repeat) >= 2);
  sim::keyUp(Key::Left);
  r->step(60);
}

void testV2BusFault() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(1000);
  sim::i2cSetStuck(true);
  r->step(300);
  CHECK(!r->expander.ok());
  CHECK_EQ(r->expander.keyMask(), 0);
  CHECK(r->pump.state() == PumpState::Running);  // the infusion goes on
  r->pressStartStop();  // direct pin with interrupt: works without the bus
  CHECK(r->pump.state() == PumpState::Paused);
  sim::i2cSetStuck(false);
  r->step(1500);
  CHECK(r->expander.ok());
  sim::keyDown(Key::Ok);
  r->step(60);
  CHECK(r->buttons.isDown(Key::Ok));
  sim::keyUp(Key::Ok);
  r->step(60);
  // a restarted expander (power-on state) is set up again within EXP_CHECK_MS
  CHECK(simi2c::expander().cfg != 0xFFFF);
  simi2c::expander().cfg = 0xFFFF;
  simi2c::expander().out = 0xFFFF;
  r->step(cfg::EXP_CHECK_MS + 100);
  CHECK(simi2c::expander().cfg != 0xFFFF);
  CHECK(r->expander.reinits() >= 1);
}

void testV2PowerKey() {
  const uint32_t saved = g_slice;
  for (uint32_t slice : {2u, 40u}) {
    g_slice = slice;
    std::unique_ptr<Rig> r = makeRig();
    simpower::power().intMinMs = 19;  // worst case of the LTC2955
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());  // during an infusion the App asks, nothing switches off
    r->step(200);
    for (int i = 0; i < 5; i++) {
      simpower::setPowerKey(true);
      r->step(36);  // just past the 32 ms debounce: ~INT low for 19 ms only
      simpower::setPowerKey(false);
      r->step(300);
    }
    CHECK_EQ(r->powerPresses, 5);
    CHECK_EQ(r->powerAsks, 5);
    CHECK(simpower::power().on);
  }
  g_slice = saved;
}

void testV2Latch() {
  std::unique_ptr<Rig> r = makeRig();
  const simpower::Power& p = simpower::power();
  CHECK(loadSyringe(*r));
  CHECK(!p.alarmArmed);
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(200);
  CHECK(p.alarmArmed);
  CHECK(r->alarmLatch.armed());
  CHECK(!r->alarmLatch.fault());
  r->pressStartStop();  // paused: still an infusion
  r->step(200);
  CHECK(p.alarmArmed);
  r->pump.endInfusion();
  r->step(200);
  CHECK(!p.alarmArmed);
  CHECK(!r->alarmLatch.fault());
  // a latch that does not follow is reported
  simpower::power().latchBroken = true;
  setProgram(*r, 5.0f, 60.0f);
  CHECK(r->pump.start());
  r->step(500);
  CHECK(r->alarmLatch.fault());
  CHECK_EQ(r->alarmLatch.faults(), 1);
  simpower::power().latchBroken = false;
  r->step(1500);  // retried once a second
  CHECK(r->alarmLatch.armed());
  CHECK(!r->alarmLatch.fault());
}

void testV2Watchdog() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  r->step(2000);
  CHECK(!simpower::takeRunReset());
  sim::advance(1700);  // the loop hangs
  CHECK_EQ(simpower::takeRunReset(), cfg::EXT_WATCHDOG_ENABLE);
  // the Pico restarts, the expander still has WDT_EN low: kicked from the start
  r = rebootWarm(r);
  CHECK(r->expander.warmStart());
  CHECK_EQ(r->expander.watchdogWasOn(), cfg::EXT_WATCHDOG_ENABLE);
  CHECK_EQ(simpower::power().almSetRises, 0);
  r->step(4000);
  CHECK(!simpower::takeRunReset());
  // switched off (firmware update): no reset however long the loop stands
  r->extWatchdog.disable(r->expander);
  sim::advance(5000);
  CHECK(!simpower::takeRunReset());
}

void testV2ChargeIna() {
  std::unique_ptr<Rig> r = makeRig();
  simpower::Power& p = simpower::power();
  p.socPct = 50.0;
  r->step(3000);
  CHECK(r->chargeStatus.state() == ChargeStat::Charging);
  CHECK_NEAR(r->ina.currentA(), -0.58, 0.01);
  CHECK_NEAR(r->ina.busV(), simpower::vbatChgV(), 0.01);
  CHECK_NEAR(r->powerMonitor.vbatV(), simpower::batPosV(), 0.05);
  const uint32_t n0 = r->ina.samples();
  r->step(2000);
  CHECK(r->ina.samples() - n0 >= 6);  // a value every 282 ms
  p.chargerFault = true;
  r->step(5000);
  CHECK(r->chargeStatus.state() == ChargeStat::Fault);
  p.chargerFault = false;
  r->step(3000);
  CHECK(r->chargeStatus.state() == ChargeStat::Charging);
  simpower::setAdapter(0.0f);  // on the battery
  r->step(3000);
  CHECK(r->chargeStatus.state() == ChargeStat::NotCharging);
  CHECK(r->ina.currentA() > 0.1);
  CHECK(!r->power.mains());
  CHECK(r->power.driveSupply());
  // the INA226 restarts: set up again, values come back
  simi2c::inaPowerOnReset();
  r->step(3000);
  CHECK(r->ina.online());
  CHECK(r->ina.currentA() > 0.1);
}

// --- Power management (app/Battery, app/PowerManager, app/PowerAlarms) -------------------------

// A pump on the carrier v2 with the battery at socPct and the adapter (15 V) plugged or not.
std::unique_ptr<Rig> powerRig(double socPct, bool adapter, const std::function<void()>& more = nullptr) {
  RigOptions o;
  o.beforeBegin = [socPct, adapter, more] {
    simpower::power().socPct = socPct;
    simpower::setAdapter(adapter ? 15.0f : 0.0f);
    if (more) more();
  };
  return makeRig(o);
}

void testBatteryMath() {
  // the OCV table both ways
  CHECK_NEAR(Battery::socFromCellV(4.20f), 100.0, 1e-4);
  CHECK_NEAR(Battery::socFromCellV(3.27f), 0.0, 1e-4);
  CHECK_NEAR(Battery::socFromCellV(3.84f), 50.0, 1e-3);
  for (float soc = 0.0f; soc <= 100.0f; soc += 2.5f) CHECK_NEAR(Battery::socFromCellV(Battery::cellVFromSoc(soc)), soc, 0.01);
  CHECK_NEAR(Battery::cellVFromSoc(50.0f), simpower::ocvCell(50.0), 1e-6);  // the same table as the model
  // estimate with the I * R correction (charging raises the voltage)
  Battery b;
  b.begin(BatteryNv());
  CHECK(!b.known());
  const float ocv50 = 3.0f * Battery::cellVFromSoc(50.0f);
  b.estimateFromVoltage(ocv50 + 0.58f * Battery::R_INT_OHM, -0.58f, false);
  CHECK_NEAR(b.socPct(), 50.0, 0.1);
  // charge counting: 100 mAh out of 1000 mAh = 10 %
  b.integrate(1.0f, 360000);
  CHECK_NEAR(b.socPct(), 40.0, 0.01);
  b.integrate(-0.5f, 360000);  // 50 mAh in
  CHECK_NEAR(b.socPct(), 45.0, 0.01);
  // capacity learning: full, then 880 mAh to empty -> the capacity moves towards 880 mAh
  b.setFull();
  CHECK_NEAR(b.socPct(), 100.0, 1e-4);
  b.integrate(2.0f, static_cast<uint32_t>(880.0f / 2000.0f * 3600000.0f));
  b.setEmpty();
  CHECK_NEAR(b.capacityMah(), 1000.0 + 0.2 * (880.0 - 1000.0), 0.5);
  CHECK_NEAR(b.socPct(), 0.0, 1e-4);
  // limited to 60 ... 110 % of the nominal capacity
  b.setFull();
  b.integrate(2.0f, 360000);  // only 200 mAh
  b.setEmpty();
  CHECK(b.capacityMah() >= 0.6f * Battery::NOMINAL_MAH - 0.5f);
  // learning from a boot estimate below 50 % after a full charge
  Battery c;
  c.begin(BatteryNv());
  c.setFull();
  c.integrate(1.0f, 2160000);  // 600 mAh
  c.estimateFromVoltage(3.0f * Battery::cellVFromSoc(40.0f), 0.0f, true);
  CHECK_NEAR(c.capacityMah(), 1000.0, 0.5);  // 600 mAh / 60 % = 1000 mAh: no change
  CHECK_NEAR(c.socPct(), 40.0, 0.1);
  // the infusion current is learnt slowly
  c.learnRunCurrent(0.5f, 60000);
  CHECK(c.runA() > 0.3f && c.runA() < 0.45f);
}

void testPowerCharging() {
  std::unique_ptr<Rig> r = powerRig(50.0, true);
  PowerManager& pm = r->power;
  r->step(3000);
  CHECK(pm.mains());
  CHECK(pm.batteryPresent());
  CHECK(pm.charge() == ChargeUi::Charging);
  CHECK(pm.percent() >= 47 && pm.percent() <= 53);  // boot estimate with the charging current
  CHECK(pm.lastsFor(100UL * 3600));                  // on mains: always
  // while charging: never falling, at most 99 %
  int last = pm.percent();
  bool monotonic = true;
  simpower::power().socPct = 94.0;  // close to the end of the charge (the counter follows the INA226)
  for (int i = 0; i < 80; i++) {
    r->step(15000, 20);
    if (pm.percent() < last) monotonic = false;
    last = pm.percent();
    if (simpower::power().charger == simpower::Charger::Done) break;
  }
  CHECK(monotonic);
  r->step(4000, 20);  // STAT high steady: done
  CHECK(simpower::power().charger == simpower::Charger::Done);
  CHECK(pm.charge() == ChargeUi::Full);
  CHECK_EQ(pm.percent(), 100);
  // a top-up of the charger keeps "full"
  simpower::power().socPct = 96.0;
  r->step(3000, 20);
  CHECK(pm.charge() == ChargeUi::Full);
  // a charger fault on the full battery: the screens keep "full", E33 is a diagnosis (testPowerProblems)
  simpower::power().chargerFault = true;
  r->step(9000, 20);
  CHECK(pm.charge() == ChargeUi::Full);
  CHECK(pm.rawFaults() & pwrfault::CHARGER);
  simpower::power().chargerFault = false;
  // full, then on the battery; the counter still says 100 %, the voltage is far from full (a pack
  // swapped while off, or a counter off): the charger charges, the display shows at most 99 %
  r->step(5000, 20);
  CHECK_EQ(pm.percent(), 100);
  simpower::setAdapter(0.0f);
  r->step(3000, 20);
  CHECK_EQ(pm.percent(), 100);
  simpower::power().socPct = 60.0;
  simpower::setAdapter(15.0f);
  r->step(4000, 20);
  CHECK(pm.charge() == ChargeUi::Charging);
  CHECK_EQ(pm.percent(), 99);
  simpower::setBatteryConnected(false);
  r->step(2000, 20);
  CHECK(pm.batteryPresent());  // the charger output sits at BAT_POS: only its search gives it away
  r->step(33000, 20);           // STAT seen blinking (about 3 s), then 30 s
  CHECK(!pm.batteryPresent());
  CHECK(pm.charge() == ChargeUi::NoBattery);
  CHECK(pm.rawFaults() & pwrfault::NO_BATTERY);
  CHECK_EQ(pm.percent(), -1);
  CHECK(pm.driveSupply());  // the adapter alone supplies the pump
}

void testPowerDischarge() {
  std::unique_ptr<Rig> r = powerRig(80.0, false);
  PowerManager& pm = r->power;
  simpower::power().baseLoadW = 12.0;  // about 1 A: the test runs through 15 % in a few minutes
  r->step(3000);
  CHECK(!pm.mains());
  CHECK(pm.onBattery());
  CHECK(pm.charge() == ChargeUi::None);
  CHECK(std::abs(pm.percent() - 80) <= 3);
  // never rising on the battery, close to the true state of charge
  int last = pm.percent();
  bool monotonic = true;
  double worst = 0.0;
  for (int i = 0; i < 60; i++) {
    r->step(10000, 20);
    if (pm.percent() > last) monotonic = false;
    last = pm.percent();
    const double err = std::abs(pm.battery().socPct() - simpower::power().socPct);
    if (err > worst) worst = err;
  }
  CHECK(monotonic);
  CHECK(worst < 3.0);
  CHECK(pm.percent() < 72);
  // runtime from the average current (about 1 A)
  const double expectS = pm.battery().remainingMah() / 1000.0 / simpower::shuntA() * 3600.0;
  CHECK(std::abs(static_cast<double>(pm.runtimeS()) - expectS) < 0.1 * expectS);
  // about 35 min left at 1 A: "low" is the 30 min mark, nothing more
  CHECK(pm.level() == BatteryLevel::Ok || pm.level() == BatteryLevel::Low);
  CHECK(!pm.lastsFor(100UL * 3600));
}

void testPowerLevelsInfusion() {
  std::unique_ptr<Rig> r = powerRig(24.0, false);
  PowerManager& pm = r->power;
  CHECK(loadSyringe(*r));
  setProgram(*r, 40.0f, 2.0f);  // long enough
  CHECK(r->pump.start());
  simpower::power().baseLoadW = 25.0;  // about 2 A
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::BatteryLow); }, 600000, 20));
  CHECK_EQ(r->alarms.currentLevel(), AlarmLevel::Medium);
  CHECK(r->alarms.value(AlarmId::BatteryLow) > 0.0f);
  CHECK(r->pump.state() == PumpState::Running);
  r->alarms.acknowledge();
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::BatteryCritical); }, 900000, 20));
  CHECK(!r->alarms.active(AlarmId::BatteryLow));
  CHECK(r->pump.state() == PumpState::Running);
  CHECK(r->runUntil([&] { return r->alarms.active(AlarmId::BatteryEmpty); }, 900000, 20));
  CHECK(r->pump.state() == PumpState::Paused);  // stopped in order
  CHECK_EQ(r->pump.checkStart(), StartCheck::BatteryEmpty);
  CHECK(!r->pump.resume());
  CHECK(simpower::power().alarmArmed);  // still an infusion: the power-fail alarm stays armed
  // switched off within 15 min (or at once below 9.6 V)
  CHECK(r->runUntil([&] { return r->powerSwitch.offRequested(); }, PowerAlarms::SWITCH_OFF_INFUSION_MS + 60000, 20));
  r->step(1500, 20);
  CHECK(!simpower::power().on);
  CHECK(simpower::power().lastOff == simpower::OffReason::Kill);
  CHECK(simpower::power().alarmArmed);
  r->step(1000, 20);
  CHECK(simpower::power().powerFailBeepMs > 500);  // the last tone comes from the power-fail alarm
}

// Problems of the supply: a wrong adapter (over-voltage, cut off by the charger), a charger fault, a
// charger that stays off; silent notices without an infusion, alarms with one long tone during one.
void testPowerProblems() {
  {
    std::unique_ptr<Rig> r = powerRig(60.0, true);
    r->step(3000);
    CHECK(r->power.mains());
    CHECK(r->power.charge() == ChargeUi::Charging);
    simpower::setAdapter(19.0f);
    r->step(2000);
    CHECK(!r->power.mains());
    CHECK(r->power.adapterWrong());
    CHECK(r->power.adapterPlugged());
    CHECK(r->power.onBattery());
    CHECK(r->power.rawFaults() & pwrfault::WRONG_ADAPTER);
    CHECK(!(r->power.rawFaults() & pwrfault::CHARGER));  // STAT blinks, but the cause is the adapter
    CHECK_EQ(r->powerNotices, 1);
    CHECK(r->lastNotice == PowerNotice::WrongAdapter);
    CHECK(!r->alarms.pending());
    CHECK(loadSyringe(*r));
    setProgram(*r, 10.0f, 10.0f);
    CHECK(r->pump.start());
    r->step(500);
    CHECK(r->alarms.active(AlarmId::WrongAdapter));
    CHECK(r->pump.state() == PumpState::Running);  // goes on from the battery
    CHECK_EQ(r->powerNotices, 1);                  // the alarm, not a notice
    simpower::setAdapter(15.0f);
    r->step(1000);
    CHECK(r->power.mains());
    CHECK(!r->alarms.active(AlarmId::WrongAdapter));
    // the right adapter again: STAT blinks a few seconds more, that is no charger fault
    r->step(PowerAlarms::PROBLEM_CONFIRM_MS + 5000, 20);
    CHECK(!r->alarms.active(AlarmId::ChargerFault));
    CHECK_EQ(r->powerNotices, 1);
  }
  {  // a charger fault (or the BMS holding charging): no notice, no alarm, the screens say "not
     // charging"; E33 for the service after REPORT_MS, kept until the restart (decided 2026-10-28)
    std::unique_ptr<Rig> r = powerRig(60.0, true);
    r->step(3000);
    simpower::power().chargerFault = true;
    r->step(12000, 20);
    CHECK(r->power.charge() == ChargeUi::Idle);
    CHECK(r->power.rawFaults() & pwrfault::CHARGER);
    CHECK_EQ(r->power.faults() & pwrfault::CHARGER, 0);  // reported after REPORT_MS
    r->step(60000, 50);
    CHECK(r->power.faults() & pwrfault::CHARGER);
    CHECK_EQ(r->powerNotices, 0);
    CHECK(loadSyringe(*r));
    setProgram(*r, 10.0f, 10.0f);
    CHECK(r->pump.start());
    r->step(PowerAlarms::PROBLEM_CONFIRM_MS + 1000, 20);
    CHECK(!r->alarms.active(AlarmId::ChargerFault));
    simpower::power().chargerFault = false;
    r->step(6000, 20);
    CHECK(r->power.charge() == ChargeUi::Charging);
    CHECK(r->power.faults() & pwrfault::CHARGER);  // kept until the restart
  }
  {
    // "Charging" only while STAT says so; a charger that stays off below the recharge voltage: E33
    PowerManager pm;
    PowerInputs in;
    in.mainsAdc = true;
    in.vbatAdcV = 11.6f;
    in.charge = ChargeStat::NotCharging;
    pm.begin(in, BatteryNv());
    for (uint32_t t = 0; t <= 30000; t += 100) pm.update(in, 1000 + t);
    CHECK(pm.charge() == ChargeUi::Idle);
    CHECK(!(pm.rawFaults() & pwrfault::NOT_CHARGING));
    for (uint32_t t = 30100; t <= 65000; t += 100) pm.update(in, 1000 + t);
    CHECK(pm.charge() == ChargeUi::Idle);  // the screens: only "not charging"
    CHECK(pm.rawFaults() & pwrfault::NOT_CHARGING);
    CHECK(!(pm.faults() & pwrfault::NOT_CHARGING));
    for (uint32_t t = 65100; t <= 126000; t += 100) pm.update(in, 1000 + t);
    CHECK(pm.faults() & pwrfault::NOT_CHARGING);  // the service: after REPORT_MS
    in.charge = ChargeStat::Charging;
    pm.update(in, 128000);
    CHECK(pm.charge() == ChargeUi::Charging);
    CHECK(pm.faults() & pwrfault::NOT_CHARGING);  // kept until the restart
  }
  {
    // switched on by plugging a wrong adapter: the charge display (it says so), not off after 1.5 s
    RigOptions o;
    o.chargeMode = true;
    o.beforeBegin = [] { simpower::setAdapter(19.0f); };
    std::unique_ptr<Rig> r = makeRig(o);
    r->step(4000);
    CHECK(r->flow.mode() == AppMode::ChargeOnly);
    CHECK(simpower::power().on);
    CHECK(r->power.adapterWrong());
  }
}

// Faults of the motor driver from GSTAT and DRV_STATUS: shown with their code also without a motion;
// the over-temperature pre-warning during an infusion is a medium alarm, the infusion goes on.
void testDriverFaults() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  CHECK_EQ(r->pump.driveIssueCode(), 0);
  simworld::world().driverOvertemp = true;
  r->step(cfg::DRIVER_CHECK_MS + 200);
  CHECK_EQ(r->pump.driveIssueCode(), 25);
  CHECK(strstr(r->pump.driveFaultText(), "E25") != nullptr);
  CHECK_EQ(r->pump.checkStart(), StartCheck::NoSyringe);
  simworld::world().driverOvertemp = false;
  r->step(cfg::DRIVER_RETRY_MS + cfg::DRIVER_CHECK_MS + 500);
  CHECK_EQ(r->pump.driveIssueCode(), 0);
  CHECK(loadSyringe(*r));
  setProgram(*r, 10.0f, 10.0f);
  CHECK(r->pump.start());
  simworld::world().driverWarm = true;
  r->step(500);
  CHECK(r->alarms.active(AlarmId::DriverWarm));
  CHECK(r->pump.driverWarm());
  CHECK(r->pump.state() == PumpState::Running);
  CHECK_EQ(r->pump.driveIssueCode(), 0);
  simworld::world().driverWarm = false;
  r->step(500);
  CHECK(!r->alarms.active(AlarmId::DriverWarm));
  simworld::world().driverShort = true;
  r->step(500);
  CHECK(r->pump.state() == PumpState::Paused);
  CHECK(r->alarms.active(AlarmId::PositionLost));
  CHECK_EQ(r->pump.driveIssueCode(), 26);
  CHECK_EQ(r->pump.checkStart(), StartCheck::PositionLost);  // first: unload and load again
}

void testPowerMainsDuringInfusion() {
  std::unique_ptr<Rig> r = powerRig(60.0, true);
  CHECK(loadSyringe(*r));
  setProgram(*r, 10.0f, 30.0f);
  CHECK(r->pump.start());
  r->step(1000);
  simpower::setAdapter(0.0f);
  r->step(1000);
  CHECK_EQ(r->mainsLostNotices, 1);
  CHECK(r->pump.state() == PumpState::Running);  // goes on from the battery
  CHECK(!r->alarms.pending());
  CHECK(r->power.onBattery());
  const uint32_t pulsesBeforePlug = simpower::power().buzzerPulses;
  simpower::setAdapter(15.0f);
  r->step(1000);
  CHECK(r->power.mains());
  CHECK_EQ(simpower::power().buzzerPulses, pulsesBeforePlug + 1);  // short plug beep while infusing
  CHECK(simpower::power().buzzerLastLenMs >= cfg::PLUG_BEEP_MS &&
        simpower::power().buzzerLastLenMs <= cfg::PLUG_BEEP_MS + 2 * g_slice);
  CHECK_EQ(r->mainsLostNotices, 1);
  CHECK(r->pump.state() == PumpState::Running);
  // not infusing: no notice, but plugging the adapter still gives the short plug beep
  r->pump.endInfusion();
  simpower::setAdapter(0.0f);
  r->step(1000);
  CHECK_EQ(r->mainsLostNotices, 1);
  const uint32_t pulsesIdle = simpower::power().buzzerPulses;
  simpower::setAdapter(15.0f);
  r->step(1000);
  CHECK_EQ(simpower::power().buzzerPulses, pulsesIdle + 1);
}

// The BMS of the pack keeps charging off after a reset with cells above 4.05 V (BQ7791501, found on
// the first board 2026-10-28): the screens say "not charging", nothing flickers, no notice; E33 for
// the service after REPORT_MS; used below 4.05 V per cell, charging starts again.
void testBmsChargeHold() {
  for (double soc : {90.0, 97.0}) {
    std::unique_ptr<Rig> r = powerRig(soc, true, [] { simpower::power().bmsChargeHold = true; });
    r->step(5000, 20);
    bool steady = true;
    for (int i = 0; i < 70; i++) {
      r->step(1000, 20);
      if (r->power.charge() != ChargeUi::Idle) steady = false;
    }
    CHECK(steady);
    CHECK(simpower::power().charger == simpower::Charger::Fault);
    CHECK(r->power.faults() & pwrfault::CHARGER);  // the service sees it
    CHECK_EQ(r->powerNotices, 0);
    CHECK(!r->alarms.pending());
    // used a little on the battery: below 4.05 V per cell the BMS lets charging through again
    simpower::setAdapter(0.0f);
    simpower::power().socPct = 60.0;
    r->step(2000, 20);
    CHECK(!simpower::power().bmsChargeHold);
    simpower::setAdapter(15.0f);
    r->step(8000, 20);
    CHECK(r->power.charge() == ChargeUi::Charging);
  }
}

// --- Diagnostic log (app/DiagLog, DiagRecorder; decided by the user 2026-10-28) ------------------

namespace {
uint32_t countLog(const diag::DiagLog& log, diag::Type type, int code = -1) {
  diag::DiagLog::Reader rd;
  rd.begin(log, 0);
  diag::Record r;
  uint32_t n = 0;
  while (rd.next(r)) {
    if (r.type == static_cast<uint8_t>(type) && (code < 0 || r.code == code)) n++;
  }
  return n;
}
}  // namespace

// The ring of 32-byte records: found again after a restart, a record half written at a power loss
// skipped, writes only when allowed, the oldest sector erased when full, the dump in order.
void testDiagLog() {
  sim::logFlashReset();
  {
    diag::DiagLog log;
    log.begin(7);
    CHECK(log.enabled());
    CHECK_EQ(log.capacity(), 32768u);
    CHECK_EQ(log.used(), 0u);
    diag::Sample s;
    s.vinV = 15.0f;
    s.vbatAdcV = 12.3f;
    s.inaV = 12.28f;
    s.inaA = -0.25f;
    s.socPct = 87.5f;
    s.shownPct = 88;
    s.remainingMah = 900.0f;
    s.capacityMah = 1000.0f;
    s.charger = 1;
    s.display = 1;
    s.mains = true;
    s.battery = true;
    s.rawFaults = 0x008;
    s.tempC = 31.4f;
    log.sample(s);
    log.event(diag::Ev::Battery, 1, 990, 700, 11800, -120, 1000, 1000);
    CHECK_EQ(log.queued(), 2);
    log.update(false, false);  // not allowed now: nothing written
    CHECK_EQ(log.used(), 0u);
    const uint32_t p0 = sim::logFlashPrograms();
    log.update(true, false);  // page writes allowed (motor slow)
    CHECK_EQ(log.used(), 2u);
    CHECK_EQ(sim::logFlashPrograms() - p0, 2u);
    CHECK_EQ(log.firstSeq(), 1u);
    CHECK_EQ(log.lastSeq(), 2u);
    diag::DiagLog::Reader rd;
    rd.begin(log, 0);
    diag::Record r;
    char line[200];
    CHECK(rd.next(r));
    diag::DiagLog::format(r, line, sizeof line);
    CHECK(strncmp(line, "S,1,7,", 6) == 0);
    CHECK(strstr(line, ",15.000,12.300,12.280,-0.250,87.5,88,900,1000,charging,charging,1,1,0,0x008,31\n") != nullptr);
    CHECK(rd.next(r));
    diag::DiagLog::format(r, line, sizeof line);
    CHECK(strncmp(line, "E,2,7,", 6) == 0);
    CHECK(strstr(line, ",battery,kind=boot_estimate soc_before=99.0 soc_after=70.0 pack_v=11.800 current_a=-0.120 "
                       "cap_before=1000 cap_after=1000\n") != nullptr);
    CHECK(!rd.next(r));
  }
  {  // a restart finds the ring again, the numbers go on
    diag::DiagLog log;
    log.begin(8);
    CHECK_EQ(log.used(), 2u);
    CHECK_EQ(log.lastSeq(), 2u);
    log.event(diag::Ev::Mains, 1, 15000, 12300);
    log.update(true, true);
    CHECK_EQ(log.lastSeq(), 3u);
    diag::DiagLog::Reader rd;
    rd.begin(log, 3);
    diag::Record r;
    CHECK(rd.next(r));
    CHECK_EQ(r.seq, 3u);
    CHECK_EQ(r.boot, 8);
    CHECK(!rd.next(r));
  }
  {  // a power loss in the middle of a record: not valid after the restart, the next one goes behind it
    diag::DiagLog log;
    log.begin(9);
    log.event(diag::Ev::Cleared);
    sim::logFlashCutNextProgram(12);
    log.update(true, false);
    diag::DiagLog log2;
    log2.begin(10);
    CHECK_EQ(log2.used(), 3u);
    CHECK_EQ(log2.lastSeq(), 3u);
    log2.event(diag::Ev::Dropped, 1);
    log2.update(true, false);
    CHECK_EQ(log2.used(), 4u);
    diag::DiagLog::Reader rd;
    rd.begin(log2, 0);
    diag::Record r;
    uint32_t last = 0;
    while (rd.next(r)) last = r.seq;
    CHECK_EQ(last, 4u);
    CHECK_EQ(countLog(log2, diag::Type::Event, static_cast<int>(diag::Ev::Dropped)), 1u);
  }
  {  // full: the oldest sectors go, the numbers stay in order, a restart finds the same
    sim::logFlashReset();
    diag::DiagLog log;
    log.begin(1);
    const uint32_t n = log.capacity() + 1000;
    for (uint32_t i = 0; i < n; i++) {
      log.event(diag::Ev::Pump, static_cast<int16_t>(i & 7), static_cast<int16_t>((i + 1) & 7));
      log.update(true, true);
    }
    CHECK(log.used() <= log.capacity());
    CHECK(log.used() >= log.capacity() - (diag::DiagLog::ERASE_AHEAD + 1) * 128);
    CHECK_EQ(log.lastSeq(), n);
    CHECK_EQ(log.firstSeq(), n - log.used() + 1);
    diag::DiagLog::Reader rd;
    rd.begin(log, 0);
    diag::Record r;
    uint32_t prev = 0, count = 0;
    bool ordered = true;
    while (rd.next(r)) {
      if (prev && r.seq != prev + 1) ordered = false;
      prev = r.seq;
      count++;
    }
    CHECK(ordered);
    CHECK_EQ(count, log.used());
    CHECK_EQ(prev, n);
    diag::DiagLog log2;
    log2.begin(2);
    CHECK_EQ(log2.used(), log.used());
    CHECK_EQ(log2.lastSeq(), n);
    CHECK_EQ(log2.firstSeq(), log.firstSeq());
    // during slow motion (page writes only) the sectors erased ahead take the records; only when none is
    // left an erase runs then (a very long infusion)
    const uint32_t e0 = sim::logFlashErases();
    for (uint32_t i = 0; i < diag::DiagLog::ERASE_AHEAD * 128u; i++) {
      log2.event(diag::Ev::Pump, 1, 2);
      log2.update(true, false);
    }
    CHECK_EQ(sim::logFlashErases(), e0);
    CHECK_EQ(log2.queued(), 0);
    for (uint32_t i = 0; i < 300; i++) {
      log2.event(diag::Ev::Pump, 1, 2);
      log2.update(true, false);
    }
    CHECK(sim::logFlashErases() > e0);
    CHECK_EQ(log2.queued(), 0);
  }
  {  // the queue full: records dropped and counted, an event about it afterwards
    sim::logFlashReset();
    diag::DiagLog log;
    log.begin(3);
    for (uint32_t i = 0; i < diag::DiagLog::QUEUE + 5u; i++) log.event(diag::Ev::Pump, 1, 2);
    CHECK_EQ(log.queued(), diag::DiagLog::QUEUE);
    CHECK_EQ(log.dropped(), 5u);
    for (int k = 0; k < 40 && log.queued(); k++) log.update(true, true);
    for (int k = 0; k < 5; k++) log.update(true, true);
    CHECK_EQ(log.queued(), 0);
    CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Dropped)), 1u);
    CHECK_EQ(log.lastSeq(), diag::DiagLog::QUEUE + 1u);  // no gap in the numbers
  }
  {  // held while a dump reads: nothing written; cleared: only while erasing is allowed, numbers go on
    diag::DiagLog log;
    log.begin(4);
    const uint32_t used = log.used(), last = log.lastSeq();
    log.hold(true);
    log.event(diag::Ev::Pump, 1, 2);
    log.update(true, true);
    CHECK_EQ(log.used(), used);
    log.hold(false);
    log.update(true, true);
    CHECK_EQ(log.used(), used + 1);
    log.clear();
    log.update(true, false);
    CHECK(log.clearing());
    for (int k = 0; k < 400 && log.clearing(); k++) log.update(true, true);
    CHECK(!log.clearing());
    for (int k = 0; k < 3; k++) log.update(true, true);
    CHECK_EQ(log.used(), 1u);  // the "cleared" event
    CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Cleared)), 1u);
    CHECK(log.lastSeq() > last);
  }
}

// When the recorder samples (60 s, 10 s for 5 min after the boot, the adapter and the charger status)
// and which changes become events.
// The load cell in the diagnostic log (app/DiagLoadCell, decided by the user 2026-10-28): a gap without
// an alarm is noted (the first at once, more summed up every 10 s), E10 only after the doubled offline
// time (80 Hz 600 ms) and then with its cause; saturated samples name their cause too.
void testLoadCellDiag() {
  sim::logFlashReset();
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  CHECK_EQ(r->loadCell.offlineMs(), 600u);
  CHECK_EQ(r->loadCell.gapMs(), 100u);
  diag::DiagLog log;
  log.begin(1);
  diag::LoadCellWatch watch;
  const auto watchPass = [&] {
    watch.update(log, r->loadCell, r->alarms.active(AlarmId::SensorFault), r->motor.moving(), sim::now());
    log.update(true, true);
    return false;
  };
  const auto runFor = [&](uint32_t ms) { r->runUntil(watchPass, ms); };
  const auto events = [&](diag::Ev e) { return countLog(log, diag::Type::Event, static_cast<int>(e)); };
  // the text of the last event of this kind
  const auto lastText = [&](diag::Ev e) {
    static char line[160];
    line[0] = '\0';
    log.flush();
    diag::DiagLog::Reader rd;
    rd.begin(log, 0);
    diag::Record rec;
    while (rd.next(rec)) {
      if (rec.type == static_cast<uint8_t>(diag::Type::Event) && rec.code == static_cast<uint8_t>(e)) {
        diag::DiagLog::format(rec, line, sizeof line);
      }
    }
    return std::string(line);
  };
  CHECK(loadSyringe(*r));
  setProgram(*r, 5.0f, 120.0f);
  CHECK(r->pump.start());
  runFor(3000);
  CHECK_EQ(events(diag::Ev::LoadCellGap), 0u);  // the normal loop: no gap

  // 450 ms without a sample: below the doubled limit, no E10, one gap noted at once
  simworld::world().sensorOffline = true;
  runFor(450);
  simworld::world().sensorOffline = false;
  runFor(300);
  CHECK(r->pump.state() == PumpState::Running);
  CHECK(!r->alarms.active(AlarmId::SensorFault));
  CHECK_EQ(events(diag::Ev::LoadCellGap), 1u);
  const std::string gap = lastText(diag::Ev::LoadCellGap);
  CHECK(gap.find("count=1 ") != std::string::npos);
  CHECK(gap.find("nominal_hz=80 motor=1") != std::string::npos);
  const int gapMs = atoi(gap.c_str() + gap.find("gap_ms=") + 7);
  CHECK(gapMs >= 450 && gapMs <= 520);
  // two more short gaps within 10 s: summed up in one record after the 10 s
  for (int k = 0; k < 2; k++) {
    simworld::world().sensorOffline = true;
    runFor(200);
    simworld::world().sensorOffline = false;
    runFor(1500);
  }
  CHECK_EQ(events(diag::Ev::LoadCellGap), 1u);
  runFor(8000);
  CHECK_EQ(events(diag::Ev::LoadCellGap), 2u);
  CHECK(lastText(diag::Ev::LoadCellGap).find("count=2 ") != std::string::npos);

  // offline for good: E10 after the 600 ms, logged with its cause
  simworld::world().sensorOffline = true;
  const uint32_t t0 = sim::now();
  CHECK(r->runUntil([&] { watchPass(); return r->alarms.active(AlarmId::SensorFault); }, 1500));
  CHECK(r->loadCell.msSinceSample() >= 600u);              // not before the doubled limit
  CHECK(sim::now() - t0 + 13 + 2 * g_slice >= 600u);        // the last sample came up to a period before
  watchPass();
  CHECK_EQ(events(diag::Ev::LoadCell), 1u);
  const std::string e10 = lastText(diag::Ev::LoadCell);
  CHECK(e10.find("cause=no_sample ") != std::string::npos);
  const int since = atoi(e10.c_str() + e10.find("since_ms=") + 9);
  CHECK(since >= 600 && since <= 700);
  simworld::world().sensorOffline = false;
  runFor(500);
  r->alarms.acknowledge();
  CHECK(r->pump.resume());
  runFor(2000);
  CHECK_EQ(events(diag::Ev::LoadCell), 1u);  // logged once per alarm

  // saturated samples: E10 at once, named as such with the raw value at the rail
  simworld::world().sensorSaturated = true;
  CHECK(r->runUntil([&] { watchPass(); return r->alarms.active(AlarmId::SensorFault); }, 500));
  watchPass();
  simworld::world().sensorSaturated = false;
  CHECK_EQ(events(diag::Ev::LoadCell), 2u);
  const std::string sat = lastText(diag::Ev::LoadCell);
  CHECK(sat.find("cause=saturated ") != std::string::npos);
  CHECK(sat.find("raw=8388607 ") != std::string::npos || sat.find("raw=-8388608 ") != std::string::npos);
}

void testDiagRecorder() {
  sim::logFlashReset();
  diag::DiagLog log;
  log.begin(1);
  diag::Recorder rec;
  uint32_t t = 1000;
  rec.begin(log, t);
  diag::Inputs in;
  in.s.mains = true;
  in.s.battery = true;
  in.s.charger = 1;
  auto run = [&](uint32_t ms) {
    for (uint32_t k = 0; k < ms; k += 100) {
      t += 100;
      rec.update(in, t, nullptr);
      log.update(true, true);
    }
  };
  const auto samples = [&] { return countLog(log, diag::Type::Sample); };
  rec.update(in, t, nullptr);
  log.update(true, true);
  CHECK_EQ(samples(), 1u);  // at once
  run(diag::Recorder::FAST_FOR_MS);
  CHECK_EQ(samples(), 30u);  // every 10 s for 5 min (0 ... 290 s)
  run(10 * 60000);
  CHECK_EQ(samples(), 40u);  // then every 60 s
  in.s.mains = false;  // the adapter pulled: an event, a sample at once, 10 s again
  run(100);
  CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Mains)), 1u);
  CHECK_EQ(samples(), 41u);
  run(60000);
  CHECK_EQ(samples(), 47u);
  in.s.charger = 2;  // the charger status
  in.pumpState = static_cast<uint8_t>(PumpState::Ready);
  in.faults = pwrfault::CHARGER;
  run(100);
  CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Charger)), 1u);
  CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Pump)), 1u);
  CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Faults)), 1u);
  run(5000);
  CHECK_EQ(countLog(log, diag::Type::Event, static_cast<int>(diag::Ev::Faults)), 1u);  // only new bits
}

// No battery on mains (first board 2026-10-28): the charger keeps BAT_POS and the INA226 at about
// 12.5 V while it looks for one (STAT blinks). After 30 s "Akku nicht erkannt" (E40) with its notice;
// a BMS that holds charging (the node at or below 12.3 V) is no missing battery; a battery plugged
// again is estimated from its own voltage.
void testBatteryAbsentOnMains() {
  {
    std::unique_ptr<Rig> r = powerRig(60.0, true);
    r->step(3000);
    CHECK(r->power.batteryPresent());
    simpower::setBatteryConnected(false);
    r->step(20000, 20);
    CHECK(r->power.batteryPresent());  // not yet
    CHECK_NEAR(simpower::batPosV(), 12.6, 0.01);
    r->step(15000, 20);
    CHECK(!r->power.batteryPresent());
    CHECK(r->power.charge() == ChargeUi::NoBattery);
    CHECK_EQ(r->power.percent(), -1);
    CHECK(r->power.rawFaults() & pwrfault::NO_BATTERY);
    CHECK(!(r->power.rawFaults() & pwrfault::CHARGER));
    r->step(PowerAlarms::PROBLEM_CONFIRM_MS + 1000, 20);
    CHECK(r->lastNotice == PowerNotice::NoBattery);
    // plugged again: found, charged, estimated from its own voltage (60 %, not the 12.6 V of before)
    simpower::setBatteryConnected(true);
    r->step(8000, 20);
    CHECK(r->power.batteryPresent());
    CHECK(r->power.charge() == ChargeUi::Charging);
    CHECK(r->power.percent() >= 50 && r->power.percent() <= 75);
  }
  {  // the BMS holds charging on a full battery: no missing battery
    std::unique_ptr<Rig> r = powerRig(97.0, true, [] { simpower::power().bmsChargeHold = true; });
    r->step(120000, 20);
    CHECK(r->power.batteryPresent());
    CHECK(r->power.charge() == ChargeUi::Idle);
    CHECK_EQ(r->powerNotices, 0);
  }
}

// The boot estimate only raises the saved state (decided by the user 2026-10-28): off, the battery
// cannot lose charge, a lower voltage is the BMS diode (first board: 67 % read instead of about 88 %).
// Charged while off it is taken; unknown it is taken; a battery found again is estimated both ways.
void testBootEstimateOnlyRaises() {
  const auto inputs = [](float v, float a, uint32_t now) {
    PowerInputs in;
    in.mainsAdc = false;
    in.vbatAdcV = v;
    in.inaOnline = v > 5.0f;
    in.inaBusV = v;
    in.inaCurrentA = a;
    in.inaSamples = now / 282 + 1;
    in.inaSampleMs = now;
    in.charge = ChargeStat::NotCharging;
    return in;
  };
  const auto run = [&](PowerManager& pm, float v, float a, uint32_t from, uint32_t to) {
    for (uint32_t t = from; t < to; t += 100) pm.update(inputs(v, a, t), t);
  };
  BatteryNv nv;
  nv.capacityMah = 1000.0f;
  {  // lower (the diode): the saved 88 % stay
    PowerManager pm;
    nv.socPct = 88.0f;
    pm.begin(inputs(11.78f, 0.05f, 1000), nv);
    run(pm, 11.78f, 0.05f, 1000, 4000);
    CHECK_NEAR(pm.battery().socPct(), 88.0, 0.5);
  }
  {  // higher (charged while off): taken
    PowerManager pm;
    nv.socPct = 60.0f;
    pm.begin(inputs(12.30f, 0.0f, 1000), nv);
    run(pm, 12.30f, 0.0f, 1000, 4000);
    CHECK_NEAR(pm.battery().socPct(), Battery::socFromPack(12.30f, 0.0f), 0.5);
  }
  {  // unknown: taken
    PowerManager pm;
    nv.socPct = -1.0f;
    pm.begin(inputs(11.78f, 0.05f, 1000), nv);
    run(pm, 11.78f, 0.05f, 1000, 4000);
    CHECK_NEAR(pm.battery().socPct(), Battery::socFromPack(11.78f, 0.05f), 0.5);
  }
  {  // a battery found again after "no battery": lower as well
    PowerManager pm;
    nv.socPct = 97.0f;
    pm.begin(inputs(2.0f, 0.0f, 1000), nv);
    run(pm, 2.0f, 0.0f, 1000, 3000);
    CHECK(!pm.batteryPresent());
    run(pm, 11.50f, 0.05f, 3000, 8000);
    CHECK(pm.batteryPresent());
    CHECK_NEAR(pm.battery().socPct(), Battery::socFromPack(11.50f, 0.05f), 0.5);
  }
}

// The boot estimate on the adapter, the limit of the charging voltage and the capacity from a whole charge
// (2026-11-15, first board: the adapter plugged without the battery made 97 % of the saved 60 %; the pump
// then ran empty at a shown 70 %; the capacity learnt from that came out too small).
// "Rot/Grün tauschen" (service, 2026-11-28): the colours change lines, the lit colour stays lit.
void testLedSwap() {
  Indicators ind;
  static bool xp = false;  // P17 of the expander
  ind.begin();
  ind.setRedWriter([](bool on) { xp = on; });
  ind.setColorsSwapped(false);
  ind.setGreen(true);
  CHECK(sim::outputLevel(pins::LED_GREEN) == cfg::LED_PWM_GP1_GREEN);
  CHECK(!xp);
  ind.setColorsSwapped(true);
  CHECK(ind.green() && !ind.red());
  CHECK(sim::outputLevel(pins::LED_GREEN) == 0);
  CHECK(xp);                                       // green now on P17
  ind.setGreen(false);
  ind.setRed(true);
  CHECK(sim::outputLevel(pins::LED_GREEN) == cfg::LED_PWM_GP1_RED);
  CHECK(!xp);
  ind.setColorsSwapped(false);
  CHECK(sim::outputLevel(pins::LED_GREEN) == 0);
  CHECK(xp);
  ind.setRed(false);
  CHECK(!xp);
}

void testBatteryTrust() {
  const auto inputs = [](bool mains, ChargeStat st, float v, float a, uint32_t now) {
    PowerInputs in;
    in.mainsAdc = mains;
    in.vbatAdcV = v;
    in.inaOnline = true;
    in.inaBusV = v;
    in.inaCurrentA = a;
    in.inaSamples = now / 282 + 1;
    in.inaSampleMs = now;
    in.charge = st;
    return in;
  };
  const auto run = [&](PowerManager& pm, bool mains, ChargeStat st, float v, float a, uint32_t from, uint32_t to) {
    for (uint32_t t = from; t < to; t += 100) pm.update(inputs(mains, st, v, a, t), t);
  };
  BatteryNv nv;
  nv.capacityMah = 1000.0f;
  {  // the adapter without the battery: STAT not known, then blinking, 12.52 V at 0 A: the saved 60 % stay
    PowerManager pm;
    nv.socPct = 59.7f;
    pm.begin(inputs(true, ChargeStat::Unknown, 12.52f, 0.0f, 1000), nv);
    run(pm, true, ChargeStat::Unknown, 12.52f, 0.0f, 1000, 5000);
    CHECK_NEAR(pm.battery().socPct(), 59.7, 0.1);
    run(pm, true, ChargeStat::Fault, 12.52f, 0.0f, 5000, 25000);
    CHECK_NEAR(pm.battery().socPct(), 59.7, 0.1);
    CHECK_EQ(pm.percent(), 60);
    // the battery back, at 10.83 V and charging: the estimate is lower, the counter goes on from 60 %
    run(pm, true, ChargeStat::Charging, 10.83f, -0.565f, 25000, 35000);
    CHECK(pm.battery().socPct() > 59.7f && pm.battery().socPct() < 60.5f);
  }
  {  // unknown before: it stays unknown while the voltage is not the pack's
    PowerManager pm;
    nv.socPct = -1.0f;
    pm.begin(inputs(true, ChargeStat::Unknown, 12.52f, 0.0f, 1000), nv);
    run(pm, true, ChargeStat::Fault, 12.52f, 0.0f, 1000, 20000);
    CHECK(!pm.battery().known());
    CHECK_EQ(pm.percent(), -1);
  }
  {  // charged while off, the charger rests (STAT steady high): the voltage is the pack's, taken
    PowerManager pm;
    nv.socPct = 60.0f;
    pm.begin(inputs(true, ChargeStat::Unknown, 12.30f, 0.0f, 1000), nv);
    run(pm, true, ChargeStat::Unknown, 12.30f, 0.0f, 1000, 3500);
    CHECK_NEAR(pm.battery().socPct(), 60.0, 0.1);  // waits for STAT
    run(pm, true, ChargeStat::NotCharging, 12.30f, 0.0f, 3500, 5000);
    CHECK_NEAR(pm.battery().socPct(), Battery::socFromPack(12.30f, 0.0f), 0.5);
  }
  {  // charged while off and still charging: taken with the charging current
    PowerManager pm;
    nv.socPct = 40.0f;
    pm.begin(inputs(true, ChargeStat::Unknown, 12.20f, -0.565f, 1000), nv);
    run(pm, true, ChargeStat::Unknown, 12.20f, -0.565f, 1000, 2000);
    CHECK_NEAR(pm.battery().socPct(), Battery::socFromPack(12.20f, -0.565f), 1.0);
  }
  {  // the limit of the charging voltage: 97 % counted, but 10.83 V at the full charging current
    PowerManager pm;
    nv.socPct = 97.4f;
    pm.begin(inputs(true, ChargeStat::Charging, 10.83f, -0.565f, 1000), nv);
    run(pm, true, ChargeStat::Charging, 10.83f, -0.565f, 1000, 15000);
    CHECK(pm.battery().socPct() > 97.0f);  // not before the voltage has settled
    CHECK(pm.percent() >= 97);
    run(pm, true, ChargeStat::Charging, 10.83f, -0.565f, 15000, 30000);
    CHECK(pm.battery().socPct() < 46.0f && pm.battery().socPct() > 40.0f);
    CHECK(pm.percent() <= 46);  // the display follows although it charges
    // the tapering end of the charge (below the full current): no limit
    PowerManager pm2;
    nv.socPct = 97.4f;
    pm2.begin(inputs(true, ChargeStat::Charging, 12.58f, -0.20f, 1000), nv);
    run(pm2, true, ChargeStat::Charging, 12.58f, -0.20f, 1000, 40000);
    CHECK(pm2.battery().socPct() > 97.0f);
  }
  {  // a counter that fits its voltage is left alone (a common LiPo at 50 %: 11.6 V while charging)
    PowerManager pm;
    nv.socPct = 50.0f;
    pm.begin(inputs(true, ChargeStat::Charging, 11.61f, -0.565f, 1000), nv);
    run(pm, true, ChargeStat::Charging, 11.61f, -0.565f, 1000, 61000);
    // the boot estimate (50.9 % from this voltage) and the counted charge (0.9 %), nothing taken off
    CHECK_NEAR(pm.battery().socPct(), Battery::socFromPack(11.61f, -0.565f) + 0.565 * 60.0 / 3.6 / 10.0, 0.3);
  }
  // --- capacity from a whole charge ---
  CHECK_EQ(sizeof(BatteryNv), 24u);
  {
    Battery b;
    BatteryNv start;
    start.capacityMah = 951.0f;
    start.socPct = 3.0f;
    b.begin(start);
    b.setEmpty();
    b.integrate(-0.565f, static_cast<uint32_t>(600.0f / 565.0f * 3600000.0f));  // 600 mAh in
    CHECK_NEAR(b.sinceEmptyMah(), 600.0, 1.0);
    // kept over a restart
    BatteryNv saved = b.nv();
    CHECK_EQ(saved.emptySeen, Battery::EMPTY_SEEN);
    CHECK_EQ(saved.sinceEmptyMah, 600);
    Battery c;
    c.begin(saved);
    c.integrate(-0.565f, static_cast<uint32_t>(584.0f / 565.0f * 3600000.0f));  // 1184 mAh in all
    CHECK_NEAR(c.socPct(), 100.0, 0.01);  // the counter stopped at its 951 mAh long before
    c.setFull();
    CHECK_NEAR(c.capacityMah(), 951.0 + 0.5 * (1184.0 * Battery::CHARGE_EFF - 951.0), 2.0);
    CHECK_NEAR(c.socPct(), 100.0, 0.01);
    CHECK_EQ(c.nv().emptySeen, 0);
    const float cap = c.capacityMah();
    c.setFull();  // a top-up: nothing learnt again
    CHECK_NEAR(c.capacityMah(), cap, 0.01);
  }
  {  // a short charge after an "empty" (far below the allowed range): nothing learnt
    Battery b;
    b.begin(BatteryNv());
    b.estimateFromVoltage(10.0f, 0.0f, false);
    b.setEmpty();
    b.integrate(-0.565f, 600000);  // 94 mAh
    b.setFull();
    CHECK_NEAR(b.capacityMah(), 1000.0, 0.01);
  }
  {  // old padding of the record (not the marker): no anchor
    BatteryNv old;
    old.socPct = 50.0f;
    old.emptySeen = 1;
    old.sinceEmptyMah = 900;
    Battery b;
    b.begin(old);
    b.setFull();
    CHECK_NEAR(b.capacityMah(), 1000.0, 0.01);
  }
  {  // net discharge since "full": a charge in between does not count twice
    Battery b;
    b.begin(BatteryNv());
    b.setFull();
    b.integrate(1.0f, 1080000);   // 300 mAh out
    b.integrate(-1.0f, 720000);   // 200 mAh in
    b.integrate(1.0f, 2880000);   // 800 mAh out: 900 mAh net
    b.setEmpty();
    CHECK_NEAR(b.capacityMah(), 1000.0 + 0.2 * (900.0 - 1000.0), 0.5);
  }
  {  // the whole pump: the adapter plugged without the battery shows no state; the battery back (30 %)
     // is estimated from its own voltage
    std::unique_ptr<Rig> r = powerRig(30.0, true, [] { simpower::setBatteryConnected(false); });
    r->step(10000, 20);
    CHECK_EQ(r->power.percent(), -1);
    simpower::setBatteryConnected(true);
    r->step(8000, 20);
    CHECK(r->power.charge() == ChargeUi::Charging);
    CHECK(r->power.percent() >= 22 && r->power.percent() <= 38);
  }
}

void testPowerFaults() {
  {  // blown fuse with the adapter: VBAT_SENSE sees the pack, behind the fuse only the charger output
    std::unique_ptr<Rig> r = powerRig(60.0, true);
    r->step(2000);
    CHECK_EQ(r->power.rawFaults() & ~pwrfault::INA_STALE, 0);
    simpower::power().fuseBlown = true;
    r->step(16000, 20);  // the blinking STAT (3 phases), then 10 s
    CHECK(r->power.rawFaults() & pwrfault::FUSE);
    CHECK(!(r->power.rawFaults() & pwrfault::MISMATCH));
  }
  {  // INA226 missing: the ADC gives the voltage, the state of charge is still known
    std::unique_ptr<Rig> r = powerRig(60.0, false, [] { sim::i2cSetAbsent(pins::I2C_INA226, true); });
    r->step(3000);
    CHECK(r->power.rawFaults() & pwrfault::INA_STALE);
    CHECK(r->power.percent() >= 50 && r->power.percent() <= 70);
    CHECK_EQ(r->power.faults() & pwrfault::INA_STALE, 0);  // the service sees it after REPORT_MS
    r->step(60000, 50);
    CHECK(r->power.faults() & pwrfault::INA_STALE);
  }
  {  // INA226 and ADC disagree (an offset on VBAT_SENSE)
    std::unique_ptr<Rig> r = powerRig(60.0, false);
    r->step(2000);
    sim::setAnalog(pins::VBAT_SENSE, static_cast<int>((simpower::batPosV() + 1.0) / (1220.0 / 220.0) / 3.3 * 4095.0));
    r->step(12000, 20);
    CHECK(r->power.rawFaults() & pwrfault::MISMATCH);
    sim::setAnalog(pins::VBAT_SENSE, -1);
  }
  {  // "adapter plugged" (VIN_SENSE), but the battery discharges
    std::unique_ptr<Rig> r = powerRig(60.0, false);
    sim::setAnalog(pins::VIN_SENSE, static_cast<int>(15.0 / (1220.0 / 220.0) / 3.3 * 4095.0));
    r->step(35000, 20);
    CHECK(r->power.mains());
    CHECK(r->power.rawFaults() & pwrfault::MAINS_NOT_SUPPLYING);
    sim::setAnalog(pins::VIN_SENSE, -1);
  }
  {  // "charging", but the voltage falls
    std::unique_ptr<Rig> r = powerRig(60.0, true);
    r->step(2000);
    for (int i = 0; i < 11; i++) {
      simpower::power().socPct -= 3.0;  // faster than the charger fills it
      r->step(60000, 50);
    }
    CHECK(simpower::power().charger == simpower::Charger::Charging);
    CHECK(r->power.rawFaults() & pwrfault::CHARGING_FALLS);
  }
}


// --- Power on and off (app/PowerFlow) ------------------------------------------------------------

void testChargeDisplay() {
  RigOptions o;
  o.chargeMode = true;
  {  // cold start with the adapter: only the charge display, nothing moves, short plug beep
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(r->flow.mode() == AppMode::ChargeOnly);
    CHECK(!r->pump.started());
    // the first sample after the reset (the pad pull-down drained the 100 nF at the sense pins)
    CHECK_NEAR(r->powerMonitor.vinV(), simpower::power().adapterV, 0.3);
    CHECK_NEAR(r->powerMonitor.vbatV(), simpower::batPosV(), 0.3);
    r->step(5000);
    CHECK_EQ(simpower::power().buzzerPulses, 1);  // short plug beep when adapter plugged while off
    CHECK(simpower::power().buzzerFirstLenMs >= cfg::PLUG_BEEP_MS &&
          simpower::power().buzzerFirstLenMs <= cfg::PLUG_BEEP_MS + 2 * g_slice);
    CHECK_EQ(simworld::world().moveStarts, 0);
    CHECK(!r->grippers.attached(0) && !r->grippers.attached(1));
    CHECK(!simpower::power().alarmArmed);
    CHECK(simpower::power().wdtEnabled == cfg::EXT_WATCHDOG_ENABLE);
    // only the power key switches the pump on (decided by the user 2026-10-23) and plays the startup tune
    const uint32_t pulsesBeforeOn = simpower::power().buzzerPulses;
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    r->step(450);
    CHECK(r->flow.mode() == AppMode::Normal);
    CHECK(r->pump.started());
    CHECK(simpower::power().on);
    CHECK_EQ(r->powerAsks, 0);
    CHECK_EQ(simpower::power().buzzerPulses, pulsesBeforeOn + 3);
    CHECK(simpower::power().buzzerLastLenMs >= cfg::TUNE_LONG_MS &&
          simpower::power().buzzerLastLenMs <= cfg::TUNE_LONG_MS + 2 * g_slice);
    CHECK_EQ(simpower::power().buzzerLastFreqHz, cfg::TUNE_FREQ_HIGH);
    CHECK(boot(*r));
  }
  {  // switched off with the adapter, JP_AUTOON open (the first board): the shutdown tune, the charge
     // display for CHARGE_SHOW_MS in the same run; the charger does not charge here (a fault): off for real
     // after CHARGE_IDLE_OFF_MS (no reboot, decided by the user 2026-10-28); the LTC2955 stays off with
     // the adapter
    std::unique_ptr<Rig> r = makeRig();
    CHECK(r->flow.mode() == AppMode::Normal);  // without JP_AUTOON a cold start comes from the key
    CHECK(boot(*r));
    CHECK(loadSyringe(*r));
    r->step(400);  // let clampedTone() finish before counting shutdown pulses
    const uint32_t reboots = sim::rebootRequests();
    const uint32_t offs = r->storage.counters().orderlyOffs;
    const uint32_t pulsesBeforeOff = simpower::power().buzzerPulses;
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    CHECK(r->runUntil([&] { return r->flow.mode() == AppMode::ChargeOnly; }, 3000));
    CHECK(r->flow.chargeAfterOff());
    CHECK_EQ(simpower::power().buzzerPulses, pulsesBeforeOff + 3);  // the shutdown tune, reverse order
    CHECK_EQ(simpower::power().buzzerLastFreqHz, cfg::TUNE_FREQ_LOW);
    CHECK(simpower::power().on);
    CHECK(!simpower::power().alarmArmed);
    CHECK_EQ(r->storage.counters().orderlyOffs, offs + 1);
    const uint32_t moves = simworld::world().moveStarts;
    const uint32_t pulses = simpower::power().buzzerPulses;
    simpower::power().chargerFault = true;  // STAT blinks: nothing to count
    r->step(cfg::CHARGE_SHOW_MS - 1000);
    CHECK(simpower::power().on);
    CHECK(r->flow.mode() == AppMode::ChargeOnly);
    CHECK(!r->indicators.green() && !r->indicators.red());  // the LED is off
    CHECK(r->runUntil([&] { return !simpower::power().on; }, cfg::CHARGE_IDLE_OFF_MS + 8000));  // the blinking STAT is seen after about 3 s
    CHECK(!simpower::power().on);
    CHECK(simpower::power().lastOff == simpower::OffReason::Kill);
    CHECK(r->flow.offReason() == OffReason::ChargeTimeout);
    CHECK_EQ(sim::rebootRequests(), reboots);
    CHECK_EQ(simworld::world().moveStarts, moves);
    CHECK_EQ(simpower::power().buzzerPulses, pulses);        // silent
    CHECK_EQ(r->storage.counters().orderlyOffs, offs + 1);  // counted once
    r->step(5000);
    CHECK(!simpower::power().on);
  }
  {  // switched off with the adapter while charging (decided by the user 2026-10-31): after CHARGE_SHOW_MS the
     // display goes dark and the pump counts the charge; a key shows it again; off when the charger is full
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simpower::power().socPct = 90.0;
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    CHECK(r->runUntil([&] { return r->flow.mode() == AppMode::ChargeOnly; }, 3000));
    CHECK(!r->flow.chargeDark());
    r->step(cfg::CHARGE_SHOW_MS + 500);
    CHECK(simpower::power().on);
    CHECK(r->flow.chargeDark());
    CHECK(r->power.charge() == ChargeUi::Charging);
    const float before = r->power.battery().socPct();
    const uint32_t moves = simworld::world().moveStarts;
    r->step(60000);
    CHECK(simpower::power().on);
    CHECK(r->power.battery().socPct() > before + 0.5f);  // counted while dark (0.58 A, 1 min: about 1 %)
    // a key: shown again, dark again after CHARGE_SHOW_MS
    sim::keyDown(Key::Ok);
    r->step(80);
    sim::keyUp(Key::Ok);
    r->step(200);
    CHECK(!r->flow.chargeDark());
    r->step(cfg::CHARGE_SHOW_MS + 500);
    CHECK(r->flow.chargeDark());
    // the charger finishes: full, then off for real; the state saved at 100 %
    simpower::power().socPct = 99.7;
    CHECK(r->runUntil([&] { return !simpower::power().on; }, 60u * 60u * 1000u, 20));
    CHECK(r->flow.offReason() == OffReason::ChargeDone);
    CHECK_EQ(simworld::world().moveStarts, moves);
    BatteryNv nv;
    CHECK(r->storage.loadBattery(nv));
    CHECK_NEAR(nv.socPct, 100.0, 0.5);
  }
  {  // pulled while dark: off at once (as before)
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simpower::power().socPct = 60.0;
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    CHECK(r->runUntil([&] { return r->flow.mode() == AppMode::ChargeOnly; }, 3000));
    r->step(cfg::CHARGE_SHOW_MS + 500);
    CHECK(r->flow.chargeDark());
    simpower::setAdapter(0.0f);
    CHECK(r->runUntil([&] { return !simpower::power().on; }, 5000));
    CHECK(r->flow.offReason() == OffReason::ChargeUnplugged);
    simpower::setAdapter(15.0f);
  }
  {  // the power key in that charge display: a fresh start (reboot). The key still held after the reboot
     // (the LTC2955 keeps ~INT low while it is held) is no new press, or it would switch off again.
    std::unique_ptr<Rig> r = makeRig();
    CHECK(boot(*r));
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    CHECK(r->runUntil([&] { return r->flow.mode() == AppMode::ChargeOnly; }, 3000));
    r->step(2000);
    const uint32_t reboots = sim::rebootRequests();
    simpower::setPowerKey(true);  // and held
    CHECK(r->runUntil([&] { return sim::rebootRequests() > reboots; }, 1000));
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::SOFT_RESET);
    CHECK(r2->flow.mode() == AppMode::Normal);
    CHECK(r2->pump.started());
    CHECK(r2->expander.powerKeyDown());
    r2->step(600);  // still held
    simpower::setPowerKey(false);
    r2->step(500);
    CHECK_EQ(r2->powerPresses, 0);
    CHECK(r2->flow.mode() == AppMode::Normal);
    CHECK(simpower::power().on);
    CHECK(boot(*r2));
    // the next press switches off again, into the charge display
    simpower::setPowerKey(true);
    r2->step(80);
    simpower::setPowerKey(false);
    CHECK(r2->runUntil([&] { return r2->flow.mode() == AppMode::ChargeOnly; }, 3000));
    CHECK_EQ(r2->powerPresses, 1);
  }
  {  // every other key shows the charge display CHARGE_SHOW_MS again; without one it goes dark while charging
     // and ends when the charger stops (JP_AUTOON)
    std::unique_ptr<Rig> r = makeRig(o);
    CHECK(r->flow.mode() == AppMode::ChargeOnly);
    r->step(cfg::CHARGE_SHOW_MS - 2000);
    sim::keyDown(Key::Ok);
    r->step(100);
    sim::keyUp(Key::Ok);
    r->step(cfg::CHARGE_SHOW_MS - 1000);
    CHECK(simpower::power().on);
    CHECK(r->flow.mode() == AppMode::ChargeOnly);
    CHECK(!r->pump.started());
    CHECK(!r->flow.chargeDark());
    r->step(2000);
    CHECK(simpower::power().on);
    CHECK(r->flow.chargeDark());
    simpower::power().chargerFault = true;
    CHECK(r->runUntil([&] { return !simpower::power().on; }, cfg::CHARGE_IDLE_OFF_MS + 8000));  // the blinking STAT is seen after about 3 s
    CHECK(r->flow.offReason() == OffReason::ChargeTimeout);
    simpower::power().chargerFault = false;
  }
  {  // with JP_AUTOON: a plain software reboot with the adapter (no request) starts normally
    std::unique_ptr<Rig> r = makeRig(o);
    std::unique_ptr<Rig> r3 = rebootRig(r, RP2040::SOFT_RESET);
    CHECK(r3->flow.mode() == AppMode::Normal);
  }
  {  // the adapter pulled in the charge display: off after CHARGE_UNPLUG_MS (the LTC2955 would stay on)
    std::unique_ptr<Rig> r = makeRig(o);
    r->step(1000);
    simpower::setAdapter(0.0f);
    r->step(1000);
    CHECK(simpower::power().on);
    r->step(PowerFlow::CHARGE_UNPLUG_MS + 1500);
    CHECK(!simpower::power().on);
    CHECK(r->flow.offReason() == OffReason::ChargeUnplugged);
  }
  {  // cold start on the battery: normal
    RigOptions b = o;
    b.beforeBegin = [] { simpower::setAdapter(0.0f); };
    std::unique_ptr<Rig> r = makeRig(b);
    CHECK(r->flow.mode() == AppMode::Normal);
    CHECK(boot(*r));
  }
}

// Park position on the power key (decided by the user 2026-10-29): without a syringe the head drives to
// the left end switch after the saving, then the pump switches off; the key again stops it at once; with
// the setting off or a syringe loaded it switches off where it stands.
void testPark() {
  const simpower::Power& pw = simpower::power();
  const auto pressPower = [](Rig& r) {
    simpower::setPowerKey(true);
    r.step(80);
    simpower::setPowerKey(false);
  };
  {  // parks, then off
    RigOptions o;
    o.park = true;
    std::unique_ptr<Rig> r = makeRig(o);
    simpower::setAdapter(0.0f);
    simworld::world().leftLimitMm = -90.0;  // the travel of the real device
    simworld::world().leftReleaseMm = 1.5;  // the lever frees 1.5 mm later (first board: E22 at the next start)
    CHECK(boot(*r));
    CHECK(simworld::headMm() > -1.0);
    CHECK_EQ(Settings::defaults().parkOff, 0);  // on by default
    pressPower(*r);
    r->step(300);
    CHECK(r->flow.parking());
    CHECK(pw.on);
    CHECK(r->runUntil([&] { return !pw.on; }, 70000));  // 90 mm at 2 mm/s
    // off the switch again: free plus PARK_CLEAR_MM
    CHECK_NEAR(simworld::headMm(), -90.0 + 1.5 + cfg::PARK_CLEAR_MM, 0.1);
    CHECK(!simworld::world().leftPressed);
    CHECK(!r->flow.parking());
    const SettingsData& s = r->settings.data();
    for (uint8_t i = 0; i < 2; i++) {  // the arms closed at the end
      CHECK_EQ(r->grippers.angle(i), s.servoClosed[i]);
      CHECK_NEAR(simworld::world().servoDeg[i], s.servoClosed[i], 1.0);
    }
    // the next start: the arms open first, then it homes from the park position
    r->step(3000);
    sim::powerOnReset();
    simpower::setPowerKey(true);
    r->step(100);
    simpower::setPowerKey(false);
    CHECK(pw.on);
    const uint32_t gripped = simworld::world().retractStartsGripped;
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::PWRON_RESET);
    CHECK(boot(*r2));  // no E22: the head did not start on the switch
    CHECK(r2->pump.state() == PumpState::NoSyringe);
    CHECK_EQ(simworld::world().retractStartsGripped, gripped);
    CHECK(simworld::headMm() > -1.0);
  }
  {  // the key again: off at once where the head is
    RigOptions o;
    o.park = true;
    std::unique_ptr<Rig> r = makeRig(o);
    simpower::setAdapter(0.0f);
    CHECK(boot(*r));
    pressPower(*r);
    r->step(1500);
    CHECK(r->flow.parking());
    pressPower(*r);
    CHECK(r->runUntil([&] { return !pw.on; }, 3000));
    const double head = simworld::headMm();
    CHECK(head < -2.0 && head > -20.0);
    CHECK_EQ(r->grippers.angle(0), r->settings.data().servoOpen[0]);  // skipped: the arms as they were
  }
  {  // setting off: no motion
    std::unique_ptr<Rig> r = makeRig();  // parkOff = 1
    simpower::setAdapter(0.0f);
    CHECK(boot(*r));
    const double head = simworld::headMm();
    pressPower(*r);
    CHECK(r->runUntil([&] { return !pw.on; }, 3000));
    CHECK_NEAR(simworld::headMm(), head, 0.01);
  }
  {  // a syringe loaded: never parks (it would push the plunger)
    RigOptions o;
    o.park = true;
    std::unique_ptr<Rig> r = makeRig(o);
    simpower::setAdapter(0.0f);
    CHECK(loadSyringe(*r));
    const double head = simworld::headMm();
    pressPower(*r);
    r->step(300);
    CHECK(!r->flow.parking());
    CHECK(r->runUntil([&] { return !pw.on; }, 3000));
    CHECK_NEAR(simworld::headMm(), head, 0.01);
  }
}

// "OK Ausschalten" on the empty-syringe screen (decided by the user 2026-10-31): the normal unloading, but
// after the removal no homing; the pump parks (setting on) and switches off, with the setting off it
// switches off where the head stands after the retract.
void testUnloadThenOff() {
  const simpower::Power& pw = simpower::power();
  {  // parks, then off
    RigOptions o;
    o.park = true;
    std::unique_ptr<Rig> r = makeRig(o);
    simpower::setAdapter(0.0f);
    simworld::world().leftLimitMm = -90.0;
    CHECK(loadSyringe(*r));
    CHECK(r->pump.beginUnload(true));
    CHECK(r->pump.offAfterUnload());
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    r->step(2000);
    CHECK(r->flow.mode() == AppMode::Normal);  // waits for the syringe
    CHECK(pw.on);
    simworld::removeSyringe();
    bool homed = false;
    CHECK(r->runUntil([&] {
      homed = homed || r->pump.unloadStep() == UnloadStep::Homing || r->motor.homing();
      return r->flow.parking();
    }, cfg::UNLOAD_REMOVED_MS + 1000));
    CHECK(!homed);  // no homing before the park move
    CHECK_EQ(r->pump.state(), PumpState::NoSyringe);
    CHECK(!r->pump.offAfterUnload());
    CHECK_EQ(r->flow.offReason(), OffReason::AfterUnload);
    CHECK(r->runUntil([&] { return !pw.on; }, 70000));
    CHECK(simworld::headMm() < -85.0);  // at the left end switch (backed off)
    CHECK(!simworld::world().leftPressed);
    for (uint8_t i = 0; i < 2; i++) CHECK_EQ(r->grippers.angle(i), r->settings.data().servoClosed[i]);
  }
  {  // setting off: off where the head stands
    std::unique_ptr<Rig> r = makeRig();  // parkOff = 1
    simpower::setAdapter(0.0f);
    CHECK(loadSyringe(*r));
    CHECK(r->pump.beginUnload(true));
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    const double head = simworld::headMm();
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return !pw.on; }, cfg::UNLOAD_REMOVED_MS + 5000));
    CHECK(!r->flow.parking());
    CHECK_NEAR(simworld::headMm(), head, 0.01);
  }
  {  // the normal unloading still homes and stays on
    std::unique_ptr<Rig> r = makeRig();
    simpower::setAdapter(0.0f);
    CHECK(loadSyringe(*r));
    CHECK(r->pump.beginUnload());
    CHECK(!r->pump.offAfterUnload());
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::WaitRemoval; }, 10000));
    simworld::removeSyringe();
    CHECK(r->runUntil([&] { return r->pump.unloadStep() == UnloadStep::Homing; }, cfg::UNLOAD_REMOVED_MS + 1000));
    CHECK(r->runUntil([&] { return r->pump.state() == PumpState::NoSyringe; }, 70000));
    r->step(500);
    CHECK(r->flow.mode() == AppMode::Normal);
    CHECK(pw.on);
  }
}

void testSwitchOff() {
  const simpower::Power& pw = simpower::power();
  {  // without an infusion: off at once, in order
    std::unique_ptr<Rig> r = makeRig();
    simpower::setAdapter(0.0f);  // with the adapter: the charge display instead (testChargeDisplay)
    r->step(1000);
    CHECK(loadSyringe(*r));
    r->step(400);  // let clampedTone() finish before counting shutdown pulses
    const uint32_t offs = r->storage.counters().orderlyOffs;
    const uint32_t pulsesBeforeOff = pw.buzzerPulses;
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    CHECK(r->runUntil([&] { return !pw.on; }, 3000));
    CHECK_EQ(pw.buzzerPulses, pulsesBeforeOff + 3);  // shutdown tune played before power off
    CHECK(pw.buzzerLastLenMs >= cfg::TUNE_LONG_MS && pw.buzzerLastLenMs <= cfg::TUNE_LONG_MS + 2 * g_slice);
    CHECK_EQ(pw.buzzerLastFreqHz, cfg::TUNE_FREQ_LOW);  // reverse tone order on shutdown
    CHECK_EQ(r->powerAsks, 0);
    CHECK_EQ(r->storage.counters().orderlyOffs, offs + 1);
    CHECK(!pw.wdtEnabled);
    CHECK_EQ(pw.powerFailBeepMs, 0);
    JournalState j;
    JournalProgress jp;
    Storage again;
    again.begin(r->fram);
    CHECK(again.bootJournal(j, jp));
    CHECK_EQ(j.cleanOff, 1);
  }
  {  // during an infusion: asked; on "yes" paused, disarmed, silent; the next start is a normal one
    std::unique_ptr<Rig> r = makeRig();
    simpower::setAdapter(0.0f);  // with the adapter: the charge display instead (testChargeDisplay)
    r->step(1000);
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(1000);
    CHECK(pw.alarmArmed);
    simpower::setPowerKey(true);
    r->step(80);
    simpower::setPowerKey(false);
    r->step(300);
    CHECK_EQ(r->powerAsks, 1);
    CHECK(pw.on);
    CHECK(r->pump.state() == PumpState::Running);  // goes on while the question is open
    const uint32_t pulsesBeforeConfirm = pw.buzzerPulses;
    r->flow.requestOff(OffReason::PowerKey);       // "Aus"
    r->step(100);
    CHECK(r->pump.state() == PumpState::Paused);
    CHECK(r->runUntil([&] { return !pw.on; }, 3000));
    CHECK_EQ(pw.buzzerPulses, pulsesBeforeConfirm + 3);  // shutdown tune played after confirming "Aus"
    CHECK(!pw.alarmArmed);
    r->step(3000);
    CHECK_EQ(pw.powerFailBeepMs, 0);  // switched off in order: silent
    // switched on again with the key: cold start, no recovery, grippers open first
    sim::powerOnReset();
    simpower::setPowerKey(true);
    r->step(100);
    simpower::setPowerKey(false);
    CHECK(pw.on);
    std::unique_ptr<Rig> r2 = rebootRig(r, RP2040::PWRON_RESET);
    CHECK(!r2->recoveryPlan.restore);
    CHECK(boot(*r2));
    CHECK_EQ(simworld::world().retractStartsGripped, 0);
  }
  {  // hard off: the key held 5.3 s during an infusion; the journal saved before, the alarm sounds
    std::unique_ptr<Rig> r = makeRig();
    simpower::setAdapter(0.0f);  // with the adapter: the charge display instead (testChargeDisplay)
    r->step(1000);
    CHECK(loadSyringe(*r));
    setProgram(*r, 5.0f, 20.0f);
    CHECK(r->pump.start());
    r->step(1000);
    simpower::setPowerKey(true);
    r->step(2000);
    EventEntry e;
    CHECK(r->storage.event(0, e));
    CHECK_EQ(e.code, static_cast<uint16_t>(Event::PowerOff));
    CHECK_EQ(e.arg, 9);
    r->step(3500);
    CHECK(!pw.on);
    CHECK(pw.lastOff == simpower::OffReason::HardOff);
    simpower::setPowerKey(false);
    r->step(2000);
    CHECK(pw.powerFailBeepMs > 1000);  // an infusion was cut: the power-fail alarm
  }
  {  // on USB: KILL released, the mode says so
    std::unique_ptr<Rig> r = makeRig();
    simpower::setAdapter(0.0f);  // with the adapter: the charge display instead (testChargeDisplay)
    r->step(1000);
    CHECK(boot(*r));
    simpower::setUsb(true);
    r->flow.requestOff(OffReason::PowerKey);
    r->step(1500);
    CHECK(!pw.on);
    CHECK(simpower::boardPowered());
    CHECK(r->flow.mode() == AppMode::OffUsb);
    CHECK_EQ(sim::outputLevel(pins::PWR_KILL), HIGH);  // released: the next turn-on is not cut
    simpower::setUsb(false);
  }
}

void testSafeMode() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(boot(*r));
  for (int i = 0; i < 2; i++) {
    r = rebootRig(r, RP2040::RUN_PIN_RESET);
    CHECK(r->flow.mode() == AppMode::Normal);
  }
  r = rebootRig(r, RP2040::RUN_PIN_RESET);  // the third in a row
  CHECK(r->flow.mode() == AppMode::SafeMode);
  CHECK(!r->pump.started());
  CHECK(!simpower::power().wdtEnabled);
  r->step(3000);
  CHECK_EQ(simpower::power().runResets, 0);
  // a normal start resets the count after a minute
  r = rebootRig(r, RP2040::PWRON_RESET);
  CHECK(r->flow.mode() == AppMode::Normal);
  CHECK_EQ(r->storage.counters().resetsInRow, 0);
  r = rebootRig(r, RP2040::RUN_PIN_RESET);
  CHECK_EQ(r->storage.counters().resetsInRow, 1);
  r->step(PowerFlow::RESET_LOOP_UPTIME_MS + 1000, 20);
  CHECK_EQ(r->storage.counters().resetsInRow, 0);
}

void testNightLedPulse() {
  std::unique_ptr<Rig> r = makeRig();
  CHECK(loadSyringe(*r));
  setProgram(*r, 10.0f, 60.0f);
  r->settings.data().nightMode = 1;
  CHECK(r->pump.start());
  r->step(200);
  CHECK_EQ(r->indicators.led(), Led::GreenNight);
  uint32_t onMs = 0;
  for (int i = 0; i < 500; i++) {
    r->step(10);
    if (r->indicators.green()) onMs += 10;
    CHECK(!r->indicators.red());
  }
  // 80 ms flash every 5000 ms -> ~80 ms on within one 5 s cycle.
  CHECK(onMs >= 40 && onMs <= 160);
}

struct TestCase {
  const char* name;
  void (*fn)();
};

const TestCase TESTS[] = {
    {"program rules and clamps", testProgram},
    {"conversions", testConversions},
    {"settings defaults, roundtrip, validate, migration", testSettings},
    {"alarms: priority, acknowledge, tones", testAlarms},
    {"alarms: notice before the end without its tone", testNearEndTone},
    {"drive ratio: 16-tooth pulley, stored empty position converted", testDriveRatio},
    {"driver mode: StealthChop up to \"Leise bis\", SpreadCycle above", testStealthThreshold},
    {"start/stop edge guard", testStopKeyGuard},
    {"boot: grippers first, homing, timeout, no power", testBoot},
    {"loading: contact, cancel, no plunger, flange lost", testLoading},
    {"infusion accuracy 60 mL/h, 1 mL", testInfusionAccuracy},
    {"pause via Start/Stop and resume", testPauseResumeStopKey},
    {"paused too long", testPausedTooLong},
    {"occlusion, relief, hard limit", testOcclusion},
    {"flange lost", testFlangeLost},
    {"sensor offline", testSensorOffline},
    {"whole syringe ends at the empty position", testWholeSyringe},
    {"volume = content completes", testVolumeEqualsContent},
    {"near-end pre-alarm", testNearEnd},
    {"bolus: rate, cap, counted, paused", testBolus},
    {"program volume after loading: the detected content, not the previous syringe", testProgramVolumeOnLoad},
    {"plunger search: false contact at a stiff spot of the guide, fast again", testApproachFalseContact},
    {"pressure alarm off: no alarm below the force limit, emergency stop at it", testPressureOff},
    {"load test: quiet and loud shuttle, step check, arms, faults, battery empty", testStressTest},
    {"bolus mode amount and time: runs alone, cap, rate limit, paused, S/S", testTimedBolus},
    {"prime: cap, not counted", testPrime},
    {"unloading: grippers open first, removal, homing", testUnloading},
    {"unloading from running, during the search, S/S", testUnloadingMore},
    {"power lost, driver set up again", testPowerLost},
    {"driver reset and no driver", testDriver},
    {"start refusals", testStartRefusals},
    {"change rate", testChangeRate},
    {"drive fault", testDriveFault},
    {"step timer: slow rates, stops, exact rate", testMotorTimer},
    {"quiet motor: S-curve, settle, StealthChop tuning", testMotorSoft},
    {"grippers close from beyond", testGripperSettle},
    {"wrong motor direction", testWrongDirection},
    {"limit switch that frees late: proven direction, 5 mm, reported", testSwitchRelease},
    {"servos need their supply", testServoPower},
    {"load cell wiring: stuck, constant, 10 Hz", testLoadCellWiring},
    {"prime needs the force sensor", testPrimeNeedsSensor},
    {"driver faults while dosing", testDriverFaultsDosing},
    {"restart alarm without FRAM (0.3 behaviour)", testRestartAlarm},
    {"clock wrap", testClockWrap},
    {"settings: gripper span, direction kept", testSettingsSafety},
    {"slow main loop 20-40 ms", testSlowLoop},
    {"load cell at 10 Hz: loading, occlusion, offline", testRate10Hz},
    {"sim: expander, start order, key matrix, power-on reset", testSimExpander},
    {"sim: INA226, FRAM, I2C faults and bus time", testSimInaFramBus},
    {"sim: charger, power path, LTC2955, USB, fuse", testSimPower},
    {"sim: watchdog, power-fail latch, buzzer", testSimWatchdogLatch},
    {"v2 boot: start order, self test, E9, watchdog, missing devices", testV2Boot},
    {"v2 keys through the expander: every key, pairs, chord", testV2Keys},
    {"v2 I2C fault: Start/Stop still stops, recovery, expander restart", testV2BusFault},
    {"v2 power key: short presses seen once, also with slow loop passes", testV2PowerKey},
    {"v2 power-fail latch follows the infusion, fault", testV2Latch},
    {"v2 external watchdog: hang, warm restart, disabled", testV2Watchdog},
    {"v2 charge status and INA226", testV2ChargeIna},
    {"battery: OCV table, counting, capacity learning", testBatteryMath},
    {"power: charging, full, top-up, charger fault, no battery", testPowerCharging},
    {"power: discharge, percent never rising, counting, runtime", testPowerDischarge},
    {"power: battery levels during an infusion, empty, switch-off", testPowerLevelsInfusion},
    {"power: adapter pulled during an infusion", testPowerMainsDuringInfusion},
    {"power: plausibility faults", testPowerFaults},
    {"power: the boot estimate only raises the saved state", testBootEstimateOnlyRaises},
    {"power: estimate only from the pack's voltage, charge limit, capacity from a charge", testBatteryTrust},
    {"LED: red and green swapped in the service", testLedSwap},
    {"power: no battery on mains (the charger looks for one)", testBatteryAbsentOnMains},
    {"diagnostic log: ring, restart, power loss, full, queue, clear", testDiagLog},
    {"diagnostic log: sampling 60 s / 10 s, events", testDiagRecorder},
    {"diagnostic log: load cell gaps and the cause of E10", testLoadCellDiag},
    {"power: the BMS holds charging above 4.05 V per cell", testBmsChargeHold},
    {"power: wrong adapter, charger fault, not charging", testPowerProblems},
    {"drive: driver faults and over-temperature", testDriverFaults},
    {"restart: recovery from the FRAM journal", testRecovery},
    {"storage: records, settings v8, event ring, counters, battery", testStorage},
    {"charge display: nothing moves, power key and unplug switch off", testChargeDisplay},
    {"switch-off: in order, during an infusion, hard off, on USB", testSwitchOff},
    {"switch-off: park position, skipped, off, not with a syringe", testPark},
    {"switch-off after unloading (OK Ausschalten on the empty syringe)", testUnloadThenOff},
    {"safe mode after watchdog restarts in a row", testSafeMode},
    {"night mode: subtle 5 s green LED pulse", testNightLedPulse},
};

}  // namespace

int main(int argc, char** argv) {
  const char* filter = nullptr;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--slice") == 0 && i + 1 < argc) {
      g_slice = static_cast<uint32_t>(atoi(argv[++i]));
      if (g_slice == 0) g_slice = 1;
    } else {
      filter = argv[i];
    }
  }
  if (g_slice != 2) printf("main loop pass: %u ms\n", static_cast<unsigned>(g_slice));
  int run = 0;
  for (const TestCase& t : TESTS) {
    if (filter && !strstr(t.name, filter)) continue;
    g_currentTest = t.name;
    g_currentFailed = false;
    t.fn();
    g_rig = nullptr;
    run++;
    if (g_currentFailed) {
      g_testsFailed++;
    } else {
      printf("[ ok ] %s\n", t.name);
    }
  }
  printf("\n%d tests, %d checks, %d failed checks in %d tests\n", run, g_checks, g_failures, g_testsFailed);
  return g_failures == 0 && run > 0 ? 0 : 1;
}
