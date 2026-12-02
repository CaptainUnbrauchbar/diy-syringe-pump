#include "Storage.h"
#include <Arduino.h>
#include <string.h>
#include "../hw/Fram.h"

namespace {
constexpr uint32_t PROGRESS_MS = 250;
static_assert(sizeof(EventEntry) == nv::EVENT_SIZE, "event size");
static_assert(sizeof(JournalState) + nv::HEADER + 4 <= nv::JOURNAL_SLOT, "journal slot");
static_assert(sizeof(JournalProgress) + nv::HEADER + 4 <= nv::PROGRESS_SLOT, "progress slot");
static_assert(sizeof(Counters) + nv::HEADER + 4 <= nv::COUNTERS_SLOT, "counters slot");
static_assert(sizeof(BatteryNv) + nv::HEADER + 4 <= nv::BATTERY_SLOT, "battery slot");
static_assert(nv::PROGRESS + 2 * nv::PROGRESS_SLOT <= nv::EVENTS, "layout");
static_assert(nv::EVENTS + nv::EVENT_COUNT * nv::EVENT_SIZE <= 8191, "event ring");
}  // namespace

bool Storage::present() const { return fram_ && fram_->present(); }

void Storage::begin(Fram& fram) {
  fram_ = &fram;
  if (!present()) return;
  Counters c;
  if (counterRec_.load(fram, &c, sizeof c)) counters_ = c;
  JournalState s;
  JournalProgress p;
  haveJournal_ = journal_.load(fram, &s, sizeof s);
  if (haveJournal_) {
    bootState_ = s;
    if (progress_.load(fram, &p, sizeof p)) bootProgress_ = p;
  }
  // The newest event: the highest sequence number in the ring.
  uint32_t best = 0;
  count_ = 0;
  for (uint16_t i = 0; i < nv::EVENT_COUNT; i++) {
    EventEntry e;
    if (!fram.read(static_cast<uint16_t>(nv::EVENTS + i * nv::EVENT_SIZE), &e, sizeof e)) break;
    if (e.seq == 0 || e.seq == 0xFFFFFFFFu) continue;
    count_++;
    if (e.seq > best) {
      best = e.seq;
      head_ = static_cast<uint16_t>((i + 1) % nv::EVENT_COUNT);
    }
  }
  nextSeq_ = best + 1;
}

bool Storage::loadBattery(BatteryNv& nv) { return present() && battery_.load(*fram_, &nv, sizeof nv); }

void Storage::saveBattery(const BatteryNv& nv) {
  if (present()) battery_.save(*fram_, &nv, sizeof nv);
}

void Storage::saveCounters() {
  if (present()) counterRec_.save(*fram_, &counters_, sizeof counters_);
}

void Storage::resetCounters() {
  counters_ = Counters{};
  saveCounters();
}

bool Storage::bootJournal(JournalState& s, JournalProgress& p) const {
  if (!haveJournal_) return false;
  s = bootState_;
  p = bootProgress_;
  return true;
}

void Storage::writeJournalNow(const JournalState& s, const JournalProgress& p) {
  if (!present()) return;
  journal_.save(*fram_, &s, sizeof s);
  progress_.save(*fram_, &p, sizeof p);
  lastState_ = s;
  lastProgress_ = p;
  written_ = true;
  lastProgressMs_ = millis();
}

void Storage::updateJournal(const JournalState& s, const JournalProgress& p, uint32_t now) {
  if (!present() || frozen_) return;
  if (!written_ || memcmp(&s, &lastState_, sizeof s) != 0) {
    writeJournalNow(s, p);
    return;
  }
  // Progress only matters with a gripped syringe (the plunger search does not need it).
  if (!s.gripped || now - lastProgressMs_ < PROGRESS_MS || memcmp(&p, &lastProgress_, sizeof p) == 0) return;
  progress_.save(*fram_, &p, sizeof p);
  lastProgress_ = p;
  lastProgressMs_ = now;
}

void Storage::markCleanOff(JournalState s, const JournalProgress& p) {
  s.cleanOff = 1;
  writeJournalNow(s, p);
  frozen_ = true;
}

void Storage::log(Event e, int32_t arg) {
  if (hook_) hook_(e, arg);
  if (!present()) return;
  EventEntry x;
  x.seq = nextSeq_++;
  x.boot = bootNumber();
  x.code = static_cast<uint16_t>(e);
  x.uptimeS = millis() / 1000;
  x.arg = arg;
  fram_->write(static_cast<uint16_t>(nv::EVENTS + head_ * nv::EVENT_SIZE), &x, sizeof x);
  head_ = static_cast<uint16_t>((head_ + 1) % nv::EVENT_COUNT);
  if (count_ < nv::EVENT_COUNT) count_++;
}

bool Storage::event(uint16_t newest, EventEntry& out) {
  if (!present() || newest >= count_) return false;
  const uint16_t i = static_cast<uint16_t>((head_ + nv::EVENT_COUNT - 1 - newest) % nv::EVENT_COUNT);
  return fram_->read(static_cast<uint16_t>(nv::EVENTS + i * nv::EVENT_SIZE), &out, sizeof out);
}
