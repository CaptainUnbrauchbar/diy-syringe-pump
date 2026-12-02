#pragma once
#include <stdint.h>
#include "Alarms.h"

class PowerManager;
class Pump;

// Alarms and notices around the power source (pcb/Plan_Carrier_v2.md 4), no UI code:
//   - an infusion (running or paused) on the battery: "Akku schwach" (level Low, medium alarm, once),
//     "Akku fast leer" (Critical, high), "Akku leer" (Empty, high: the infusion is paused);
//   - mains back clears them;
//   - the adapter pulled during an infusion: takeMainsLost() once (the App shows "Akkubetrieb");
//   - switchOffDue(): the battery is empty and the pump should switch itself off in order, after
//     SWITCH_OFF_IDLE_MS without an infusion, after SWITCH_OFF_INFUSION_MS (or below 9.6 V) with one,
//     so the "Akku leer" alarm is heard first;
//   - a problem of the supply that is certain and needs someone to act (wrong adapter E36, no battery
//     E40; a battery that is not charged is no problem here, a diagnosis only: PowerManager): during an
//     infusion an alarm (medium, one long tone, cleared when the problem is gone; "no battery" not when
//     the infusion was started without one, that was confirmed at the start), otherwise a silent
//     notice for the App (takeNotice), again every NOTICE_REPEAT_MS while it lasts. A problem counts
//     after PROBLEM_CONFIRM_MS (the wrong adapter after ADAPTER_CONFIRM_MS): the charge status needs a
//     few seconds after a change (STAT still blinking after the right adapter was plugged).
enum class PowerNotice : uint8_t { None, WrongAdapter, NoBattery };

class PowerAlarms {
public:
  static constexpr uint32_t SWITCH_OFF_IDLE_MS = 10000;
  static constexpr uint32_t SWITCH_OFF_INFUSION_MS = 15UL * 60 * 1000;
  static constexpr float FLOOR_V = 9.6f;  // 3.2 V per cell: off at once
  static constexpr uint32_t NOTICE_REPEAT_MS = 5UL * 60 * 1000;
  static constexpr uint32_t PROBLEM_CONFIRM_MS = 10000;
  static constexpr uint32_t ADAPTER_CONFIRM_MS = 1000;

  void update(const PowerManager& pm, Pump& pump, Alarms& alarms, uint32_t now);
  bool switchOffDue() const { return switchOff_; }
  bool takeMainsLost();
  PowerNotice takeNotice();
  static PowerNotice problem(const PowerManager& pm);

private:
  void updateProblem(const PowerManager& pm, bool infusing, Alarms& alarms, uint32_t now);

  bool lastMains_ = true;
  bool init_ = false;
  bool lowRaised_ = false, criticalRaised_ = false, emptyRaised_ = false;
  bool mainsLost_ = false;
  bool switchOff_ = false;
  uint32_t emptySince_ = 0;
  PowerNotice problem_ = PowerNotice::None;   // confirmed
  PowerNotice candidate_ = PowerNotice::None;
  uint32_t candidateSince_ = 0;
  PowerNotice notice_ = PowerNotice::None;
  uint32_t noticeAt_ = 0;
  AlarmId problemAlarm_ = AlarmId::None;  // raised (or accepted at the start) for this infusion
  bool wasInfusing_ = false;
};
