#pragma once
#include <stdint.h>

// Service codes. A user screen says what happened in one plain sentence, what to do, and for a
// technical cause only "Bitte Service informieren (E10)." The cause behind a code is named in the
// service menu and in DESIGN.md (table "Fehlercodes"); the user texts write the number literally.
enum class ErrorCode : uint8_t {
  None = 0,
  SensorOffline = 10,       // force sensor (HX711) does not answer
  SensorRate = 11,          // HX711 measures slower than set: rate jumper and setting disagree
  SensorUncalibrated = 12,  // force sensor not calibrated: no occlusion alarm
  EmptyPosUnset = 13,       // empty position not calibrated
  DriveStopped = 20,        // the motion ended unexpectedly (stall, driver switched off)
  DriverFailed = 21,        // motor driver failed during an infusion: the position is lost
  WrongDirection = 22,      // the drive moved the wrong way (motor wiring or setting)
  HomingTimeout = 23,       // start position not reached (end switch, drive)
  DriveNoAnswer = 24,       // motor driver does not answer (UART)
  DriverHot = 25,           // motor driver over-temperature: pre-warning (120 °C) or shutdown (150 °C)
  DriverShort = 26,         // motor driver: short to GND or to the supply at a coil output
  InaStale = 30,            // no INA226 values: the battery is measured by the ADC only
  PowerMismatch = 31,       // INA226 and ADC disagree
  Fuse = 32,                // battery fuse blown
  Charger = 33,             // battery not charged: charger fault (STAT blinks) or the charger stays off
  ChargingFalls = 34,       // "charging", but the voltage falls
  MainsNotSupplying = 35,   // adapter plugged, but the battery discharges
  WrongAdapter = 36,        // adapter voltage too high (above 16.5 V): the charger cuts it off
  NoBattery = 40,           // adapter plugged, no battery recognized (VBAT_SENSE below 5 V, or the charger looks for one)
  SafeMode = 50,            // restarted again and again (watchdog): safe mode
  Keypad = 60,              // port expander does not answer: only Start/Stopp works
};

inline uint8_t errorNumber(ErrorCode c) { return static_cast<uint8_t>(c); }
