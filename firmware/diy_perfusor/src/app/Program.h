#pragma once
#include <stdint.h>

// Infusion program: volume, time and rate. Pure math, no hardware.
//
// The volume is always entered by the user (0 = whole syringe). Editing the rate recalculates the
// time, editing the time recalculates the rate; editing the volume keeps the one of rate/time that
// was edited last and recalculates the other. A calculated rate that leaves its range is clamped
// and the time follows. Every setter returns true when a value had to be clamped (UI: toast).
//
// contentMl < 0 means the syringe content is unknown (empty position not calibrated).
class Program {
public:
  // Rate range (max = min(RATE_MAX_ML_H, mechanical limit)) and the syringe capacity.
  void setLimits(float maxRateMlH, float capacityMl);
  // Defaults from the settings, rate counts as edited last. isSet() becomes false.
  void reset(float volumeMl, float rateMlH, float contentMl);

  bool setVolume(float ml, float contentMl);  // 0 = whole syringe (refused while the content is unknown)
  bool setTime(uint32_t seconds, float contentMl);
  bool setRate(float mlH, float contentMl);
  // The content changed (prime, relief): recalculate a "whole syringe" program without counting as
  // an edit. True = something was clamped.
  bool refresh(float contentMl) { return recalc(contentMl); }

  float volumeMl() const { return volumeMl_; }        // 0 = whole syringe
  bool wholeSyringe() const { return volumeMl_ <= 0.0f; }
  uint32_t timeS() const;                              // rounded to whole seconds
  float rateMlH() const { return rateMlH_; }
  bool rateCalculated() const { return !rateEditedLast_; }
  bool timeCalculated() const { return rateEditedLast_; }
  bool rateEditedLast() const { return rateEditedLast_; }

  // A program counts as set once the user changed or confirmed it (setters and markSet()).
  // "No program yet" until then; the pump clears it when an infusion ends.
  bool isSet() const { return set_; }
  // From the journal after a restart: the values as they were, nothing recalculated.
  void restore(float volumeMl, float timeS, float rateMlH, bool rateEditedLast, bool set);
  float timeSeconds() const { return timeS_; }
  void markSet() { set_ = true; }
  void clearSet() { set_ = false; }

  float effectiveVolume(float contentMl) const;  // whole syringe -> content (0 if unknown)
  float maxVolume(float contentMl) const;        // content if known, else the capacity
  bool valid(float contentMl) const;             // volume > 0 and rate in range

  float rateMin() const;
  float rateMax() const { return rateMax_; }
  static uint32_t timeMinS();
  static uint32_t timeMaxS();

private:
  bool recalc(float contentMl);

  float volumeMl_ = 20.0f;
  float timeS_ = 3600.0f;
  float rateMlH_ = 20.0f;
  bool rateEditedLast_ = true;
  bool set_ = false;
  float rateMax_ = 999.9f;
  float capacityMl_ = 50.0f;
};
