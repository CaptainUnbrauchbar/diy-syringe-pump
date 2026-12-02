#pragma once
#include <stdint.h>

// Central compile-time configuration. Everything the user may tune at runtime (syringe volume per
// cm, pressure limits, motor current, load cell calibration, servo angles, ...) lives in Settings
// and only takes its factory default from the DEF_* values here.
namespace cfg {

constexpr const char* FW_NAME = "Perfusor by Flo";
constexpr const char* FW_VERSION = "1.0.0";

// Internal watchdog of the RP2350: started after the boot, fed every loop. 0 = off. It stays as the
// fallback for the external watchdog (STWD100, 1.6 s, Plan 3.9), e.g. when JP_WDT is open.
constexpr uint32_t WATCHDOG_MS = 4000;
// External watchdog STWD100: switched on (WDT_EN low) at the end of the boot, kicked every loop pass
// and between the boot steps, switched off before the USB bootloader. Uploads from the Arduino IDE
// reset the Pico into the bootloader without asking the firmware: during development either open
// JP_WDT on the board or set this to false.
constexpr bool EXT_WATCHDOG_ENABLE = true;
// A restart of the Pico during an infusion may continue it after a confirmation when the position is
// trusted (app/Recovery, decided 2026-10-20). false = always stop safely (the syringe must be unloaded).
// Check on the bench first how the servos behave while the Pico restarts.
constexpr bool RESUME_AFTER_RESET = true;

// --- Debugging -------------------------------------------------------------------------------
// At boot, wait up to this long for the serial monitor to connect, so no boot message is lost
// (the onboard LED blinks fast while waiting). Set to 0 for normal operation without USB.
constexpr uint32_t SERIAL_WAIT_MS = 0;

// --- Mechanics -------------------------------------------------------------------------------
// NEMA17 -> GT2 pulleys MOTOR_PULLEY_TEETH on LEADSCREW_PULLEY_TEETH -> Tr8x2 lead screw (2 mm lead).
// The first device has a 16-tooth motor pulley instead of the planned 20-tooth one (found 2026-10-29: a
// 40 ml program delivered 31.8 ml, 0.8): 0.8 mm travel per motor revolution, 16000 steps/mm. Another
// pulley: change the teeth here; the stored empty position follows at the next start (Settings,
// mmPerRevX100). The volume calibration (ml per cm) only absorbs small remaining errors.
constexpr uint16_t MOTOR_FULL_STEPS = 200;
constexpr uint16_t MICROSTEPS = 64;
constexpr uint8_t MOTOR_PULLEY_TEETH = 16;
constexpr uint8_t LEADSCREW_PULLEY_TEETH = 40;
constexpr float LEADSCREW_LEAD_MM = 2.0f;
constexpr float MM_PER_MOTOR_REV = LEADSCREW_LEAD_MM * MOTOR_PULLEY_TEETH / LEADSCREW_PULLEY_TEETH;  // 0.8
constexpr float STEPS_PER_MM = MOTOR_FULL_STEPS * MICROSTEPS / MM_PER_MOTOR_REV;  // 16000

// Positive motion = drive head moves towards the drive side (+X, right, away from the needle).
// Position 0 = right reference switch after homing; delivering moves into negative positions.
// The direction can be flipped at runtime: Service > Motor & drive > Invert direction.
// Absolute speed cap: 5 mm/s = 375 rpm, 80 000 steps/s. Measured on the first board 2026-10-29 (pancake
// motor): at 7 mm/s (112 000 step interrupts per second) the main loop starved and the external watchdog
// restarted the Pico (reset by RUN), at 6 mm/s the load cell got 2 samples per second instead of 80. Was
// 10 mm/s for trials (2026-10-29); on 2026-10-28 600 rpm switched the board off the same way.
constexpr float MOTOR_MAX_SPEED_MM_S = 5.0f;
// Driver mode by speed (decided by the user 2026-10-29): StealthChop (quiet) up to this speed, SpreadCycle
// above it (TMC2209 TPWMTHRS, Motor::setStealthMaxMmS). StealthChop ran cleanly up to about 5 mm/s on the
// first board; 4 for a margin. Service > Motor & Antrieb > "Leise bis" (setting stealthMaxX10); the
// infusions (at most 1200 ml/h, about 0.55 mm/s) always stay quiet. "Leiser Modus" off = SpreadCycle always.
// 3 since 2026-10-29 (pancake motor): StealthChop ran out of voltage above 3 mm/s (PWM_SCALE_SUM 255 at
// 4 mm/s, strong rattle), SpreadCycle above it only whines a little.
constexpr float DEF_STEALTH_MAX_MM_S = 3.0f;
constexpr float STEALTH_MAX_MIN_MM_S = 1.0f, STEALTH_MAX_MAX_MM_S = 10.0f;
constexpr float TMC_CLOCK_HZ = 12.0e6f;  // internal clock of the TMC2209: the unit of TSTEP and TPWMTHRS
// Speed ramps. Towards a speed of MOTOR_SOFT_FROM_MM_S or more (homing, parking, fast search, unloading,
// motor test) an S-curve (wish of the user 2026-10-29: a gentle start, a quiet motor): the acceleration
// itself rises and falls at MOTOR_SOFT_JERK_MM_S3 up to MOTOR_SOFT_ACCEL_MM_S2, so the motor never gets a
// jolt. To the homing speed of 3.5 mm/s: 0.45 s over about 0.8 mm (the linear ramp took 0.18 s and started
// with the full acceleration). Towards slower speeds (infusion, bolus, prime, relief, the gentle touch of
// the search) the linear ramp of MOTOR_ACCEL_MM_S2 as before: there the volumes and the plunger search
// depend on it, and at these speeds the motor is quiet anyway. Stops at a switch, at the window and
// stopNow() stay immediate.
constexpr float MOTOR_ACCEL_MM_S2 = 20.0f;
constexpr float MOTOR_SOFT_FROM_MM_S = 1.0f;
constexpr float MOTOR_SOFT_ACCEL_MM_S2 = 10.0f;
constexpr float MOTOR_SOFT_JERK_MM_S3 = 100.0f;
constexpr float MOTOR_MIN_SPEED_SPS = 100.0f;   // start/stop speed of the ramp (steps/s)
// Step pulses from the PIO (hw/StepGen, 2026-10-29): the motor plans segments of this length at the actual
// speed (one step per segment when slower); the ramp changes the speed from segment to segment.
constexpr float STEP_SEGMENT_MS = 1.0f;
// Homing and park: 5 mm/s (decided by the user 2026-10-29), above "Leise bis" in SpreadCycle: heard as
// acceptably quiet on battery and adapter. In StealthChop the pancake motor ran out of voltage above 3 mm/s
// (PWM_SCALE_SUM 255 at 11.1 V: rattle); 2 mm/s would be the quietest (StealthChop with 30 % reserve).
constexpr float HOMING_SPEED_MM_S = 5.0f;
// Wrong motor direction (Motor, StopReason::WrongDirection): a limit switch the head starts on must
// free within this travel, and a freed switch counts as free after this travel (contact bounce).
constexpr float WRONG_DIR_RELEASE_MM = 1.0f;
constexpr float WRONG_DIR_FREE_MM = 0.5f;
// A motion that leaves the switch an earlier motion reached by moving (and the head has not moved since: the
// direction is proven, e.g. the plunger search after the homing) may take this long to free it (2026-10-31:
// "falsche Richtung" while loading on the first board; its levers and the belt slack on the reversal need
// more than 1 mm, see PARK_BACKOFF_MAX_MM). Motor::lastRelease() and the diagnostic log show the travel.
constexpr float WRONG_DIR_RELEASE_PROVEN_MM = 5.0f;
constexpr uint32_t HOMING_TIMEOUT_MS = 60000;   // 200 mm at 5 mm/s plus margin
// Park position when switched off by the power key (decided by the user 2026-10-29, for storing the
// device compact): the head to the left end switch, only without a syringe; setting parkOff.
constexpr float PARK_SPEED_MM_S = HOMING_SPEED_MM_S;  // as the homing (quiet, see there)
constexpr uint32_t PARK_TIMEOUT_MS = HOMING_TIMEOUT_MS;
// At the left end switch the head backs off until the switch is free again plus PARK_CLEAR_MM (at most
// PARK_BACKOFF_MAX_MM), so the next start does not begin on a pressed switch: on the first board its lever
// (and the belt slack on the reversal) needed more than WRONG_DIR_RELEASE_MM to free, the homing then
// stopped with E22 (2026-10-29).
constexpr float PARK_BACKOFF_SPEED_MM_S = 1.0f;
constexpr float PARK_CLEAR_MM = 0.5f;
constexpr float PARK_BACKOFF_MAX_MM = 5.0f;
// Load test (2026-11-28, wish of the user: drain the battery fast, and the manual stress test of motor,
// driver, switches and arms; app/StressTest): the head shuttles between the end switches until stopped or
// the battery is empty. Turning points STRESS_END_MARGIN_MM before the switches (a guard window
// STRESS_GUARD_MM before them stops a motion that overruns). Quiet: StealthChop at STRESS_QUIET_SHARE of
// "Leise bis"; loud: SpreadCycle at the speed cap, the arms close and open at every right turn. Every
// STRESS_CHECK_EVERY cycles the head runs to the right switch: its position there (0 after the homing) is
// the step loss, above STRESS_MAX_LOSS_MM the test stops.
constexpr float STRESS_END_MARGIN_MM = 3.0f;
constexpr float STRESS_GUARD_MM = 1.0f;
constexpr float STRESS_MIN_SPAN_MM = 20.0f;
constexpr float STRESS_QUIET_SHARE = 0.8f;
constexpr float STRESS_QUIET_MIN_MM_S = 0.5f;
constexpr uint16_t STRESS_CHECK_EVERY = 10;
constexpr float STRESS_MAX_LOSS_MM = 0.5f;
constexpr uint32_t STRESS_POLL_MS = 1000;  // DRV_STATUS (temperature, shorts)
constexpr float INFUSION_MAX_SPEED_MM_S = 2.0f; // fastest allowed infusion (about 4400 ml/h)
constexpr float TRAVEL_MAX_MM = 200.0f;         // search range when no empty position is known
constexpr float CLAMP_BACKOFF_MM = 0.6f;        // back off after the fast contact, then touch slowly
constexpr float EMPTY_MARGIN_MM = 0.2f;         // stop this far before the calibrated empty position
constexpr float RELIEF_MAX_MM = 0.6f;           // max. retract for pressure relief after an occlusion
constexpr float RELIEF_SPEED_MM_S = 0.3f;
constexpr float SEARCH_MARGIN_MM = 2.0f;        // plunger search ends this far past the empty position
constexpr float UNLOAD_RETRACT_MM = 5.0f;       // head moves back this far before the syringe is taken out
constexpr float UNLOAD_SPEED_MM_S = 2.0f;
constexpr uint32_t UNLOAD_REMOVED_MS = 1000;    // flange free this long = syringe taken out
constexpr float PRIME_SPEED_MM_S = 0.3f;        // about 670 ml/h with the 50 ml syringe (6.19 ml/cm)
constexpr float PRIME_MAX_ML = 2.0f;            // cap per press of the prime key
constexpr float CALIBRATION_DISPENSE_ML = 10.0f;  // nominal volume of the volume calibration (the smallest choice)
// Choices of the dispensed volume (2026-10-31, wish of the user: more volume, smaller error of the scale);
// only those that fit the content (+0.5 ml) and the capacity are offered.
constexpr float CALIBRATION_DISPENSE_CHOICES_ML[] = {10.0f, 15.0f, 20.0f};
// Density of water at 20 degC: the volume calibrations convert the weighed grams with it (25 degC: 0.997).
constexpr float WATER_G_PER_ML = 0.998f;
// Volume per cm from the filling: at least this plunger travel (shorter: the scale error weighs more).
constexpr float CALIBRATION_FILL_MIN_MM = 20.0f;

// --- TMC2209 (BTT TMC2209 v1.3 module on the carrier v2) -------------------------------------
constexpr float TMC_R_SENSE = 0.11f;            // sense resistor in ohms: TO CHECK on the module (marking R110)
constexpr uint8_t TMC_ADDRESS = 0;              // MS1/MS2 open on the carrier (internal pull-downs)
constexpr uint32_t TMC_BAUD = 115200;
constexpr uint16_t MOTOR_CURRENT_MIN_MA = 100;
constexpr uint16_t MOTOR_CURRENT_MAX_MA = 1200;
// StealthChop2 set-up (2026-10-29, for a quiet motor). Until then the library wrote its PWMCONF shadow
// 0xC10D0024: PWM_REG 1 (the slowest regulation, 0.5 per half wave), PWM_GRAD 0 and PWM_OFS 36 as start
// values, and IHOLDDELAY 1 (current drop at standstill at once). The values below are the ones Klipper and
// Marlin use for the TMC2209: PWM_REG 8 lets the amplitude follow a speed change, PWM_GRAD 14 / PWM_OFS 36
// are only start values until the motor was measured (TmcTune below), PWM_FREQ 1 = 2/683 fCLK = 35 kHz.
constexpr uint8_t TMC_PWM_REG = 8;
constexpr uint8_t TMC_PWM_LIM = 12;
constexpr uint8_t TMC_PWM_FREQ = 1;
constexpr uint8_t TMC_PWM_OFS_START = 36, TMC_PWM_GRAD_START = 14;
constexpr uint8_t TMC_TOFF = 4, TMC_TBL_CLOCKS = 24;   // chopper off time, blank time (24 clocks = 2 us)
constexpr float TMC_HOLD_FACTOR = 0.5f;          // standstill current = half the run current (battery)
constexpr uint8_t TMC_IHOLDDELAY = 8;            // standstill: current down in steps of 8 x 21.8 ms (no click)
constexpr uint8_t TMC_TPOWERDOWN = 20;           // standstill this long (x 21.8 ms = 0.44 s) before the drop
// After the driver was switched on or set up: standstill with the run current this long before the first
// step. StealthChop measures the coil there (automatic tuning AT#1: standstill detection 2^20 clocks =
// 87 ms, then up to 130 ms); before, the first homing after power-on started with untuned values.
constexpr uint32_t TMC_SETTLE_MS = 300;
// Learned StealthChop values (TmcTune, settings tuneCoil/tuneBemf): after a move in StealthChop of at least
// TUNE_MIN_TRAVEL_MM at TUNE_MIN_MM_S or more (60 rpm, the range of AT#2), the pump reads PWM_OFS_AUTO and
// PWM_GRAD_AUTO TUNE_READ_MS after the stop (still at the run current) and keeps them as coil resistance and
// back-EMF constant. Every set-up of the driver writes start values from them for the actual current and
// supply voltage, so even the first move after power-on runs tuned.
constexpr float TUNE_MIN_MM_S = 0.8f;
constexpr float TUNE_MIN_TRAVEL_MM = 20.0f;
constexpr uint32_t TUNE_READ_MS = 300;
constexpr float TUNE_SAVE_CHANGE = 0.08f;        // saved again only after a change of more than 8 %
// A move counts only while the driver had voltage to spare: PWM_SCALE_SUM checked every TUNE_SAT_CHECK_MS,
// at TUNE_SAT_SUM or more (255 = the end) the move teaches nothing.
constexpr uint32_t TUNE_SAT_CHECK_MS = 250;
constexpr uint8_t TUNE_SAT_SUM = 250;
// PWM amplitude -> volts: the datasheet formulas give twice the real values on the first board (2026-10-29,
// pancake motor 1 A / 17 Ncm): PWM_OFS gave 7.27 ohm, the multimeter 3.7 ohm per coil (dealer: 3.6);
// PWM_GRAD (30, tuned at 2 mm/s with voltage to spare) gave 0.155 V s/rad, the datasheet torque 0.085
// (17 Ncm / 2 / 1 A). One factor for both (both are PWM amplitudes); applied both ways, so the start
// values written from the stored values stay what the chip learned.
constexpr float TMC_PWM_FACTOR = 0.51f;
// Plausible for a NEMA17 (settings validation): coil 0.3-60 ohm, back-EMF 0.005-0.6 V s/rad.
constexpr uint16_t TUNE_COIL_MIN_X100 = 30, TUNE_COIL_MAX_X100 = 6000;
constexpr uint16_t TUNE_BEMF_MIN_X10000 = 50, TUNE_BEMF_MAX_X10000 = 6000;
// Supply voltage when none is measured yet (the start values scale with 1 / VM).
constexpr float TMC_VM_FALLBACK_V = 12.0f;
// Torque estimate for the current recommendation (serial command "motor"): Tr8x2 lead screw with an
// efficiency of about 0.3, the belt MOTOR_PULLEY_TEETH : LEADSCREW_PULLEY_TEETH, safety factor 2 on the hard
// force limit, 70 % of the holding torque usable while microstepping.
constexpr float LEADSCREW_EFFICIENCY = 0.3f;
constexpr float MOTOR_TORQUE_MARGIN = 2.0f;
constexpr float MOTOR_TORQUE_USABLE = 0.7f;
// The TMC2209 runs from VSYS_SW (adapter or battery): without it the chip resets and falls back to
// the MS1/MS2 pin defaults (1/8 microstepping). The pump re-initialises it when the supply is back and
// checks its reset flag while the supply is present.
constexpr uint32_t DRIVER_POWERUP_MS = 200;     // supply back this long before the driver is set up again
constexpr uint32_t DRIVER_RETRY_MS = 2000;      // retry interval while the driver does not answer
constexpr uint32_t DRIVER_CHECK_MS = 1000;      // GSTAT check interval (reset, drv_err, uv_cp)
// While a dosing motion runs: a reset falls back to 1/8 microstepping (8x travel per step), so the
// time until it is seen bounds the extra volume (bolus 600 ml/h: 0.1 s x 8 = about 0.13 ml).
constexpr uint32_t DRIVER_CHECK_DOSING_MS = 100;

// --- Load cell -------------------------------------------------------------------------------
// Force is measured at the syringe barrel flange. Positive = push (delivery direction), as set by
// the calibration wizard. Samples go through a median-of-3 spike filter first, so a single bad
// HX711 reading can never trip anything.
//
// The HX711 runs at 10 Hz or 80 Hz (RATE jumper on the board), selected in Service > Kalibrierung >
// Kraftsensor-Rate (setting loadCellRate80, default 10 Hz). Everything that depends on the sample
// period follows the selected rate (LoadCell): offline time, smoothing, confirm times, tare and
// averaging sample counts, and the speeds of the plunger search (PlungerApproach).
constexpr float GRAVITY = 9.80665f;
constexpr bool DEF_LOAD_CELL_80HZ = false;      // 10 Hz: the safe choice (slower search, longer timeouts)
constexpr float LOAD_CELL_TAU_S = 0.15f;        // time constant of the smoothed force, at least 2 sample periods
// No sample for this long = sensor offline (E10 during an infusion): at least LOAD_CELL_OFFLINE_PERIODS
// periods, 80 Hz 600 ms, 10 Hz 800 ms. Doubled by the user 2026-10-28 (was 300 ms / 4 periods) after
// an E10 that was gone when acknowledged: a restart of the HX711 alone takes 4 periods (settling time).
constexpr uint32_t LOAD_CELL_OFFLINE_MS = 600;
constexpr uint8_t LOAD_CELL_OFFLINE_PERIODS = 8;
// The diagnostic log notes a gap (app/DiagLoadCell): a sample after this long without one, at least
// LOAD_CELL_GAP_PERIODS periods (80 Hz 100 ms, 10 Hz 300 ms; a normal loop pass takes 10-40 ms).
constexpr uint32_t LOAD_CELL_GAP_MS = 100;
constexpr uint8_t LOAD_CELL_GAP_PERIODS = 3;
// Measured rate below this = a 10 Hz board, above = an 80 Hz board (a 10 Hz board runs 10-12 Hz; at
// 80 Hz a slow main loop reads only every pass, 25-50 Hz). A board slower than the setting refuses
// loading (the search speeds would be too high); a faster one is only reported.
constexpr float LOAD_CELL_RATE_SPLIT_HZ = 20.0f;
// Plunger search (PlungerApproach): the contact is seen about 2.5 sample periods (conversion, median
// of 3) plus one slow loop pass after it happened. The speeds are capped so that the head travels
// at most this far past the contact: 80 Hz up to 4.2 mm/s fast / 0.85 mm/s slow (defaults 4.0 / 0.3
// fit), 10 Hz up to 1.0 mm/s fast / 0.2 mm/s slow.
constexpr float LOAD_CELL_LOOP_ALLOWANCE_S = 0.04f;  // one main loop pass with a frame drawn
constexpr float APPROACH_OVERSHOOT_FAST_MM = 0.3f;   // the back-off (CLAMP_BACKOFF_MM) frees it again
constexpr float APPROACH_OVERSHOOT_SLOW_MM = 0.06f;  // the final contact
// Drag in the force path (first board 2026-10-31: about +-0.6 N by the direction of travel, built up over
// 1-3 mm, held at a stop): the plunger search tares again while it moves, once APPROACH_RETARE_MM into
// the fast phase, and once more standing after the back-off (PlungerApproach). A moving tare that
// shifts the zero by more than APPROACH_RETARE_MAX_N down, or more than half the contact force up (a
// contact during the tare), is not taken.
constexpr float APPROACH_RETARE_MM = 2.0f;
constexpr float APPROACH_RETARE_MAX_N = 2.0f;
// Wrong calibration sign: the force below -APPROACH_WRONG_SIGN_N while the head pushes ends the search
// (fixed since 2026-10-31; it was -contactForceN and tripped on drag and noise with a contact force of 1 N).
constexpr float APPROACH_WRONG_SIGN_N = 3.0f;
// False contact (2026-11-28, wish of the user: the search crawled at the fine speed from far before the
// plunger): a fast contact that the slow touch does not find again within this travel after the back-off
// (CLAMP_BACKOFF_MM + the fast overshoot, with room) was drag of the guide, not the plunger. The search
// tares standing and goes on fast.
constexpr float APPROACH_FALSE_CONTACT_MM = 2.0f;
// A stuck data line (HX711 without supply, DOUT shorted to GND) delivers samples that look valid
// (raw 0). Such samples are dropped, so the sensor reads as offline: DOUT still low after the 25th
// clock this many reads in a row, or this many identical raw values in a row (real noise is about
// +-40 counts, a repeat run this long does not happen).
constexpr uint8_t LOAD_CELL_STUCK_READS = 3;
constexpr uint8_t LOAD_CELL_STUCK_SAMPLES = 16;
constexpr uint32_t HARD_LIMIT_CONFIRM_MS = 120; // force above the hard limit for this long = stop (at least 2 periods)
constexpr uint32_t PRESSURE_SETTLE_MS = 5000;   // ignore the start-up transient for the rise warning
constexpr float PRESSURE_BASELINE_TAU_S = 120;  // how fast the rise-warning baseline follows
constexpr uint32_t FLANGE_LOST_CONFIRM_MS = 300;
// Loading: the flange switch must be steady this long before the plunger search starts by itself
// (the hand is off the syringe; the spring clamp holds it, there is nothing to confirm).
constexpr uint32_t LOAD_SETTLE_MS = 1000;
constexpr uint32_t PAUSE_REMINDER_MS = 120000;  // reminder alarm every 2 minutes while paused
// Uncalibrated force sensor: contact detection on raw counts above the tare (as in 0.2.0).
constexpr int32_t RAW_CONTACT_FAST = 10000;
constexpr int32_t RAW_CONTACT_SLOW = 8000;

// --- Servos (MG90S) --------------------------------------------------------------------------
constexpr uint16_t SERVO_MIN_US = 500;
constexpr uint16_t SERVO_MAX_US = 2400;
constexpr uint16_t SERVO_MOVE_MS = 600;         // time for the arms to reach their position
// The servos are fed from the +5 V step-down of VSYS_SW: they only move while it is present, so
// SERVO_MOVE_MS counts from the later of the command and the return of the supply.
constexpr uint8_t SERVO_MIN_SPAN_DEG = 20;      // open and closed angle of an arm differ at least this much
// Closing goes SERVO_SETTLE_DEG past the closed angle and comes back after SERVO_SETTLE_HOLD_MS (hw/Grippers:
// the servo stays quiet instead of grinding, 2026-10-30). The hold covers the whole way from open (MG90S
// about 0.1 s per 60 degrees); the way back (2 degrees) ends well within SERVO_MOVE_MS.
constexpr uint8_t SERVO_SETTLE_DEG = 2;
constexpr uint16_t SERVO_SETTLE_HOLD_MS = 350;
static_assert(SERVO_SETTLE_HOLD_MS + 150 <= SERVO_MOVE_MS, "the way back must end before the arms count as there");

// --- Night mode (2026-10-30) --------------------------------------------------------------------
// "Nachtmodus" during an infusion: the LED stays dark while all is well, the display dims this long after
// the last key. The backlight is fixed at 3.3 V on the carrier v2, so the picture itself is darkened to
// NIGHT_DIM_LEVEL / 256 (the black of the IPS panel stays as it is).
constexpr uint32_t NIGHT_DIM_AFTER_MS = 10000;
constexpr uint16_t NIGHT_DIM_LEVEL = 48;

// --- Display (ST7789, mounted landscape) ------------------------------------------------------
// DISPLAY_PANEL 1 = 1.69" 240 x 280 (rounded corners, first panel), 2 = 2.4" 240 x 320 module (Amazon
// B0HGPY3MFM, 2026-10-29). The UI follows the width (theme::SCREEN_W: 280 or 320 x 240). Back to the 1.69"
// panel on 2026-10-30 (wish of the user).
constexpr uint8_t DISPLAY_PANEL = 1;
constexpr uint16_t DISPLAY_NATIVE_W = 240;
constexpr uint16_t DISPLAY_NATIVE_H = DISPLAY_PANEL == 2 ? 320 : 280;
constexpr uint8_t DISPLAY_ROTATION = 3;         // 1 or 3 for landscape, depends on mounting (3: first panel, 2026-10-28)
// Colours of the panel (modules differ): INVON (the library default, IPS panels) or not, and the order
// red-green-blue or blue-green-red (MADCTL bit 3). Try both live with the serial command "anzeige
// invert" / "anzeige bgr" and enter what looks right here: a white or light background = invert wrong,
// red and blue swapped (the orange accent looks blue) = bgr wrong.
constexpr bool DISPLAY_INVERT = true;
constexpr bool DISPLAY_BGR = false;
constexpr uint8_t DISPLAY_SPI_MODE = 0;         // ST7789 typically uses mode 0 or 3
constexpr uint32_t DISPLAY_SPI_HZ = 40000000;   // Hardware SPI can easily do 40+ MHz

// --- Supply (carrier v2, Plan 3.3-3.8) --------------------------------------------------------
// VIN_SENSE (adapter, before the power path) and VBAT_SENSE (battery, before the fuse): 1 M / 220 k.
constexpr float SENSE_DIVIDER = 1220.0f / 220.0f;
constexpr float VIN_PRESENT_V = 12.0f;          // adapter plugged (15 V; the BQ24133 needs about 13.5 V to charge)
constexpr float VIN_GONE_V = 10.0f;             // ... and gone again below this (hysteresis)
// Above this the adapter is the wrong one: ours gives at most 15.45 V, the input protection of the
// BQ24133 (OVPSET) cuts it off from 16.7 ... 18.5 V on and the pump runs from the battery (Plan 3.3).
constexpr float VIN_MAX_V = 16.5f;
constexpr float VIN_MAX_BACK_V = 16.0f;         // ... and fine again below this
constexpr float VBAT_DRIVE_MIN_V = 9.0f;        // battery still supplies the drive (5 V step-down stops at 6 V)
constexpr float VBAT_LOW_V = 10.5f;             // 3.5 V per cell on the battery: status bar "low"
constexpr uint16_t ANALOG_SAMPLE_MS = 20;
// From reset until the core switches a pad to the ADC (first analogRead()) the RP2350 holds it at its
// pull-down (50-80 kOhm, reset default). Against the 180 kOhm of the divider that drains the 100 nF at
// VIN_SENSE / VBAT_SENSE to about a quarter; it charges again with 180 kOhm * 100 nF = 18 ms. The first
// sample waits this long after the switch (5 tau), or it reads an adapter of 15 V as about 4 V.
constexpr uint16_t SENSE_SETTLE_MS = 100;
// Diagnostic log (app/DiagLog): flash page writes (about 1 ms, interrupts off) while the motor stands or
// moves at most this fast (an infusion); erases only while it stands.
constexpr float DIAG_FLASH_MAX_MM_S = 0.5f;

// --- I2C and port expander (TCA9555 0x20, INA226 0x40, FRAM 0x50) -------------------------------
constexpr uint32_t I2C_HZ = 400000;
constexpr uint32_t I2C_TIMEOUT_MS = 5;          // per transaction; a stuck bus is cleared by Wire (9 clocks)
constexpr uint8_t I2C_FAILS_OFFLINE = 3;        // failed accesses in a row: the device counts as offline
constexpr uint16_t EXP_POLL_MS = 8;             // inputs and keys (~INT not connected): a 19 ms ~INT pulse is seen twice
constexpr uint16_t EXP_POLL_MIN_MS = 6;          // extra polls between the display bands, not more often
constexpr uint16_t EXP_CHECK_MS = 1000;         // configuration read back: a restarted expander is set up again
// Key matrix scan direction. false (carrier v2): the columns P00-P02 drive, the rows P03/P04 are read.
// true: the rows drive and the columns are read, for a front panel with diodes in the v1 direction.
constexpr bool KEY_SCAN_ROWS = false;

// --- INA226 (20 mOhm shunt in the battery path, Plan 3.8) ---------------------------------------
constexpr float INA_SHUNT_OHM = 0.020f;
constexpr float INA_CURRENT_LSB_A = 0.000125f;  // range +-4.096 A
constexpr uint16_t INA_CAL = 2048;              // 0.00512 / (LSB * R_shunt)
constexpr uint16_t INA_CONFIG = 0x4927;         // AVG 128, bus and shunt 1.1 ms, continuous: a value every 282 ms
constexpr uint16_t INA_POLL_MS = 50;            // CVRF poll

// --- Power switch LTC2955 (Plan 3.7) and power-fail alarm (Plan 3.10) ---------------------------
constexpr uint8_t PWR_INT_CONFIRM_POLLS = 2;    // ~INT low in this many expander polls = power key pressed
constexpr uint32_t KILL_HOLD_MS = 1000;         // KILL low this long (the LTC2955 ignores it 304-720 ms after turn-on)
constexpr uint16_t ALM_PULSE_MS = 20;           // ALM_SET / ALM_CLR pulse (ALM_CLR needs >= 10 ms)
constexpr uint16_t ALM_VERIFY_MS = 50;          // ALM_STATE must follow within this time
constexpr uint16_t SELF_TEST_BEEP_MS = 100;     // piezo self test at power-on (Plan 3.10, always audible)
constexpr uint16_t BUZZER_FREQ_HZ = 2700;       // nominal piezo frequency for alarms, clicks and info beeps
constexpr uint16_t TUNE_FREQ_LOW = 880;         // doorbell chime frequencies (A5 - C#6 - E6, reversed on shutdown)
constexpr uint16_t TUNE_FREQ_MID = 1109;
constexpr uint16_t TUNE_FREQ_HIGH = 1319;
constexpr uint16_t TUNE_SHORT_MS = 80;          // startup and shutdown chime note durations
constexpr uint16_t TUNE_LONG_MS = 140;
constexpr uint16_t TUNE_GAP_MS = 25;
constexpr uint16_t PLUG_BEEP_MS = 25;           // very short beep when the power cable is plugged in
constexpr uint32_t SHUTDOWN_TUNE_WAIT_MS = 420; // max wait for the shutdown tune before KILL
// Must match JP_AUTOON; the firmware cannot read the jumper. true (fitted, the first board since
// 2026-10-28): plugging the adapter switches the LTC2955 on (rising edge at ON), and a cold start with
// the adapter may come from the plug as well as from the power key, so it shows the charge display; the
// power key starts the pump. false (open): only the power key switches on, a cold start always starts
// the pump. Fitted with false here, plugging the adapter would start the pump with its homing.
constexpr bool AUTO_ON_FITTED = true;
// The charge display (battery state while the adapter is plugged) is shown this long after switching off
// with the adapter, or after a plug-in with JP_AUTOON; every other key shows it this long again, the power
// key starts the pump. Afterwards (decided by the user 2026-10-31, the state stayed at 49 % after charging
// while off): while the charger charges the pump stays on with a dark display and counts the charge;
// off for real (KILL) when the charger reports full, when it has not charged for CHARGE_IDLE_OFF_MS (fault,
// no battery, BMS hold), after CHARGE_MAX_MS, or at once when the adapter is pulled.
constexpr uint32_t CHARGE_SHOW_MS = 10000;
constexpr uint32_t CHARGE_IDLE_OFF_MS = 20000;
constexpr uint32_t CHARGE_MAX_MS = 10ul * 3600ul * 1000ul;

// --- Keys ------------------------------------------------------------------------------------
constexpr uint16_t KEY_SCAN_MS = 10;            // the matrix sits on the expander (EXP_POLL_MS)
constexpr uint16_t KEY_DEBOUNCE_MS = 20;
constexpr uint16_t KEY_LONG_MS = 700;
constexpr uint16_t KEY_REPEAT_MS = 90;
// Start/Stop interrupt: a falling edge only counts when the pin was high this long before, so
// the bounce of the release never triggers a stop.
constexpr uint16_t STOP_KEY_GUARD_MS = 40;
// Service menu: hold both keys of the chord this long in the menu (DESIGN 3.8).
constexpr uint16_t SERVICE_CHORD_MS = 3000;
// Duo LED of the panel. false: red leg on J8 pin 8 (P17, 22 kOhm, on/off), green on pin 9 (GP1,
// 1 kOhm, PWM), as in pcb/anleitungen/Anleitung_14. true: the legs the other way round (first panel,
// 2026-10-28): red from GP1 by PWM, green from P17 on/off; its brightness is then set by the 22 kOhm.
// Only the default: Service > Tests > LED & Summer > "Rot/Grün tauschen" overrides it (stored, kept by
// both resets, 2026-11-28).
constexpr bool LED_COLORS_SWAPPED = true;
// PWM brightness on GP1 (1 kOhm), 0-255 (lower = dimmer). 12/255 (~4.7 %) matches the ~0.06-0.07 mA of
// the 22 kOhm expander line (P17). Raised green from 1 -> 12 (2026-11-29: 1 was far too dim on 1 kOhm).
constexpr uint8_t LED_PWM_GP1_GREEN = 12;
constexpr uint8_t LED_PWM_GP1_RED = 12;

// --- Switches --------------------------------------------------------------------------------
// Flange switch to GND, pin with pull-up. false = pin LOW means "syringe in place": the switch is wired
// C-NO and closes when the flange sits in the slot (Plan 3.12, fail-safe: a broken wire reads "no
// syringe"). The limit switches are wired C-NC: HIGH = triggered or broken wire.
constexpr bool FLANGE_ACTIVE_HIGH = false;

// --- Program limits --------------------------------------------------------------------------
constexpr float RATE_MIN_ML_H = 0.1f;
constexpr float RATE_MAX_ML_H = 999.9f;         // further limited by INFUSION_MAX_SPEED_MM_S
constexpr float VOLUME_MIN_ML = 0.1f;
constexpr uint16_t TIME_MIN_MIN = 1;
constexpr uint16_t TIME_MAX_MIN = 99 * 60 + 59; // 99 h 59 min

// --- Factory defaults of the runtime settings --------------------------------------------------
// B. Braun Perfusor 50 ml, measured: 50 ml = 80.8 mm stroke -> 6.188 ml per cm.
constexpr float DEF_ML_PER_CM = 50.0f / 8.08f;
constexpr float DEF_CAPACITY_ML = 50.0f;
constexpr float DEF_CONTACT_N = 2.0f;           // plunger contact while clamping
constexpr float DEF_RATE_ML_H = 20.0f;          // program default
// Program default, 0 = whole syringe (since 2026-11-28, wish of the user: the volume shown after loading is
// the detected content). A setting at or above the content counts as the whole syringe (Program::reset).
constexpr float DEF_VOLUME_ML = 0.0f;
constexpr float PROGRAM_VOLUME_UNKNOWN_ML = 20.0f;  // whole syringe with an unknown content (no empty position)
constexpr float DEF_BOLUS_RATE_ML_H = 600.0f;
constexpr float DEF_BOLUS_MAX_ML = 1.0f;        // per bolus
constexpr uint8_t DEF_PRESSURE_LEVEL = 1;       // 0 Low, 1 Medium, 2 High
constexpr float DEF_PRESSURE_LOW_N = 20.0f;     // occlusion alarm levels
constexpr float DEF_PRESSURE_MEDIUM_N = 35.0f;
constexpr float DEF_PRESSURE_HIGH_N = 55.0f;
constexpr float DEF_OCCLUSION_CONFIRM_S = 2.0f; // must stay above the level this long
constexpr float DEF_RISE_WARN_N = 8.0f;         // early warning above the running baseline, 0 = off
constexpr float DEF_HARD_LIMIT_N = 80.0f;       // immediate stop during any motion
constexpr bool DEF_NEAR_END_ON = true;          // "Infusion fast beendet" notification on
constexpr uint8_t DEF_NEAR_END_MIN = 3;         // pre-alarm time before the end (1 ... NEAR_END_MAX_MIN)
constexpr float DEF_APPROACH_FAST_MM_S = 2.0f;   // as the homing (quiet, 2026-10-29; was 4)
constexpr float DEF_APPROACH_SLOW_MM_S = 0.3f;
constexpr bool MOTOR_INVERT_DIR = false;
// Motor since 2026-10-29: STEPPERONLINE pancake NEMA17, 23 mm, 1.0 A, 17 Ncm (most likely 17HE08-1004S,
// 3.6 ohm per phase by a dealer listing). Holding torque ~ 17 Ncm per A: the hard limit of 80 N needs about
// 3.4 Ncm at the motor (Tr8x2 at 0.3, belt 16:40), x 2 reserve / 70 % usable -> 0.57 A. 600 mA gives
// 0.58 A real (CS 18, VSENSE); 400 mA left a reserve of only 1.4. StealthChop regulates from about
// 0.29 A at 15 V (tBLANK fPWM VM / R). Measured 2026-10-29 (back-EMF 0.079 V s/rad, 3.7 ohm): 80 N need
// 0.61 A -> 620 mA (0.61 A real, CS 19).
constexpr uint16_t DEF_MOTOR_CURRENT_MA = 620;
constexpr int16_t DEF_SERVO_OPEN_DEG = 120;
constexpr int16_t DEF_SERVO_CLOSED_DEG = 0;
constexpr bool DEF_KEY_CLICK = false;
constexpr bool DEF_INFO_BEEPS = true;
constexpr uint8_t DEF_TONE_VOLUME_PCT = 80;     // PWM tone volume (all non-alarm tones, 10..100 %, step 10 %)
constexpr uint8_t TONE_VOLUME_MIN_PCT = 10, TONE_VOLUME_MAX_PCT = 100;
constexpr uint8_t DEF_CLICK_VOLUME_PCT = 60;    // independent key-click volume (10..100 %, step 10 %)
constexpr uint8_t CLICK_VOLUME_MIN_PCT = 10, CLICK_VOLUME_MAX_PCT = 100;
constexpr uint16_t DEF_CLICK_FREQ_HZ = 900;     // key-click PWM frequency (200..3000 Hz, step 100 Hz)
constexpr uint16_t CLICK_FREQ_MIN_HZ = 200, CLICK_FREQ_MAX_HZ = 3000;
constexpr uint16_t DEF_BATTERY_MAH = 1100;      // Gens ace 3S 1100 mAh (Plan 3.1)

// --- Ranges of the runtime settings (editors and Settings::validate) ---------------------------
constexpr float ML_PER_CM_MIN = 0.5f, ML_PER_CM_MAX = 25.0f;
constexpr float CAPACITY_MIN_ML = 1.0f, CAPACITY_MAX_ML = 100.0f;
constexpr float CONTACT_MIN_N = 0.5f, CONTACT_MAX_N = 15.0f;
// Empty position (2026-11-28, wish of the user: the infusion stopped 1 ml before the end): after the touch the
// calibration presses the plunger of the empty syringe with this force, so the rubber stopper sits at the
// bottom as at the end of an infusion (it springs back 1-2 mm after a push by hand). Service > Spritze >
// "Kraft Leerpos."; at most EMPTY_PRESS_MAX_MM past the touch.
constexpr float DEF_EMPTY_PRESS_N = 5.0f;
constexpr float EMPTY_PRESS_MIN_N = 1.0f, EMPTY_PRESS_MAX_N = 15.0f;
constexpr float EMPTY_PRESS_MAX_MM = 4.0f;
constexpr float BOLUS_RATE_MIN_ML_H = 50.0f, BOLUS_RATE_MAX_ML_H = 1200.0f;
constexpr float BOLUS_MAX_MIN_ML = 0.5f, BOLUS_MAX_MAX_ML = 10.0f;
// Bolus mode "Menge und Zeit" (2026-11-28): smallest amount; the time follows from the amount and the
// bolus rate range (BOLUS_RATE_MIN_ML_H ... mechanical limit), while running at least the infusion rate.
constexpr float BOLUS_TIMED_MIN_ML = 0.1f;
constexpr float PRESSURE_MIN_N = 5.0f, PRESSURE_MAX_N = 100.0f;
constexpr float PRESSURE_HARD_GAP_N = 5.0f;     // every pressure level stays this far below the hard limit
constexpr float OCCLUSION_CONFIRM_MIN_S = 0.5f, OCCLUSION_CONFIRM_MAX_S = 10.0f;
constexpr float RISE_WARN_MAX_N = 30.0f;        // 0 = off
constexpr float HARD_LIMIT_MIN_N = 30.0f, HARD_LIMIT_MAX_N = 120.0f;
constexpr uint8_t NEAR_END_MAX_MIN = 30;
// Up to the motor cap (2026-10-29); the plunger search still caps them by the load cell (above).
constexpr float APPROACH_FAST_MIN_MM_S = 0.5f, APPROACH_FAST_MAX_MM_S = MOTOR_MAX_SPEED_MM_S;
constexpr float APPROACH_SLOW_MIN_MM_S = 0.05f, APPROACH_SLOW_MAX_MM_S = MOTOR_MAX_SPEED_MM_S;
constexpr float ADC_GAIN_MIN = 0.9f, ADC_GAIN_MAX = 1.1f;  // service corrections of VBAT/VIN and the shunt
constexpr uint16_t BATTERY_MAH_MIN = 300, BATTERY_MAH_MAX = 5000;

}  // namespace cfg

