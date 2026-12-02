#pragma once
#include <Arduino.h>

// Analog supply sensing of the carrier v2 (Plan 3.8): VIN_SENSE (GP27, adapter input before the power
// path) and VBAT_SENSE (GP26, battery before the fuse), both 1 M / 220 k. The pins are only ever read
// with analogRead(), whose first call switches their digital input buffer off; a pinMode() on them would
// switch it on again (RP2350 erratum E9). Smoothing by elapsed time (about 90 ms), loop-rate independent.
// Until that first call the pad pull-down drains the 100 nF at the pin (cfg::SENSE_SETTLE_MS): prepare()
// as early as possible in the boot, begin() waits for the rest of the settling before its first sample.
class PowerMonitor {
public:
  void prepare();  // first analogRead() of both pins: pull-down and input buffer off
  void begin();    // prepare() if not done, wait until settled, first sample
  void update();  // call every loop
  float vinV() const { return vin_; }
  float vbatV() const { return vbat_; }
  // Adapter plugged (VIN_PRESENT_V / VIN_GONE_V), whatever its voltage; over-voltage = above VIN_MAX_V
  // (the charger cuts it off); mains = plugged and not over-voltage: the adapter feeds the pump.
  bool plugged() const { return plugged_; }
  bool overVoltage() const { return over_; }
  bool mains() const { return plugged_ && !over_; }
  // The motor driver (VSYS_SW) and the servos (+5 V) have their supply: the adapter or the battery
  // feeds the power path. Without both the board can only run from USB.
  bool driveSupply() const;
  bool low() const;  // on the battery and below VBAT_LOW_V
  // Corrections from the service calibration (settings vinAdcGain, vbatAdcGain), 1.0 = nominal.
  void setGains(float vin, float vbat) {
    vinGain_ = vin;
    vbatGain_ = vbat;
  }

private:
  float vinGain_ = 1.0f, vbatGain_ = 1.0f;
  float vin_ = 0.0f;
  float vbat_ = 0.0f;
  bool plugged_ = false;
  bool over_ = false;
  bool first_ = true;
  uint32_t last_ = 0;
  bool prepared_ = false;
  uint32_t preparedMs_ = 0;
};
