#pragma once
#include <Arduino.h>
#include "I2cBus.h"

// TCA9555 port expander of the carrier v2 (0x20, Plan 3.12): the 2 x 3 key matrix on port 0 and the
// status and control lines on port 1 (pins::xp). Its ~INT is not connected: the inputs are polled
// every EXP_POLL_MS from the loop, and in between from the display (pollSoon(), between the bands of
// a frame), so a short ~INT pulse of the LTC2955 (19 ms at least) is always seen twice.
//
// Start (begin): the configuration is read first. All inputs (0xFFFF) = power-on state (cold). Anything
// else = the Pico restarted and the expander kept its state (warm): WDT_EN is taken over, so a running
// external watchdog stays on; the alarm pulses end. Then the output registers are written, then the
// configuration (Plan 3.10: the output register still holds 1 after power-on, ALM_SET would go high).
//
// Keys: at rest all three columns drive low (same level, no short through two keys); when a row reads
// low, the columns are driven one at a time (the others high-Z, review 13.10. section 5) to find the key.
// More than two keys at once are ignored (no diodes: a third key can show a fourth one).
class PortExpander {
public:
  bool begin(I2cBus& bus);
  bool warmStart() const { return warm_; }
  bool watchdogWasOn() const { return warm_ && !(out1_ & bit1(WDT_EN_BIT)); }

  void update();     // every loop pass: polls when EXP_POLL_MS is due
  void pollSoon();   // between display bands: polls when EXP_POLL_MIN_MS has passed

  bool ok() const { return fails_ < cfgFailsOffline(); }
  uint16_t inputs() const { return inputs_; }  // levels P00..P17 of the last good poll
  bool input(uint8_t bit) const { return (inputs_ >> bit) & 1u; }
  uint8_t keyMask() const { return keyMask_; }  // bit i = Key i down (row-major, see Buttons)
  // ~INT of the LTC2955 low in PWR_INT_CONFIRM_POLLS polls in a row: true once per press. A press
  // already held at begin() (from before a reboot) counts only after a release.
  bool takePowerKeyPress();
  bool powerKeyDown() const { return pwrDown_; }

  void setOutput(uint8_t bit, bool high);  // port 1 outputs (pins::xp), written at once
  bool output(uint8_t bit) const { return (out1_ >> (bit - 8)) & 1u; }

  // Diagnostics (service): polls, longest gap between two polls since resetMaxGap(), I2C failures.
  uint32_t polls() const { return polls_; }
  uint32_t maxGapMs() const { return maxGap_; }
  void resetMaxGap() { maxGap_ = 0; }
  uint32_t reinits() const { return reinits_; }

private:
  static constexpr uint8_t WDT_EN_BIT = 10;
  static uint8_t bit1(uint8_t bit) { return static_cast<uint8_t>(1u << (bit - 8)); }
  static uint8_t cfgFailsOffline();
  bool setup();  // outputs, then configuration
  void poll(uint32_t now);
  bool scanKeys(uint8_t& mask);
  bool writeCfg0(uint8_t v);
  bool readIn0(uint8_t& v);
  void failed();

  I2cBus* bus_ = nullptr;
  bool warm_ = false;
  uint8_t out1_ = 0;
  bool out1Dirty_ = false;
  uint16_t inputs_ = 0xFFFF;
  uint8_t keyMask_ = 0;
  uint8_t fails_ = 0;
  uint32_t lastPoll_ = 0;
  uint32_t lastCheck_ = 0;
  uint32_t polls_ = 0;
  uint32_t maxGap_ = 0;
  uint32_t reinits_ = 0;
  uint8_t pwrLowPolls_ = 0;
  bool pwrDown_ = false;
  bool pwrPress_ = false;
};
