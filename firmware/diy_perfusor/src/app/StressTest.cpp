#include "StressTest.h"
#include <Arduino.h>
#include <math.h>
#include "../Config.h"
#include "../hw/Grippers.h"
#include "../hw/Motor.h"
#include "Devices.h"
#include "PowerManager.h"
#include "Pump.h"
#include "Settings.h"
#include "Syringe.h"

StressTest::Fail StressTest::refusal() const {
  if (pump_.syringeLoaded() || pump_.flangePresent()) return Fail::Syringe;
  if (!dev_.power.driveSupply()) return Fail::Supply;
  if (!dev_.motor.driverConnected() || !dev_.motor.stepGenReady()) return Fail::Driver;
  return Fail::None;
}

bool StressTest::start(Variant v, uint32_t now) {
  if (active()) return true;
  const Fail f = refusal();
  if (f != Fail::None || pump_.motionActive()) {
    fail_ = f;
    return false;
  }
  stats_ = Stats();
  fail_ = Fail::None;
  variant_ = v;
  lastMs_ = pollMs_ = now;
  otpwMs_ = 0;
  drv_ = 0;
  lastCheckCycle_ = 0;
  lastPosMm_ = dev_.motor.positionMm();
  wasEnabled_ = dev_.motor.enabled();
  if (dev_.motor.moving()) dev_.motor.stopNow(StopReason::User);
  dev_.motor.setEnabled(true);
  applyDriverMode();
  openArms(now);
  phase_ = Phase::Arms;
  Serial.printf("load test: start, %s, %.2f mm/s, %u mA\n", v == Variant::Loud ? "loud" : "quiet",
                static_cast<double>(speedMmS()), static_cast<unsigned>(dev_.motor.current()));
  return true;
}

void StressTest::stop() {
  if (!active()) return;
  halt();
  restore();
  phase_ = Phase::Stopped;
  Serial.printf("load test: stopped after %lu cycles, %.0f mAh\n", static_cast<unsigned long>(stats_.cycles),
                static_cast<double>(stats_.mah));
}

void StressTest::setVariant(Variant v) {
  if (v == variant_) return;
  variant_ = v;
  if (!active()) return;
  applyDriverMode();
  if (phase_ == Phase::Shuttle && dev_.motor.moving() && dir_ != 0) dev_.motor.jog(dir_ * speedMmS());
  if (v == Variant::Quiet && phase_ == Phase::ArmsCycle) {  // no more arm cycle: open, and on
    openArms(lastMs_);
    armsStep_ = 2;
  }
}

float StressTest::speedMmS() const {
  if (variant_ == Variant::Loud) return cfg::MOTOR_MAX_SPEED_MM_S;
  const float v = dev_.motor.stealthMaxMmS() * cfg::STRESS_QUIET_SHARE;
  return v < cfg::STRESS_QUIET_MIN_MM_S ? cfg::STRESS_QUIET_MIN_MM_S
         : v > cfg::MOTOR_MAX_SPEED_MM_S ? cfg::MOTOR_MAX_SPEED_MM_S
                                         : v;
}

// Quiet: StealthChop (also when the setting is SpreadCycle), loud: SpreadCycle at every speed.
void StressTest::applyDriverMode() { dev_.motor.setStealthChop(variant_ == Variant::Quiet); }

void StressTest::restore() {
  dev_.motor.clearWindow();
  dev_.motor.setStealthChop(settings_.data().stealthChop != 0);
  if (!wasEnabled_ && !dev_.motor.moving()) dev_.motor.setEnabled(false);
  // the arms open again (a stop inside the arm cycle may leave them closed)
  const SettingsData& s = settings_.data();
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (dev_.grippers.attached(i) && dev_.grippers.angle(i) != s.servoOpen[i]) dev_.grippers.setAngle(i, s.servoOpen[i]);
  }
}

void StressTest::halt() {
  if (dev_.motor.moving() && !pump_.motionActive()) dev_.motor.stopNow(StopReason::User);
  dev_.motor.clearWindow();
  dir_ = 0;
}

void StressTest::failNow(Fail f) {
  halt();
  restore();
  fail_ = f;
  phase_ = Phase::Failed;
  Serial.printf("load test: failed (%u) after %lu cycles, at %.3f mm, DRV_STATUS 0x%08lx\n", static_cast<unsigned>(f),
                static_cast<unsigned long>(stats_.cycles), static_cast<double>(dev_.motor.positionMm()),
                static_cast<unsigned long>(drv_));
}

// The motor stopped without being told: why.
void StressTest::unexpectedStop() {
  switch (dev_.motor.lastStop()) {
    case StopReason::StopKey:
    case StopReason::User:
      stop();
      return;
    case StopReason::LimitLeft:
    case StopReason::LimitRight: failNow(Fail::SwitchEarly); return;
    case StopReason::WrongDirection: failNow(Fail::WrongDirection); return;
    case StopReason::Disabled: failNow(dev_.power.driveSupply() ? Fail::Driver : Fail::Supply); return;
    default: failNow(Fail::Motor); return;
  }
}

void StressTest::openArms(uint32_t now) {
  const SettingsData& s = settings_.data();
  bool moved = false;
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (!dev_.grippers.attached(i) || dev_.grippers.angle(i) != s.servoOpen[i]) {
      dev_.grippers.setAngle(i, s.servoOpen[i]);
      moved = true;
    }
  }
  armsMs_ = moved ? now : now - cfg::SERVO_MOVE_MS;
}

bool StressTest::armsDone(uint32_t now) const { return now - armsMs_ >= cfg::SERVO_MOVE_MS; }

float StressTest::rightEndMm() const { return -cfg::STRESS_END_MARGIN_MM; }
float StressTest::leftEndMm() const { return leftMm_ + cfg::STRESS_END_MARGIN_MM; }

// Way to stand still from v (the S-curve: v^2 / 2a plus the time the deceleration needs to build up),
// plus a margin.
float StressTest::brakeMm(float v) {
  return v * v / (2.0f * cfg::MOTOR_SOFT_ACCEL_MM_S2) + v * cfg::MOTOR_SOFT_ACCEL_MM_S2 / cfg::MOTOR_SOFT_JERK_MM_S3 + 0.3f;
}

void StressTest::beginFindLeft() {
  Motor& m = dev_.motor;
  m.setWindow(syringe::stepsFromMm(-cfg::TRAVEL_MAX_MM), INT32_MAX);
  m.jog(-cfg::HOMING_SPEED_MM_S);
  phase_ = Phase::FindLeft;
}

void StressTest::beginShuttle(int8_t dir) {
  Motor& m = dev_.motor;
  m.setWindow(syringe::stepsFromMm(leftMm_ + cfg::STRESS_GUARD_MM), syringe::stepsFromMm(-cfg::STRESS_GUARD_MM));
  dir_ = dir;
  m.jog(dir * speedMmS());
  phase_ = Phase::Shuttle;
}

void StressTest::update(uint32_t now) {
  if (!active()) return;
  Motor& m = dev_.motor;
  PowerManager& pw = dev_.power;
  const uint32_t dt = now - lastMs_;
  lastMs_ = now;
  stats_.runMs += dt;
  const float pos = m.positionMm();
  stats_.travelMm += fabsf(pos - lastPosMm_);
  lastPosMm_ = pos;
  if (pw.onBattery()) {  // what the battery gives (on the adapter the charger feeds the pump)
    const float a = pw.currentA();
    if (a > 0.0f) {
      stats_.mah += a * static_cast<float>(dt) / 3600.0f;
      stats_.wh += a * pw.packV() * static_cast<float>(dt) / 3.6e6f;
    }
    if (a > stats_.maxA) stats_.maxA = a;
    if (pw.packV() > 1.0f && (stats_.minV <= 0.0f || pw.packV() < stats_.minV)) stats_.minV = pw.packV();
  }

  if (pump_.flangePresent() || pump_.syringeLoaded()) return failNow(Fail::Syringe);
  if (!pw.driveSupply()) return failNow(Fail::Supply);
  if (!m.driverConnected()) return failNow(Fail::Driver);
  if (pw.onBattery() && pw.level() == BatteryLevel::Empty) {  // the goal: the pump switches itself off
    halt();
    restore();
    phase_ = Phase::Empty;
    Serial.printf("load test: battery empty after %.0f mAh, %.2f Wh, %lu cycles\n", static_cast<double>(stats_.mah),
                  static_cast<double>(stats_.wh), static_cast<unsigned long>(stats_.cycles));
    return;
  }
  if (now - pollMs_ >= cfg::STRESS_POLL_MS) {
    pollMs_ = now;
    drv_ = m.driverStatus();
    if (drv_ & DRV_OT) return failNow(Fail::DriverHot);
    if (drv_ & DRV_SHORTS) return failNow(Fail::DriverShort);
    if (drv_ & DRV_OTPW) {
      otpwMs_ += cfg::STRESS_POLL_MS;
      stats_.otpwS = otpwMs_ / 1000;
    }
  }

  switch (phase_) {
    case Phase::Arms:
      if (!armsDone(now)) return;
      if (m.homed()) {
        if (leftKnown_) beginShuttle(-1);
        else beginFindLeft();
      } else {
        m.home();
        phase_ = Phase::Homing;
      }
      return;
    case Phase::Homing:
      if (m.homing() || m.moving()) return;
      if (!m.homed()) return failNow(m.lastStop() == StopReason::WrongDirection ? Fail::WrongDirection : Fail::Homing);
      lastPosMm_ = m.positionMm();  // the new zero is no travel
      if (leftKnown_) beginShuttle(-1);
      else beginFindLeft();
      return;
    case Phase::FindLeft:
      if (m.moving()) return;
      m.clearWindow();
      if (m.lastStop() == StopReason::LimitLeft) {
        leftMm_ = m.positionMm();
        leftKnown_ = true;
        Serial.printf("load test: left switch at %.2f mm\n", static_cast<double>(leftMm_));
        if (rightEndMm() - leftEndMm() < cfg::STRESS_MIN_SPAN_MM) return failNow(Fail::ShortTravel);
        beginShuttle(1);
      } else if (m.lastStop() == StopReason::Target) {
        failNow(Fail::NoLeftSwitch);
      } else {
        unexpectedStop();
      }
      return;
    case Phase::Shuttle: {
      if (!m.moving()) return unexpectedStop();
      const float brake = brakeMm(speedMmS());
      if (dir_ > 0 && pos >= rightEndMm() - brake) {
        if (stats_.cycles >= lastCheckCycle_ + cfg::STRESS_CHECK_EVERY) {  // run on to the right switch
          lastCheckCycle_ = stats_.cycles;
          m.setWindow(syringe::stepsFromMm(leftMm_ + cfg::STRESS_GUARD_MM), INT32_MAX);
          m.jog(cfg::HOMING_SPEED_MM_S);
          phase_ = Phase::Check;
        } else if (variant_ == Variant::Loud) {
          m.stop();
          armsStep_ = 0;
          phase_ = Phase::ArmsCycle;
        } else {
          dir_ = -1;
          m.jog(-speedMmS());
        }
      } else if (dir_ < 0 && pos <= leftEndMm() + brake) {
        dir_ = 1;
        stats_.cycles++;
        m.jog(speedMmS());
      }
      return;
    }
    case Phase::Check:
      if (m.moving()) return;
      if (m.lastStop() != StopReason::LimitRight) return unexpectedStop();
      stats_.checks++;
      stats_.lastLossMm = m.positionMm();  // 0 after the homing: the steps lost (or gained) since
      if (fabsf(stats_.lastLossMm) > stats_.maxLossMm) stats_.maxLossMm = fabsf(stats_.lastLossMm);
      Serial.printf("load test: check %lu, right switch at %.3f mm\n", static_cast<unsigned long>(stats_.checks),
                    static_cast<double>(stats_.lastLossMm));
      if (fabsf(stats_.lastLossMm) > cfg::STRESS_MAX_LOSS_MM) return failNow(Fail::StepLoss);
      if (variant_ == Variant::Loud) {
        armsStep_ = 0;
        phase_ = Phase::ArmsCycle;
      } else {
        beginShuttle(-1);
      }
      return;
    case Phase::ArmsCycle: {
      const SettingsData& s = settings_.data();
      if (armsStep_ == 0) {
        if (m.moving()) return;
        const StopReason r = m.lastStop();
        if (r != StopReason::User && r != StopReason::LimitRight && r != StopReason::Halt) return unexpectedStop();
        for (uint8_t i = 0; i < Grippers::Count; i++) dev_.grippers.setAngle(i, s.servoClosed[i]);
        armsMs_ = now;
        armsStep_ = 1;
      } else if (armsStep_ == 1) {
        if (!armsDone(now)) return;
        openArms(now);
        armsStep_ = 2;
      } else if (armsDone(now)) {
        stats_.armCycles++;
        beginShuttle(-1);
      }
      return;
    }
    default: return;
  }
}
