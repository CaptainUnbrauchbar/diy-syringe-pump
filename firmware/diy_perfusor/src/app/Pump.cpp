#include "Pump.h"
#include <Arduino.h>
#include "../Config.h"
#include "../hw/Grippers.h"
#include "../hw/Indicators.h"
#include "../hw/LoadCell.h"
#include "../hw/Motor.h"
#include "PowerManager.h"
#include "../hw/Switches.h"
#include "Alarms.h"
#include "Settings.h"
#include "Syringe.h"

namespace {
constexpr float VOLUME_TOLERANCE_ML = 0.05f;  // program volume may exceed the content by this much
constexpr uint32_t POWER_BACK_MS = 1000;      // 12 V back this long: retry after a NoPower fault
// TMC2209 GSTAT (write 1 to clear): reset = registers back at their defaults (1/8 microstepping from
// the MS pins), drv_err = outputs shut off (over-temperature, short), uv_cp = charge pump undervoltage
// (driver disabled). Each of them means the head did not move as counted.
constexpr uint8_t GSTAT_ALL = 0x07;
constexpr uint8_t GSTAT_ERRORS = 0x06;        // drv_err, uv_cp: still set after clearing = still there
// DRV_STATUS: otpw (pre-warning about 120 °C), ot (shutdown about 150 °C), s2ga/s2gb (short to GND),
// s2vsa/s2vsb (short to the supply). A missing reply reads as 0.
constexpr uint32_t DRV_OTPW = 1u << 0, DRV_OT = 1u << 1, DRV_SHORTS = 0x3Cu;

// Error code of a driver fault from GSTAT and DRV_STATUS (0 = only a reset: set it up again, no fault).
uint8_t faultCode(uint8_t gstat, uint32_t drv) {
  if (!(gstat & GSTAT_ERRORS)) return 0;
  if (drv & DRV_OT) return 25;
  if (drv & DRV_SHORTS) return 26;
  return 21;
}

int32_t maxI(int32_t a, int32_t b) { return a > b ? a : b; }
float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
}  // namespace

// --- Setup and helpers -----------------------------------------------------------------------

const SettingsData& Pump::cfgData() const { return settings_->data(); }

void Pump::begin(Devices& dev, Settings& settings, Alarms& alarms) {
  dev_ = &dev;
  settings_ = &settings;
  alarms_ = &alarms;
  approach_.begin(dev.motor, dev.loadCell);
  const uint32_t now = millis();
  flangeRaw_ = flange_ = dev.switches.active(Switch::Flange);
  flangeSince_ = now;
  powerRaw_ = dev.power.driveSupply();
  powerSince_ = now;
  positionLost_ = false;
  driverStale_ = !dev.motor.driverConnected();
  // The reset flag tells a power-up of the driver from a restart of the Pico alone (app/Recovery).
  driverResetAtBoot_ = !driverStale_ && (dev.motor.driver().GSTAT() & 0x01) != 0;
  if (!driverStale_) dev.motor.driver().GSTAT(GSTAT_ALL);  // clear the power-up reset flag
  driverTryMs_ = now - cfg::DRIVER_RETRY_MS;
  driverCheckMs_ = now;
  lastContentMl_ = -1.0f;
  syncProgramLimits();
  program_.reset(cfgData().defaultVolumeMl, cfgData().defaultRateMlH, -1.0f);
}

void Pump::startUp() {
  started_ = true;
  enterStarting();
}

// --- Journal and restart ---------------------------------------------------------------------

uint32_t Pump::fingerprint(const SettingsData& s) {
  uint32_t h = 2166136261u;  // FNV-1a over the fields of the step math
  auto mix = [&h](const void* p, size_t n) {
    const uint8_t* b = static_cast<const uint8_t*>(p);
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
  };
  mix(&s.mlPerCm, sizeof s.mlPerCm);
  mix(&s.capacityMl, sizeof s.capacityMl);
  mix(&s.emptyPosMm, sizeof s.emptyPosMm);
  mix(&s.emptyPosValid, sizeof s.emptyPosValid);
  mix(&s.invertDir, sizeof s.invertDir);
  return h;
}

JournalState Pump::journalState() const {
  JournalState j;
  j.pumpState = static_cast<uint8_t>(state_);
  j.gripped = syringeLoaded() ? 1 : 0;
  j.hasVolumeLimit = hasVolumeLimit_ ? 1 : 0;
  j.programSet = program_.isSet() ? 1 : 0;
  j.rateEditedLast = program_.rateEditedLast() ? 1 : 0;
  j.positionLost = positionLost_ ? 1 : 0;
  j.volumeMl = program_.volumeMl();
  j.timeS = program_.timeSeconds();
  j.programRateMlH = program_.rateMlH();
  if (infusing()) {
    j.startSteps = startSteps_;
    j.endSteps = endSteps_;
    j.emptySteps = emptySteps_;
    j.targetMl = targetMl_;
    j.rateMlH = rate_;
  }
  j.fingerprint = fingerprint(cfgData());
  return j;
}

JournalProgress Pump::journalProgress() const {
  JournalProgress p;
  const Motor& m = dev_->motor;
  p.posSteps = m.positionSteps();
  p.deliveredMl = deliveredMl();
  p.bolusTotalMl = bolusTotalMl();
  p.runMs = runMs_;
  p.speedMmS = m.moving() ? m.speedMmS() : 0.0f;
  p.moving = m.moving() ? 1 : 0;
  return p;
}

void Pump::restore(const JournalState& j, const JournalProgress& p, int32_t posSteps, bool trusted) {
  const PumpState was = static_cast<PumpState>(j.pumpState);
  const bool infusion = was == PumpState::Running || was == PumpState::Paused;
  syncProgramLimits();
  program_.restore(j.volumeMl, j.timeS, j.programRateMlH, j.rateEditedLast != 0, j.programSet != 0);
  if (infusion) {
    startSteps_ = j.startSteps;
    endSteps_ = j.endSteps;
    emptySteps_ = j.emptySteps;
    hasVolumeLimit_ = j.hasVolumeLimit != 0;
    targetMl_ = j.targetMl;
    rate_ = j.rateMlH;
    bolusTotal_ = p.bolusTotalMl;
    runMs_ = p.runMs;
  }
  bolusGiven_ = 0.0f;
  dev_->motor.restorePosition(posSteps);
  closeGrippers();
  motion_ = Motion::None;
  fault_ = PumpFault::None;
  loadStep_ = LoadStep::Retracting;
  positionLost_ = !trusted;
  delivered_ = infusion ? syringe::mlFromSteps(cfgData(), startSteps_ - posSteps) : 0.0f;
  justCompleted_ = false;
  nearEndArmed_ = false;
  setState(infusion ? PumpState::Paused : PumpState::Ready);
  reminderMs_ = millis();
  started_ = true;
}

void Pump::setState(PumpState s) {
  state_ = s;
  stateMs_ = millis();
}

void Pump::syncProgramLimits() {
  const SettingsData& s = cfgData();
  program_.setLimits(syringe::maxRateMlH(s), s.capacityMl);
}

void Pump::resetProgram() {
  syncProgramLimits();
  program_.reset(cfgData().defaultVolumeMl, cfgData().defaultRateMlH, contentMl());
}

void Pump::trackInputs(uint32_t now) {
  const bool raw = dev_->switches.active(Switch::Flange);
  if (raw != flangeRaw_) {
    flangeRaw_ = raw;
    flangeSince_ = now;
  }
  if (raw != flange_ && now - flangeSince_ >= cfg::FLANGE_LOST_CONFIRM_MS) flange_ = raw;
  if (flange_) syringeOutRaised_ = false;

  const bool p = dev_->power.driveSupply();
  if (p != powerRaw_) {
    powerRaw_ = p;
    powerSince_ = now;
    if (p) dev_->grippers.resettle(now);  // the servos stood still without their supply
  }
  if (!p) driverStale_ = true;  // the TMC2209 runs from the 12 V: its configuration is gone
}

// The servo time only counts from the last angle change, whoever made it.
void Pump::trackGrippers(uint32_t now) {
  for (uint8_t i = 0; i < 2; i++) {
    const int16_t a = dev_->grippers.attached(i) ? dev_->grippers.angle(i) : -1;
    if (a != seenAngle_[i]) {
      seenAngle_[i] = a;
      gripMs_ = now;
    }
  }
}

bool Pump::grippersAt(const uint8_t* angles) const {
  for (uint8_t i = 0; i < 2; i++) {
    if (!dev_->grippers.attached(i) || dev_->grippers.angle(i) != angles[i]) return false;
  }
  return true;
}

// The servos are fed from the 12 V supply (5 V step-down): they move only while it is present, so
// the arms are where they were sent SERVO_MOVE_MS after both the command and the return of the 12 V.
bool Pump::servosSettled(uint32_t now) const {
  return powerRaw_ && now - gripMs_ >= cfg::SERVO_MOVE_MS && now - powerSince_ >= cfg::SERVO_MOVE_MS;
}

bool Pump::grippersSettledOpen(uint32_t now) const { return grippersAt(cfgData().servoOpen) && servosSettled(now); }

void Pump::openGrippers() {
  const SettingsData& s = cfgData();
  dev_->grippers.setAngle(Grippers::Front, s.servoOpen[0]);
  dev_->grippers.setAngle(Grippers::Rear, s.servoOpen[1]);
  trackGrippers(millis());
}

void Pump::closeGrippers() {
  const SettingsData& s = cfgData();
  dev_->grippers.close(Grippers::Front, s.servoClosed[0], s.servoOpen[0]);
  dev_->grippers.close(Grippers::Rear, s.servoClosed[1], s.servoOpen[1]);
  trackGrippers(millis());
}

void Pump::haltMotor() {
  if (dev_->motor.moving()) dev_->motor.stopNow(StopReason::Halt);
}

int32_t Pump::searchLimitSteps() const {
  const SettingsData& s = cfgData();
  float mm = s.emptyPosValid ? s.emptyPosMm - cfg::SEARCH_MARGIN_MM : -cfg::TRAVEL_MAX_MM;
  if (mm < -cfg::TRAVEL_MAX_MM) mm = -cfg::TRAVEL_MAX_MM;
  return syringe::stepsFromMm(mm);
}

int32_t Pump::emptyStopSteps() const {
  const SettingsData& s = cfgData();
  return s.emptyPosValid ? syringe::stepsFromMm(s.emptyPosMm + cfg::EMPTY_MARGIN_MM) : INT32_MIN;
}

int32_t Pump::deliveryMinSteps() const { return maxI(endSteps_, emptySteps_); }

// --- Main update -----------------------------------------------------------------------------

void Pump::update() {
  if (!dev_) return;
  const uint32_t now = millis();
  dev_->grippers.update(now);  // the way back of a close (also for the service screens)
  if (!started_) return;
  trackGrippers(now);
  trackInputs(now);
  updateDriver(now);
  syncProgramLimits();

  switch (state_) {
    case PumpState::Starting:
      if (!grippersAt(cfgData().servoOpen)) openGrippers();
      if (!powerRaw_) {  // neither the servos nor the motor can move
        if (now - stateMs_ >= cfg::SERVO_MOVE_MS) setFault(PumpFault::NoPower);
        break;
      }
      if (!grippersSettledOpen(now)) break;
      prepareDriver();  // homing also works without an answer (STEP/DIR); the splash reports it
      startHoming(now);
      setState(PumpState::Homing);
      break;

    case PumpState::Homing: {
      const int8_t r = homingStep(now);
      if (r > 0) {
        setState(PumpState::NoSyringe);
        if (now - homingMs_ >= 150u) dev_->indicators.readyTone();
      }
      if (r < 0) setState(PumpState::Fault);
      break;
    }

    case PumpState::Fault:
      if (fault_ == PumpFault::NoPower && powerRaw_ && now - powerSince_ >= POWER_BACK_MS) enterStarting();
      break;

    case PumpState::NoSyringe:
      break;

    case PumpState::Loading:
      updateLoading(now);
      break;

    case PumpState::Ready: {
      updatePrime();
      const float c = contentMl();  // "whole syringe": the time follows the content (prime, relief)
      if (program_.wholeSyringe() && c >= 0.0f && fabsf(c - lastContentMl_) > 0.01f) {
        program_.refresh(c);
        lastContentMl_ = c;
      }
      break;
    }

    case PumpState::Running:
      runMs_ += now - lastRunMs_;
      lastRunMs_ = now;
      if (motion_ == Motion::Infusion || motion_ == Motion::Bolus) {
        superviseDelivery(now);
      } else {
        toPaused(now);
      }
      break;

    case PumpState::Paused:
      if (motion_ == Motion::Bolus) superviseDelivery(now);
      if (motion_ == Motion::Relief) updateRelief();
      if (state_ != PumpState::Paused) break;
      if (motionActive()) {
        reminderMs_ = now;
      } else if (now - reminderMs_ >= cfg::PAUSE_REMINDER_MS) {
        alarms_->raise(AlarmId::PausedTooLong);
        reminderMs_ = now;
      }
      if (!flange_ && !syringeOutRaised_) {
        alarms_->raise(AlarmId::SyringeOut);
        syringeOutRaised_ = true;
      }
      break;

    case PumpState::Unloading:
      updateUnloading(now);
      break;
  }

  if (infusing()) delivered_ = syringe::mlFromSteps(cfgData(), startSteps_ - dev_->motor.positionSteps());
  updateLed();
}

// --- Start, homing, fault --------------------------------------------------------------------

void Pump::enterStarting() {
  fault_ = PumpFault::None;
  motion_ = Motion::None;
  setState(PumpState::Starting);
  openGrippers();  // never move the head before the grippers are open
}

void Pump::setFault(PumpFault f) {
  fault_ = f;
  motion_ = Motion::None;
  setState(PumpState::Fault);
}

void Pump::retry() {
  if (state_ == PumpState::Fault) enterStarting();
}

void Pump::startHoming(uint32_t now) {
  dev_->motor.home();
  motion_ = Motion::Homing;
  homingMs_ = now;
}

int8_t Pump::homingStep(uint32_t now) {
  Motor& m = dev_->motor;
  if (m.homing()) {
    if (!powerRaw_) {  // at once: the step counter would run on while the head stands
      m.stopNow(StopReason::Halt);
      motion_ = Motion::None;
      fault_ = PumpFault::NoPower;
      return -1;
    }
    if (now - homingMs_ >= cfg::HOMING_TIMEOUT_MS) {
      m.stopNow(StopReason::Halt);
      motion_ = Motion::None;
      fault_ = PumpFault::HomingTimeout;
      return -1;
    }
    return 0;
  }
  motion_ = Motion::None;
  if (m.homed()) {
    positionLost_ = false;  // the position is known again
    return 1;
  }
  fault_ = m.lastStop() == StopReason::WrongDirection ? PumpFault::WrongDirection : PumpFault::HomingStopped;
  return -1;
}

bool Pump::changeDirection(bool invert) {
  if ((state_ != PumpState::NoSyringe && state_ != PumpState::Fault) || dev_->motor.moving()) return false;
  settings_->data().invertDir = invert ? 1 : 0;
  dev_->motor.setInvertDir(invert);
  enterStarting();  // home again in the new direction (grippers open first)
  return true;
}

const char* Pump::faultText() const {
  switch (fault_) {
    case PumpFault::HomingTimeout: return "Der Antrieb hat seine Startposition nicht erreicht.";
    case PumpFault::HomingStopped: return "Der Antrieb wurde vor der Startposition angehalten.";
    case PumpFault::NoPower: return "Der Antrieb hat keinen Strom.";
    case PumpFault::WrongDirection: return "Der Antrieb fährt in die falsche Richtung.";
    default: return "";
  }
}

const char* Pump::faultHint() const {
  switch (fault_) {
    case PumpFault::HomingTimeout: return "Bitte erneut versuchen, sonst Service informieren (E23).";
    case PumpFault::HomingStopped: return "Bitte erneut versuchen.";
    case PumpFault::NoPower: return "Bitte das Netzteil anschließen.";
    case PumpFault::WrongDirection: return "Bitte Service informieren (E22).";
    default: return "";
  }
}

// --- Loading ---------------------------------------------------------------------------------

bool Pump::beginLoad() {
  if (state_ != PumpState::NoSyringe) return false;
  loadFail_ = LoadFail::None;
  setState(PumpState::Loading);
  enterLoadRetract();
  return true;
}

void Pump::enterLoadRetract() {
  loadStep_ = LoadStep::Retracting;
  homingStarted_ = false;
  stepMs_ = millis();
  openGrippers();
}

bool Pump::park() {
  Motor& m = dev_->motor;
  if (!started_ || state_ != PumpState::NoSyringe || flange_ || !m.homed() || !powerRaw_ || m.moving()) return false;
  m.clearWindow();
  m.jog(-cfg::PARK_SPEED_MM_S);
  return m.moving();
}

bool Pump::parkBackOff() {
  Motor& m = dev_->motor;
  if (!started_ || state_ != PumpState::NoSyringe || flange_ || !powerRaw_ || m.moving()) return false;
  parkFreeSteps_ = INT32_MIN;
  m.setWindow(INT32_MIN, m.positionSteps() + syringe::stepsFromMm(cfg::PARK_BACKOFF_MAX_MM));
  // The park move to this switch proved the direction: the lever may take the whole back-off to free.
  m.jogOffSwitch(cfg::PARK_BACKOFF_SPEED_MM_S, cfg::PARK_BACKOFF_MAX_MM);
  if (!m.moving()) m.clearWindow();
  return m.moving();
}

bool Pump::parkBackOffDone() {
  Motor& m = dev_->motor;
  if (!m.moving()) {
    m.clearWindow();
    return true;
  }
  // Not debounced: the debounced state may not even show the press yet when the back-off starts.
  if (parkFreeSteps_ == INT32_MIN && !dev_->switches.rawActive(Switch::LimitLeft)) {
    parkFreeSteps_ = m.positionSteps();
    m.setWindow(INT32_MIN, parkFreeSteps_ + syringe::stepsFromMm(cfg::PARK_CLEAR_MM));
  }
  return false;
}

bool Pump::closeGrippersParked() {
  if (!started_ || state_ != PumpState::NoSyringe || flange_ || !powerRaw_) return false;
  closeGrippers();
  return true;
}

bool Pump::continueLoad() {
  if (state_ != PumpState::Loading || loadStep_ != LoadStep::Stopped || !flange_) return false;
  return startSearch(millis());
}

void Pump::holdLoad() {
  if (state_ != PumpState::Loading || loadStep_ != LoadStep::Detected) return;
  loadStep_ = LoadStep::Stopped;
  stepMs_ = millis();
}

bool Pump::startSearch(uint32_t now) {
  if (!dev_->power.driveSupply()) {
    loadFailed(LoadFail::NoPower);
    return false;
  }
  if (!prepareDriver()) {
    loadFailed(LoadFail::DriveFault);
    return false;
  }
  // 80 Hz set, but the board runs at 10 Hz (jumper): the search would be too fast for the samples.
  if (dev_->loadCell.online() && dev_->loadCell.slowerThanSet()) {
    loadFailed(LoadFail::SensorRate);
    return false;
  }
  approach_.start(cfgData(), searchLimitSteps());
  motion_ = Motion::Approach;
  loadStep_ = LoadStep::Approaching;
  stepMs_ = now;
  return true;
}

void Pump::cancelLoad() {
  if (state_ == PumpState::Ready && loadStep_ == LoadStep::Done) {
    finishLoad();
    return;
  }
  if (state_ != PumpState::Loading) return;
  switch (loadStep_) {
    case LoadStep::Approaching:
      approach_.abort();
      motion_ = Motion::None;
      loadStep_ = LoadStep::Stopped;
      stepMs_ = millis();
      break;
    case LoadStep::Gripping:
      break;  // finishes by itself within SERVO_MOVE_MS
    default:
      haltMotor();
      motion_ = Motion::None;
      dev_->motor.clearWindow();
      openGrippers();
      setState(PumpState::NoSyringe);
      break;
  }
}

void Pump::retryLoad() {
  if (state_ != PumpState::Loading || loadStep_ != LoadStep::Failed) return;
  loadFail_ = LoadFail::None;
  enterLoadRetract();
}

void Pump::finishLoad() {
  if (loadStep_ == LoadStep::Done) loadStep_ = LoadStep::Retracting;
}

void Pump::loadFailed(LoadFail f) {
  loadFail_ = f;
  loadStep_ = LoadStep::Failed;
  stepMs_ = millis();
  dev_->motor.clearWindow();
}

const char* Pump::loadFailText() const {
  switch (loadFail_) {
    case LoadFail::NoPlunger:
      return "Kein Kolben gefunden. Ist der Kolben zu weit herausgezogen?";
    case LoadFail::SyringeLeft: return "Die Spritze hat die Halterung verlassen.";
    case LoadFail::SensorError: return "Die Pumpe kann den Druck nicht messen.";
    case LoadFail::NoPower: return "Der Antrieb hat keinen Strom. Bitte das Netzteil anschließen.";
    case LoadFail::DriveFault: return "Der Antrieb antwortet nicht.";
    case LoadFail::WrongDirection: return "Der Antrieb fährt in die falsche Richtung.";
    case LoadFail::SensorRate: return "Die Druckmessung ist falsch eingestellt.";
    default: return "";
  }
}

void Pump::updateLoading(uint32_t now) {
  switch (loadStep_) {
    case LoadStep::Retracting: {
      if (!homingStarted_) {
        if (!grippersAt(cfgData().servoOpen)) openGrippers();
        if (!grippersSettledOpen(now)) return;
        if (!dev_->power.driveSupply()) {
          loadFailed(LoadFail::NoPower);
          return;
        }
        startHoming(now);
        homingStarted_ = true;
        return;
      }
      const int8_t r = homingStep(now);
      if (r == 0) return;
      if (r > 0) {
        loadStep_ = flange_ ? LoadStep::Detected : LoadStep::WaitFlange;
        stepMs_ = now;
        if (!flange_ && now - homingMs_ >= 150u) dev_->indicators.readyTone();
      } else if (fault_ == PumpFault::HomingStopped) {
        fault_ = PumpFault::None;  // stopped by the user: same as cancel
        setState(PumpState::NoSyringe);
      } else if (fault_ == PumpFault::NoPower) {
        fault_ = PumpFault::None;  // the wizard shows it, OK tries again
        loadFailed(LoadFail::NoPower);
      } else {
        setState(PumpState::Fault);
      }
      return;
    }

    case LoadStep::WaitFlange:
      if (flange_) {
        loadStep_ = LoadStep::Detected;
        stepMs_ = now;
      }
      return;

    case LoadStep::Detected:
      if (!flange_) {
        loadStep_ = LoadStep::WaitFlange;
        stepMs_ = now;
        return;
      }
      // The spring clamp holds the syringe: start by itself once the flange switch has been steady
      // for LOAD_SETTLE_MS (the hand is off the syringe, a bouncing switch restarts the wait).
      if (now - stepMs_ < cfg::LOAD_SETTLE_MS || !flangeRaw_ || now - flangeSince_ < cfg::LOAD_SETTLE_MS) return;
      startSearch(now);
      return;

    case LoadStep::Stopped:
      if (!flange_) {
        loadStep_ = LoadStep::WaitFlange;
        stepMs_ = now;
      }
      return;

    case LoadStep::Approaching:
      if (!flange_ || !dev_->power.driveSupply()) {
        approach_.abort();
        motion_ = Motion::None;
        loadFailed(flange_ ? LoadFail::NoPower : LoadFail::SyringeLeft);
        return;
      }
      approach_.update();
      if (approach_.busy()) return;
      motion_ = Motion::None;
      if (dev_->motor.lastStop() == StopReason::WrongDirection) {
        loadFailed(LoadFail::WrongDirection);
        return;
      }
      switch (approach_.result()) {
        case PlungerApproach::Result::Contact:
          closeGrippers();
          loadStep_ = LoadStep::Gripping;
          stepMs_ = now;
          break;
        case PlungerApproach::Result::NotFound: loadFailed(LoadFail::NoPlunger); break;
        case PlungerApproach::Result::SensorError: loadFailed(LoadFail::SensorError); break;
        default:  // stopped (Start/Stop, back key)
          loadStep_ = LoadStep::Stopped;
          stepMs_ = now;
          break;
      }
      return;

    case LoadStep::Gripping:
      if (!servosSettled(now)) return;  // without 12 V the arms stand still: wait for it
      primed_ = 0.0f;
      delivered_ = 0.0f;
      bolusGiven_ = bolusTotal_ = 0.0f;
      runMs_ = 0;
      justCompleted_ = false;
      loadStep_ = LoadStep::Done;
      setState(PumpState::Ready);
      dev_->indicators.clampedTone();
      // Every new syringe starts from the defaults (2026-11-28): a program set for the previous syringe (kept
      // through unloading) would keep its volume, e.g. 49.4 ml on a syringe holding 49.7 ml.
      resetProgram();  // needs Ready for the content
      return;

    default:
      return;
  }
}

// --- Unloading -------------------------------------------------------------------------------

bool Pump::beginUnload(bool thenOff) {
  switch (state_) {
    case PumpState::Ready:
    case PumpState::Running:
    case PumpState::Paused:
    case PumpState::Loading:
      break;
    default:
      return false;
  }
  if (motion_ == Motion::Approach) approach_.abort();
  haltMotor();
  endBolusAccounting();
  if (motion_ == Motion::Prime) endPrimeAccounting();
  motion_ = Motion::None;
  dev_->motor.clearWindow();
  if (infusing()) finishInfusion();
  loadStep_ = LoadStep::Retracting;
  unloadStep_ = UnloadStep::Releasing;
  offAfterUnload_ = thenOff;
  offRequest_ = false;
  stepMs_ = millis();
  setState(PumpState::Unloading);
  openGrippers();  // first release the plunger, then move back
  return true;
}

void Pump::updateUnloading(uint32_t now) {
  Motor& m = dev_->motor;
  switch (unloadStep_) {
    case UnloadStep::Releasing:
      if (!grippersAt(cfgData().servoOpen)) openGrippers();
      if (!grippersSettledOpen(now)) return;  // also waits for the 12 V: unpowered servos stay closed
      if (!prepareDriver()) {  // no confirmed microstepping: do not move, the grippers are open anyway
        unloadStep_ = UnloadStep::WaitRemoval;
        removedSince_ = now;
        stepMs_ = now;
        dev_->indicators.readyTone();
        return;
      }
      m.setWindow(INT32_MIN, m.positionSteps() + syringe::stepsFromMm(cfg::UNLOAD_RETRACT_MM));
      m.jog(cfg::UNLOAD_SPEED_MM_S);
      motion_ = Motion::Retract;
      unloadStep_ = UnloadStep::Retracting;
      stepMs_ = now;
      return;

    case UnloadStep::Retracting:
      if (m.moving() && !powerRaw_) {  // stop at once; once the 12 V are back: grippers settle, move back
        haltMotor();
        motion_ = Motion::None;
        m.clearWindow();
        unloadStep_ = UnloadStep::Releasing;
        stepMs_ = now;
        return;
      }
      if (m.moving()) return;
      motion_ = Motion::None;
      m.clearWindow();
      unloadStep_ = UnloadStep::WaitRemoval;
      removedSince_ = now;
      stepMs_ = now;
      dev_->indicators.readyTone();
      return;

    case UnloadStep::WaitRemoval:
      if (dev_->switches.active(Switch::Flange)) {
        removedSince_ = now;
        return;
      }
      if (now - removedSince_ < cfg::UNLOAD_REMOVED_MS) return;
      if (offAfterUnload_) {  // switching off: the park move follows instead of the homing (PowerFlow)
        offAfterUnload_ = false;
        offRequest_ = true;
        setState(PumpState::NoSyringe);
        return;
      }
      startHoming(now);
      unloadStep_ = UnloadStep::Homing;
      stepMs_ = now;
      return;

    case UnloadStep::Homing: {
      const int8_t r = homingStep(now);
      if (r == 0) return;
      if (r > 0 || fault_ == PumpFault::HomingStopped) {
        fault_ = PumpFault::None;  // a stopped homing is repeated by the next load
        setState(PumpState::NoSyringe);
        if (r > 0) dev_->indicators.readyTone();
      } else {
        setState(PumpState::Fault);
      }
      return;
    }
  }
}

// --- Syringe readouts ------------------------------------------------------------------------

bool Pump::syringeLoaded() const {
  return state_ == PumpState::Ready || state_ == PumpState::Running || state_ == PumpState::Paused;
}

bool Pump::contentKnown() const { return cfgData().emptyPosValid != 0 && syringeLoaded(); }

float Pump::contentMl() const {
  if (!contentKnown()) return -1.0f;
  const int32_t steps = dev_->motor.positionSteps() - emptyStopSteps();
  return steps > 0 ? syringe::mlFromSteps(cfgData(), steps) : 0.0f;
}

float Pump::capacityMl() const { return cfgData().capacityMl; }

float Pump::fillFraction() const {
  if (!contentKnown()) return -1.0f;
  const float cap = capacityMl();
  return cap > 0.0f ? clampf(contentMl() / cap, 0.0f, 1.0f) : -1.0f;
}

// Volume until the motion stops at the empty position, -1 = unknown.
float Pump::contentLeftMl() const {
  const int32_t stopAt = infusing() ? emptySteps_ : emptyStopSteps();
  if (stopAt == INT32_MIN || !syringeLoaded()) return -1.0f;
  const int32_t steps = dev_->motor.positionSteps() - stopAt;
  return steps > 0 ? syringe::mlFromSteps(cfgData(), steps) : 0.0f;
}

// --- Start checks and infusion ---------------------------------------------------------------

StartCheck Pump::checkStart() const {
  if (state_ == PumpState::NoSyringe) return StartCheck::NoSyringe;
  if (state_ != PumpState::Ready && state_ != PumpState::Paused) return StartCheck::NotReady;
  if (motion_ != Motion::None) return StartCheck::NotReady;  // wait for occlusion relief too (S4)
  if (positionLost_) return StartCheck::PositionLost;
  if (!dev_->power.driveSupply()) return StartCheck::NoPower;
  if (dev_->power.onBattery() && dev_->power.level() == BatteryLevel::Empty) return StartCheck::BatteryEmpty;
  if (!driverReady()) return StartCheck::DriveFault;
  if (!flange_ || !dev_->switches.active(Switch::Flange)) return StartCheck::SyringeOut;
  if (!dev_->loadCell.online()) return StartCheck::SensorOffline;
  if (state_ == PumpState::Ready) {
    const float content = contentMl();
    if (!program_.isSet() || !program_.valid(content)) return StartCheck::NoProgram;
    if (content >= 0.0f &&
        (content < cfg::VOLUME_MIN_ML || program_.effectiveVolume(content) > content + VOLUME_TOLERANCE_ML)) {
      return StartCheck::VolumeTooLarge;
    }
  }
  if (!dev_->loadCell.calibrated()) return StartCheck::SensorUncalibrated;
  return StartCheck::Ok;
}

const char* Pump::startCheckName(StartCheck c) {
  switch (c) {
    case StartCheck::Ok: return "ok";
    case StartCheck::NoSyringe: return "no syringe";
    case StartCheck::NotReady: return "not ready";
    case StartCheck::NoProgram: return "no program";
    case StartCheck::NoPower: return "no power";
    case StartCheck::SyringeOut: return "syringe out";
    case StartCheck::SensorOffline: return "sensor offline";
    case StartCheck::SensorUncalibrated: return "sensor uncalibrated";
    case StartCheck::VolumeTooLarge: return "volume too large";
    case StartCheck::DriveFault: return "drive fault";
    case StartCheck::PositionLost: return "position lost";
    case StartCheck::BatteryEmpty: return "battery empty";
    default: return "?";
  }
}

uint8_t Pump::driveIssueCode() const {
  if (driveCause_) return driveCause_;
  if (started_ && powerRaw_ && !dev_->motor.driverConnected()) return 24;
  return 0;
}

const char* Pump::driveFaultText() const {
  static char buf[48];
  switch (driveIssueCode()) {
    case 25: snprintf(buf, sizeof buf, "Der Antrieb ist überhitzt (E25)."); break;
    case 26: snprintf(buf, sizeof buf, "Kurzschluss am Antrieb (E26)."); break;
    case 21: snprintf(buf, sizeof buf, "Der Antrieb ist gestört (E21)."); break;
    default: return startCheckText(StartCheck::DriveFault);
  }
  return buf;
}

const char* Pump::startCheckText(StartCheck c) {
  switch (c) {
    case StartCheck::NoSyringe: return "Keine Spritze eingelegt.";
    case StartCheck::NotReady: return "Die Pumpe ist noch nicht bereit.";
    case StartCheck::NoProgram: return "Bitte zuerst die Infusion einstellen.";
    case StartCheck::NoPower: return "Keine Stromversorgung. Bitte das Netzteil anschließen.";
    case StartCheck::SyringeOut: return "Die Spritze sitzt nicht in der Halterung.";
    case StartCheck::SensorOffline: return "Die Pumpe kann den Druck nicht messen (E10).";
    case StartCheck::SensorUncalibrated: return "Druckmessung nicht eingerichtet: kein Druckalarm (E12).";
    case StartCheck::VolumeTooLarge: return "Das Volumen ist größer als der Spritzeninhalt.";
    case StartCheck::DriveFault: return "Der Antrieb antwortet nicht (E24).";
    case StartCheck::PositionLost: return "Bitte die Spritze entnehmen und neu einlegen.";
    case StartCheck::BatteryEmpty: return "Akku leer. Bitte das Netzteil anschließen.";
    default: return "";
  }
}

bool Pump::start(bool ignoreWarnings) {
  if (state_ != PumpState::Ready) return false;
  prepareDriver();
  const StartCheck c = checkStart();
  if (!(c == StartCheck::Ok || (c == StartCheck::SensorUncalibrated && ignoreWarnings))) return false;
  const SettingsData& s = cfgData();
  const float content = contentMl();
  startSteps_ = dev_->motor.positionSteps();
  hasVolumeLimit_ = !program_.wholeSyringe();
  targetMl_ = program_.effectiveVolume(content);
  endSteps_ = hasVolumeLimit_ ? startSteps_ - syringe::stepsFromMl(s, targetMl_) : INT32_MIN;
  emptySteps_ = emptyStopSteps();
  rate_ = program_.rateMlH();
  delivered_ = 0.0f;
  bolusGiven_ = bolusTotal_ = 0.0f;
  runMs_ = 0;
  justCompleted_ = false;
  nearEndArmed_ = false;
  alarms_->clear(AlarmId::Complete);
  alarms_->clear(AlarmId::SyringeEmpty);
  program_.markSet();
  startDelivery(millis());
  return true;
}

void Pump::startDelivery(uint32_t now) {
  Motor& m = dev_->motor;
  m.setWindow(deliveryMinSteps(), INT32_MAX);
  m.jog(-syringe::speedMmS(cfgData(), rate_));
  motion_ = Motion::Infusion;
  if (state_ != PumpState::Running) setState(PumpState::Running);
  lastRunMs_ = now;
  segmentMs_ = now;
  occlusion_.reset();
  alarms_->clear(AlarmId::PausedTooLong);
}

void Pump::pause() {
  if (state_ == PumpState::Running) {
    toPaused(millis());
  } else if (state_ == PumpState::Paused && motion_ == Motion::Bolus) {
    bolusStop();
  }
}

bool Pump::resume(bool ignoreWarnings) {
  if (state_ != PumpState::Paused) return false;
  prepareDriver();
  const StartCheck c = checkStart();
  if (!(c == StartCheck::Ok || (c == StartCheck::SensorUncalibrated && ignoreWarnings))) return false;
  if (motion_ == Motion::Relief) {
    haltMotor();
    motion_ = Motion::None;
  }
  startDelivery(millis());
  return true;
}

void Pump::endInfusion() {
  if (!infusing()) return;
  haltMotor();
  endBolusAccounting();
  motion_ = Motion::None;
  finishInfusion();
  justCompleted_ = false;
}

bool Pump::changeRate(float mlH) {
  if (!infusing()) return false;
  if (mlH < program_.rateMin() - 1e-4f || mlH > program_.rateMax() + 1e-4f) return false;
  program_.setRate(mlH, contentMl());
  rate_ = mlH;
  if (motion_ == Motion::Infusion) dev_->motor.jog(-syringe::speedMmS(cfgData(), rate_));
  if (!nearEndEnabled() || secondsLeft() > cfgData().nearEndMin * 60u) alarms_->clear(AlarmId::NearEnd);
  return true;
}

void Pump::finishInfusion() {
  delivered_ = syringe::mlFromSteps(cfgData(), startSteps_ - dev_->motor.positionSteps());
  motion_ = Motion::None;
  dev_->motor.clearWindow();
  alarms_->clear(AlarmId::NearEnd);
  alarms_->clear(AlarmId::PausedTooLong);
  program_.clearSet();
  setState(PumpState::Ready);
}

void Pump::toPaused(uint32_t now) {
  haltMotor();
  endBolusAccounting();
  motion_ = Motion::None;
  dev_->motor.clearWindow();
  if (state_ != PumpState::Paused) setState(PumpState::Paused);
  reminderMs_ = now;
}

void Pump::endBolusAccounting() {
  if (motion_ != Motion::Bolus) return;
  bolusGiven_ = syringe::mlFromSteps(cfgData(), bolusStartSteps_ - dev_->motor.positionSteps());
  bolusTotal_ += bolusGiven_;
  motion_ = Motion::None;
}

// Checks every loop while the infusion or a bolus moves the plunger.
void Pump::superviseDelivery(uint32_t now) {
  Motor& m = dev_->motor;
  LoadCell& lc = dev_->loadCell;
  if (!m.moving()) {
    onDeliveryStopped(now);
    return;
  }
  if (!flange_) {
    toPaused(now);
    alarms_->raise(AlarmId::SyringeOut);
    syringeOutRaised_ = true;
    return;
  }
  if (!lc.online() || lc.saturated()) {
    toPaused(now);
    alarms_->raise(AlarmId::SensorFault);
    return;
  }
  if (!dev_->power.driveSupply()) {  // at once: an unpowered motor does not move, the counter would drift
    toPaused(now);
    alarms_->raise(AlarmId::PowerLost);
    return;
  }
  if (lc.calibrated() && occlusion_.update(lc, cfgData(), true, now - segmentMs_)) {
    if (occlusion_.state() == OcclusionState::SensorFault) {
      toPaused(now);
      alarms_->raise(AlarmId::SensorFault);
    } else {
      occlusionStop(now);
    }
    return;
  }
  if (state_ == PumpState::Running && motion_ == Motion::Infusion) updateNearEnd();
}

void Pump::onDeliveryStopped(uint32_t now) {
  Motor& m = dev_->motor;
  const StopReason r = m.lastStop();
  const int32_t pos = m.positionSteps();
  const bool wasBolus = motion_ == Motion::Bolus;
  const bool wasTimed = wasBolus && bolusTimed_;
  endBolusAccounting();
  motion_ = Motion::None;

  if (r == StopReason::Target) {
    // A volume limit at most VOLUME_TOLERANCE_ML beyond the content ends at the empty stop: complete.
    const float deliveredNow = syringe::mlFromSteps(cfgData(), startSteps_ - pos);
    const bool atEmpty = emptySteps_ != INT32_MIN && pos <= emptySteps_;
    if (hasVolumeLimit_ && (pos <= endSteps_ || (atEmpty && targetMl_ - deliveredNow <= VOLUME_TOLERANCE_ML))) {
      finishInfusion();
      justCompleted_ = true;
      alarms_->raise(AlarmId::Complete, delivered_);
      return;
    }
    if (atEmpty) {
      finishInfusion();
      // Whole syringe (no volume limit) finished regularly at the empty position: pass 1.0f so
      // Alarms::update() plays the end-of-infusion melody instead of the high alarm when optional tones are on.
      alarms_->raise(AlarmId::SyringeEmpty, hasVolumeLimit_ ? 0.0f : 1.0f);
      return;
    }
    if (wasBolus) {  // bolus cap reached
      bolusDone_ = wasTimed;  // "Menge und Zeit": the whole amount is given
      if (state_ == PumpState::Running) {
        startDelivery(now);
      } else {
        m.clearWindow();
      }
      return;
    }
  } else if (r == StopReason::StopKey) {
    if (state_ == PumpState::Running) {
      toPaused(now);
    } else {
      m.clearWindow();
    }
    return;
  } else if (r == StopReason::ForceLimit) {
    occlusionStop(now);
    return;
  } else if (r == StopReason::WrongDirection) {
    toPaused(now);
    wrongDirectionStop();
    return;
  }
  toPaused(now);
  alarms_->raise(AlarmId::DriveFault);
}

bool Pump::wrongDirectionStop() {
  const Motor& m = dev_->motor;
  if (m.moving() || m.lastStop() != StopReason::WrongDirection) return false;
  positionLost_ = true;  // the head moved the other way than counted (a gripped plunger was pulled)
  alarms_->raise(AlarmId::WrongDirection);
  return true;
}

// Occlusion: stop, raise the alarm, pause and relieve the pressure (the grippers pull the plunger
// back by at most RELIEF_MAX_MM until the force has dropped to the contact level).
void Pump::occlusionStop(uint32_t now) {
  toPaused(now);
  alarms_->raise(AlarmId::Occlusion);
  LoadCell& lc = dev_->loadCell;
  if (!lc.online() || !lc.calibrated()) return;
  Motor& m = dev_->motor;
  m.setWindow(INT32_MIN, m.positionSteps() + syringe::stepsFromMm(cfg::RELIEF_MAX_MM));
  m.jog(cfg::RELIEF_SPEED_MM_S);
  motion_ = Motion::Relief;
}

void Pump::updateRelief() {
  Motor& m = dev_->motor;
  LoadCell& lc = dev_->loadCell;
  if (m.moving() && lc.online() && dev_->power.driveSupply() && lc.forceFastN() > cfgData().contactForceN) return;
  wrongDirectionStop();
  haltMotor();
  motion_ = Motion::None;
  m.clearWindow();
  if (dev_->power.driveSupply() && !alarms_->active(AlarmId::WrongDirection)) dev_->indicators.readyTone();
}

bool Pump::nearEndEnabled() const { return cfgData().nearEndOn != 0 && cfgData().nearEndMin > 0; }

void Pump::updateNearEnd() {
  if (!nearEndEnabled()) {  // switched off (Settings): no NearEnd alarm, a pending one goes away
    nearEndArmed_ = false;
    alarms_->clear(AlarmId::NearEnd);
    return;
  }
  const uint32_t left = secondsLeft();
  const uint32_t threshold = cfgData().nearEndMin * 60u;
  if (left > threshold) {
    nearEndArmed_ = true;  // only an infusion that was longer than the pre-alarm time gets one
  } else if (nearEndArmed_) {
    alarms_->raise(AlarmId::NearEnd, static_cast<float>((left + 59) / 60));
    nearEndArmed_ = false;
  }
}

// --- Bolus and prime -------------------------------------------------------------------------

float Pump::bolusLimitMl() const { return cfgData().bolusMaxMl; }

float Pump::bolusRateMlH() const {
  const float mx = syringe::maxBolusRateMlH(cfgData());
  return cfgData().bolusRateMlH < mx ? cfgData().bolusRateMlH : mx;
}

float Pump::bolusAvailableMl() const {
  const float cap = bolusLimitMl();
  if (!infusing() || !dev_) return 0.0f;
  const int32_t lo = deliveryMinSteps();
  if (lo == INT32_MIN) return cap;  // no volume limit and the content unknown: only the cap
  const float left = syringe::mlFromSteps(cfgData(), dev_->motor.positionSteps() - lo);
  return left < 0.0f ? 0.0f : (left < cap ? left : cap);
}

uint32_t Pump::bolusSecondsLeft() const {
  if (!bolusTimed() || bolusRunRate_ <= 0.0f) return 0;
  const float left = bolusTarget_ - bolusGivenMl();
  return left > 0.0f ? static_cast<uint32_t>(left * 3600.0f / bolusRunRate_ + 0.999f) : 0;
}

bool Pump::takeBolusDone(float& ml) {
  if (!bolusDone_) return false;
  bolusDone_ = false;
  ml = bolusGiven_;
  return true;
}

bool Pump::bolusStart(float ml, float rateMlH) {
  if (!infusing() || positionLost_) return false;
  if (motion_ != Motion::Infusion && motion_ != Motion::None) return false;
  // After an occlusion the line is checked first: no bolus while the alarm is not acknowledged.
  if (state_ == PumpState::Paused && alarms_->active(AlarmId::Occlusion)) return false;
  if (!flange_ || !dev_->power.driveSupply() || !dev_->loadCell.online() || !prepareDriver()) return false;
  Motor& m = dev_->motor;
  const SettingsData& s = cfgData();
  const int32_t pos = m.positionSteps();
  const bool timed = ml > 0.0f;
  float amount = bolusLimitMl();
  float rate = bolusRateMlH();
  if (timed) {
    if (ml < amount) amount = ml;
    const float mx = syringe::maxBolusRateMlH(s);
    rate = rateMlH < cfg::BOLUS_RATE_MIN_ML_H ? cfg::BOLUS_RATE_MIN_ML_H : rateMlH;
    if (rate > mx) rate = mx;
  }
  const int32_t minSteps = maxI(pos - syringe::stepsFromMl(s, amount), deliveryMinSteps());
  if (pos <= minSteps) return false;
  bolusStartSteps_ = pos;
  bolusGiven_ = 0.0f;
  bolusTimed_ = timed;
  bolusDone_ = false;
  bolusTarget_ = amount;
  bolusRunRate_ = rate;
  m.setWindow(minSteps, INT32_MAX);
  m.jog(-syringe::speedMmS(s, rate));
  if (state_ == PumpState::Paused) {
    segmentMs_ = millis();
    occlusion_.reset();
  }
  motion_ = Motion::Bolus;
  return true;
}

void Pump::bolusStop() {
  if (motion_ != Motion::Bolus) return;
  Motor& m = dev_->motor;
  if (state_ == PumpState::Running) {
    endBolusAccounting();
    m.setWindow(deliveryMinSteps(), INT32_MAX);
    m.jog(-syringe::speedMmS(cfgData(), rate_));  // ramps back to the infusion rate
    motion_ = Motion::Infusion;
  } else {
    haltMotor();
    endBolusAccounting();
    m.clearWindow();
  }
}

float Pump::bolusGivenMl() const {
  if (motion_ != Motion::Bolus) return bolusGiven_;
  return syringe::mlFromSteps(cfgData(), bolusStartSteps_ - dev_->motor.positionSteps());
}

float Pump::bolusTotalMl() const {
  if (motion_ != Motion::Bolus) return bolusTotal_;
  return bolusTotal_ + bolusGivenMl();
}

bool Pump::primeStart() {
  if (state_ != PumpState::Ready || motion_ != Motion::None || positionLost_) return false;
  // The force sensor guards the prime (pressure level, force limit): it must deliver samples.
  if (!flange_ || !dev_->power.driveSupply() || !dev_->loadCell.online() || !prepareDriver()) return false;
  Motor& m = dev_->motor;
  const int32_t pos = m.positionSteps();
  const int32_t minSteps = maxI(pos - syringe::stepsFromMl(cfgData(), cfg::PRIME_MAX_ML), emptyStopSteps());
  if (pos <= minSteps) return false;
  primeStartSteps_ = pos;
  m.setWindow(minSteps, INT32_MAX);
  m.jog(-cfg::PRIME_SPEED_MM_S);
  motion_ = Motion::Prime;
  return true;
}

void Pump::primeStop() {
  if (motion_ != Motion::Prime) return;
  haltMotor();
  endPrimeAccounting();
  motion_ = Motion::None;
  dev_->motor.clearWindow();
}

void Pump::endPrimeAccounting() {
  const int32_t pos = dev_->motor.positionSteps();
  primed_ += syringe::mlFromSteps(cfgData(), primeStartSteps_ - pos);
  primeStartSteps_ = pos;
}

float Pump::primedMl() const {
  if (motion_ != Motion::Prime) return primed_;
  return primed_ + syringe::mlFromSteps(cfgData(), primeStartSteps_ - dev_->motor.positionSteps());
}

// Ready: prime and service dispense end by window, key release or a safety condition.
void Pump::updatePrime() {
  Motor& m = dev_->motor;
  LoadCell& lc = dev_->loadCell;
  if (motion_ == Motion::Prime) {
    const bool overForce = lc.calibrated() && lc.forceFastN() >= pressureLimitN();
    if (m.moving() && flange_ && dev_->power.driveSupply() && lc.online() && !overForce) return;
    wrongDirectionStop();
    primeStop();
  } else if (motion_ == Motion::Dispense) {
    if (m.moving() && flange_ && dev_->power.driveSupply() && lc.online()) return;
    wrongDirectionStop();
    serviceStop();
  }
}

// --- Readouts --------------------------------------------------------------------------------

float Pump::deliveredMl() const {
  if (!infusing()) return delivered_;
  return syringe::mlFromSteps(cfgData(), startSteps_ - dev_->motor.positionSteps());
}

bool Pump::hasVolumeLimit() const { return infusing() ? hasVolumeLimit_ : !program_.wholeSyringe(); }

float Pump::targetVolumeMl() const { return infusing() ? targetMl_ : program_.effectiveVolume(contentMl()); }

float Pump::volumeLeftMl() const {
  if (!infusing()) return program_.effectiveVolume(contentMl());
  if (hasVolumeLimit_) {
    const float left = targetMl_ - deliveredMl();
    return left > 0.0f ? left : 0.0f;
  }
  const float c = contentLeftMl();
  return c > 0.0f ? c : 0.0f;
}

uint32_t Pump::secondsLeft() const {
  if (!infusing()) return program_.timeS();
  if (rate_ <= 0.0f) return 0;
  float v = volumeLeftMl();
  if (hasVolumeLimit_) {
    const float c = contentLeftMl();
    if (c >= 0.0f && c < v) v = c;
  }
  return static_cast<uint32_t>(v / rate_ * 3600.0f + 0.5f);
}

uint32_t Pump::runningSeconds() const { return runMs_ / 1000u; }

float Pump::rateMlH() const { return infusing() ? rate_ : program_.rateMlH(); }

float Pump::forceN() const { return dev_->loadCell.calibrated() ? dev_->loadCell.forceN() : 0.0f; }

float Pump::pressureLimitN() const { return settings_->pressureLimitN(); }

float Pump::pressureFraction() const {
  const float limit = pressureLimitN();
  return limit > 0.0f ? clampf(forceN() / limit, 0.0f, 1.5f) : 0.0f;
}

float Pump::pressureBaselineN() const {
  const bool delivering = motion_ == Motion::Infusion || motion_ == Motion::Bolus;
  return delivering && occlusion_.baselineReady() ? occlusion_.baselineForceN() : NAN;
}

OcclusionState Pump::pressureState() const {
  if (!dev_->loadCell.online()) return OcclusionState::SensorFault;
  if (motion_ == Motion::Infusion || motion_ == Motion::Bolus) return occlusion_.state();
  return OcclusionDetector::classify(forceN(), pressureLimitN());
}

// --- Motion control and service --------------------------------------------------------------

void Pump::stopMotion() {
  const uint32_t now = millis();
  Motor& m = dev_->motor;
  switch (motion_) {
    case Motion::None:
      return;
    case Motion::Infusion:
    case Motion::Bolus:
      if (state_ == PumpState::Running) {
        toPaused(now);
      } else {
        haltMotor();
        endBolusAccounting();
        m.clearWindow();
      }
      return;
    case Motion::Prime:
      primeStop();
      return;
    case Motion::Dispense:
      serviceStop();
      return;
    case Motion::Relief:
      haltMotor();
      motion_ = Motion::None;
      m.clearWindow();
      return;
    case Motion::Approach:
      approach_.abort();
      motion_ = Motion::None;
      loadStep_ = LoadStep::Stopped;
      stepMs_ = now;
      return;
    case Motion::Retract:
      haltMotor();
      motion_ = Motion::None;
      m.clearWindow();
      if (state_ == PumpState::Unloading) {
        unloadStep_ = UnloadStep::WaitRemoval;
        removedSince_ = now;
      }
      return;
    case Motion::Homing:
      haltMotor();
      motion_ = Motion::None;
      if (state_ == PumpState::Loading) {
        openGrippers();
        setState(PumpState::NoSyringe);
      } else if (state_ == PumpState::Unloading) {
        setState(PumpState::NoSyringe);
      } else {
        setFault(PumpFault::HomingStopped);
      }
      return;
  }
}

bool Pump::serviceDispense(float mm, float speedMmS) {
  if (state_ != PumpState::Ready || motion_ != Motion::None || !flange_ || mm <= 0.0f || positionLost_) return false;
  if (!dev_->power.driveSupply() || !dev_->loadCell.online() || !prepareDriver()) return false;
  Motor& m = dev_->motor;
  const int32_t pos = m.positionSteps();
  const int32_t end = maxI(pos - syringe::stepsFromMm(mm), emptyStopSteps());
  if (pos <= end) return false;
  serviceStartSteps_ = pos;
  serviceEndSteps_ = end;
  m.setWindow(end, INT32_MAX);
  m.jog(-clampf(speedMmS, 0.01f, cfg::MOTOR_MAX_SPEED_MM_S));
  motion_ = Motion::Dispense;
  return true;
}

void Pump::serviceStop() {
  if (motion_ != Motion::Dispense) return;
  haltMotor();
  motion_ = Motion::None;
  dev_->motor.clearWindow();
}

float Pump::serviceMovedMm() const {
  return (serviceStartSteps_ - dev_->motor.positionSteps()) / cfg::STEPS_PER_MM;
}

bool Pump::forceLimitHit() const {
  if (!dev_) return false;
  const Motor& m = dev_->motor;
  const LoadCell& lc = dev_->loadCell;
  if (!m.moving() || !lc.calibrated()) return false;
  const float f = lc.forceN();
  const float limit = cfgData().hardLimitN;
  const float v = m.speedMmS();
  return (f > limit && v < 0.0f) || (f < -limit && v > 0.0f);
}

// --- Motor driver ----------------------------------------------------------------------------

bool Pump::driverReady() const { return !driverStale_ && dev_->motor.driverConnected(); }

bool Pump::reinitDriver(uint32_t now) {
  driverTryMs_ = now;
  driverCheckMs_ = now;
  if (!dev_->motor.reinitDriver()) return false;
  dev_->motor.driver().GSTAT(GSTAT_ALL);  // clear the flags, so the next event shows up
  const uint8_t g = dev_->motor.driver().GSTAT();
  if (g & GSTAT_ERRORS) {  // error still there: outputs off, retry later
    driveCause_ = faultCode(g, dev_->motor.driver().DRV_STATUS());
    return false;
  }
  driverStale_ = false;
  driveCause_ = 0;
  return true;
}

bool Pump::prepareDriver() {
  if (driverStale_ && dev_->power.driveSupply() && !dev_->motor.moving()) reinitDriver(millis());
  return driverReady();
}

// After a 12 V loss: set the driver up again once the supply is back and the motor stands still.
// While the 12 V are present: check GSTAT (reset, drv_err, uv_cp), every DRIVER_CHECK_DOSING_MS while
// a pump motion moves the head. Any flag stops a dosing motion: the head did not move as counted, so
// the position counts as lost until the next homing (unload and load again).
void Pump::updateDriver(uint32_t now) {
  Motor& m = dev_->motor;
  if (!powerRaw_) return;
  if (driverStale_) {
    if (!m.moving() && now - powerSince_ >= cfg::DRIVER_POWERUP_MS && now - driverTryMs_ >= cfg::DRIVER_RETRY_MS) {
      reinitDriver(now);
    }
    return;
  }
  const bool dosing = m.moving() && (motion_ == Motion::Infusion || motion_ == Motion::Bolus ||
                                     motion_ == Motion::Prime || motion_ == Motion::Dispense ||
                                     motion_ == Motion::Relief || motion_ == Motion::Approach);
  const uint32_t interval = dosing ? cfg::DRIVER_CHECK_DOSING_MS : cfg::DRIVER_CHECK_MS;
  if (!m.driverConnected() || now - driverCheckMs_ < interval) return;
  driverCheckMs_ = now;
  // Over-temperature pre-warning: during an infusion a medium alarm (one long tone), the infusion goes
  // on; gone when the driver cooled down. Read twice like GSTAT.
  const bool warm = (m.driver().DRV_STATUS() & DRV_OTPW) && (m.driver().DRV_STATUS() & DRV_OTPW);
  driverWarm_ = warm;
  if (warm && infusing() && !warmRaised_) {
    warmRaised_ = true;
    alarms_->raise(AlarmId::DriverWarm);
  } else if (!warm && warmRaised_) {
    warmRaised_ = false;
    alarms_->clear(AlarmId::DriverWarm);
  }
  // Read twice: a garbled reply must not stop an infusion (no reply reads as 0).
  const uint8_t first = m.driver().GSTAT() & GSTAT_ALL;
  if (first == 0 || (first & m.driver().GSTAT()) == 0) return;
  driveCause_ = faultCode(first, m.driver().DRV_STATUS());
  driverStale_ = true;
  driverTryMs_ = now - cfg::DRIVER_RETRY_MS;  // set it up again as soon as the motor stands still
  switch (motion_) {
    case Motion::Infusion:
    case Motion::Bolus:
    case Motion::Prime:
    case Motion::Dispense:
    case Motion::Relief:
      stopMotion();  // the travel per step is wrong now
      if (syringeLoaded()) {
        positionLost_ = true;
        alarms_->raise(AlarmId::PositionLost);
      }
      break;
    case Motion::Approach:  // the contact position would be wrong: search again after a homing
      approach_.abort();
      motion_ = Motion::None;
      loadFailed(LoadFail::DriveFault);
      break;
    default:
      break;  // homing and the unload retract end at a switch or with open grippers
  }
}

// --- LED -------------------------------------------------------------------------------------

void Pump::updateLed() {
  if (!ledAuto_) return;
  Led led = Led::AmberBlink;
  const AlarmId a = alarms_->current();
  if (a != AlarmId::None && Alarms::level(a) == AlarmLevel::High) {
    led = Led::RedBlink;
  } else if (a != AlarmId::None && Alarms::level(a) == AlarmLevel::Medium) {
    led = Led::AmberBlink;
  } else if (state_ == PumpState::Running && a == AlarmId::None && cfgData().nightMode) {
    led = Led::GreenNight;  // Nachtmodus (I6): discreet green pulse every 5 s while all is well
  } else {
    switch (state_) {
      case PumpState::Fault: led = Led::Red; break;
      case PumpState::Running: led = Led::GreenBlink; break;
      case PumpState::Paused: led = Led::Amber; break;
      case PumpState::Ready:
      case PumpState::NoSyringe: led = Led::Green; break;
      default: led = Led::AmberBlink; break;
    }
  }
  dev_->indicators.setLed(led);
}

const char* Pump::stateName(PumpState s) {
  switch (s) {
    case PumpState::Starting: return "starting";
    case PumpState::Homing: return "homing";
    case PumpState::Fault: return "fault";
    case PumpState::NoSyringe: return "no syringe";
    case PumpState::Loading: return "loading";
    case PumpState::Ready: return "ready";
    case PumpState::Running: return "running";
    case PumpState::Paused: return "paused";
    case PumpState::Unloading: return "unloading";
    default: return "?";
  }
}
