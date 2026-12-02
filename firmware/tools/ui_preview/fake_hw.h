#pragma once
// World model of the simulated pump and the device models behind the pins (fake_hw.cpp). The real
// firmware drivers run on top of it, hw/Motor.cpp and hw/LoadCell.cpp included:
//   - stepper: the real step timer IRQ runs on the simulated repeating timer (stub/pico/time.h);
//     each STEP pulse moves the head by the microstepping of the driver, in the direction of the DIR
//     pin (and of the motor wiring), only with EN low, its supply present and the driver outputs on;
//   - TMC2209 (UART registers through stub/TMCStepper.h): answers only with its supply and a connected
//     UART, falls back to 1/8 microstepping (8 microsteps per pulse) after a reset or a supply loss,
//     GSTAT reset / drv_err flags with write-1-to-clear;
//   - HX711 on SCK/DOUT, bit by bit: a conversion every 1/hxRateHz s, only the newest one is kept,
//     DOUT high again after the 25th clock; faults: offline (DOUT high), stuck low, saturated;
//   - servos: move at a finite speed and only while their supply is there (+5 V of the carrier);
//     a plunger is gripped when the arms really closed at it, and released when they really open.
// The supply of the driver and the servos comes from the power model of the carrier v2
// (fake_power.h); the I2C devices are in fake_i2c.h. reset() resets all of them.
//
// Coordinates in mm, like the firmware after homing: 0 = right limit switch, negative = towards
// the needle. The head starts at an unknown position (-30 mm), so homing is exercised.
#include <stdint.h>

class Grippers;
struct SettingsData;

namespace simworld {

struct World {
  // --- Drive ---
  int64_t headSteps = 0;            // true head position in 1/64 microsteps (use headMm()/setHeadMm())
  double leftLimitMm = -200.0;      // the left limit switch is pressed at or beyond this position
  double leftReleaseMm = 0.0;       // ... and frees only this far right of it (lever travel, belt slack)
  bool leftPressed = false;         // model state of the left switch (with leftReleaseMm)
  double rightReleaseMm = 0.0;      // the right switch (pressed at 0 and beyond) frees only this far left of 0
  bool rightPressed = false;        // model state of the right switch (with rightReleaseMm)
  double rightChatterFromMm = 0.0;  // the right switch reads pressed again between these distances left of 0
  double rightChatterToMm = 0.0;    // (lever chatter, belt slack), 0/0 = never; only when leaving the switch
  bool rightChatterArmed = false;   // model state: the head was at the switch since it was last beyond the window
  bool motorReversed = false;       // motor wired the other way round: DIR high moves the head left
  bool driveStalled = false;        // pulses are counted but the head does not move (mechanics blocked)
  bool driverConnected = true;      // TMC2209 answers on the UART (while it has its supply)
  // Registers set by Motor::reinitDriver(). A supply loss (or resetDriver()) clears them: the driver
  // falls back to 1/8 microstepping from its MS pins, so the head moves 8 microsteps per pulse.
  bool driverConfigured = false;
  uint32_t driverResets = 0;
  bool driverError = false;         // another driver error: drv_err, outputs off until toff is set again
  bool driverOvertemp = false;      // over-temperature shutdown (DRV_STATUS ot + otpw), like driverError
  bool driverShort = false;         // short at a coil output (DRV_STATUS s2ga), like driverError
  bool driverWarm = false;          // over-temperature pre-warning only (DRV_STATUS otpw), keeps running
  bool driverShutdown = false;      // outputs off (model state)
  uint8_t gstat = 0x01;             // reset flag set at power-up, like the real chip
  uint64_t stepPulses = 0;          // STEP pulses seen
  bool enabled = false;             // EN low

  // --- Syringe ---
  bool inserted = false;            // barrel flange in its slot (drives the flange switch pin)
  double plungerMm = -60.0;         // position of the plunger thumb plate
  double emptyMm = -140.0;          // thumb plate position with the plunger at the barrel bottom
  bool gripped = false;             // plunger held by the closed grippers (model output)
  double stiffnessNPerMm = 60.0;    // contact head - thumb plate (syringe and load cell)
  double frictionN = 6.0;           // force that moves the plunger
  double bottomStiffnessNPerMm = 400.0;  // added at the barrel bottom: steep rise
  bool blocked = false;             // occlusion: the fluid cannot leave, the plunger stops
  double extraForceN = 0.0;         // injected force while the head touches the plunger
  double forkLoadN = 0.0;           // load on the empty flange fork (calibration weight, no syringe)

  // --- Load cell (HX711) ---
  bool sensorOffline = false;       // no conversions: DOUT stays high (open wire with pull-up)
  bool sensorStuckLow = false;      // DOUT stuck low (HX711 without supply, line shorted to GND)
  bool sensorSaturated = false;     // samples at the rail
  float hxRateHz = 80.0f;           // RATE pin high = 80 Hz, low = 10 Hz
  int32_t rawZero = 148210;         // raw counts at zero force
  float countsPerN = 4000.0f;       // true sensitivity
  int32_t noiseCounts = 20;         // +- deterministic noise per sample
  // Drag in the force path (measured on the first board 2026-10-31): the load cell reads -dragN while
  // the head moves left, +dragN while it moves right, built up over dragBuildMm and held at a stop.
  double dragN = 0.0;
  double dragBuildMm = 2.0;
  // A stiff spot of the guide (2026-11-28): more drag while the head is between these positions.
  double dragSpotFromMm = 0.0, dragSpotToMm = 0.0, dragSpotN = 0.0;
  double dragState = 0.0;           // model state, N
  double dragLastHeadMm = 0.0;      // model state

  // --- Servos ---
  double servoDeg[2] = {90.0, 90.0};  // physical angle of the arms (front, rear)
  bool servosMoving = false;        // an arm moved in the last tick (load of the power model)

  // --- Records for the tests ---
  bool grippersOpen = false;        // both commanded open AND powered since (what the firmware may assume)
  bool grippersClosed = false;      // both commanded closed
  uint32_t grippersOpenSinceMs = 0; // valid while grippersOpen
  bool armsOpen = false;            // both arms physically at the open angle
  uint32_t moveStarts = 0;          // motor starts (step timer armed)
  int32_t firstMoveOpenForMs = -2;  // how long the grippers were open at the first start (-1 = closed, -2 = no start yet)
  int32_t lastMoveOpenForMs = -2;   // same for the last start
  int8_t lastMoveDir = 0;           // physical direction of the last start (+1 = towards the right switch)
  uint32_t lastMoveMs = 0;
  uint32_t retractStartsGripped = 0;  // starts in + direction while the plunger was gripped
  double aspiratedMm = 0.0;         // how far a gripped plunger was pulled back
  uint32_t samples = 0;             // load cell samples read out completely
};

World& world();
void reset();                       // fresh world, pins synced, hooks installed; call before the firmware begin()s
void attach(Grippers* grippers, const SettingsData* settings);  // for the clamp model
void insertSyringe(double plungerMm, double emptyMm);
void removeSyringe();
double headMm();
void setHeadMm(double mm);
void syncPins();                    // limit switch and flange pins from the world
void resetDriver();                 // driver reset without a visible supply loss (short dip)
void tick();                        // servos and supply; call at the end of every loop pass
double forceN();                    // true force at the barrel flange (positive = push)
double contentMm();                 // plunger - empty position
bool powered();                     // driver and servos have their supply (simpower::driveSupply())

}  // namespace simworld
