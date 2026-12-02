#pragma once
#include <stddef.h>
#include <stdint.h>

#include "../hw/Indicators.h"

enum class AlarmId : uint8_t { None, Occlusion, SyringeEmpty, SyringeOut, SensorFault, DriveFault,
                               PositionLost, WrongDirection, PowerLost, Restarted, NearEnd, PausedTooLong,
                               Complete, BatteryLow, BatteryCritical, BatteryEmpty, RestartResume, RestartLost,
                               PowerFailure, WrongAdapter, ChargerFault, NoBattery, DriverWarm, Count };
// ChargerFault is no longer raised (2026-10-28: a battery that is not charged is a diagnosis for the
// service, PowerManager::faults()); it stays for the numbering of logged alarms.
enum class AlarmLevel : uint8_t { Info, Medium, High };

// Display texts (German, UTF-8, see DESIGN 1.5 and 3.6). message may contain one "%s" placeholder
// for the value of the alarm (see Alarms::formatMessage).
struct AlarmText {
  const char* title;
  const char* message;  // what happened
  const char* action;   // what to do, may be ""
};

// Active alarms. The pump raises them and has already gone to its safe state; the UI shows the
// current one and acknowledges it. No UI code here.
class Alarms {
public:
  // Active and unacknowledged. Raising an alarm that is still pending keeps its place in the order
  // and only updates its value (NearEnd, BatteryLow: minutes left, Complete: delivered mL).
  void raise(AlarmId id, float value = 0.0f);
  void clear(AlarmId id);     // condition gone (e.g. NearEnd after a rate change)
  void acknowledge();         // the current one: tone off, removed
  void clearAll();

  bool pending() const;       // something unacknowledged -> show the alarm screen
  bool active(AlarmId id) const;
  AlarmId current() const;    // highest level, then oldest
  AlarmLevel currentLevel() const;  // level of current(), Info if none
  uint8_t count() const;
  float value(AlarmId id) const;

  static AlarmLevel level(AlarmId id);
  static AlarmTone tone(AlarmId id);  // by the level, some alarms with a tone played once
  static AlarmText text(AlarmId id);
  // Title for the status bar (shorter where the full title does not fit next to the power badge).
  static const char* barTitle(AlarmId id);
  static const char* name(AlarmId id);  // short ASCII id for logs
  // Message with its placeholder filled in. valueText = the value formatted by the screen with
  // ui/Format (NearEnd: a duration such as "3 min", Complete: a volume such as "20,0 ml"). Without
  // it the value is formatted here with a decimal comma: "Noch etwa 3 min.", "20,0 ml abgegeben."
  size_t formatMessage(AlarmId id, char* buf, size_t size, const char* valueText = nullptr) const;

  void update(Indicators& ind);  // alarm tone of the current alarm (Off when none is pending)
  // Audio pause (IEC 60601-1-8, S7): silences repeating alarm tones for AUDIO_PAUSE_MS while keeping the
  // alarm visible; any newly raised alarm cancels the pause immediately.
  static constexpr uint32_t AUDIO_PAUSE_MS = 120000;
  void pauseAudio(uint32_t now);
  void cancelAudioPause();
  bool audioPaused(uint32_t now) const;
  uint32_t audioPauseLeftS(uint32_t now) const;
  // "Voralarm mit Ton" (setting nearEndSilent): off = NearEnd is shown without a tone.
  void setNearEndTone(bool on) { nearEndTone_ = on; }
  bool nearEndTone() const { return nearEndTone_; }

private:
  static constexpr uint8_t N = static_cast<uint8_t>(AlarmId::Count);
  bool active_[N] = {};
  uint32_t seq_[N] = {};
  float value_[N] = {};
  uint32_t nextSeq_ = 1;
  AlarmId toneId_ = AlarmId::None;  // alarm whose tone plays
  bool nearEndTone_ = true;
  bool audioPaused_ = false;
  uint32_t audioPausedUntil_ = 0;
  AlarmId audioPausedId_ = AlarmId::None;
};
