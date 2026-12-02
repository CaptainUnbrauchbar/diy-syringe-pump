#pragma once
#include <stdint.h>

class AlarmLatch;
class ExtWatchdog;
class Indicators;
class Motor;
class PortExpander;
class PowerManager;
class PowerSwitch;
class Pump;
class Settings;
class Storage;

// Operating mode of the pump around the power switch (pcb/Plan_Carrier_v2.md 3.7 and 4), no UI code:
//   ChargeOnly    the charge display for cfg::CHARGE_SHOW_MS: after switching off with the adapter plugged
//                 (in the same run, the pump stopped and saved), or after a cold start with the adapter
//                 when JP_AUTOON is fitted (nothing started). Then, while the charger charges, the display
//                 goes dark (chargeDark()) and the charge is counted (2026-10-31); off (KILL) when the
//                 charger is full (OffReason::ChargeDone), does not charge for CHARGE_IDLE_OFF_MS or after
//                 CHARGE_MAX_MS (ChargeTimeout). Nothing moves, no alarm tones. The power key starts the pump (decided by the user 2026-10-23; after a switch-off
//                 by a fresh boot), every other key shows the display CHARGE_SHOW_MS again, the adapter
//                 pulled (CHARGE_UNPLUG_MS) switches off at once. Decided by the user 2026-10-28: off with
//                 the adapter is really off, no reboot; the BQ24133 charges on without the system.
//   Normal        the pump. The power key: off at once without an infusion, otherwise the App asks first.
//   ShuttingDown  in order: motion stopped (an infusion paused), journal marked "switched off in order",
//                 settings, battery and counters saved, the power-fail alarm disarmed (not with an empty
//                 battery: its tone is the last one then); by the power key from Normal without a syringe
//                 (or "OK Ausschalten" on the empty-syringe screen after the removal, OffReason::AfterUnload,
//                 decided by the user 2026-10-31) the head first drives to the left end switch, backs off until it is free (PARK_CLEAR_MM)
//                 and the arms close there (park position,
//                 setting parkOff, decided by the user 2026-10-29; the power key again skips it and leaves
//                 the arms as they are); then, by the power key (or AfterUnload) with the adapter
//                 plugged, the charge display; else the external watchdog off and KILL. With the adapter
//                 the LTC2955 stays off (it switches on again only on a new rising edge at ON or the key).
//   OffUsb        KILL ran, but the Pico still runs from USB: KILL released, a key (or with JP_AUTOON the
//                 adapter) restarts.
//   SafeMode      the pump restarted RESET_LOOP_COUNT times in a row shortly after its start: no watchdog,
//                 nothing moves, only the service menu works.
enum class AppMode : uint8_t { Normal, ChargeOnly, ShuttingDown, OffUsb, SafeMode };
// Logged with Event::PowerOff (4 = firmware update, 9 = key held for the hard off, both from elsewhere).
// AfterUnload: "OK Ausschalten" on the empty-syringe screen, the syringe taken out (Pump::takeOffRequest()).
// ChargeDone: the charger reported full while the pump counted in the dark charge display.
enum class OffReason : uint8_t { None, PowerKey = 1, BatteryEmpty = 2, ChargeUnplugged = 3, ChargeTimeout = 5,
                                 AfterUnload = 6, ChargeDone = 7 };

class PowerFlow {
public:
  static constexpr uint32_t CHARGE_UNPLUG_MS = 1500;
  static constexpr uint32_t HARD_OFF_NOTE_MS = 1500;   // key held this long: journal saved (hard off at 5.3 s)
  static constexpr uint32_t LATCH_WAIT_MS = 500;        // waiting for ALM_STATE before KILL
  static constexpr uint8_t RESET_LOOP_COUNT = 3;
  static constexpr uint32_t RESET_LOOP_UPTIME_MS = 60000;

  struct Deps {
    Pump& pump;
    Motor& motor;
    Settings& settings;
    PowerManager& power;
    PortExpander& expander;
    PowerSwitch& powerSwitch;
    ExtWatchdog& watchdog;
    AlarmLatch& latch;
    Storage& storage;
    Indicators& indicators;
  };

  explicit PowerFlow(const Deps& d) : d_(d) {}
  void begin(AppMode initial);
  AppMode mode() const { return mode_; }

  // The power key was pressed (not in ChargeOnly: there the App switches the pump on). True = the App
  // must ask first (an infusion runs or is paused); then it calls requestOff(OffReason::PowerKey) on
  // "yes". Otherwise the pump switches off by itself.
  bool powerKey();
  void requestOff(OffReason why);
  // The power key in the charge display. True = the App starts the pump now (Pump::startUp(), nothing
  // ran yet). After a switch-off in this run (journal closed, alarm disarmed) the Pico reboots instead,
  // a start like from off (the key still held then counts only after a release, PortExpander).
  bool leaveCharge();
  void chargeKey();            // any other key in the charge display: shown CHARGE_SHOW_MS again
  bool chargeAfterOff() const { return mode_ == AppMode::ChargeOnly && chargeAfterOff_; }
  // The charge display is dark while the pump only counts the charge (a key shows it again).
  bool chargeDark() const { return mode_ == AppMode::ChargeOnly && chargeDark_; }
  bool parking() const { return parking_; }  // the head drives to the park position before the off
  void update(uint32_t now);   // every loop pass
  // The power-fail alarm may be armed (not while switching off in order).
  bool latchAllowed() const { return mode_ == AppMode::Normal || (mode_ == AppMode::ShuttingDown && keepLatch_); }
  OffReason offReason() const { return reason_; }
  // Boot: count watchdog restarts in a row; true = safe mode.
  static bool resetLoop(Storage& storage, bool watchdogReset);
  void clearResetLoop();       // after RESET_LOOP_UPTIME_MS of normal running

private:
  Deps d_;
  AppMode mode_ = AppMode::Normal;
  OffReason reason_ = OffReason::None;
  uint8_t step_ = 0;
  uint32_t stepMs_ = 0;
  uint32_t unplugSince_ = 0;
  uint32_t chargeShownMs_ = 0;  // start of the CHARGE_SHOW_MS, restarted by a key
  uint32_t chargeStartMs_ = 0;  // ChargeOnly entered (CHARGE_MAX_MS)
  uint32_t notChargingSince_ = 0;
  bool chargeDark_ = false;
  void chargeUpdate(uint32_t now);  // ChargeOnly: dark display, counting, off when done
  bool chargeAfterOff_ = false; // ChargeOnly entered by switching off in this run
  uint32_t keyDownSince_ = 0;
  bool keyNoted_ = false;
  bool keepLatch_ = false;
  // Switched off by the user (the power key, AfterUnload): park, shutdown tune, charge display with the adapter.
  static bool byUser(OffReason r) { return r == OffReason::PowerKey || r == OffReason::AfterUnload; }
  bool parkWanted_ = false;     // switched off by the user from Normal with "Parken beim Ausschalten" on
  bool parking_ = false;
  bool skipPark_ = false;       // the power key during the park: off where the head is, arms as they are
  bool loopCleared_ = false;
  uint32_t beginMs_ = 0;
};
