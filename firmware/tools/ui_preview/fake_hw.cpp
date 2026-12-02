// Device models behind the simulated pins (see fake_hw.h). The firmware drivers are the real ones:
// hw/Motor.cpp steps from the simulated repeating timer, hw/LoadCell.cpp clocks the bits out of the
// HX711 model, hw/Grippers.cpp drives the servo model, the TMC2209 registers go through
// stub/TMCStepper.h to the driver model here (namespace simtmc).
#include "fake_hw.h"
#include <math.h>
#include <Arduino.h>
#include <TMCStepper.h>
#include <pico/time.h>
#include "Config.h"
#include "Pins.h"
#include "app/Settings.h"
#include "fake_i2c.h"
#include "fake_power.h"
#include "hw/Grippers.h"
#include "sim.h"

namespace {

constexpr double GRIP_RANGE_MM = 0.3;      // the grippers catch the thumb plate within this distance
constexpr double SERVO_DEG_PER_MS = 0.4;   // MG90S: 120 deg in 300 ms (the firmware waits SERVO_MOVE_MS)
constexpr uint8_t GSTAT_RESET = 0x01, GSTAT_DRV_ERR = 0x02;

simworld::World g_world;
Grippers* g_grippers = nullptr;
const SettingsData* g_settings = nullptr;

struct DriveSim {
  bool dirHigh = false;
  bool stepHigh = false;
  bool powered = true;  // drive supply as last seen
} g_drive;

struct HxSim {
  uint64_t nextReadyUs = 0;  // next conversion done
  bool ready = false;        // a conversion waits to be read (DOUT low)
  bool reading = false;
  int bit = 0;
  uint32_t data = 0;
  int dout = HIGH;
  bool sck = false;
  uint32_t seed = 12345;
} g_hx;

struct ServoSim {
  uint32_t lastMs = 0;
  bool physClosed = false;
} g_servo;

bool supplyOn() { return simpower::driveSupply(); }

bool driverFaulted() { return g_world.driverError || g_world.driverOvertemp || g_world.driverShort; }

double toMm(int64_t steps) { return static_cast<double>(steps) / cfg::STEPS_PER_MM; }
int64_t toSteps(double mm) { return static_cast<int64_t>(llround(mm * cfg::STEPS_PER_MM)); }

// The TMC2209 runs from VSYS_SW: without it no motion, and it comes back with its registers at the
// defaults (1/8 microstepping) and the reset flag set.
void updatePower() {
  simworld::World& w = g_world;
  const bool p = supplyOn();
  if (p != g_drive.powered) {
    g_drive.powered = p;
    if (!p) {
      w.driverConfigured = false;
      w.driverShutdown = false;
      w.driverResets++;
    } else {
      w.gstat = GSTAT_RESET;
    }
  }
  if (driverFaulted() && p) {
    w.driverShutdown = true;
    w.gstat = static_cast<uint8_t>(w.gstat | GSTAT_DRV_ERR);
  }
}

void syncLimits() {
  if (g_world.headSteps >= 0) g_world.rightPressed = true;
  else if (g_world.headSteps < -toSteps(g_world.rightReleaseMm)) g_world.rightPressed = false;
  if (g_world.headSteps >= 0) g_world.rightChatterArmed = true;
  else if (g_world.headSteps < -toSteps(g_world.rightChatterToMm)) g_world.rightChatterArmed = false;
  const bool chatter = g_world.rightChatterArmed && g_world.rightChatterToMm > g_world.rightChatterFromMm &&
                       g_world.headSteps <= -toSteps(g_world.rightChatterFromMm) &&
                       g_world.headSteps >= -toSteps(g_world.rightChatterToMm);
  sim::setPin(pins::LIMIT_RIGHT, g_world.rightPressed || chatter ? HIGH : LOW);  // NC to GND: HIGH = triggered
  if (g_world.headSteps <= toSteps(g_world.leftLimitMm)) g_world.leftPressed = true;
  else if (g_world.headSteps > toSteps(g_world.leftLimitMm + g_world.leftReleaseMm)) g_world.leftPressed = false;
  sim::setPin(pins::LIMIT_LEFT, g_world.leftPressed ? HIGH : LOW);
}

// --- Servos ----------------------------------------------------------------------------------

void pollGrippers() {
  simworld::World& w = g_world;
  const uint32_t now = sim::now();
  const uint32_t dt = now - g_servo.lastMs;
  g_servo.lastMs = now;
  updatePower();
  if (!g_grippers || !g_settings) return;
  bool cmdOpen = true, cmdClosed = true, physOpen = true, physClosed = true, holding = true;
  w.servosMoving = false;
  for (uint8_t i = 0; i < 2; i++) {
    const bool att = g_grippers->attached(i);
    const double cmd = g_grippers->angle(i);
    double& a = w.servoDeg[i];
    if (att && g_drive.powered) {  // only with pulses and with their supply
      const double d = cmd - a, step = dt * SERVO_DEG_PER_MS;
      if (d != 0.0) w.servosMoving = true;
      a = fabs(d) <= step ? cmd : a + (d > 0 ? step : -step);
    }
    const double open = g_settings->servoOpen[i], closed = g_settings->servoClosed[i];
    cmdOpen = cmdOpen && att && cmd == open;
    cmdClosed = cmdClosed && att && cmd == closed;
    physOpen = physOpen && fabs(a - open) < 0.5;
    physClosed = physClosed && fabs(a - closed) < 0.5;
    holding = holding && fabs(a - closed) <= 0.25 * fabs(open - closed);
  }
  const bool openPowered = cmdOpen && g_drive.powered;
  if (openPowered && !w.grippersOpen) w.grippersOpenSinceMs = now;
  w.grippersOpen = openPowered;
  w.grippersClosed = cmdClosed;
  w.armsOpen = physOpen;
  if (physClosed && !g_servo.physClosed && w.inserted) {
    const double c = w.plungerMm - simworld::headMm();
    w.gripped = c > -GRIP_RANGE_MM && c < 2.0 * GRIP_RANGE_MM;
  }
  if (!holding) w.gripped = false;
  g_servo.physClosed = physClosed;
}

// --- Head ------------------------------------------------------------------------------------

// One microstep of the head. The plunger moves when the contact force exceeds its friction (unless
// blocked or at the bottom); a gripped plunger follows a retracting head.
void moveHead(int8_t dir) {
  simworld::World& w = g_world;
  w.headSteps += dir;
  if (!w.inserted) return;
  const double head = simworld::headMm();
  const double cSlide = w.frictionN / w.stiffnessNPerMm;
  const double c = w.plungerMm - head;
  if (dir < 0) {
    if (c > cSlide && !w.blocked && w.plungerMm > w.emptyMm) {
      const double p = head + cSlide;
      w.plungerMm = p > w.emptyMm ? p : w.emptyMm;
    }
  } else if (w.gripped && c < -cSlide && !w.blocked) {
    const double p = head - cSlide;
    w.aspiratedMm += p - w.plungerMm;
    w.plungerMm = p;
  }
}

int8_t physicalDir() {
  const int8_t d = g_drive.dirHigh ? 1 : -1;
  return g_world.motorReversed ? static_cast<int8_t>(-d) : d;
}

// One STEP pulse: nothing without EN, supply or with the outputs off; 8 microsteps when the driver
// lost its configuration.
uint64_t g_lastStepUs = 0, g_stepIntervalUs = 0;  // for DRV_STATUS.stealth (simtmc::drvStatus)

void stepPulse() {
  simworld::World& w = g_world;
  updatePower();
  w.stepPulses++;
  const uint64_t nowUs = sim::nowUs();
  g_stepIntervalUs = nowUs - g_lastStepUs;
  g_lastStepUs = nowUs;
  if (!w.enabled || !g_drive.powered || w.driveStalled || w.driverShutdown) return;
  const int8_t dir = physicalDir();
  const int n = w.driverConfigured ? 1 : 8;
  for (int i = 0; i < n; i++) moveHead(dir);
  syncLimits();
}

void noteMoveStart(int8_t dir) {
  pollGrippers();
  simworld::World& w = g_world;
  const uint32_t now = sim::now();
  const int32_t openFor = w.grippersOpen ? static_cast<int32_t>(now - w.grippersOpenSinceMs) : -1;
  if (w.moveStarts == 0) w.firstMoveOpenForMs = openFor;
  w.moveStarts++;
  w.lastMoveOpenForMs = openFor;
  w.lastMoveDir = dir;
  w.lastMoveMs = now;
  if (dir > 0 && w.gripped) w.retractStartsGripped++;
}

// --- HX711 -----------------------------------------------------------------------------------

int32_t noise() {
  if (g_world.noiseCounts <= 0) return 0;
  g_hx.seed = g_hx.seed * 1664525u + 1013904223u;
  const int32_t span = 2 * g_world.noiseCounts + 1;
  return static_cast<int32_t>((g_hx.seed >> 8) % static_cast<uint32_t>(span)) - g_world.noiseCounts;
}

uint64_t hxPeriodUs() {
  const double hz = g_world.hxRateHz > 1.0f ? g_world.hxRateHz : 1.0;
  return static_cast<uint64_t>(1e6 / hz);
}

int32_t sampleValue() {
  const simworld::World& w = g_world;
  if (w.sensorSaturated) return 0x7FFFFF;
  // Drag: follows the head motion of the last sample period (left = negative), held at a stop.
  simworld::World& wm = g_world;
  const double head = simworld::headMm();
  const bool spot = wm.dragSpotN > 0.0 && head >= wm.dragSpotFromMm && head <= wm.dragSpotToMm;
  const double dragN = wm.dragN + (spot ? wm.dragSpotN : 0.0);
  if (dragN > 0.0 && wm.dragBuildMm > 0.0) {
    wm.dragState += (head - wm.dragLastHeadMm) / wm.dragBuildMm * dragN;
    if (wm.dragState > dragN) wm.dragState = dragN;
    if (wm.dragState < -dragN) wm.dragState = -dragN;
  }
  wm.dragLastHeadMm = head;
  const double counts = w.rawZero + (simworld::forceN() + wm.dragState) * w.countsPerN + noise();
  if (counts >= 0x7FFFFF) return 0x7FFFFF;
  if (counts <= -0x800000) return -0x800000;
  return static_cast<int32_t>(lround(counts));
}

// A finished conversion replaces an unread one (the HX711 keeps only the newest).
void hxUpdate() {
  const uint64_t now = sim::nowUs();
  if (now < g_hx.nextReadyUs) return;
  const uint64_t p = hxPeriodUs();
  g_hx.nextReadyUs += ((now - g_hx.nextReadyUs) / p + 1) * p;
  if (g_hx.reading) return;
  g_hx.data = static_cast<uint32_t>(sampleValue()) & 0xFFFFFFu;
  g_hx.ready = true;
}

int hxDout() {
  const simworld::World& w = g_world;
  if (w.sensorStuckLow) return LOW;
  if (w.sensorOffline) return HIGH;  // no conversions, the pull-up holds the line high
  hxUpdate();
  if (g_hx.reading) return g_hx.dout;
  return g_hx.ready ? LOW : HIGH;
}

// Rising edges 1-24 shift the bits out (MSB first), the 25th ends the read: DOUT high until the
// next conversion.
void hxSck(bool high) {
  const bool rising = high && !g_hx.sck;
  g_hx.sck = high;
  if (!rising || g_world.sensorStuckLow || g_world.sensorOffline) return;
  if (!g_hx.reading) {
    hxUpdate();
    if (!g_hx.ready) return;
    g_hx.reading = true;
    g_hx.bit = 0;
  }
  if (g_hx.bit < 24) {
    g_hx.dout = static_cast<int>((g_hx.data >> (23 - g_hx.bit)) & 1u);
    g_hx.bit++;
    return;
  }
  g_hx.reading = false;
  g_hx.ready = false;
  g_hx.dout = HIGH;
  g_world.samples++;
}

// --- Pin hooks -------------------------------------------------------------------------------

void onOutput(uint8_t pin, int level) {
  if (pin == pins::STEP) {
    const bool h = level != 0;
    if (h && !g_drive.stepHigh) stepPulse();
    g_drive.stepHigh = h;
  } else if (pin == pins::DIR) {
    g_drive.dirHigh = level != 0;
  } else if (pin == pins::EN) {
    g_world.enabled = level == 0;
  } else if (pin == pins::HX_SCK) {
    hxSck(level != 0);
  }
  simpower::onOutput(pin, level);
}

int onInput(uint8_t pin) { return pin == pins::HX_DOUT ? hxDout() : simpower::onInput(pin); }

void onTimerAdd(repeating_timer*) { noteMoveStart(physicalDir()); }

}  // namespace

// --- TMC2209 registers (stub/TMCStepper.h) ---------------------------------------------------

namespace simtmc {

bool online() {
  updatePower();
  return g_drive.powered && g_world.driverConnected;
}

void setMicrosteps(uint16_t ms) {
  if (online()) g_world.driverConfigured = ms == cfg::MICROSTEPS;
}

void setToff(uint8_t toff) {
  if (online() && toff > 0 && !driverFaulted()) g_world.driverShutdown = false;
}

uint8_t gstat() { return online() ? g_world.gstat : 0; }

void clearGstat(uint8_t mask) {
  if (!online()) return;
  const uint8_t keep = driverFaulted() ? GSTAT_DRV_ERR : 0;  // cleared only once the error is gone
  g_world.gstat = static_cast<uint8_t>((g_world.gstat & ~mask) | (g_world.gstat & keep));
}

// CS from the current (as TMCStepper: 0.325 V full scale, VSENSE 0.180 V below CS 16), standstill,
// otpw / ot / s2ga from the fault injections.
uint32_t g_cs = 12;

void setCurrent(uint16_t mA) {
  const double r = cfg::TMC_R_SENSE + 0.02;
  double cs = 32.0 * 1.41421 * mA / 1000.0 * r / 0.325 - 1.0;
  if (cs < 16.0) cs = 32.0 * 1.41421 * mA / 1000.0 * r / 0.180 - 1.0;
  g_cs = static_cast<uint32_t>(cs < 0.0 ? 0.0 : cs > 31.0 ? 31.0 : cs);
}

bool g_spreadCycle = false;
uint32_t g_tpwmthrs = 0;

void setChopper(bool spreadCycle, uint32_t tpwmthrs) {
  g_spreadCycle = spreadCycle;
  g_tpwmthrs = tpwmthrs;
}

// StealthChop active: not forced to SpreadCycle and TSTEP >= TPWMTHRS (standing still: TSTEP overflows).
// TSTEP = 12 MHz * the time of one 1/256 microstep (four of them per 1/64 step).
bool stealthNow() {
  if (g_spreadCycle) return false;
  const bool moving = sim::nowUs() - g_lastStepUs < 50000 && g_stepIntervalUs > 0;
  if (!moving || g_tpwmthrs == 0) return true;
  const double tstep = 12.0 * static_cast<double>(g_stepIntervalUs) / (256.0 / cfg::MICROSTEPS);
  return tstep >= g_tpwmthrs;
}

uint32_t drvStatus() {
  if (!online()) return 0;
  const simworld::World& w = g_world;
  uint32_t v = (g_cs << 16) | (1u << 31);
  if (stealthNow()) v |= 1u << 30;
  if (w.driverWarm || w.driverOvertemp) v |= 1u << 0;
  if (w.driverOvertemp) v |= 1u << 1;
  if (w.driverShort) v |= 1u << 2;
  return v;
}

}  // namespace simtmc

// --- World -------------------------------------------------------------------------------------

namespace simworld {

World& world() { return g_world; }

void reset() {
  sim::clearTimers();  // a previous Motor may be gone
  simpower::reset();
  simpower::compatSupply(sim::supplyVolts());  // the supply the harness set before the reset
  simi2c::reset();
  sim::setSupplyHook(simpower::compatSupply);
  sim::setAnalogHook(simpower::analog);
  g_world = World();
  setHeadMm(-30.0);
  g_grippers = nullptr;
  g_settings = nullptr;
  g_drive = DriveSim();
  g_drive.powered = supplyOn();
  g_hx = HxSim();
  g_hx.nextReadyUs = sim::nowUs() + hxPeriodUs();
  g_servo = ServoSim();
  g_servo.lastMs = sim::now();
  sim::setOutputHook(onOutput);
  sim::setInputHook(onInput);
  sim::setTimerAddHook(onTimerAdd);
  syncPins();
}

void attach(Grippers* grippers, const SettingsData* settings) {
  g_grippers = grippers;
  g_settings = settings;
  pollGrippers();
}

void insertSyringe(double plungerMm, double emptyMm) {
  g_world.inserted = true;
  g_world.plungerMm = plungerMm;
  g_world.emptyMm = emptyMm;
  g_world.gripped = false;
  syncPins();
}

void removeSyringe() {
  g_world.inserted = false;
  g_world.gripped = false;
  syncPins();
}

double headMm() { return toMm(g_world.headSteps); }
void setHeadMm(double mm) { g_world.headSteps = toSteps(mm); }

void syncPins() {
  syncLimits();
  const bool level = g_world.inserted == cfg::FLANGE_ACTIVE_HIGH;
  sim::setPin(pins::FLANGE, level ? HIGH : LOW);
}

void tick() {
  simpower::update();
  pollGrippers();
  syncPins();
}

void resetDriver() {
  g_world.driverConfigured = false;
  g_world.driverResets++;
  g_world.gstat = static_cast<uint8_t>(g_world.gstat | GSTAT_RESET);
}

bool powered() { return supplyOn(); }

double forceN() {
  const World& w = g_world;
  if (!w.inserted) return w.forkLoadN;
  const double k = w.stiffnessNPerMm;
  const double c = w.plungerMm - headMm();  // compression, > 0 = the head pushes
  double f = 0.0;
  if (c > 0.0 || w.gripped) f = k * c;
  const double cSlide = w.frictionN / k;
  if (w.plungerMm <= w.emptyMm + 1e-9 && c > cSlide) f += w.bottomStiffnessNPerMm * (c - cSlide);
  if (c > -0.02) f += w.extraForceN;
  return f;
}

double contentMm() { return g_world.plungerMm - g_world.emptyMm; }

}  // namespace simworld
