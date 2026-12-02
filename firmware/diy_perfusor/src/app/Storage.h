#pragma once
#include <stdint.h>
#include "Battery.h"
#include "Journal.h"
#include "NvStore.h"

class Fram;

// Counters kept in the FRAM (service: Protokoll and Zähler).
struct Counters {
  uint32_t boots = 0;
  uint32_t warmBoots = 0;        // Pico restarted without a power cycle (watchdog, RUN, software)
  uint32_t watchdogResets = 0;   // external (RUN) or internal watchdog
  uint32_t brownouts = 0;
  uint32_t orderlyOffs = 0;
  uint32_t infusionsStarted = 0;
  uint32_t infusionsCompleted = 0;
  uint32_t recoveries = 0;       // infusions taken over after a restart
  uint8_t resetsInRow = 0;       // watchdog resets in a row, each within RESET_LOOP_UPTIME_MS (safe mode)
  uint8_t reserved[3] = {0, 0, 0};
};

// Entries of the event ring (service: Protokoll).
enum class Event : uint16_t {
  Boot = 1,           // arg: reset reason (RP2040::resetReason_t)
  AlarmRaised,        // arg: AlarmId
  AlarmAcknowledged,  // arg: AlarmId
  MainsLost,
  MainsBack,
  PowerOff,           // arg: 1 power key, 2 battery empty, 3 adapter pulled in the charge display, 4 firmware update,
                      // 5 charge display ended (not charging), 6 after the unloading, 7 charging done, 9 key held
  Recovered,          // arg: delivered ml x 100, the infusion can be continued
  RecoveryRefused,    // arg: reason bits (see Recovery)
  InfusionStart,
  InfusionEnd,
  PowerFault,         // arg: pwrfault bits
  I2cFault,           // arg: device address
  SafeMode,
};

struct EventEntry {
  uint32_t seq = 0;
  uint16_t boot = 0;
  uint16_t code = 0;
  uint32_t uptimeS = 0;
  int32_t arg = 0;
};

// Everything the pump keeps in the FRAM besides the settings: battery state, counters, the infusion
// journal and the event ring. Without a FRAM every call does nothing (and load calls return false).
class Storage {
public:
  void begin(Fram& fram);        // loads counters and journal, finds the newest event
  bool present() const;

  bool loadBattery(BatteryNv& nv);
  void saveBattery(const BatteryNv& nv);

  Counters& counters() { return counters_; }
  void saveCounters();
  // All counters back to 0 (service: Zähler, serial "zaehler loeschen"; 2026-10-31). The boot number of
  // the event ring and the diagnostic log starts at 1 again with the next start.
  void resetCounters();

  // Journal as found at boot (before anything was written in this run).
  bool bootJournal(JournalState& s, JournalProgress& p) const;
  // Every loop pass: the state record when it changed, the progress every 250 ms while it changes.
  void updateJournal(const JournalState& s, const JournalProgress& p, uint32_t now);
  void writeJournalNow(const JournalState& s, const JournalProgress& p);  // e.g. on a power key press
  void markCleanOff(JournalState s, const JournalProgress& p);            // orderly switch-off

  void log(Event e, int32_t arg = 0);
  // Every log() also goes here (the diagnostic log in the flash, app/DiagLog), with or without a FRAM.
  using LogHook = void (*)(Event e, int32_t arg);
  void setLogHook(LogHook h) { hook_ = h; }
  uint16_t eventCount() const { return count_; }
  bool event(uint16_t newest, EventEntry& out);  // 0 = newest
  uint16_t bootNumber() const { return static_cast<uint16_t>(counters_.boots); }

private:
  Fram* fram_ = nullptr;
  nv::Record battery_{nv::BATTERY, nv::BATTERY_SLOT, nv::Type::Battery, 1};
  nv::Record counterRec_{nv::COUNTERS, nv::COUNTERS_SLOT, nv::Type::Counters, 1};
  nv::Record journal_{nv::JOURNAL, nv::JOURNAL_SLOT, nv::Type::Journal, 1};
  nv::Record progress_{nv::PROGRESS, nv::PROGRESS_SLOT, nv::Type::Progress, 1};
  Counters counters_;
  LogHook hook_ = nullptr;
  bool haveJournal_ = false;
  JournalState bootState_;
  JournalProgress bootProgress_;
  JournalState lastState_;
  JournalProgress lastProgress_;
  bool written_ = false;
  bool frozen_ = false;          // switched off in order: the journal stays as marked
  uint32_t lastProgressMs_ = 0;
  uint32_t nextSeq_ = 1;
  uint16_t head_ = 0;            // next slot of the ring
  uint16_t count_ = 0;
};
