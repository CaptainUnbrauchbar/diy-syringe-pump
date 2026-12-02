#include "PlungerApproach.h"
#include <Arduino.h>
#include "../Config.h"
#include "../hw/LoadCell.h"
#include "../hw/Motor.h"
#include "Settings.h"
#include "Syringe.h"

namespace {
constexpr uint32_t TARE_TIMEOUT_MIN_MS = 2000;  // and at least 3x the tare time
constexpr uint32_t SETTLE_MS = 80;           // after the back-off: let the contact force decay
constexpr float BACKOFF_MAX_SPEED_MM_S = 2.0f;
constexpr uint8_t RAW_HITS = 2;              // consecutive samples above the raw threshold
}  // namespace

void PlungerApproach::begin(Motor& motor, LoadCell& loadCell) {
  motor_ = &motor;
  lc_ = &loadCell;
}

float PlungerApproach::contactMm() const { return contactSteps_ / cfg::STEPS_PER_MM; }

void PlungerApproach::start(const SettingsData& s, int32_t limitSteps) {
  s_ = &s;
  limitSteps_ = limitSteps;
  result_ = Result::None;
  contactSteps_ = 0;
  rawHits_ = 0;
  falseContacts_ = 0;
  fault_ = SensorFault::None;
  rawCounts_ = !lc_->calibrated();
  motor_->clearWindow();
  phaseMs_ = millis();
  // A board slower than the selected rate: the speeds below would push the plunger too far.
  if (!lc_->online() || lc_->slowerThanSet()) {
    phase_ = Phase::Taring;  // for the printed phase
    sensorError(lc_->online() ? SensorFault::SlowRate : SensorFault::Offline);
    return;
  }
  // Speeds capped by the sample rate: the head travels at most APPROACH_OVERSHOOT_*_MM past the
  // contact before the search sees it (10 Hz: about 1 mm/s fast, 0.2 mm/s slow).
  const float latency = lc_->contactLatencyS();
  const float fastMax = cfg::APPROACH_OVERSHOOT_FAST_MM / latency;
  const float slowMax = cfg::APPROACH_OVERSHOOT_SLOW_MM / latency;
  fastMmS_ = s.approachFastMmS < fastMax ? s.approachFastMmS : fastMax;
  slowMmS_ = s.approachSlowMmS < slowMax ? s.approachSlowMmS : slowMax;
  lc_->tare();
  phase_ = Phase::Taring;
}

void PlungerApproach::abort() {
  if (!busy()) return;
  motor_->stopNow(StopReason::Halt);
  finish(Result::Aborted);
}

void PlungerApproach::dropTare() {
  if (lc_->taring()) lc_->startAverage(1);  // ends the pending tare, the offset stays as it was
}

uint32_t PlungerApproach::tareTimeoutMs() const {
  const uint32_t tareMs = static_cast<uint32_t>(3000.0f * lc_->tareSamples() * lc_->samplePeriodS());
  return tareMs > TARE_TIMEOUT_MIN_MS ? tareMs : TARE_TIMEOUT_MIN_MS;
}

bool PlungerApproach::tareTimedOut(uint32_t now) {
  if (now - phaseMs_ <= tareTimeoutMs()) return false;
  dropTare();
  sensorError(SensorFault::TareTimeout);
  return true;
}

void PlungerApproach::updateRetare() {
  if (retare_ == Retare::Waiting) {
    if (fastStartSteps_ - motor_->positionSteps() < syringe::stepsFromMm(cfg::APPROACH_RETARE_MM)) return;
    retareOldOffset_ = lc_->offset();
    lc_->tare();
    retare_ = Retare::Running;
    return;
  }
  if (retare_ != Retare::Running || lc_->taring()) return;
  retare_ = Retare::Done;
  if (rawCounts_) return;
  // Down: the drag (the force read negative); up: a push during the tare (a contact below its threshold).
  const float shiftN = static_cast<float>(lc_->offset() - retareOldOffset_) / lc_->countsPerN();
  const bool taken = shiftN >= -cfg::APPROACH_RETARE_MAX_N && shiftN <= 0.5f * s_->contactForceN;
  if (!taken) lc_->setCalibration(retareOldOffset_, lc_->countsPerN());
  Serial.printf("plunger search: moving tare at %.2f mm: zero %+.2f N%s\n",
                static_cast<double>(motor_->positionSteps() / cfg::STEPS_PER_MM), static_cast<double>(shiftN),
                taken ? "" : " (not taken)");
}

void PlungerApproach::note(Phase to, int32_t fromSteps) {
  const int32_t pos = motor_->positionSteps();
  ev_.phase = to;
  ev_.posMm = pos / cfg::STEPS_PER_MM;
  ev_.forceN = lc_->forceFastN();
  ev_.travelMm = (fromSteps - pos) / cfg::STEPS_PER_MM;
  ev_.result = result_;
  ev_.falseContacts = falseContacts_;
  evSeq_++;
}

void PlungerApproach::finish(Result r) {
  dropTare();
  result_ = r;
  const bool slow = phase_ == Phase::Slow;
  phase_ = Phase::Done;
  motor_->clearWindow();
  note(Phase::Done, slow ? slowStartSteps_ : fastStartSteps_);
}

void PlungerApproach::sensorError(SensorFault f) {
  if (motor_->moving()) motor_->stopNow(StopReason::Halt);
  fault_ = f;
  faultForceN_ = lc_->forceFastN();
  faultMm_ = motor_->positionSteps() / cfg::STEPS_PER_MM;
  faultPhase_ = phase_;
  const uint32_t since = lc_->msSinceSample();
  Serial.printf("plunger search: sensor error (%s) in %s at %.2f mm: force %.2f N (wrong sign below -%.2f N), raw %ld, "
                "offset %ld, rate %.1f Hz (set %.0f Hz), last sample %lu ms ago, gaps %lu (longest %lu ms)\n",
                faultName(f), phaseName(phase_), static_cast<double>(faultMm_), static_cast<double>(faultForceN_),
                static_cast<double>(cfg::APPROACH_WRONG_SIGN_N), static_cast<long>(lc_->raw()),
                static_cast<long>(lc_->offset()), static_cast<double>(lc_->rateHz()),
                static_cast<double>(lc_->nominalRateHz()), static_cast<unsigned long>(since),
                static_cast<unsigned long>(lc_->gapCount()), static_cast<unsigned long>(lc_->lastGapMs()));
  finish(Result::SensorError);
}

void PlungerApproach::endOnStop() {
  const StopReason r = motor_->lastStop();
  finish(r == StopReason::Target || r == StopReason::LimitLeft ? Result::NotFound : Result::Aborted);
}

// A calibrated force below -APPROACH_WRONG_SIGN_N while the head pushes means a wrong calibration sign:
// the search would push the plunger (and fluid) up to the limit, so it ends as a sensor error. A fixed
// limit: drag and the noise of the fast force (first board: down to -1.35 N) stay well above it. The fast
// force, the smoothed one would let a wrong sign push the plunger about 0.2 mm.
bool PlungerApproach::wrongSign() const { return !rawCounts_ && lc_->forceFastN() <= -cfg::APPROACH_WRONG_SIGN_N; }

bool PlungerApproach::contact(int32_t rawThreshold) {
  if (!rawCounts_) return lc_->forceFastN() >= s_->contactForceN;
  const uint32_t n = lc_->sampleCount();
  if (n == lastSample_) return false;
  lastSample_ = n;
  const int64_t d = static_cast<int64_t>(lc_->raw()) - lc_->offset();
  rawHits_ = (d > rawThreshold || d < -rawThreshold) ? static_cast<uint8_t>(rawHits_ + 1) : 0;
  return rawHits_ >= RAW_HITS;
}

void PlungerApproach::update() {
  if (!busy()) return;
  const uint32_t now = millis();
  if (!lc_->online()) {
    sensorError(SensorFault::Offline);
    return;
  }

  switch (phase_) {
    case Phase::Taring:
      if (lc_->taring()) {
        tareTimedOut(now);
        return;
      }
      if (motor_->positionSteps() <= limitSteps_) {
        finish(Result::NotFound);
        return;
      }
      motor_->setWindow(limitSteps_, INT32_MAX);
      lastSample_ = lc_->sampleCount();
      rawHits_ = 0;
      motor_->jog(-fastMmS_);
      phase_ = Phase::Fast;
      phaseMs_ = now;
      fastStartSteps_ = motor_->positionSteps();
      retare_ = Retare::Waiting;
      note(Phase::Fast, fastStartSteps_);
      break;

    case Phase::Fast:
      if (wrongSign()) {
        sensorError(SensorFault::WrongSign);
      } else if (contact(cfg::RAW_CONTACT_FAST)) {
        dropTare();  // a contact during the moving tare: the zero from before stays
        motor_->stopNow(StopReason::Halt);
        note(Phase::BackOff, fastStartSteps_);
        motor_->setWindow(INT32_MIN, motor_->positionSteps() + syringe::stepsFromMm(cfg::CLAMP_BACKOFF_MM));
        const float v = fastMmS_ < BACKOFF_MAX_SPEED_MM_S ? fastMmS_ : BACKOFF_MAX_SPEED_MM_S;
        motor_->jog(v);
        phase_ = Phase::BackOff;
        phaseMs_ = now;
      } else if (!motor_->moving()) {
        endOnStop();
      } else {
        updateRetare();
      }
      break;

    case Phase::BackOff:
      if (motor_->moving()) return;
      if (motor_->lastStop() == StopReason::Target || motor_->lastStop() == StopReason::LimitRight) {
        phase_ = Phase::Settle;
        phaseMs_ = now;
        settleTared_ = false;
      } else {
        finish(Result::Aborted);
      }
      break;

    case Phase::Settle:
      // The contact force decays, then a tare standing: the back-off turned the drag around, the
      // moving zero of the fast phase would read it as a push (a false contact).
      if (!settleTared_) {
        if (now - phaseMs_ < SETTLE_MS) return;
        lc_->tare();
        settleTared_ = true;
        phaseMs_ = now;
        return;
      }
      if (lc_->taring()) {
        tareTimedOut(now);
        return;
      }
      motor_->setWindow(limitSteps_, INT32_MAX);
      lastSample_ = lc_->sampleCount();
      rawHits_ = 0;
      motor_->jog(-slowMmS_);
      phase_ = Phase::Slow;
      phaseMs_ = now;
      slowStartSteps_ = motor_->positionSteps();
      note(Phase::Slow, slowStartSteps_);
      break;

    case Phase::Slow:
      if (wrongSign()) {
        sensorError(SensorFault::WrongSign);
      } else if (contact(cfg::RAW_CONTACT_SLOW)) {
        motor_->stopNow(StopReason::Halt);
        contactSteps_ = motor_->positionSteps();
        finish(Result::Contact);
      } else if (!motor_->moving()) {
        endOnStop();
      } else if (slowStartSteps_ - motor_->positionSteps() >= syringe::stepsFromMm(cfg::APPROACH_FALSE_CONTACT_MM)) {
        // No contact where the fast phase saw one: drag of the guide. Tare standing, then fast again.
        motor_->stopNow(StopReason::Halt);
        if (falseContacts_ < 255) falseContacts_++;
        Serial.printf("plunger search: false contact (no plunger %.1f mm after the back-off), fast again\n",
                      static_cast<double>(cfg::APPROACH_FALSE_CONTACT_MM));
        note(Phase::Taring, slowStartSteps_);
        lc_->tare();
        phase_ = Phase::Taring;
        phaseMs_ = now;
      }
      break;

    default:
      break;
  }
}

const char* PlungerApproach::phaseName(Phase p) {
  switch (p) {
    case Phase::Idle: return "idle";
    case Phase::Taring: return "taring";
    case Phase::Fast: return "fast";
    case Phase::BackOff: return "back off";
    case Phase::Settle: return "settle";
    case Phase::Slow: return "touch";
    case Phase::Done: return "done";
    default: return "?";
  }
}

const char* PlungerApproach::faultName(SensorFault f) {
  switch (f) {
    case SensorFault::None: return "none";
    case SensorFault::Offline: return "offline";
    case SensorFault::SlowRate: return "slower than set";
    case SensorFault::TareTimeout: return "tare timeout";
    case SensorFault::WrongSign: return "negative force while pushing";
    default: return "?";
  }
}
