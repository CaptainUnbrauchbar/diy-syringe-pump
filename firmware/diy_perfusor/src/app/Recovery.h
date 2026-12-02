#pragma once
#include <stdint.h>
#include "Journal.h"

struct SettingsData;
class Alarms;
class Grippers;
class Pump;
class Storage;

// Restart of the Pico during an infusion (pcb/Plan_Carrier_v2.md 4 and FMEA "Pico-Reset während
// Infusion"; decided 2026-10-20: continue after a confirmation when it is safe, else stop safely).
//
// The journal in the FRAM says whether a syringe was gripped. Then the pump does not open the grippers
// and does not home; it closes the grippers at once (holdEarly) and restores its state (Paused or Ready).
// The infusion may be continued (trusted) only if all of these hold:
//   - warm start (watchdog, RUN, software): the TMC2209 kept its supply, nothing moved meanwhile;
//   - the TMC2209 answers and does not report a reset (GSTAT);
//   - the settings of the step math are unchanged (fingerprint);
//   - the uncertainty is small: while the main loop hangs, the step timer keeps running until the
//     watchdog resets the Pico (up to 2.24 s); with the 250 ms between the progress records the head
//     may have moved RESUME_WINDOW_S at the recorded speed. The position is taken at the worst end
//     (the most delivered), so the pump may give a little less, never more; at most RESUME_MAX_ML.
// Otherwise the position counts as lost (as after a driver fault): the syringe must be unloaded.
// A syringe that is no longer in the holder, or a clean switch-off, starts normally.
namespace recovery {

constexpr float RESUME_WINDOW_S = 2.5f;
constexpr float RESUME_MAX_ML = 0.1f;

// Reasons a restore is not trusted (bits, logged as Event::RecoveryRefused).
constexpr uint8_t COLD = 1u << 0;
constexpr uint8_t DRIVER_RESET = 1u << 1;
constexpr uint8_t DRIVER_OFFLINE = 1u << 2;
constexpr uint8_t SETTINGS_CHANGED = 1u << 3;
constexpr uint8_t UNCERTAIN = 1u << 4;
constexpr uint8_t DISABLED = 1u << 5;
constexpr uint8_t LOST_BEFORE = 1u << 6;

struct Plan {
  bool restore = false;   // the syringe stays gripped, no homing
  bool infusion = false;  // an infusion was running or paused
  bool trusted = false;   // the infusion may be continued
  uint8_t refusal = 0;
  int32_t posSteps = 0;   // position to take over (worst end)
  float extraMl = 0.0f;   // added by the worst-end assumption
};

struct BootFacts {
  bool haveJournal = false;
  bool flange = false;        // syringe in the holder now
  bool warm = false;
  bool driverReset = false;
  bool driverOnline = false;
};

Plan plan(const JournalState& j, const JournalProgress& p, const BootFacts& f, const SettingsData& s);
// Right after the settings are loaded: close the grippers when the journal says one was gripped, so the
// servos hold during the rest of the boot.
void holdEarly(Grippers& g, const SettingsData& s, const JournalState& j, bool haveJournal);
// Instead of Pump::startUp() when plan.restore: restores the pump, raises the alarm, logs the event.
void apply(Pump& pump, Alarms& alarms, Storage& storage, const Plan& plan, const JournalState& j,
           const JournalProgress& p, bool warm);

}  // namespace recovery
