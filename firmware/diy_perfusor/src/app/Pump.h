#pragma once
#include <stdint.h>
#include "Devices.h"
#include "Journal.h"
#include "OcclusionDetector.h"
#include "PlungerApproach.h"
#include "Program.h"

class Settings;
struct SettingsData;
class Alarms;

enum class PumpState : uint8_t { Starting, Homing, Fault, NoSyringe, Loading, Ready, Running, Paused, Unloading };
// Loading (DESIGN 3.5): Detected = the flange switch found the syringe; the plunger search starts by
// itself once the switch has been steady for LOAD_SETTLE_MS (the spring clamp holds the syringe, there
// is nothing to confirm). Stopped = the search (or the wait before it) was stopped by S/S, the back
// key or SYR; OK continues (continueLoad()).
enum class LoadStep : uint8_t { Retracting, WaitFlange, Detected, Stopped, Approaching, Gripping, Done, Failed };
enum class UnloadStep : uint8_t { Releasing, Retracting, WaitRemoval, Homing };
// DriveFault: the TMC2209 does not answer, or its configuration is not confirmed since the 12 V
// supply came back (it would run at the wrong microstepping). PositionLost: the driver failed or the
// head moved the wrong way during a motion with the syringe gripped; the counted position (and the
// delivered volume) is not reliable until the syringe was unloaded and the head homed again.
enum class StartCheck : uint8_t { Ok, NoSyringe, NotReady, NoProgram, NoPower, SyringeOut, SensorOffline,
                                  SensorUncalibrated /* warning: start(true) allowed */, VolumeTooLarge,
                                  DriveFault, PositionLost, BatteryEmpty };
enum class PumpFault : uint8_t { None, HomingTimeout, HomingStopped, NoPower, WrongDirection };
// SensorRate: 80 Hz is set, but the HX711 delivers 10 Hz (RATE jumper and setting disagree).
enum class LoadFail : uint8_t { None, NoPlunger, SyringeLeft, SensorError, NoPower, DriveFault, WrongDirection,
                                SensorRate };

// The pump state machine: homing, loading and unloading the syringe, infusion with bolus, prime,
// pressure relief and the service dispense. No UI code: it reports its state, raises alarms and
// goes to the safe state itself; commands return bool or a StartCheck so the UI can explain a
// refusal. Every motion that ends at a volume uses the motor window, so it ends on the exact step.
// Display texts (faultText, loadFailText, startCheckText) are German (DESIGN 1.5); the *Name()
// helpers return short English ASCII ids for the serial log only, screens use German texts.
//
// The pump also looks after the motor driver: when the 12 V supply was lost (or the driver reports
// a reset) it re-initialises the TMC2209 before the next dosing motion, and it stops a dosing motion
// at once when the supply or the driver configuration is lost (GSTAT every DRIVER_CHECK_DOSING_MS
// while dosing). The servos are fed from the 12 V too: grippers count as moved only SERVO_MOVE_MS
// after both the command and the return of the supply, and nothing retracts without the 12 V.
class Pump {
public:
  void begin(Devices& dev, Settings& settings, Alarms& alarms);  // wiring only, nothing moves
  // Open the grippers, then home (state Starting); call once after begin(). Until then (charge display)
  // update() does nothing: no servo, no motor.
  void startUp();
  bool started() const { return started_; }
  void update();  // every loop, after motor.update()

  PumpState state() const { return state_; }
  uint32_t stateSinceMs() const { return stateMs_; }
  LoadStep loadStep() const { return loadStep_; }
  UnloadStep unloadStep() const { return unloadStep_; }
  PlungerApproach::Phase approachPhase() const { return approach_.phase(); }
  const PlungerApproach& approach() const { return approach_; }  // diagnostic log (phase changes)
  static const char* stateName(PumpState s);

  PumpFault fault() const { return fault_; }
  const char* faultText() const;   // what failed
  const char* faultHint() const;   // what to do
  void retry();                    // Fault -> Starting (a missing 12 V supply also retries by itself)
  // Service "invert direction": only without a syringe and with the motor standing still (NoSyringe
  // or Fault). Sets the setting (the caller saves it) and homes again in the new direction.
  bool changeDirection(bool invert);

  // --- Syringe ---
  bool beginLoad();     // NoSyringe -> Loading (Retracting)
  // Park position for storing (switching off, PowerFlow): the head to the left end switch at
  // PARK_SPEED_MM_S. Only without a syringe (NoSyringe, the fork empty), homed, with the drive supply
  // and the motor standing; false = not started. The motor stops by itself at the switch.
  bool park();
  // The arms closed at the end of the park move (decided by the user 2026-10-29: compact): only without a
  // syringe and with the servo supply; false = not. The next start opens them before it homes.
  bool closeGrippersParked();
  // After park() reached the left end switch: back off at PARK_BACKOFF_SPEED_MM_S until the switch is free
  // plus PARK_CLEAR_MM, at most PARK_BACKOFF_MAX_MM. parkBackOffDone() every pass: true = it stands.
  bool parkBackOff();
  bool parkBackOffDone();
  // Stopped -> Approaching. False = not started: wrong step or no flange (nothing changes), or
  // no 12 V / driver not ready / load cell slower than set (-> Failed with loadFail()). The same
  // checks run when Detected starts the search by itself.
  bool continueLoad();
  // Detected -> Stopped: S/S before the automatic search start (nothing moves yet).
  void holdLoad();
  // Approaching: stop the search -> Stopped. Retracting, WaitFlange, Detected, Stopped, Failed:
  // cancel -> NoSyringe. Done: same as finishLoad().
  void cancelLoad();
  void retryLoad();     // Failed -> Retracting -> WaitFlange/Detected
  // Loading ends with state() == Ready and loadStep() == Done; finishLoad() clears the Done step
  // once the wizard has shown it.
  void finishLoad();
  LoadFail loadFail() const { return loadFail_; }
  const char* loadFailText() const;  // reason of LoadStep::Failed
  // Ready, Paused, Running (stops first) or Loading -> Unloading. thenOff (the switch-off from the
  // empty-syringe screen, decided by the user 2026-10-31): after the removal no homing, the pump goes
  // to NoSyringe at once and asks for the switch-off (takeOffRequest(), PowerFlow parks).
  bool beginUnload(bool thenOff = false);
  bool offAfterUnload() const { return offAfterUnload_; }  // unloading for the switch-off
  bool takeOffRequest() {  // once: the syringe of an unload for the switch-off is out
    const bool r = offRequest_;
    offRequest_ = false;
    return r;
  }
  bool syringeLoaded() const;  // Ready, Running, Paused
  bool flangePresent() const { return flange_; }  // syringe in the holder (confirmed)

  bool contentKnown() const;   // empty position calibrated and a syringe loaded
  // Deliverable content: down to the empty position + EMPTY_MARGIN_MM, where every motion stops.
  // -1 = unknown. Use it for the program (Program setters) as well.
  float contentMl() const;
  float capacityMl() const;
  float fillFraction() const;  // 0..1, < 0 = unknown

  // --- Program and infusion ---
  Program& program() { return program_; }
  const Program& program() const { return program_; }
  void resetProgram();         // defaults from the settings, isSet() false
  StartCheck checkStart() const;  // for start() (Ready) and resume() (Paused)
  static const char* startCheckName(StartCheck c);  // ASCII id
  static const char* startCheckText(StartCheck c);  // short hint for the UI (German), "" for Ok
  bool start(bool ignoreWarnings = false);
  void pause();
  bool resume(bool ignoreWarnings = false);
  void endInfusion();          // Running/Paused -> Ready, the program ends
  bool changeRate(float mlH);  // Running/Paused, within the rate range
  bool infusing() const { return state_ == PumpState::Running || state_ == PumpState::Paused; }
  // "Infusion fast beendet" (NearEnd alarm and the banner): on in the settings (nearEndOn) with a time.
  bool nearEndEnabled() const;
  bool justCompleted() const { return justCompleted_; }  // for the "Infusion complete" card
  void clearCompleted() { justCompleted_ = false; }

  // --- Hold-to-run activities ---
  // Running or Paused. Without arguments: hold-to-run with the bolus rate up to "Max. je Bolus".
  // With an amount and a rate: the bolus mode "Menge und Zeit" (2026-11-28), runs on its own until the
  // amount (at most "Max. je Bolus") is given; the rate is clamped to the bolus rate range.
  bool bolusStart(float ml = 0.0f, float rateMlH = 0.0f);
  void bolusStop();
  bool bolusActive() const { return motion_ == Motion::Bolus; }
  bool bolusTimed() const { return motion_ == Motion::Bolus && bolusTimed_; }  // "Menge und Zeit" running
  float bolusGivenMl() const;  // current (or last) bolus
  float bolusTotalMl() const;  // all boluses of this infusion
  float bolusLimitMl() const;
  float bolusRateMlH() const;  // effective (mechanical limit)
  float bolusTargetMl() const { return bolusTarget_; }    // amount of the current (or last) bolus
  float bolusRunRateMlH() const { return bolusRunRate_; } // rate of the current (or last) bolus
  uint32_t bolusSecondsLeft() const;                      // timed bolus: until the amount is given
  // What a bolus can give from here: to the volume limit or the empty position, at most "Max. je Bolus".
  float bolusAvailableMl() const;
  // A timed bolus gave its whole amount (once per bolus, for the toast); ml = the amount given.
  bool takeBolusDone(float& ml);
  bool primeStart();           // Ready only, not counted as delivered
  void primeStop();
  bool primeActive() const { return motion_ == Motion::Prime; }
  float primedMl() const;      // since the syringe was loaded

  // --- Readouts ---
  float deliveredMl() const;   // net, incl. boluses; kept after the end until the next start
  float volumeLeftMl() const;  // to the volume limit, or to the empty position without a limit
  bool hasVolumeLimit() const; // false = whole syringe
  float targetVolumeMl() const;
  uint32_t secondsLeft() const;     // 0 = unknown
  uint32_t runningSeconds() const;  // time spent Running
  float rateMlH() const;            // infusion rate (program rate when not infusing)
  float forceN() const;             // 0 when the load cell is not calibrated
  float pressureFraction() const;   // force / alarm level, 0..1.5
  OcclusionState pressureState() const;
  float pressureLimitN() const;
  // Baseline of the rise warning (OcclusionDetector) while infusing, NAN without one (serial "druck").
  float pressureBaselineN() const;
  bool reliefActive() const { return motion_ == Motion::Relief; }
  // Global force limit (App::safety): true while a motion pushes the force beyond hardLimitN in its
  // own direction (calibrated load cell only). A motion that lowers the force (pressure relief) is
  // never stopped by it. App calls motor.emergencyStop(StopReason::ForceLimit) when true.
  bool forceLimitHit() const;

  // Motor driver
  bool driverReady() const;    // UART answers and the configuration is confirmed since the last 12 V loss
  bool positionLost() const { return positionLost_; }  // see StartCheck::PositionLost
  // A fault of the drive to show (app/ErrorCodes.h): 25 over-temperature, 26 short at a coil output,
  // 21 another driver error (drv_err, charge pump), 24 no answer with the supply on; 0 = none.
  uint8_t driveIssueCode() const;
  const char* driveFaultText() const;  // the start refusal for StartCheck::DriveFault with its code
  bool driverWarm() const { return driverWarm_; }  // over-temperature pre-warning (DRV_STATUS otpw)

  // --- Motion control ---
  // Anything the pump itself runs, also its still phases (tare and settle of the plunger search).
  bool motionActive() const { return motion_ != Motion::None; }
  // Stop now and go to the safe state of the activity. SYR path, and S/S when the interrupt did not
  // stop anything (motionActive() but the motor stood still, e.g. while taring).
  void stopMotion();

  // --- Service ---
  bool serviceDispense(float mm, float speedMmS);  // Ready only, ends by motor window
  void serviceStop();
  bool serviceBusy() const { return motion_ == Motion::Dispense; }
  float serviceMovedMm() const;

  // --- Journal and restart (app/Storage, app/Recovery) ---
  JournalState journalState() const;
  JournalProgress journalProgress() const;
  static uint32_t fingerprint(const SettingsData& s);  // the settings the step math depends on
  // Instead of startUp() after a restart with a gripped syringe: no Starting, no homing, the grippers
  // closed at once. Paused (an infusion) or Ready, the head at posSteps; trusted = false blocks
  // Continue, bolus and prime until the syringe was unloaded (as PositionLost).
  void restore(const JournalState& j, const JournalProgress& p, int32_t posSteps, bool trusted);
  bool driverResetAtBoot() const { return driverResetAtBoot_; }  // GSTAT reset seen in begin()

  // LED: the pump sets the LED pattern every loop. A LED test switches this off while it runs.
  void setLedAuto(bool on) { ledAuto_ = on; }

private:
  enum class Motion : uint8_t { None, Homing, Approach, Retract, Infusion, Bolus, Prime, Relief, Dispense };

  const SettingsData& cfgData() const;
  void setState(PumpState s);
  void trackInputs(uint32_t now);
  void trackGrippers(uint32_t now);
  void openGrippers();
  void closeGrippers();
  bool grippersAt(const uint8_t* angles) const;
  bool servosSettled(uint32_t now) const;
  bool grippersSettledOpen(uint32_t now) const;
  bool wrongDirectionStop();  // the last motion ended with StopReason::WrongDirection: alarm, position lost
  void syncProgramLimits();

  void enterStarting();
  void setFault(PumpFault f);
  void startHoming(uint32_t now);
  int8_t homingStep(uint32_t now);  // 0 busy, 1 homed, -1 failed (fault_ set)
  void updateLoading(uint32_t now);
  void enterLoadRetract();
  bool startSearch(uint32_t now);  // Detected/Stopped -> Approaching, or Failed (no 12 V, driver, rate)
  void loadFailed(LoadFail f);
  void updateUnloading(uint32_t now);

  int32_t searchLimitSteps() const;
  int32_t emptyStopSteps() const;  // INT32_MIN when the empty position is unknown
  int32_t deliveryMinSteps() const;
  void startDelivery(uint32_t now);
  void superviseDelivery(uint32_t now);
  void onDeliveryStopped(uint32_t now);
  void endBolusAccounting();
  void toPaused(uint32_t now);
  void occlusionStop(uint32_t now);
  void finishInfusion();
  void updateRelief();
  void updatePrime();
  void endPrimeAccounting();
  void haltMotor();
  void updateNearEnd();
  void updateLed();
  float contentLeftMl() const;
  void updateDriver(uint32_t now);
  bool reinitDriver(uint32_t now);
  bool prepareDriver();         // re-initialise if needed (motor still), true = ready

  Devices* dev_ = nullptr;
  Settings* settings_ = nullptr;
  Alarms* alarms_ = nullptr;
  PlungerApproach approach_;
  OcclusionDetector occlusion_;
  Program program_;

  PumpState state_ = PumpState::Starting;
  LoadStep loadStep_ = LoadStep::Retracting;
  UnloadStep unloadStep_ = UnloadStep::Releasing;
  PumpFault fault_ = PumpFault::None;
  LoadFail loadFail_ = LoadFail::None;
  Motion motion_ = Motion::None;
  uint32_t stateMs_ = 0;
  uint32_t stepMs_ = 0;
  uint32_t homingMs_ = 0;
  bool homingStarted_ = false;

  // Inputs
  bool flange_ = false;
  bool flangeRaw_ = false;
  uint32_t flangeSince_ = 0;
  bool powerRaw_ = true;          // 12 V present (PowerMonitor), no extra delay
  uint32_t powerSince_ = 0;       // last change of powerRaw_
  uint32_t removedSince_ = 0;
  bool offAfterUnload_ = false;   // beginUnload(true): switch off instead of homing
  bool offRequest_ = false;       // see takeOffRequest()
  bool syringeOutRaised_ = false;

  // Motor driver
  bool driverStale_ = false;      // configuration lost or not confirmed (12 V loss, reset, no reply)
  bool positionLost_ = false;     // see StartCheck::PositionLost, cleared by a successful homing
  bool driverResetAtBoot_ = false;
  uint8_t driveCause_ = 0;        // error code of the last driver fault, until the driver is set up again
  bool driverWarm_ = false;
  bool warmRaised_ = false;       // AlarmId::DriverWarm raised for this warm phase
  bool started_ = false;          // startUp() or restore() ran
  uint32_t driverTryMs_ = 0;
  uint32_t driverCheckMs_ = 0;
  float lastContentMl_ = -1.0f;   // for the program refresh in Ready

  // Grippers
  int16_t seenAngle_[2] = {-1, -1};
  uint32_t gripMs_ = 0;

  // Infusion
  int32_t startSteps_ = 0;
  int32_t endSteps_ = 0;          // volume limit, INT32_MIN without
  int32_t emptySteps_ = 0;        // empty position + margin, INT32_MIN when unknown
  bool hasVolumeLimit_ = true;
  float targetMl_ = 0.0f;
  float rate_ = 0.0f;
  float delivered_ = 0.0f;
  uint32_t runMs_ = 0;
  uint32_t lastRunMs_ = 0;
  uint32_t segmentMs_ = 0;        // start of the current motion segment (occlusion settle)
  int32_t parkFreeSteps_ = INT32_MIN;  // where the left end switch freed during parkBackOff()
  uint32_t reminderMs_ = 0;
  bool nearEndArmed_ = false;
  bool justCompleted_ = false;

  // Bolus, prime, service
  int32_t bolusStartSteps_ = 0;
  bool bolusTimed_ = false;
  bool bolusDone_ = false;
  float bolusTarget_ = 0.0f;
  float bolusRunRate_ = 0.0f;
  float bolusGiven_ = 0.0f;
  float bolusTotal_ = 0.0f;
  int32_t primeStartSteps_ = 0;
  float primed_ = 0.0f;
  int32_t serviceStartSteps_ = 0;
  int32_t serviceEndSteps_ = 0;
  bool ledAuto_ = true;
};
