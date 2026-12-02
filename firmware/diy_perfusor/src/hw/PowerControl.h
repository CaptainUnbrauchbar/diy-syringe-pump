#pragma once
#include <Arduino.h>
#include "../Pins.h"
#include "PortExpander.h"

// Power hardware of the carrier v2 around the port expander: the LTC2955 on/off controller, the
// external watchdog STWD100, the power-fail alarm latch and the charge status of the BQ24133.

// LTC2955-2 (Plan 3.7). The power key reaches the firmware as ~INT on the expander
// (PortExpander::takePowerKeyPress()); KILL on GP12 switches the system off. The LTC2955 ignores KILL
// for 304-720 ms after turning on, so off() holds it low KILL_HOLD_MS. If the Pico still runs after that
// (it is powered over USB), KILL is released again: held low it would cut every next turn-on after
// 512 ms (review 13.10. section 5).
class PowerSwitch {
public:
  void begin();         // KILL output high at once (the RP2350 pads have a pull-down after a reset)
  void update();
  void off();
  bool offRequested() const { return offAt_ != 0; }
  bool stillAlive() const { return released_; }  // off() ran its course and the Pico still runs (USB)

private:
  uint32_t offAt_ = 0;
  bool released_ = false;
};

// External watchdog STWD100 (Plan 3.9): every edge on WDI (GP20) restarts its 1.6 s (1.12 s at least).
// It runs while WDT_EN (expander P12) is low; the pull-up keeps it off after power-on. After a watchdog
// reset the expander keeps WDT_EN low, so the boot kicks it from the first instruction on.
class ExtWatchdog {
public:
  void begin();         // GP20 output, first edge
  void kick();          // one edge
  void enable(PortExpander& xp);
  void disable(PortExpander& xp);
  bool enabled(const PortExpander& xp) const { return !xp.output(pins::xp::WDT_EN); }
  uint32_t kicks() const { return kicks_; }

private:
  bool level_ = false;
  uint32_t kicks_ = 0;
};

// Power-fail alarm latch (Plan 3.10): ALM_SET pulse arms it, ALM_CLR held >= 10 ms disarms it,
// ALM_STATE low = armed. setWanted() says what it should be; the driver pulses and checks that
// ALM_STATE follows within ALM_VERIFY_MS, retrying once a second (the storage capacitors need about
// 2 s after power-on before the latch can hold). fault() = it does not follow.
class AlarmLatch {
public:
  void begin(PortExpander& xp);
  void update();
  void setWanted(bool armed);
  bool wanted() const { return want_; }
  bool armed() const;
  bool fault() const { return fault_; }
  uint32_t faults() const { return faults_; }

private:
  void pulse(uint8_t bit);

  PortExpander* xp_ = nullptr;
  bool want_ = false;
  uint8_t pulseBit_ = 0;      // 0 = no pulse running
  uint32_t pulseAt_ = 0;
  uint32_t checkAt_ = 0;      // millis() of the next check, 0 = none due
  uint32_t lastTry_ = 0;
  bool fault_ = false;
  uint32_t faults_ = 0;
};

// BQ24133 STAT on expander P10 (Plan 3.3): low = charging, high = done, sleeping or no adapter,
// blinking at 0.5 Hz (about 1 s low, 1 s high) = fault (temperature, timer, over-voltage, no battery).
enum class ChargeStat : uint8_t { Unknown, Charging, NotCharging, Fault };

class ChargeStatus {
public:
  void update(const PortExpander& xp);  // every loop pass
  ChargeStat state() const { return state_; }

private:
  bool level_ = true;
  bool init_ = false;
  uint32_t edgeAt_ = 0;
  uint8_t blinkPhases_ = 0;   // phases of about 1 s in a row
  ChargeStat state_ = ChargeStat::Unknown;
};
