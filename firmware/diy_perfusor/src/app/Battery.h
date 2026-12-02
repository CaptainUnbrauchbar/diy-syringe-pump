#pragma once
#include <stdint.h>

// State of charge of the LiPo 3S pack (Gens ace 1100 mAh, Plan 3.1 and 3.8), pure arithmetic:
//   - start value from the open-circuit voltage: the pack voltage corrected by I * R_int, then the
//     table of a LiPo cell (the charger also charges while the pump is off, so every boot estimates
//     again; PowerManager takes it only when it raises the saved state);
//   - charge counting with the INA226 current between the anchors;
//   - anchors: "full" (the charger finished, 100 %) and "empty" (the cut-off voltage, 0 %);
//   - usable capacity learnt from a discharge between the anchors (or down to a boot estimate below
//     50 %), limited to 60 ... 110 % of the nominal capacity and smoothed; and from a whole charge from
//     "empty" to "full" (2026-11-15: the first board took 1184 mAh while the capacity stood at 951 mAh);
//   - the current of a running infusion learnt as well (runtime forecast before a start).
// The values in BatteryNv are kept in the FRAM.
struct BatteryNv {
  float capacityMah = 1000.0f;   // usable capacity (start: 1100 mAh nominal minus a margin)
  float socPct = -1.0f;          // at the last save, -1 = unknown
  float runA = 0.25f;            // learnt current while an infusion runs (on the battery)
  float cycles = 0.0f;           // full cycles (discharged mAh / capacity)
  float sinceFullMah = 0.0f;     // net discharge since the last "full" anchor
  uint8_t fullSeen = 0;          // sinceFullMah counts from a real "full"
  // In the former padding of the record: its size stays 24 bytes, the copy in the FRAM stays valid.
  uint8_t emptySeen = 0;         // Battery::EMPTY_SEEN while sinceEmptyMah counts from a real "empty"
  uint16_t sinceEmptyMah = 0;    // net charge since the last "empty" anchor, whole mAh
};
static_assert(sizeof(BatteryNv) == 24, "the battery record in the FRAM keeps its size");

class Battery {
public:
  static constexpr float NOMINAL_MAH = 1100.0f;
  static constexpr float USABLE = 0.91f;      // usable share of the nominal capacity at the start (margin)
  static constexpr float R_INT_OHM = 0.15f;   // pack internal resistance (estimate, measured later)
  static constexpr uint8_t CELLS = 3;
  static constexpr uint8_t EMPTY_SEEN = 0xA5;  // BatteryNv::emptySeen (any other value, also old padding: no)
  static constexpr float CHARGE_EFF = 0.97f;   // usable share of the charge put in from "empty" to "full"

  static float socFromCellV(float v);          // open-circuit voltage per cell -> %
  // The pack voltage under a current (+ = discharge) -> % (its open-circuit voltage: + I * R_int).
  static float socFromPack(float packV, float currentA) { return socFromCellV((packV + currentA * R_INT_OHM) / CELLS); }
  static float cellVFromSoc(float soc);        // % -> open-circuit voltage per cell

  void begin(const BatteryNv& nv);
  // packV: voltage at the pack (INA226 VBUS or VBAT_SENSE), currentA: + = discharge. learn = a boot
  // estimate after a known "full": the capacity is learnt from it when the state is below 50 %.
  void estimateFromVoltage(float packV, float currentA, bool learn);
  void integrate(float currentA, uint32_t dtMs);  // charge counting
  void setFull();
  void setEmpty();
  // The state is not above socPct (PowerManager: the voltage while charging at the full current bounds
  // it). Lowered: the discharge counted since "full" is not trusted any more.
  void limitTo(float socPct);
  // The charge counted since "empty" is not complete (charged while off, another battery).
  void dropEmptyAnchor();
  float sinceEmptyMah() const { return sinceEmpty_; }
  void learnRunCurrent(float currentA, uint32_t dtMs);  // while an infusion runs on the battery

  bool known() const { return mah_ >= 0.0f; }
  float socPct() const;          // 0 ... 100, -1 = unknown
  float remainingMah() const;    // down to 0 %
  float capacityMah() const { return nv_.capacityMah; }
  float runA() const { return nv_.runA; }
  float cycles() const { return nv_.cycles; }
  // Service: another pack (nominal capacity changed): the capacity starts again from the nominal
  // value minus the margin, cycles and the "full" anchor are cleared.
  void newPack(float capacityMah);
  const BatteryNv& nv();         // current values for the FRAM

private:
  void learnCapacity(float mah, float weight);

  BatteryNv nv_;
  float mah_ = -1.0f;  // charge above 0 %, -1 = unknown
  float sinceEmpty_ = 0.0f;  // net charge since "empty" (BatteryNv keeps whole mAh)
};
