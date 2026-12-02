#pragma once
#include <Arduino.h>
#include <TMCStepper.h>
#include <pico/time.h>
#include "../Config.h"

// Why a motion ended. Target = the position left the window set with setWindow(). StopKey = the
// Start/Stop interrupt stopped the motion. WrongDirection = the limit switch behind the head became
// active, or the one the head started on did not free (motor wiring or "invert direction" wrong).
enum class StopReason : uint8_t { None, User, LimitRight, LimitLeft, Emergency, ForceLimit, Disabled, Target, Halt, StopKey,
                                  WrongDirection };

const char* stopReasonName(StopReason r);

// Stepper drive: TMC2209 in STEP/DIR mode, configured over UART. The step pulses come from a PIO state
// machine (hw/StepGen, since 2026-10-29; before, a timer interrupt per step starved the main loop at
// high speeds). The motor plans segments of about STEP_SEGMENT_MS (n steps at one rate) along the speed
// ramp; the generator interrupt at the end of each segment plans the next ones (two queued). A second
// state machine counts every pulse, so the position is exact at any time. Before every step the
// generator checks the limit switch of the direction of travel in hardware; the segments end exactly at
// the position window, so volume and clamp moves end on the exact step. At every segment end the switch
// behind the head is watched (see StopReason::WrongDirection), so a motor that turns the wrong way still
// stops at a switch.
//
// Below the ramp start speed (MOTOR_MIN_SPEED_SPS) a step can be seconds away (0.1 ml/h: 1.7 s per
// step, one step per segment, the step at the end of its time). There a faster speed or a reversal
// starts over at once, and stop() halts at once, so a bolus or a stop never waits for the next step of a
// slow infusion. emergencyStop() stops the generator at once (no further step); moving() turns false at
// the next update().
//
// StallGuard is not used: the load cell at the barrel flange does all force sensing.
//
// Speed changes follow an S-curve (MOTOR_ACCEL_MM_S2, MOTOR_JERK_MM_S3). After the driver was switched on
// or set up, the first step waits TMC_SETTLE_MS (StealthChop measures the coil at standstill, AT#1).
// StealthChop tuning: update() reads PWM_OFS_AUTO / PWM_GRAD_AUTO after a long enough move (Config, TUNE_*)
// and offers them as coil resistance and back-EMF constant (takeTune()); the App keeps them in the
// settings and hands them back with setTune(), so every driver set-up starts with tuned values.
//
// Sign convention: positive = drive head moves towards the drive side (+X). Position 0 is the
// reference switch on the right after homing; delivering moves into negative positions.
class Motor {
public:
  bool begin(uint16_t currentMa, bool stealthChop, bool invertDir);
  void update();  // call every loop

  // --- Motion ---
  void jog(float mmPerS);                                         // continuous, until stopped
  // As jog(), but a switch behind the head may take releaseMm to free (instead of WRONG_DIR_RELEASE_MM),
  // for this motion only. Only after a move that proved the direction (the park move reached the switch).
  void jogOffSwitch(float mmPerS, float releaseMm);
  void stop();                                                    // ramp down (at once when slow)
  void stopNow(StopReason reason = StopReason::Halt);             // immediate, main loop only
  void emergencyStop(StopReason reason = StopReason::Emergency);  // immediate, ISR-safe
  void home();                                                    // run right to the reference switch
  void setWindow(int32_t minPos, int32_t maxPos);                 // auto stop outside [min, max]
  void clearWindow();

  // The switch behind the head when a motion started on it (wrong-direction watch): how far the head
  // travelled until the switch freed, or until WrongDirection; the limit that applied (WRONG_DIR_RELEASE_MM,
  // or WRONG_DIR_RELEASE_PROVEN_MM / jogOffSwitch() when the direction was proven). releaseSeq() counts
  // such results (diagnostic log: switch_release).
  struct ReleaseInfo {
    int32_t steps = 0;
    int32_t limitSteps = 0;
    int8_t dir = 0;        // direction of the motion: -1 = away from the right switch
    bool freed = false;    // false = stopped with WrongDirection
    bool proven = false;   // the larger limit applied
    uint16_t bounces = 0;  // the switch pressed again after it had freed (lever chatter, belt slack)
  };
  uint32_t releaseSeq() const { return releaseSeq_; }
  ReleaseInfo lastRelease() const;

  bool moving() const { return running_; }
  bool stepGenReady() const { return genOk_; }  // false: no PIO state machine free, no motion possible
  bool homing() const { return homing_; }
  bool homed() const { return homed_; }
  // After a restart of the Pico with the head where it was (journal in the FRAM): this position, homed.
  // Only while the motor stands still.
  void restorePosition(int32_t steps);
  int32_t positionSteps() const;  // exact (the pulse counter) also while moving
  float positionMm() const { return positionSteps() / cfg::STEPS_PER_MM; }
  float speedMmS() const;  // signed actual speed
  StopReason lastStop() const { return lastStop_; }

  void setEnabled(bool on);
  bool enabled() const { return enabled_; }

  // --- Driver (UART) ---
  bool reinitDriver();
  bool driverConnected() const { return connected_; }
  uint8_t driverVersion();
  void setCurrent(uint16_t mA);
  uint16_t current() const { return currentMa_; }
  void setStealthChop(bool on);
  bool stealthChop() const { return stealth_; }
  // StealthChop up to this speed, SpreadCycle above (TPWMTHRS; only with stealthChop() on). Also before
  // begin(): it is written with the driver setup.
  void setStealthMaxMmS(float mmS);
  float stealthMaxMmS() const { return stealthMaxMmS_; }
  uint32_t tpwmthrs() const;  // the register value: TSTEP (1/fCLK per 1/256 microstep) at that speed
  static constexpr uint32_t DRV_STEALTH = 1u << 30;  // DRV_STATUS: StealthChop active right now
  void setInvertDir(bool on) {  // a change makes the position unknown until the next homing
    if (on != invert_) {
      homed_ = false;
      provenDir_ = 0;  // the direction is no longer proven
    }
    invert_ = on;
  }
  bool invertDir() const { return invert_; }
  uint32_t driverStatus();  // DRV_STATUS register
  uint16_t stallGuard();    // SG_RESULT, diagnostics only
  TMC2209Stepper& driver() { return driver_; }

  // --- Current and StealthChop tuning ---
  // The current the driver really sets for a requested RMS current (IRUN = CS, VSENSE as TMCStepper picks
  // them): the scale has 32 steps, so 400 mA at 0.11 ohm gives CS 12 with VSENSE = 0.398 A.
  struct CurrentScale { uint8_t cs; bool vsense; float rmsA; };
  static CurrentScale currentScale(uint16_t mA);
  float actualCurrentA() const { return currentScale(currentMa_).rmsA; }
  // Supply of the driver (VM), for the start values. 0 or less = unknown (TMC_VM_FALLBACK_V).
  void setSupplyV(float v) { supplyV_ = v; }
  float supplyV() const { return supplyV_ > 6.0f ? supplyV_ : cfg::TMC_VM_FALLBACK_V; }
  // Learned motor: coil resistance in ohms and back-EMF constant in V s/rad (0 = not known). Written as
  // PWM_OFS / PWM_GRAD start values at the next set-up of the driver (begin(), reinitDriver()).
  void setTune(float coilOhm, float bemfVsRad);
  float tuneCoilOhm() const { return coilOhm_; }
  float tuneBemf() const { return bemf_; }
  // A new measurement since the last call (true once per measurement).
  bool takeTune(float& coilOhm, float& bemfVsRad);
  // Conversions PWM_OFS <-> coil, PWM_GRAD <-> back-EMF (TMC2209 datasheet, StealthChop, initial values:
  // PWM_OFS = 374 R I / VM, PWM_GRAD = C_BEMF 2 pi fCLK 1.46 / (VM MSPR), MSPR = 51200 microsteps/rev).
  static float coilFromOfs(uint8_t ofs, float vm, float rmsA);
  static float bemfFromGrad(uint8_t grad, float vm);
  static uint8_t ofsFor(float coilOhm, float vm, float rmsA);
  static uint8_t gradFor(float bemfVsRad, float vm);
  uint8_t startOfs() const { return startOfs_; }    // the start values written at the last set-up
  uint8_t startGrad() const { return startGrad_; }

private:
  static void onStepGen(void* ctx, bool halted);  // generator IRQ: a segment ended, or the limit switch
  void service(bool halted);
  void fill();                     // plan segments while the generator has room
  bool planSegment();              // one segment along the ramp; false: none (queue full or the motion ends)
  void beginRun(float sps);        // interrupts off, generator stopped: plan from pos_ and run
  void endNow(StopReason reason);  // interrupts off or IRQ: stop the generator, latch the position
  void finish(StopReason reason);
  int32_t livePos() const;         // while running: from the pulse counter
  bool wrongDirection(int32_t pos);  // generator IRQ, at a segment end
  // Set up wrongDirection() for the current direction. atSwitch: the head starts where a limit switch is
  // known to be (the proven place, the homed zero), even when the switch reads free right now.
  void watchBehind(int32_t pos, bool atSwitch);
  void start(float sps);
  void restart(float sps);         // stop and start again at sps (motor below the ramp start speed)
  void halt(StopReason reason);
  void setDirPin(int8_t dir);
  static void rampStep(float goal, float& v, float& a, float dt);  // S-curve over dt
  void writeStartValues();                               // PWM_OFS / PWM_GRAD from the tuning
  void updateTune();                                     // main loop: measure after a long move
  void markSettle();                                     // the next first step waits TMC_SETTLE_MS

  TMC2209Stepper driver_{&Serial2, cfg::TMC_R_SENSE, cfg::TMC_ADDRESS};

  volatile bool running_ = false;
  volatile bool estop_ = false;
  volatile StopReason estopReason_ = StopReason::None;
  volatile StopReason lastStop_ = StopReason::None;
  volatile int8_t dir_ = 1;
  volatile float target_ = 0.0f;  // signed target speed, steps/s
  volatile float speed_ = 0.0f;   // actual speed magnitude, steps/s
  volatile float accel_ = 0.0f;   // actual acceleration of the magnitude, steps/s^2 (S-curve)
  uint64_t readyAtUs_ = 0;        // no step before this time (TMC_SETTLE_MS after switching on)
  volatile int32_t pos_ = 0;       // while standing; while running see livePos()
  volatile int32_t posBase_ = 0;   // position at pulseBase_ (start of the run in this direction)
  volatile uint32_t pulseBase_ = 0;
  volatile int32_t planEnd_ = 0;   // position after all queued steps
  volatile bool ending_ = false;   // no further segment: the motion ends when the queue is done
  volatile bool reversePending_ = false;
  volatile StopReason endReason_ = StopReason::None;
  double tickCarry_ = 0.0;         // generator IRQ only: the fraction of a tick carried to the next segment
  uint32_t firstMinTicks_ = 0;     // the first step of a run waits at least this long (TMC_SETTLE_MS)
  int32_t behindPos_ = 0;          // position at the last wrong-direction check
  bool genOk_ = false;
  volatile int32_t winMin_ = INT32_MIN;
  volatile int32_t winMax_ = INT32_MAX;
  volatile bool behindActive_ = false;  // limit switch behind the head, as seen at the last check
  volatile int32_t behindRun_ = 0;      // steps since it last changed (saturates)
  volatile int32_t releaseSteps_ = static_cast<int32_t>(cfg::WRONG_DIR_RELEASE_MM * cfg::STEPS_PER_MM);
  volatile bool startedOnSwitch_ = false;  // this run started on (or at) the switch behind
  volatile bool releaseReported_ = false;
  volatile bool graceActive_ = false;      // within releaseSteps_ of such a start: the switch may toggle
  volatile int32_t startPos_ = 0;
  volatile int32_t freedSteps_ = -1;       // travel when the switch first read free, -1 = not yet
  volatile uint16_t bounces_ = 0;
  volatile uint32_t releaseSeq_ = 0;
  ReleaseInfo release_;                    // written in the generator IRQ, read with interrupts off
  int32_t provenPos_ = 0;                  // where the last motion stopped at a limit switch
  int8_t provenDir_ = 0;                   // its direction (+1 = reached the right switch), 0 = none
  void reportRelease(int32_t steps, bool freed);

  bool enabled_ = false;
  bool connected_ = false;
  bool stealth_ = true;
  float stealthMaxMmS_ = cfg::DEF_STEALTH_MAX_MM_S;
  bool invert_ = false;
  bool homing_ = false;
  bool homed_ = false;
  uint16_t currentMa_ = cfg::DEF_MOTOR_CURRENT_MA;

  float supplyV_ = 0.0f;
  float coilOhm_ = 0.0f, bemf_ = 0.0f;   // learned (or from the settings), 0 = unknown
  float newCoil_ = 0.0f, newBemf_ = 0.0f;
  bool tuneNew_ = false;
  uint8_t startOfs_ = cfg::TMC_PWM_OFS_START, startGrad_ = cfg::TMC_PWM_GRAD_START;
  int64_t tuneTravel_ = 0;               // steps in StealthChop at TUNE_MIN_MM_S or more since the last reading
  int32_t tunePos_ = 0;
  uint32_t tuneStopMs_ = 0;              // the motor stopped after enough travel (0 = not yet)
  uint32_t tuneCheckMs_ = 0;             // last PWM_SCALE check while moving
  bool tuneSaturated_ = false;           // the driver ran out of voltage since the last reading
};
