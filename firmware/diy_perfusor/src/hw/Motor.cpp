#include "Motor.h"
#include <hardware/gpio.h>
#include <hardware/sync.h>
#include <hardware/timer.h>
#include "../Pins.h"
#include "StepGen.h"

namespace {
constexpr float MAX_SPS = cfg::MOTOR_MAX_SPEED_MM_S * cfg::STEPS_PER_MM;
constexpr float TWO_ACCEL = 2.0f * cfg::MOTOR_ACCEL_MM_S2 * cfg::STEPS_PER_MM;  // linear: steps^2/s^2 per step
constexpr float SOFT_FROM_SPS = cfg::MOTOR_SOFT_FROM_MM_S * cfg::STEPS_PER_MM;
constexpr float MAX_ACC = cfg::MOTOR_SOFT_ACCEL_MM_S2 * cfg::STEPS_PER_MM;  // S-curve: steps/s^2
constexpr float JERK = cfg::MOTOR_SOFT_JERK_MM_S3 * cfg::STEPS_PER_MM;      // steps/s^3
constexpr float MIN_ACC = 0.1f * MAX_ACC;  // floor while easing into the goal, so every ramp ends
constexpr float MIN_SPS = cfg::MOTOR_MIN_SPEED_SPS;
constexpr int64_t TUNE_MIN_STEPS = static_cast<int64_t>(cfg::TUNE_MIN_TRAVEL_MM * cfg::STEPS_PER_MM);
constexpr float FULL_TURN_RAD = 6.2831853f;
constexpr float MSPR = cfg::MOTOR_FULL_STEPS * 256.0f;  // 1/256 microsteps per revolution
constexpr float GRAD_PER_BEMF = FULL_TURN_RAD * cfg::TMC_CLOCK_HZ * 1.46f / MSPR;  // x C_BEMF / VM = PWM_GRAD
constexpr float SEGMENT_S = cfg::STEP_SEGMENT_MS / 1000.0f;  // segment length at speed
constexpr float SLOWEST_SPS = 0.01f;  // one step every 100 s, far below any real infusion
// Wrong-direction watch (see wrongDirection()).
constexpr int32_t BEHIND_RELEASE_STEPS = static_cast<int32_t>(cfg::WRONG_DIR_RELEASE_MM * cfg::STEPS_PER_MM);
constexpr int32_t BEHIND_FREE_STEPS = static_cast<int32_t>(cfg::WRONG_DIR_FREE_MM * cfg::STEPS_PER_MM);
constexpr int32_t BEHIND_PROVEN_STEPS = static_cast<int32_t>(cfg::WRONG_DIR_RELEASE_PROVEN_MM * cfg::STEPS_PER_MM);
}  // namespace

const char* stopReasonName(StopReason r) {
  switch (r) {
    case StopReason::None: return "-";
    case StopReason::User: return "stopped";
    case StopReason::LimitRight: return "limit right";
    case StopReason::LimitLeft: return "limit left";
    case StopReason::Emergency: return "emergency stop";
    case StopReason::ForceLimit: return "force limit";
    case StopReason::Disabled: return "driver off";
    case StopReason::Target: return "target reached";
    case StopReason::Halt: return "halted";
    case StopReason::StopKey: return "stop key";
    case StopReason::WrongDirection: return "wrong direction";
    default: return "?";
  }
}

bool Motor::begin(uint16_t currentMa, bool stealthChop, bool invertDir) {
  pinMode(pins::EN, OUTPUT);
  digitalWrite(pins::EN, HIGH);  // driver off
  pinMode(pins::STEP, OUTPUT);
  digitalWrite(pins::STEP, LOW);
  pinMode(pins::DIR, OUTPUT);
  genOk_ = stepgen::begin(pins::STEP, &Motor::onStepGen, this);  // takes STEP over (PIO)
  const stepgen::Info gi = stepgen::info();
  Serial.printf("motor: step generator %s (pio%d sm%d, counter pio%d sm%d, counter read failures %lu)\n",
                genOk_ ? "ok" : "FAILED, the motor cannot move", gi.genPio, gi.genSm, gi.cntPio, gi.cntSm,
                static_cast<unsigned long>(gi.readFails));
  invert_ = invertDir;
  setDirPin(1);

  currentMa_ = currentMa;
  stealth_ = stealthChop;
  Serial2.setTX(pins::TMC_TX);
  Serial2.setRX(pins::TMC_RX);
  Serial2.begin(cfg::TMC_BAUD);
  return reinitDriver();
}

bool Motor::reinitDriver() {
  driver_.begin();                 // PDN_UART as UART, microsteps from register
  driver_.I_scale_analog(false);   // current from rms_current, not VREF
  driver_.toff(cfg::TMC_TOFF);
  driver_.blank_time(cfg::TMC_TBL_CLOCKS);
  driver_.intpol(true);            // 1/64 steps interpolated to 1/256 (also the chip default)
  driver_.microsteps(cfg::MICROSTEPS);
  driver_.iholddelay(cfg::TMC_IHOLDDELAY);  // before rms_current(): IHOLD_IRUN is written as a whole
  driver_.TPOWERDOWN(cfg::TMC_TPOWERDOWN);
  driver_.rms_current(currentMa_, cfg::TMC_HOLD_FACTOR);
  // StealthChop2 (Config, TMC_PWM_*): the PWMCONF shadow of the library started as 0xC10D0024 (PWM_REG 1)
  driver_.pwm_lim(cfg::TMC_PWM_LIM);
  driver_.pwm_reg(cfg::TMC_PWM_REG);
  driver_.pwm_freq(cfg::TMC_PWM_FREQ);
  // Start values: with the automatic tuning off the chip takes PWM_OFS / PWM_GRAD as they are (the AUTO
  // registers follow them), switched on again it tunes from there.
  driver_.pwm_autoscale(false);
  driver_.pwm_autograd(false);
  writeStartValues();
  driver_.pwm_autograd(true);
  driver_.pwm_autoscale(true);
  driver_.en_spreadCycle(!stealth_);
  driver_.TPWMTHRS(stealth_ ? tpwmthrs() : 0);  // SpreadCycle above stealthMaxMmS_
  // StallGuard and CoolStep off. At infusion speeds (a few steps per second) the back-EMF signal
  // is meaningless and gave random stops; the load cell measures the real force instead.
  driver_.TCOOLTHRS(0);
  driver_.SGTHRS(0);
  connected_ = driver_.test_connection() == 0;
  markSettle();  // a reset driver measures the coil again before the first step
  tuneTravel_ = 0;
  tuneStopMs_ = 0;
  tuneSaturated_ = false;
  return connected_;
}

void Motor::markSettle() { readyAtUs_ = time_us_64() + cfg::TMC_SETTLE_MS * 1000ull; }

// --- Current and StealthChop tuning ----------------------------------------------------------

// As TMCStepper::rms_current(): CS from the full-scale voltage 0.325 V, VSENSE (0.180 V) when CS < 16.
Motor::CurrentScale Motor::currentScale(uint16_t mA) {
  const float r = cfg::TMC_R_SENSE + 0.02f;
  CurrentScale c{};
  float cs = 32.0f * 1.41421f * mA / 1000.0f * r / 0.325f - 1.0f;
  c.vsense = cs < 16.0f;
  if (c.vsense) cs = 32.0f * 1.41421f * mA / 1000.0f * r / 0.180f - 1.0f;
  c.cs = static_cast<uint8_t>(cs < 0.0f ? 0.0f : cs > 31.0f ? 31.0f : cs);
  c.rmsA = (c.cs + 1) / 32.0f * (c.vsense ? 0.180f : 0.325f) / r / 1.41421f;
  return c;
}

// TMC_PWM_FACTOR: the datasheet formulas gave twice the values measured on the motor (Config).
float Motor::coilFromOfs(uint8_t ofs, float vm, float rmsA) {
  return rmsA > 0.0f ? cfg::TMC_PWM_FACTOR * ofs * vm / (374.0f * rmsA) : 0.0f;
}

float Motor::bemfFromGrad(uint8_t grad, float vm) { return cfg::TMC_PWM_FACTOR * grad * vm / GRAD_PER_BEMF; }

uint8_t Motor::ofsFor(float coilOhm, float vm, float rmsA) {
  const long v = lroundf(374.0f * coilOhm * rmsA / (vm * cfg::TMC_PWM_FACTOR));
  return static_cast<uint8_t>(v < 1 ? 1 : v > 255 ? 255 : v);
}

uint8_t Motor::gradFor(float bemfVsRad, float vm) {
  const long v = lroundf(bemfVsRad * GRAD_PER_BEMF / (vm * cfg::TMC_PWM_FACTOR));
  return static_cast<uint8_t>(v < 1 ? 1 : v > 255 ? 255 : v);
}

void Motor::writeStartValues() {
  startOfs_ = cfg::TMC_PWM_OFS_START;
  startGrad_ = cfg::TMC_PWM_GRAD_START;
  if (coilOhm_ > 0.0f && bemf_ > 0.0f) {
    startOfs_ = ofsFor(coilOhm_, supplyV(), actualCurrentA());
    startGrad_ = gradFor(bemf_, supplyV());
  }
  driver_.pwm_ofs(startOfs_);
  driver_.pwm_grad(startGrad_);
}

void Motor::setTune(float coilOhm, float bemfVsRad) {
  const bool known = coilOhm > 0.0f && bemfVsRad > 0.0f;
  coilOhm_ = known ? coilOhm : 0.0f;
  bemf_ = known ? bemfVsRad : 0.0f;
  // Written at the next set-up of the driver: the running chip keeps tuning from its own values.
}

bool Motor::takeTune(float& coilOhm, float& bemfVsRad) {
  if (!tuneNew_) return false;
  tuneNew_ = false;
  coilOhm = newCoil_;
  bemfVsRad = newBemf_;
  return true;
}

// After a move of TUNE_MIN_TRAVEL_MM in StealthChop at TUNE_MIN_MM_S or more (AT#2 had its chance), read
// the learned values TUNE_READ_MS after the stop, while the driver still holds the run current (AT#1 done,
// standstill reduction not yet started: 87 ms + TPOWERDOWN 0.44 s).
void Motor::updateTune() {
  if (!connected_ || !stealth_ || !enabled_) {
    tuneTravel_ = 0;
    tuneStopMs_ = 0;
    tuneSaturated_ = false;
    tunePos_ = positionSteps();
    return;
  }
  const int32_t p = positionSteps();
  if (running_) {
    const float v = fabsf(speedMmS());
    if (v >= cfg::TUNE_MIN_MM_S && v <= stealthMaxMmS_) {
      tuneTravel_ += p > tunePos_ ? p - tunePos_ : tunePos_ - p;
      // Out of voltage (PWM_SCALE_SUM at its end): the chip then tunes PWM_GRAD too high (first board
      // 2026-10-29, 11 V: 29-31 at 2 mm/s, 38-41 at 4 mm/s). Such a move teaches nothing.
      const uint32_t now = millis();
      if (now - tuneCheckMs_ >= cfg::TUNE_SAT_CHECK_MS) {
        tuneCheckMs_ = now;
        if ((driver_.PWM_SCALE() & 0xFF) >= cfg::TUNE_SAT_SUM) tuneSaturated_ = true;
      }
    }
    tunePos_ = p;
    tuneStopMs_ = 0;
    return;
  }
  tunePos_ = p;
  if (tuneTravel_ < TUNE_MIN_STEPS) return;
  const uint32_t now = millis();
  if (!tuneStopMs_) {
    tuneStopMs_ = now | 1u;
    return;
  }
  if (now - tuneStopMs_ < cfg::TUNE_READ_MS) return;
  tuneTravel_ = 0;
  tuneStopMs_ = 0;
  if (tuneSaturated_) {
    tuneSaturated_ = false;
    return;
  }
  const CurrentScale c = currentScale(currentMa_);
  const uint32_t st = driver_.DRV_STATUS();
  if (((st >> 16) & 0x1F) != c.cs) return;  // already reduced to the standstill current: no clean reading
  const uint32_t pa = driver_.PWM_AUTO();
  const uint8_t ofs = pa & 0xFF, grad = (pa >> 16) & 0xFF;
  if (ofs < 2 || ofs > 250 || grad < 1 || grad > 250) return;  // not tuned, or at the end of the range
  newCoil_ = coilFromOfs(ofs, supplyV(), c.rmsA);
  newBemf_ = bemfFromGrad(grad, supplyV());
  tuneNew_ = true;
}

void Motor::restorePosition(int32_t steps) {
  if (running_) return;
  pos_ = steps;
  homed_ = true;
  provenDir_ = 0;
}

Motor::ReleaseInfo Motor::lastRelease() const {
  const uint32_t irq = save_and_disable_interrupts();
  const ReleaseInfo r = release_;
  restore_interrupts(irq);
  return r;
}

void Motor::update() {
  if (estop_ && running_) halt(estopReason_);
  updateTune();
  if (homing_ && !running_) {
    homing_ = false;
    if (lastStop_ == StopReason::LimitRight) {
      if (provenDir_ > 0 && provenPos_ == pos_) provenPos_ = 0;  // the proof moves with the new zero
      pos_ = 0;
      homed_ = true;
    }
  }
}

// --- Motion ----------------------------------------------------------------------------------

void Motor::setDirPin(int8_t dir) { gpio_put(pins::DIR, (dir > 0) != invert_); }

int32_t Motor::livePos() const {
  return posBase_ + dir_ * static_cast<int32_t>(stepgen::pulses() - pulseBase_);
}

int32_t Motor::positionSteps() const {
  const uint32_t irq = save_and_disable_interrupts();
  const int32_t p = running_ ? livePos() : pos_;
  restore_interrupts(irq);
  return p;
}

void Motor::jog(float mmPerS) {
  const float sps = constrain(mmPerS * cfg::STEPS_PER_MM, -MAX_SPS, MAX_SPS);
  if (fabsf(sps) < SLOWEST_SPS) {
    stop();
    return;
  }
  if (!running_) {
    start(sps);
    return;
  }
  target_ = sps;  // the next segments ramp over to the new speed (and reverse if needed)
  // Below the ramp start speed no ramp is needed, but the next step may be seconds away: a faster
  // speed or a reversal starts over now instead of at that step (bolus during a slow infusion).
  const bool reverse = (sps > 0.0f) != (dir_ > 0);
  if (speed_ < MIN_SPS && (reverse || fabsf(sps) > speed_)) restart(sps);
}

void Motor::restart(float sps) {
  const uint32_t irq = save_and_disable_interrupts();
  const bool live = running_ && !estop_;  // an emergency stop wins
  if (live) {
    stepgen::stop();
    pos_ = livePos();
    running_ = false;
  }
  restore_interrupts(irq);
  if (live) start(sps);
}

void Motor::start(float sps) {
  if (!genOk_) return;
  if (!enabled_) setEnabled(true);
  estop_ = false;
  lastStop_ = StopReason::None;
  const uint64_t now = time_us_64();
  const uint64_t waitUs = readyAtUs_ > now ? readyAtUs_ - now : 0;  // the driver was just switched on
  firstMinTicks_ = static_cast<uint32_t>(waitUs * (stepgen::TICK_HZ / 1000000u));
  const uint32_t irq = save_and_disable_interrupts();
  beginRun(sps);
  restore_interrupts(irq);
}

// Interrupts off (or the generator IRQ), generator stopped: a run in the direction of sps from pos_,
// starting at the ramp start speed.
void Motor::beginRun(float sps) {
  dir_ = sps > 0 ? 1 : -1;
  setDirPin(dir_);
  stepgen::setLimitPin(dir_ > 0 ? pins::LIMIT_RIGHT : pins::LIMIT_LEFT);
  speed_ = fminf(MIN_SPS, fabsf(sps));
  accel_ = 0.0f;
  target_ = sps;
  tickCarry_ = 0.0;
  ending_ = false;
  reversePending_ = false;
  endReason_ = StopReason::None;
  posBase_ = pos_;
  pulseBase_ = stepgen::pulses();
  planEnd_ = pos_;
  // Leaving the switch the motion before stopped at, from the same place: the direction is proven.
  if (releaseSteps_ == BEHIND_RELEASE_STEPS && provenDir_ == -dir_ && pos_ == provenPos_) {
    releaseSteps_ = BEHIND_PROVEN_STEPS;
  }
  // At a switch even when it reads free: the proven place (or jogOffSwitch), or the homed zero (the
  // homing stopped where the right switch pressed: the lever stands at its switching point).
  const bool atSwitch = releaseSteps_ > BEHIND_RELEASE_STEPS || (dir_ < 0 && homed_ && pos_ >= 0);
  watchBehind(pos_, atSwitch);
  running_ = true;
  fill();
  if (ending_ && planEnd_ == pos_) {  // nothing to do: already at the end of the window
    finish(endReason_);
    return;
  }
  stepgen::run();
}

void Motor::fill() {
  while (!ending_ && stepgen::canPush() && planSegment()) {
  }
}

// One segment of n steps at the actual speed (about STEP_SEGMENT_MS long, one step below 1 / STEP_SEGMENT),
// never past the window; then the ramp over the segment. The tick fraction is carried, so the mean rate
// is exact. When the speed ramped down to the start speed (stop or reversal) or the window is reached, no
// further segment: the motion ends when the queued ones are done (service()).
bool Motor::planSegment() {
  const float target = target_;
  const bool sameDir = (target > 0.0f) == (dir_ > 0);
  const float goal = (target != 0.0f && sameDir) ? fabsf(target) : 0.0f;
  float v = speed_;
  float a = accel_;
  if (goal == 0.0f && v < MIN_SPS) {
    ending_ = true;
    if (target == 0.0f) endReason_ = StopReason::User;
    else reversePending_ = true;
    return false;
  }
  if (v < SLOWEST_SPS) v = fminf(MIN_SPS, goal);  // ramped to 0 while the goal came back
  const int64_t rem = dir_ > 0 ? static_cast<int64_t>(winMax_) - planEnd_ : static_cast<int64_t>(planEnd_) - winMin_;
  if (rem <= 0) {
    ending_ = true;
    endReason_ = StopReason::Target;
    return false;
  }
  uint32_t n = v * SEGMENT_S >= 1.0f ? static_cast<uint32_t>(v * SEGMENT_S) : 1u;
  if (firstMinTicks_) n = 1;
  if (static_cast<int64_t>(n) > rem) n = static_cast<uint32_t>(rem);
  double d = static_cast<double>(n) * stepgen::TICK_HZ / v + tickCarry_;  // ticks of this segment
  if (firstMinTicks_ && d < firstMinTicks_) d = firstMinTicks_;
  double perD = (d - stepgen::SEGMENT_TICKS) / n;
  if (perD < stepgen::STEP_MIN_TICKS) perD = stepgen::STEP_MIN_TICKS;
  if (perD > 4.0e9) perD = 4.0e9;
  const uint32_t per = static_cast<uint32_t>(perD);
  if (!stepgen::push(n, per)) return false;
  firstMinTicks_ = 0;
  tickCarry_ = d - (static_cast<double>(n) * per + stepgen::SEGMENT_TICKS);
  if (tickCarry_ < -1.0e6 || tickCarry_ > 1.0e6) tickCarry_ = 0.0;
  planEnd_ = planEnd_ + dir_ * static_cast<int32_t>(n);
  if (goal < SOFT_FROM_SPS) {  // linear ramp, exact over the n steps
    a = 0.0f;
    if (v < goal) {
      v = fminf(goal, sqrtf(v * v + TWO_ACCEL * n));
    } else if (v > goal) {
      const float r = v * v - TWO_ACCEL * n;
      v = fmaxf(goal, r > 0.0f ? sqrtf(r) : 0.0f);
    }
  } else {
    rampStep(goal, v, a, n / v);
  }
  speed_ = v;
  accel_ = a;
  return true;
}

void Motor::onStepGen(void* ctx, bool halted) { static_cast<Motor*>(ctx)->service(halted); }

// Generator IRQ at the end of a segment (or at the limit switch): emergency stop, switch, wrong direction,
// plan the next segments; the queue done: end, or reverse after ramping down.
void Motor::service(bool halted) {
  if (!running_) return;
  if (estop_) {
    endNow(estopReason_);
    return;
  }
  if (halted) {
    endNow(dir_ > 0 ? StopReason::LimitRight : StopReason::LimitLeft);
    return;
  }
  const int32_t pos = livePos();
  if (wrongDirection(pos)) {
    endNow(StopReason::WrongDirection);
    return;
  }
  fill();
  if (!ending_ || pos != planEnd_) return;
  if (reversePending_) {  // ramped down, now reverse
    stepgen::stop();
    pos_ = pos;
    releaseSteps_ = BEHIND_RELEASE_STEPS;  // a larger limit was for leaving the switch
    beginRun(target_);
    return;
  }
  endNow(endReason_);
}

void Motor::endNow(StopReason reason) {
  stepgen::stop();
  pos_ = livePos();
  finish(reason);
}

void Motor::finish(StopReason reason) {
  // Ended within the grace travel after the switch had freed: report it (the travel was shorter).
  if (graceActive_ && freedSteps_ >= 0) reportRelease(freedSteps_, true);
  graceActive_ = false;
  releaseSteps_ = BEHIND_RELEASE_STEPS;  // jogOffSwitch() holds for one motion
  // Stopped by the switch ahead after moving: the switch pressed on the way, the direction is proven. A run
  // that started on the pressed switch stops before its first step and proves nothing (an earlier proof
  // from the same place stays).
  if ((reason == StopReason::LimitRight || reason == StopReason::LimitLeft) && pos_ != posBase_) {
    provenDir_ = reason == StopReason::LimitRight ? 1 : -1;
    provenPos_ = pos_;
  }
  running_ = false;
  speed_ = 0.0f;
  accel_ = 0.0f;
  lastStop_ = reason;
}

void Motor::stop() {
  homing_ = false;
  target_ = 0.0f;
  if (running_ && speed_ <= MIN_SPS) halt(StopReason::User);  // no ramp needed, do not wait for the next step
}

void Motor::stopNow(StopReason reason) {
  estop_ = false;
  halt(reason);
}

// ISR-safe: the generator stops at once (register writes), update() latches the position.
void Motor::emergencyStop(StopReason reason) {
  estopReason_ = reason;
  estop_ = true;
  stepgen::stop();
}

void Motor::home() {
  homed_ = false;
  clearWindow();
  jog(cfg::HOMING_SPEED_MM_S);
  homing_ = running_;
}

void Motor::setWindow(int32_t minPos, int32_t maxPos) {
  winMin_ = minPos;
  winMax_ = maxPos;
}

void Motor::clearWindow() { setWindow(INT32_MIN, INT32_MAX); }

void Motor::halt(StopReason reason) {
  const uint32_t irq = save_and_disable_interrupts();
  if (running_) endNow(reason);
  releaseSteps_ = BEHIND_RELEASE_STEPS;
  restore_interrupts(irq);
  homing_ = false;
}

float Motor::speedMmS() const {
  if (!running_) return 0.0f;
  return dir_ * speed_ / cfg::STEPS_PER_MM;
}

void Motor::watchBehind(int32_t pos, bool atSwitch) {
  behindActive_ = gpio_get(dir_ > 0 ? pins::LIMIT_LEFT : pins::LIMIT_RIGHT);
  behindRun_ = behindActive_ ? 0 : BEHIND_FREE_STEPS;  // free at the start: any activation counts
  behindPos_ = pos;
  startPos_ = pos;
  graceActive_ = behindActive_ || atSwitch;
  startedOnSwitch_ = graceActive_;
  freedSteps_ = behindActive_ ? -1 : 0;
  bounces_ = 0;
  releaseReported_ = false;
}

void Motor::reportRelease(int32_t steps, bool freed) {
  if (!startedOnSwitch_ || releaseReported_) return;
  releaseReported_ = true;
  release_.steps = steps;
  release_.limitSteps = releaseSteps_;
  release_.dir = dir_;
  release_.freed = freed;
  release_.proven = releaseSteps_ > BEHIND_RELEASE_STEPS;
  release_.bounces = bounces_;
  releaseSeq_ = releaseSeq_ + 1;
}

// The switch behind the head can only become active when the motor turns the wrong way. A motion that
// starts on (or at) a switch has a grace travel of releaseSteps_ (WRONG_DIR_RELEASE_MM, or
// WRONG_DIR_RELEASE_PROVEN_MM with a proven direction): the lever may free late and chatter (2026-10-31,
// first board: E22 while loading although the switch had freed); at its end the switch must be free.
// Afterwards, and for a start away from the switches, any activation after WRONG_DIR_FREE_MM of free
// travel trips (contact bounce when leaving). Checked at every segment end (at most STEP_SEGMENT_MS of
// travel apart) with the steps moved since the last check.
bool Motor::wrongDirection(int32_t pos) {
  const bool behind = gpio_get(dir_ > 0 ? pins::LIMIT_LEFT : pins::LIMIT_RIGHT);
  const int32_t moved = pos > behindPos_ ? pos - behindPos_ : behindPos_ - pos;
  behindPos_ = pos;
  if (graceActive_) {
    const int32_t travel = pos > startPos_ ? pos - startPos_ : startPos_ - pos;
    if (behind != behindActive_) {
      behindActive_ = behind;
      if (!behind && freedSteps_ < 0) freedSteps_ = travel;
      else if (behind && freedSteps_ >= 0 && bounces_ < 0xFFFF) bounces_ = static_cast<uint16_t>(bounces_ + 1);
    }
    if (travel < releaseSteps_) return false;
    graceActive_ = false;  // the end of the grace travel: from here on as a start away from the switches
    behindRun_ = behind ? 0 : BEHIND_FREE_STEPS;
    if (behind) {
      reportRelease(travel, false);
      return true;
    }
    reportRelease(freedSteps_, true);
    return false;
  }
  if (behind != behindActive_) {
    behindActive_ = behind;
    const bool hit = behind && behindRun_ >= BEHIND_FREE_STEPS;
    behindRun_ = 0;
    return hit;
  }
  const int32_t run = behindRun_;
  behindRun_ = run > INT32_MAX - moved ? INT32_MAX : run + moved;
  return behind && behindRun_ >= releaseSteps_;
}

void Motor::jogOffSwitch(float mmPerS, float releaseMm) {
  if (running_) return;
  releaseSteps_ = static_cast<int32_t>(releaseMm * cfg::STEPS_PER_MM);
  jog(mmPerS);
  if (!running_) releaseSteps_ = BEHIND_RELEASE_STEPS;
}

// S-curve over dt (one segment). v = speed magnitude, a = its rate of change (both per second): the
// acceleration rises and falls at JERK up to MAX_ACC and eases off when the rest of the speed change equals
// what a falling acceleration still adds (a^2 / 2J). A change of direction of the acceleration (a new goal
// while ramping) starts again from 0. The linear ramp below SOFT_FROM_SPS is in planSegment().
void Motor::rampStep(float goal, float& v, float& a, float dt) {
  const float diff = goal - v;
  if (diff > 0.0f) {
    if (a < 0.0f) a = 0.0f;
    a = diff <= a * a / (2.0f * JERK) ? fmaxf(a - JERK * dt, MIN_ACC) : fminf(a + JERK * dt, MAX_ACC);
    v = fminf(goal, v + a * dt);
  } else if (diff < 0.0f) {
    if (a > 0.0f) a = 0.0f;
    a = -diff <= a * a / (2.0f * JERK) ? fminf(a + JERK * dt, -MIN_ACC) : fmaxf(a - JERK * dt, -MAX_ACC);
    v = fmaxf(goal, v + a * dt);
  }
  if (v == goal) a = 0.0f;
}

// --- Driver ----------------------------------------------------------------------------------

void Motor::setEnabled(bool on) {
  if (!on && running_) halt(StopReason::Disabled);
  if (on && !enabled_) markSettle();  // the coils were off: StealthChop measures them first
  enabled_ = on;
  digitalWrite(pins::EN, on ? LOW : HIGH);
}

uint8_t Motor::driverVersion() { return driver_.version(); }

void Motor::setCurrent(uint16_t mA) {
  currentMa_ = constrain(mA, cfg::MOTOR_CURRENT_MIN_MA, cfg::MOTOR_CURRENT_MAX_MA);
  driver_.rms_current(currentMa_);
}

void Motor::setStealthChop(bool on) {
  stealth_ = on;
  driver_.en_spreadCycle(!on);
  driver_.TPWMTHRS(on ? tpwmthrs() : 0);
}

// TSTEP = fCLK / (1/256-microsteps per second); TSTEP >= TPWMTHRS: StealthChop, below: SpreadCycle
// (TMC2209 datasheet, TPWMTHRS; hysteresis 1/16). 4 mm/s at 16000 steps/mm and 1/64: 47.
uint32_t Motor::tpwmthrs() const {
  const float usteps256 = stealthMaxMmS_ * cfg::STEPS_PER_MM * (256.0f / cfg::MICROSTEPS);
  if (usteps256 <= 0.0f) return 0;
  const uint32_t v = static_cast<uint32_t>(lroundf(cfg::TMC_CLOCK_HZ / usteps256));
  return v < 1 ? 1 : v > 0xFFFFF ? 0xFFFFF : v;  // 20 bits
}

void Motor::setStealthMaxMmS(float mmS) {
  stealthMaxMmS_ = constrain(mmS, cfg::STEALTH_MAX_MIN_MM_S, cfg::STEALTH_MAX_MAX_MM_S);
  if (connected_ && stealth_) driver_.TPWMTHRS(tpwmthrs());
}

uint32_t Motor::driverStatus() { return driver_.DRV_STATUS(); }

uint16_t Motor::stallGuard() { return driver_.SG_RESULT(); }
