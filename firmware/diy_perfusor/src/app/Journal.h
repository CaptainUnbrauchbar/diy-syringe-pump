#pragma once
#include <stdint.h>

// Infusion journal in the FRAM (app/Storage, Plan 3.11): what a restart of the Pico needs to continue
// an infusion or to keep the syringe safe. JournalState changes with the pump state and the program,
// JournalProgress every 250 ms while the head moves with a gripped syringe.
struct JournalState {
  uint8_t pumpState = 0;        // PumpState
  uint8_t gripped = 0;          // a syringe is gripped (Ready, Running, Paused)
  uint8_t hasVolumeLimit = 1;
  uint8_t cleanOff = 0;         // the pump was switched off in order: no recovery at the next boot
  uint8_t programSet = 0;
  uint8_t rateEditedLast = 1;
  uint8_t positionLost = 0;
  uint8_t reserved = 0;
  float volumeMl = 0.0f;        // program
  float timeS = 0.0f;
  float programRateMlH = 0.0f;
  int32_t startSteps = 0;       // infusion: start, volume limit, empty stop (INT32_MIN = none)
  int32_t endSteps = 0;
  int32_t emptySteps = 0;
  float targetMl = 0.0f;
  float rateMlH = 0.0f;         // rate of the running infusion (may differ from the program after a change)
  uint32_t fingerprint = 0;     // the settings the step math depends on (Pump::fingerprint)
};

struct JournalProgress {
  int32_t posSteps = 0;
  float deliveredMl = 0.0f;
  float bolusTotalMl = 0.0f;
  uint32_t runMs = 0;
  float speedMmS = 0.0f;        // head speed at the time of the record (signed)
  uint8_t moving = 0;
  uint8_t reserved[3] = {0, 0, 0};
};
