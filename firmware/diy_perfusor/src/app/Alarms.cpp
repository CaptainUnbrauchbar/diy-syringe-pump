#include "Alarms.h"
#include <stdio.h>
#include "../hw/Indicators.h"

namespace {
uint8_t idx(AlarmId id) { return static_cast<uint8_t>(id); }
bool valid(AlarmId id) { return id != AlarmId::None && idx(id) < idx(AlarmId::Count); }
}  // namespace

AlarmLevel Alarms::level(AlarmId id) {
  switch (id) {
    case AlarmId::NearEnd:
    case AlarmId::PausedTooLong:
    case AlarmId::BatteryLow:
    case AlarmId::WrongAdapter:
    case AlarmId::ChargerFault:
    case AlarmId::NoBattery:
    case AlarmId::DriverWarm: return AlarmLevel::Medium;
    case AlarmId::Complete:
    case AlarmId::None: return AlarmLevel::Info;
    default: return AlarmLevel::High;
  }
}

AlarmTone Alarms::tone(AlarmId id) {
  switch (id) {
    // One long tone: something to see, the infusion goes on (decided by the user 2026-10-22).
    case AlarmId::WrongAdapter:
    case AlarmId::ChargerFault:
    case AlarmId::NoBattery:
    case AlarmId::DriverWarm: return AlarmTone::LongOnce;
    // A restart found an infusion: two or three long tones, not an endless series.
    case AlarmId::RestartResume:
    case AlarmId::RestartLost:
    case AlarmId::PowerFailure: return AlarmTone::LongThree;
    default: break;
  }
  switch (level(id)) {
    case AlarmLevel::High: return AlarmTone::High;
    case AlarmLevel::Medium: return AlarmTone::Medium;
    default: return AlarmTone::Info;
  }
}

const char* Alarms::barTitle(AlarmId id) {
  switch (id) {
    case AlarmId::SyringeOut: return "Spritze prüfen";
    case AlarmId::SensorFault: return "Störung";
    case AlarmId::WrongDirection: return "Antriebsfehler";
    case AlarmId::PowerLost: return "Kein Strom";
    case AlarmId::NearEnd: return "Fast beendet";
    case AlarmId::PausedTooLong: return "Noch pausiert";
    case AlarmId::WrongAdapter: return "Netzteil falsch";
    case AlarmId::DriverWarm: return "Antrieb warm";
    default: return text(id).title;
  }
}

AlarmText Alarms::text(AlarmId id) {
  switch (id) {
    case AlarmId::Occlusion:
      return {"Druckalarm", "Die Leitung ist vermutlich verstopft.",
              "Schlauch prüfen, dann Start drücken."};
    case AlarmId::SyringeEmpty:
      return {"Spritze leer", "Die Spritze ist leer.", "Bitte entnehmen und eine neue einlegen."};
    case AlarmId::SyringeOut:
      return {"Spritze nicht in der Halterung", "Der Rand der Spritze sitzt nicht mehr im Schlitz.",
              "Wieder einsetzen, dann Start drücken."};
    case AlarmId::SensorFault:
      return {"Druckmessung gestört", "Die Pumpe kann den Druck nicht messen.", "Bitte Service informieren (E10)."};
    case AlarmId::DriveFault:
      return {"Antriebsfehler", "Der Antrieb hat unerwartet angehalten.", "Spritze prüfen, dann Start drücken."};
    case AlarmId::PositionLost:
      return {"Antrieb gestört", "Der Antrieb ist ausgefallen. Die abgegebene Menge ist unsicher.",
              "Leitung abklemmen, Spritze neu einlegen (E21)."};
    case AlarmId::WrongDirection:
      return {"Falsche Richtung", "Der Antrieb fuhr in die falsche Richtung.",
              "Spritze entnehmen und Service informieren (E22)."};
    case AlarmId::PowerLost:
      return {"Keine Stromversorgung", "Der Antrieb hat keinen Strom.", "Bitte das Netzteil anschließen, dann Start drücken."};
    case AlarmId::Restarted:
      return {"Neustart", "Die Pumpe wurde unerwartet neu gestartet. Eine laufende Infusion wurde beendet.",
              "Spritze und Infusion prüfen."};
    case AlarmId::NearEnd:
      return {"Infusion fast beendet", "Noch etwa %s.", ""};
    case AlarmId::PausedTooLong:
      return {"Pumpe pausiert", "Die Infusion ist seit 2 min pausiert.", "Zum Fortsetzen Start drücken."};
    case AlarmId::Complete:
      return {"Infusion beendet", "%s abgegeben.", ""};
    case AlarmId::BatteryLow:
      return {"Akku schwach", "Der Akku reicht noch etwa %s.", "Bitte das Netzteil anschließen."};
    case AlarmId::BatteryCritical:
      return {"Akku fast leer", "Die Infusion stoppt in wenigen Minuten.", "Jetzt das Netzteil anschließen."};
    case AlarmId::BatteryEmpty:
      return {"Akku leer", "Die Infusion ist angehalten.", "Netzteil anschließen, dann Start drücken."};
    case AlarmId::RestartResume:
      return {"Neustart", "Die Pumpe wurde während der Infusion neu gestartet. Bisher %s abgegeben.",
              "Mit Start fortsetzen oder die Infusion beenden."};
    case AlarmId::RestartLost:
      return {"Neustart", "Neustart während der Infusion. Die abgegebene Menge ist unsicher.",
              "Leitung abklemmen, Spritze neu einlegen."};
    case AlarmId::PowerFailure:
      return {"Stromausfall", "Stromausfall während der Infusion. Bisher etwa %s abgegeben.",
              "Leitung abklemmen, Spritze neu einlegen."};
    case AlarmId::WrongAdapter:
      return {"Falsches Netzteil", "Die Spannung ist zu hoch. Die Pumpe läuft aus dem Akku.",
              "Bitte das mitgelieferte Netzteil anschließen (E36)."};
    case AlarmId::ChargerFault:
      return {"Akku lädt nicht", "Der Akku wird am Netzteil nicht geladen. Die Infusion läuft weiter.",
              "Bitte Service informieren (E33)."};
    case AlarmId::NoBattery:
      return {"Akku nicht erkannt", "Fällt das Netzteil aus, stoppt die Infusion.", "Akku und Stecker prüfen (E40)."};
    case AlarmId::DriverWarm:
      return {"Antrieb wird warm", "Die Infusion läuft weiter.", "Pumpe nicht abdecken, für Luft sorgen (E25)."};
    default:
      return {"", "", ""};
  }
}

const char* Alarms::name(AlarmId id) {
  switch (id) {
    case AlarmId::None: return "none";
    case AlarmId::Occlusion: return "occlusion";
    case AlarmId::SyringeEmpty: return "syringe empty";
    case AlarmId::SyringeOut: return "syringe out";
    case AlarmId::SensorFault: return "sensor fault";
    case AlarmId::DriveFault: return "drive fault";
    case AlarmId::PositionLost: return "position lost";
    case AlarmId::WrongDirection: return "wrong direction";
    case AlarmId::PowerLost: return "power lost";
    case AlarmId::Restarted: return "restarted";
    case AlarmId::NearEnd: return "near end";
    case AlarmId::PausedTooLong: return "paused too long";
    case AlarmId::Complete: return "complete";
    case AlarmId::BatteryLow: return "battery low";
    case AlarmId::BatteryCritical: return "battery critical";
    case AlarmId::BatteryEmpty: return "battery empty";
    case AlarmId::RestartResume: return "restart resume";
    case AlarmId::RestartLost: return "restart lost";
    case AlarmId::PowerFailure: return "power failure";
    case AlarmId::WrongAdapter: return "wrong adapter";
    case AlarmId::ChargerFault: return "charger fault";
    case AlarmId::NoBattery: return "no battery";
    case AlarmId::DriverWarm: return "driver warm";
    default: return "?";
  }
}

size_t Alarms::formatMessage(AlarmId id, char* buf, size_t size, const char* valueText) const {
  if (!buf || size == 0) return 0;
  const AlarmText t = text(id);
  char own[24];
  if (!valueText) {
    const float v = value(id);
    if (id == AlarmId::NearEnd || id == AlarmId::BatteryLow) {
      snprintf(own, sizeof own, "%u min", static_cast<unsigned>(v > 0.0f ? v + 0.5f : 0.0f));
    } else {
      // One decimal with a comma ("20,0 ml"); the screens use ui/Format instead.
      const long tenths = static_cast<long>(v * 10.0f + (v < 0.0f ? -0.5f : 0.5f));
      const long a = tenths < 0 ? -tenths : tenths;
      snprintf(own, sizeof own, "%s%ld,%ld ml", tenths < 0 ? "-" : "", a / 10, a % 10);
    }
    valueText = own;
  }
  const bool withValue = id == AlarmId::NearEnd || id == AlarmId::Complete || id == AlarmId::BatteryLow ||
                         id == AlarmId::RestartResume || id == AlarmId::PowerFailure;
  const int n = withValue ? snprintf(buf, size, t.message, valueText) : snprintf(buf, size, "%s", t.message);
  if (n < 0) {
    buf[0] = '\0';
    return 0;
  }
  return static_cast<size_t>(n) < size ? static_cast<size_t>(n) : size - 1;
}

void Alarms::raise(AlarmId id, float value) {
  if (!valid(id)) return;
  const uint8_t i = idx(id);
  if (!active_[i]) {
    active_[i] = true;
    seq_[i] = nextSeq_++;
    cancelAudioPause();  // a new alarm always sounds immediately
  }
  value_[i] = value;
}

void Alarms::clear(AlarmId id) {
  if (!valid(id)) return;
  active_[idx(id)] = false;
  if (id == audioPausedId_ || !pending()) cancelAudioPause();
}

void Alarms::acknowledge() {
  const AlarmId id = current();
  if (id != AlarmId::None) active_[idx(id)] = false;
  cancelAudioPause();
}

void Alarms::clearAll() {
  for (uint8_t i = 0; i < N; i++) active_[i] = false;
  cancelAudioPause();
}

void Alarms::pauseAudio(uint32_t now) {
  const AlarmId id = current();
  if (id == AlarmId::None || level(id) == AlarmLevel::Info) return;
  audioPaused_ = true;
  audioPausedUntil_ = now + AUDIO_PAUSE_MS;
  audioPausedId_ = id;
}

void Alarms::cancelAudioPause() {
  audioPaused_ = false;
  audioPausedId_ = AlarmId::None;
}

bool Alarms::audioPaused(uint32_t now) const {
  return audioPaused_ && static_cast<int32_t>(audioPausedUntil_ - now) > 0;
}

uint32_t Alarms::audioPauseLeftS(uint32_t now) const {
  if (!audioPaused(now)) return 0;
  return (audioPausedUntil_ - now + 999u) / 1000u;
}

bool Alarms::active(AlarmId id) const { return valid(id) && active_[idx(id)]; }

bool Alarms::pending() const { return current() != AlarmId::None; }

uint8_t Alarms::count() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < N; i++) n += active_[i] ? 1 : 0;
  return n;
}

float Alarms::value(AlarmId id) const { return valid(id) ? value_[idx(id)] : 0.0f; }

AlarmId Alarms::current() const {
  AlarmId best = AlarmId::None;
  for (uint8_t i = 1; i < N; i++) {
    if (!active_[i]) continue;
    const AlarmId id = static_cast<AlarmId>(i);
    if (best == AlarmId::None) {
      best = id;
      continue;
    }
    const uint8_t lb = static_cast<uint8_t>(level(best));
    const uint8_t li = static_cast<uint8_t>(level(id));
    if (li > lb || (li == lb && seq_[i] < seq_[idx(best)])) best = id;
  }
  return best;
}

AlarmLevel Alarms::currentLevel() const { return level(current()); }

void Alarms::update(Indicators& ind) {
  const AlarmId id = current();
  if (id == AlarmId::None) {
    cancelAudioPause();
    ind.setAlarmTone(AlarmTone::Off);
    toneId_ = AlarmId::None;
    return;
  }
  const uint32_t now = millis();
  if (audioPaused_) {
    if (audioPaused(now) && id == audioPausedId_) {
      ind.setAlarmTone(AlarmTone::Off);
      toneId_ = AlarmId::None;
      return;
    }
    cancelAudioPause();
  }
  // A tone played once plays again for each new alarm (the same tone of the next alarm would be silent).
  // Regularly finished infusions (programmed volume Complete, or whole syringe reaching empty with value >= 0.5)
  // play the selectable cheerful jingle instead of the alarm tone when optional tones are enabled.
  const bool regularEnd =
      id == AlarmId::Complete || (id == AlarmId::SyringeEmpty && value(AlarmId::SyringeEmpty) >= 0.5f);
  const AlarmTone t = id == AlarmId::NearEnd && !nearEndTone_ ? AlarmTone::Off
                      : regularEnd && ind.optionalTones()     ? AlarmTone::CompleteJingle
                                                              : tone(id);
  const bool once = t == AlarmTone::LongOnce || t == AlarmTone::LongThree || t == AlarmTone::Info ||
                    t == AlarmTone::CompleteJingle;
  ind.setAlarmTone(t, once && id != toneId_);
  toneId_ = id;
}
