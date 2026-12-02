#pragma once
#include <stdint.h>
#include "../hw/PowerControl.h"
#include "Battery.h"

class PowerMonitor;
class Ina226;

// What the power management reads each loop pass (from PowerMonitor, Ina226, ChargeStatus).
struct PowerInputs {
  bool mainsAdc = false;      // VIN_SENSE in the window of a good adapter (PowerMonitor::mains())
  bool adapterOver = false;   // an adapter with too high a voltage (PowerMonitor::overVoltage())
  float vinV = 0.0f;
  float vbatAdcV = 0.0f;      // VBAT_SENSE, before the fuse
  bool inaOnline = false;
  float inaCurrentA = 0.0f;   // + = discharge
  float inaBusV = 0.0f;       // VBAT_CHG, behind fuse and shunt
  uint32_t inaSamples = 0;    // counter of new INA226 values
  uint32_t inaSampleMs = 0;
  ChargeStat charge = ChargeStat::Unknown;
  bool infusing = false;      // an infusion runs or is paused (learning the infusion current)
};

PowerInputs readPowerInputs(const PowerMonitor& pm, const Ina226& ina, const ChargeStatus& cs, bool infusing);

// What the user screens show on mains, only what is certain (decided by the user 2026-10-28): charging
// (STAT low), full, no battery recognized (VBAT_SENSE below 5 V, or the charger looking for one:
// PowerManager.cpp ABSENT_*), else Idle ("Akku wird gerade nicht geladen"). Why it does not charge
// (charger fault, the BMS holding charging above 4.05 V per cell, Plan 3.2) is a diagnosis: faults(),
// service menu only. The charger and the BMS cannot tell the firmware more (one STAT pin, no BMS
// signal); the next board should (Plan, v3).
enum class ChargeUi : uint8_t { None, Charging, Full, Idle, NoBattery };
enum class BatteryLevel : uint8_t { Ok, Low, Critical, Empty };     // on the battery only

// Plausibility faults (pcb/Plan_Carrier_v2.md 4 and 5), shown in the service menu with their code and
// logged: reported after REPORT_MS (60 s) and kept until the restart (faults()); rawFaults() = now.
namespace pwrfault {
constexpr uint16_t INA_STALE = 1u << 0;        // E30 no INA226 values: the ADC is used instead
constexpr uint16_t MISMATCH = 1u << 1;         // E31 INA226 and ADC disagree
constexpr uint16_t FUSE = 1u << 2;             // E32 battery before the fuse, nothing behind it
constexpr uint16_t CHARGER = 1u << 3;          // E33 STAT blinks: charger fault or BMS hold (Plan 3.2)
constexpr uint16_t CHARGING_FALLS = 1u << 4;   // E34 "charging", but the voltage falls
constexpr uint16_t MAINS_NOT_SUPPLYING = 1u << 5;  // E35 adapter plugged, but the battery discharges
constexpr uint16_t NO_BATTERY = 1u << 6;       // E40 adapter plugged, no battery
constexpr uint16_t WRONG_ADAPTER = 1u << 7;    // E36 adapter voltage too high: the pump runs from the battery
constexpr uint16_t NOT_CHARGING = 1u << 8;     // E33 adapter plugged, battery not full, the charger stays off
constexpr uint8_t BITS = 9;
}  // namespace pwrfault

// Power management of the carrier v2 without hardware access (PC tests feed PowerInputs):
//   - mains / battery, drive supply;
//   - charge display on mains: charging, full (kept while >= 95 %, so a top-up of the charger does not
//     make the symbol flicker), fault;
//   - battery percentage for the display: whole percent, never rising on the battery and never
//     falling while charging, at most 99 % while charging; -1 = unknown;
//   - runtime from the remaining charge and the average current; levels Low (<= 30 min or 20 %),
//     Critical (<= 5 min, 7 % or < 10.3 V), Empty (< 9.9 V = 3.3 V per cell under load for 10 s);
//     on the battery a level only rises, mains resets it;
//   - plausibility faults (pwrfault), for the service only.
class PowerManager {
public:
  void begin(const PowerInputs& in, const BatteryNv& nv);
  void update(const PowerInputs& in, uint32_t now);

  bool mains() const { return mains_; }
  bool adapterWrong() const { return wrong_; }         // plugged, but over-voltage: cut off by the charger
  bool adapterPlugged() const { return mains_ || wrong_; }
  bool driveSupply() const;   // the motor driver and the servos have their supply
  bool batteryPresent() const { return present_; }
  bool onBattery() const { return !mains_ && present_; }
  ChargeUi charge() const;
  int8_t percent() const { return shown_; }
  float packV() const { return packV_; }
  float currentA() const { return currentA_; }
  uint32_t runtimeS() const;        // at the present average load (on the battery) or the infusion current
  uint32_t runtimeInfusionS() const;  // at the learnt infusion current
  bool lastsFor(uint32_t seconds) const;  // on mains always
  uint32_t secondsToFull() const;   // while charging, 0 = unknown
  BatteryLevel level() const { return level_; }
  bool low() const { return onBattery() && level_ != BatteryLevel::Ok; }
  uint16_t faults() const { return faults_; }     // reported: lasted REPORT_MS, kept until the restart
  uint16_t rawFaults() const { return raw_; }     // detected right now
  Battery& battery() { return battery_; }

  // Estimates and anchors of the battery for the diagnostic log (app/DiagLog, Ev::Battery).
  struct BatteryNote {
    uint8_t kind;  // 1 boot estimate, 2 rough estimate (no INA226), 3 full, 4 empty, 5 boot estimate below
                   // the saved state: kept (socAfter = the estimate), 6 lowered to the limit of the charging
                   // voltage, 7 boot estimate not taken: the voltage may be the charger's (socAfter = it)
    float socBefore, socAfter, packV, currentA, capBefore, capAfter;
  };
  using BatteryNoteHook = void (*)(const BatteryNote&);
  void setNoteHook(BatteryNoteHook h) { noteHook_ = h; }
  const Battery& battery() const { return battery_; }

private:
  void count(const PowerInputs& in, uint32_t now);
  void updateShown(uint32_t now);
  void updateLevel(uint32_t now);
  void updateFaults(const PowerInputs& in, uint32_t now);

  Battery battery_;
  bool mains_ = false;
  bool wrong_ = false;
  bool present_ = false;
  bool inaOk_ = false;
  float packV_ = 0.0f;
  float vbatAdcV_ = 0.0f;
  float currentA_ = 0.0f;
  float avgA_ = 0.25f;          // smoothed discharge current on the battery
  ChargeStat charge_ = ChargeStat::Unknown;
  ChargeStat lastCharge_ = ChargeStat::Unknown;
  bool full_ = false;
  int8_t shown_ = -1;
  BatteryLevel level_ = BatteryLevel::Ok;
  static constexpr uint8_t FAULT_BITS = pwrfault::BITS;
  uint16_t faults_ = 0;
  uint16_t raw_ = 0;
  uint32_t rawSince_[FAULT_BITS] = {};
  uint32_t lastMs_ = 0;
  uint32_t lastSamples_ = 0;
  uint32_t lastSampleMs_ = 0;
  uint32_t lastInaMs_ = 0;
  uint32_t beginMs_ = 0;
  bool bootEstimated_ = false;  // the boot estimate from the voltage (first INA226 value, or 1 s of ADC)
  bool roughNoted_ = false;     // the first rough estimate without the INA226 went to the log
  BatteryNoteHook noteHook_ = nullptr;
  void note(uint8_t kind, float socBefore, float socAfter, float capBefore);
  bool foundAgain_ = false;     // the next estimate may also lower the state (a battery found again)
  bool untrustedNoted_ = false; // note 7 went to the log
  uint32_t ccSince_ = 0;        // charging at the full current since (the limit of the charging voltage)
  uint32_t emptySince_ = 0;
  uint32_t criticalVSince_ = 0;
  uint32_t mismatchSince_ = 0, fuseSince_ = 0, mainsDischargeSince_ = 0, idleSince_ = 0;
  uint32_t chgRefMs_ = 0;
  uint32_t absentSince_ = 0;   // the charger looks for a battery (no battery recognized after ABSENT_MS)
  uint32_t estimateAfterMs_ = 0;  // a battery found again: the estimate not before this
  float chgRefV_ = 0.0f;
};
