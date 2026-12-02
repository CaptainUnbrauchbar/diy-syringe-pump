#pragma once
#include <stdint.h>

class Motor;
class LoadCell;
struct SettingsData;

// Contact search for the plunger, used by loading and by the empty-position calibration:
// tare -> fast approach (negative direction) until the contact force -> back off CLAMP_BACKOFF_MM
// (exact, by motor window) -> tare again standing -> gentle touch at approachSlowMmS until contact.
// Drag in the force path reads about -0.6 N while moving left (first board 2026-10-31): the fast phase
// tares once more while it moves, APPROACH_RETARE_MM after its start, so the contact sees the push
// alone. Until that tare is done the contact check uses the zero from before (LoadCell sets the offset
// only at the end); a contact during the tare drops it.
// Uncalibrated load cell: raw count thresholds above the tare (as in 0.2.0), see usedRawCounts().
// The search speeds (approachFastMmS / approachSlowMmS) are capped by the selected load cell rate,
// see fastMmS() and Config.h (APPROACH_OVERSHOOT_*_MM).
// False contact (2026-11-28): the drag of the linear guide changes along the way; read against a zero tared
// at a stiff spot it can reach the contact force in the fast phase. When the slow touch then runs
// APPROACH_FALSE_CONTACT_MM without a contact, the search tares standing and goes on fast (falseContacts()).
// Every phase change is kept as an event (lastEvent(), eventSeq()) for the diagnostic log.
// SensorError: load cell offline or slower than its rate setting, tare timeout, or a calibrated
// force below -APPROACH_WRONG_SIGN_N while pushing (wrong calibration sign). A motor that
// turns the wrong way ends the search as Aborted with Motor::lastStop() == StopReason::WrongDirection.
class PlungerApproach {
public:
  enum class Phase : uint8_t { Idle, Taring, Fast, BackOff, Settle, Slow, Done };
  enum class Result : uint8_t { None, Contact, NotFound, Aborted, SensorError };
  // Which check ended the search as SensorError (shown on the display and printed on Serial).
  enum class SensorFault : uint8_t { None, Offline, SlowRate, TareTimeout, WrongSign };

  void begin(Motor& motor, LoadCell& loadCell);
  // The motor must stand still. limitSteps = most negative position the search may reach.
  void start(const SettingsData& s, int32_t limitSteps);
  void update();
  void abort();  // stops the motor, result Aborted

  bool busy() const { return phase_ != Phase::Idle && phase_ != Phase::Done; }
  Phase phase() const { return phase_; }
  Result result() const { return result_; }
  bool fastPhase() const { return phase_ == Phase::Taring || phase_ == Phase::Fast; }
  int32_t contactSteps() const { return contactSteps_; }
  float contactMm() const;
  bool usedRawCounts() const { return rawCounts_; }
  float fastMmS() const { return fastMmS_; }  // speeds of the current search (capped)
  float slowMmS() const { return slowMmS_; }
  SensorFault sensorFault() const { return fault_; }
  float faultForceN() const { return faultForceN_; }  // WrongSign: the force that tripped it
  float faultMm() const { return faultMm_; }          // head position at the fault
  Phase faultPhase() const { return faultPhase_; }

  // Short English ASCII ids for the serial log (not for the display).
  static const char* phaseName(Phase p);
  static const char* faultName(SensorFault f);

  // The last phase change (diagnostic log "approach"): the new phase, head position, fast force, travel
  // of the phase that ended, the result (Done), false contacts so far.
  struct Event {
    Phase phase;
    float posMm;
    float forceN;
    float travelMm;
    Result result;
    uint8_t falseContacts;
  };
  const Event& lastEvent() const { return ev_; }
  uint32_t eventSeq() const { return evSeq_; }
  uint8_t falseContacts() const { return falseContacts_; }

private:
  bool contact(int32_t rawThreshold);
  bool wrongSign() const;
  void finish(Result r);
  void sensorError(SensorFault f);  // stops the motor, result SensorError, prints the cause
  void endOnStop();  // the motor stopped without contact
  uint32_t tareTimeoutMs() const;
  bool tareTimedOut(uint32_t now);  // true = timed out, the pending tare dropped, sensorError() done
  void updateRetare();  // fast phase: the moving tare (APPROACH_RETARE_MM), see the class comment
  void dropTare();      // a pending tare of the search is not taken
  void note(Phase to, int32_t fromSteps);  // records the phase change (lastEvent)

  Motor* motor_ = nullptr;
  LoadCell* lc_ = nullptr;
  const SettingsData* s_ = nullptr;
  Phase phase_ = Phase::Idle;
  Result result_ = Result::None;
  int32_t limitSteps_ = 0;
  int32_t contactSteps_ = 0;
  uint32_t phaseMs_ = 0;
  uint32_t lastSample_ = 0;
  uint8_t rawHits_ = 0;
  enum class Retare : uint8_t { Waiting, Running, Done };
  Retare retare_ = Retare::Waiting;
  int32_t fastStartSteps_ = 0;
  int32_t slowStartSteps_ = 0;
  uint8_t falseContacts_ = 0;
  Event ev_ = {};
  uint32_t evSeq_ = 0;
  int32_t retareOldOffset_ = 0;
  bool settleTared_ = false;  // Settle: the standing tare after the back-off was started
  bool rawCounts_ = false;
  float fastMmS_ = 0.0f;
  float slowMmS_ = 0.0f;
  SensorFault fault_ = SensorFault::None;
  float faultForceN_ = 0.0f;
  float faultMm_ = 0.0f;
  Phase faultPhase_ = Phase::Idle;
};
