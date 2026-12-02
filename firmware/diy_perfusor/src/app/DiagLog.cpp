#include "DiagLog.h"
#include <Arduino.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../hw/LoadCell.h"
#include "../hw/LogFlash.h"
#include "Alarms.h"
#include "Pump.h"

namespace diag {

namespace {

constexpr uint32_t ERASED = 0xFFFFFFFFu;
constexpr uint8_t WRITES_PER_UPDATE = 4;

uint16_t crcTable[256];
bool crcReady = false;

void crcInit() {
  for (uint16_t i = 0; i < 256; i++) {
    uint16_t c = static_cast<uint16_t>(i << 8);
    for (uint8_t k = 0; k < 8; k++) c = static_cast<uint16_t>(c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1);
    crcTable[i] = c;
  }
  crcReady = true;
}

int16_t clamp16(float v) {
  if (!(v == v)) return 0;  // NaN
  const float r = roundf(v);
  return static_cast<int16_t>(r > 32767.0f ? 32767 : r < -32768.0f ? -32768 : r);
}
uint16_t clampU16(float v) {
  if (!(v == v) || v <= 0.0f) return 0;
  const float r = roundf(v);
  return static_cast<uint16_t>(r > 65535.0f ? 65535 : r);
}
void put16(uint8_t* p, uint16_t v) { memcpy(p, &v, 2); }
uint16_t getU16(const uint8_t* p) {
  uint16_t v;
  memcpy(&v, p, 2);
  return v;
}
int16_t getI16(const uint8_t* p) {
  int16_t v;
  memcpy(&v, p, 2);
  return v;
}

const char* const CHARGER_NAMES[] = {"unknown", "charging", "off", "blinking"};
const char* const DISPLAY_NAMES[] = {"none", "charging", "full", "not_charging", "no_battery"};
const char* const MODE_NAMES[] = {"normal", "charge_only", "shutting_down", "off_usb", "safe_mode"};
const char* const BATTERY_KIND[] = {"?",     "boot_estimate",     "rough_estimate", "full",
                                    "empty", "boot_estimate_low", "charge_limit",   "estimate_not_trusted"};
const char* const FRAM_EVENT[] = {"?",        "boot",       "alarm_raised", "alarm_ack", "mains_lost",
                                  "mains_back", "power_off", "recovered",   "recovery_refused",
                                  "infusion_start", "infusion_end", "power_fault", "i2c_fault", "safe_mode"};
// Bit k of LoadCell::faultBits().
const char* const LOAD_CELL_FAULT[] = {"no_sample", "saturated", "dout_low", "same_value"};
static_assert(LoadCell::FAULT_NO_SAMPLE == 1 && LoadCell::FAULT_SATURATED == 2 && LoadCell::FAULT_DOUT_LOW == 4 &&
                  LoadCell::FAULT_SAME_VALUE == 8,
              "LOAD_CELL_FAULT follows the bits");

template <size_t N>
const char* pick(const char* const (&names)[N], int v) {
  return v >= 0 && static_cast<size_t>(v) < N ? names[v] : "?";
}

struct EvDesc {
  const char* name;
  uint8_t n;
  const char* keys[7];
};
// Index = Ev code.
const EvDesc EVENTS[] = {
    {"?", 0, {}},
    {"boot", 7, {"reset", "warm", "mode", "fw_major", "fw_minor", "fw_patch", "devices"}},
    {"mode", 3, {"from", "to", "off_reason"}},
    {"mains", 3, {"plugged", "vin_mv", "pack_mv"}},
    {"charger", 2, {"from", "to"}},
    {"display", 2, {"from", "to"}},
    {"faults", 3, {"new", "reported", "raw"}},
    {"battery", 7, {"kind", "soc_before", "soc_after", "pack_mv", "current_ma", "cap_before_mah", "cap_after_mah"}},
    {"pump", 2, {"from", "to"}},
    {"alarm", 2, {"id", "raised"}},
    {"fram_event", 3, {"code", "arg", "arg_high"}},
    {"dropped", 1, {"count"}},
    {"cleared", 0, {}},
    {"adc_gain", 2, {"vin_x10000", "vbat_x10000"}},
    {"load_cell", 7, {"cause", "since_ms", "raw_high", "raw_low", "rate_x10", "nominal_hz", "force_x10"}},
    {"load_cell_gap", 6, {"gap_ms", "count", "longest_ms", "rate_x10", "nominal_hz", "motor"}},
    {"switch_release", 6, {"switch", "travel_x100", "limit_x100", "freed", "proven", "bounces"}},
    {"approach", 6, {"phase", "pos_x100", "force_x100", "travel_x100", "result", "false_contacts"}},
};

size_t add(char* buf, size_t n, size_t used, const char* fmt, ...) {
  if (used >= n) return used;
  va_list ap;
  va_start(ap, fmt);
  const int k = vsnprintf(buf + used, n - used, fmt, ap);
  va_end(ap);
  if (k < 0) return used;
  return used + static_cast<size_t>(k) < n ? used + static_cast<size_t>(k) : n - 1;
}

}  // namespace

uint16_t DiagLog::crc16(const uint8_t* p, size_t n) {
  if (!crcReady) crcInit();
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) c = static_cast<uint16_t>((c << 8) ^ crcTable[((c >> 8) ^ p[i]) & 0xFF]);
  return c;
}

bool DiagLog::valid(const Record& r) {
  if (r.seq == 0 || r.seq == ERASED) return false;
  if (r.type != static_cast<uint8_t>(Type::Sample) && r.type != static_cast<uint8_t>(Type::Event)) return false;
  return crc16(reinterpret_cast<const uint8_t*>(&r), offsetof(Record, crc)) == r.crc;
}

const Record* DiagLog::slot(uint32_t i) const {
  return reinterpret_cast<const Record*>(logflash::data() + i * sizeof(Record));
}

bool DiagLog::slotErased(uint32_t i) const {
  const uint8_t* p = logflash::data() + i * sizeof(Record);
  for (size_t k = 0; k < sizeof(Record); k++) {
    if (p[k] != 0xFF) return false;
  }
  return true;
}

bool DiagLog::sectorErased(uint32_t sector) const {
  const uint8_t* p = logflash::data() + sector * logflash::SECTOR;
  for (uint32_t k = 0; k < logflash::SECTOR; k += 4) {
    uint32_t w;
    memcpy(&w, p + k, 4);
    if (w != ERASED) return false;
  }
  return true;
}

void DiagLog::begin(uint16_t boot) {
  boot_ = boot;
  enabled_ = logflash::available();
  qHead_ = qn_ = 0;
  if (!enabled_) return;
  slots_ = logflash::size() / sizeof(Record);
  sectors_ = slots_ / PER_SECTOR;
  uint32_t maxSeq = 0, maxSlot = 0;
  used_ = 0;
  for (uint32_t i = 0; i < slots_; i++) {
    const Record* r = slot(i);
    if (r->seq == ERASED || !valid(*r)) continue;
    used_++;
    if (r->seq > maxSeq) {
      maxSeq = r->seq;
      maxSlot = i;
    }
  }
  if (maxSeq >= nextSeq_) nextSeq_ = maxSeq + 1;
  head_ = maxSeq ? (maxSlot + 1) % slots_ : 0;
  findFirst();
  countAhead();
}

// The oldest record: the first valid one after the head (the ring is written in order).
void DiagLog::findFirst() {
  firstSeq_ = 0;
  if (!used_) return;
  for (uint32_t k = 0; k < slots_; k++) {
    const Record* r = slot((head_ + k) % slots_);
    if (r->seq != ERASED && valid(*r)) {
      firstSeq_ = r->seq;
      return;
    }
  }
}

void DiagLog::countAhead() {
  ahead_ = 0;
  uint32_t s = sectorOf(head_);
  while (ahead_ < ERASE_AHEAD && static_cast<uint32_t>(ahead_) + 2 < sectors_) {
    s = (s + 1) % sectors_;
    if (!sectorErased(s)) break;
    ahead_++;
  }
}

void DiagLog::push(Record& r) {
  r.seq = nextSeq_++;
  r.boot = boot_;
  r.crc = crc16(reinterpret_cast<const uint8_t*>(&r), offsetof(Record, crc));
  if (qn_ >= QUEUE) {
    if (dropped_ < 0xFFFF) dropped_++;
    droppedTotal_++;
    nextSeq_--;  // no gap for a record that never existed
    return;
  }
  q_[(qHead_ + qn_) % QUEUE] = r;
  qn_++;
}

void DiagLog::sample(const Sample& s) {
  if (!enabled_) return;
  Record r;
  memset(&r, 0, sizeof r);
  r.type = static_cast<uint8_t>(Type::Sample);
  r.code = static_cast<uint8_t>((s.charger & 0x03) | ((s.display & 0x07) << 2) | (s.mains ? Sample::FLAG_MAINS : 0) |
                                (s.battery ? Sample::FLAG_BATTERY : 0) | (s.infusing ? Sample::FLAG_INFUSING : 0));
  r.t = millis() / 100;
  uint8_t* d = r.data;
  put16(d + 0, clampU16(s.vinV * 1000.0f));
  put16(d + 2, clampU16(s.vbatAdcV * 1000.0f));
  put16(d + 4, clampU16(s.inaV * 1000.0f));
  put16(d + 6, static_cast<uint16_t>(clamp16(s.inaA * 1000.0f)));
  put16(d + 8, static_cast<uint16_t>(s.socPct < 0.0f ? -1 : clamp16(s.socPct * 10.0f)));
  d[10] = static_cast<uint8_t>(s.shownPct);
  put16(d + 11, clampU16(s.remainingMah));
  put16(d + 13, clampU16(s.capacityMah));
  put16(d + 15, s.rawFaults);
  d[17] = static_cast<uint8_t>(clamp16(s.tempC));
  push(r);
}

void DiagLog::event(Ev e, int16_t a, int16_t b, int16_t c, int16_t d, int16_t f, int16_t g, int16_t h) {
  if (!enabled_) return;
  Record r;
  memset(&r, 0, sizeof r);
  r.type = static_cast<uint8_t>(Type::Event);
  r.code = static_cast<uint8_t>(e);
  const int16_t v[7] = {a, b, c, d, f, g, h};
  memcpy(r.data, v, sizeof v);
  r.t = millis() / 100;
  push(r);
}

void DiagLog::eraseSector(uint32_t sector) {
  uint32_t lost = 0;
  bool hadFirst = false;
  for (uint32_t k = 0; k < PER_SECTOR; k++) {
    const Record* r = slot(sector * PER_SECTOR + k);
    if (r->seq != ERASED && valid(*r)) {
      lost++;
      if (r->seq == firstSeq_) hadFirst = true;
    }
  }
  logflash::erase(sector * logflash::SECTOR);
  used_ = used_ >= lost ? used_ - lost : 0;
  if (hadFirst) findFirst();
}

// The oldest queued record into the flash. erase: the sector at the head may be erased now (it is
// needed: nothing was erased ahead).
bool DiagLog::writeOne(bool erase) {
  for (uint32_t guard = 0; guard <= PER_SECTOR && !slotErased(head_); guard++) {
    if (head_ % PER_SECTOR == 0) {  // a sector with old records
      if (!erase) return false;
      eraseSector(sectorOf(head_));
      continue;
    }
    head_ = (head_ + 1) % slots_;  // a slot spoiled at a power loss: skipped
  }
  if (!slotErased(head_)) return false;
  const Record& r = q_[qHead_];
  const uint32_t off = head_ * sizeof(Record);
  uint8_t page[logflash::PAGE];
  memset(page, 0xFF, sizeof page);  // 0xFF leaves the records already in this page as they are
  memcpy(page + off % logflash::PAGE, &r, sizeof r);
  logflash::program(off - off % logflash::PAGE, page);
  if (used_ == 0) firstSeq_ = r.seq;
  used_++;
  qHead_ = static_cast<uint8_t>((qHead_ + 1) % QUEUE);
  qn_--;
  const uint32_t before = sectorOf(head_);
  head_ = (head_ + 1) % slots_;
  if (sectorOf(head_) != before && ahead_ > 0) ahead_--;
  return true;
}

void DiagLog::update(bool program, bool erase) {
  if (!enabled_ || held_) return;
  if (clearing_) {
    if (!erase) return;
    while (clearSector_ < sectors_ && sectorErased(clearSector_)) clearSector_++;
    if (clearSector_ < sectors_) {
      logflash::erase(clearSector_ * logflash::SECTOR);
      clearSector_++;
      return;
    }
    clearing_ = false;
    head_ = 0;
    used_ = 0;
    firstSeq_ = 0;
    countAhead();
    event(Ev::Cleared);
    return;
  }
  if (dropped_ && qn_ < QUEUE) {
    const uint16_t n = dropped_;
    dropped_ = 0;
    event(Ev::Dropped, static_cast<int16_t>(n > 32767 ? 32767 : n));
  }
  if (program) {
    // An erase during slow motion only when nothing is erased ahead (a very long infusion).
    for (uint8_t k = 0; k < WRITES_PER_UPDATE && qn_; k++) {
      if (!writeOne(erase || program)) break;
    }
  }
  if (erase && ahead_ < ERASE_AHEAD && static_cast<uint32_t>(ahead_) + 2 < sectors_) {
    const uint32_t s = (sectorOf(head_) + 1 + ahead_) % sectors_;
    if (!sectorErased(s)) eraseSector(s);
    ahead_++;
  }
}

void DiagLog::flush() {
  if (!enabled_ || clearing_ || held_) return;
  while (qn_ && writeOne(true)) {
  }
}

void DiagLog::clear() {
  if (!enabled_) return;
  clearing_ = true;
  clearSector_ = 0;
}

void DiagLog::Reader::begin(const DiagLog& log, uint32_t from) {
  log_ = &log;
  slot_ = log.head_;
  left_ = log.enabled_ ? log.slots_ : 0;
  from_ = from;
}

bool DiagLog::Reader::next(Record& r) {
  while (left_) {
    memcpy(&r, log_->slot(slot_), sizeof r);
    slot_ = (slot_ + 1) % log_->slots_;
    left_--;
    if (r.seq != ERASED && r.seq >= from_ && valid(r)) return true;
  }
  return false;
}

const char* DiagLog::sampleHeader() {
  return "#S,seq,boot,t_s,vin_v,vbat_adc_v,ina_v,ina_a,soc_pct,shown_pct,rest_mah,cap_mah,charger,display,mains,"
         "battery,infusing,faults_raw,temp_c\n";
}

const char* DiagLog::eventHeader() { return "#E,seq,boot,t_s,event,details\n"; }

const char* DiagLog::eventName(uint8_t code) {
  return code < sizeof(EVENTS) / sizeof(EVENTS[0]) ? EVENTS[code].name : "?";
}

size_t DiagLog::format(const Record& r, char* buf, size_t n) {
  if (!n) return 0;
  buf[0] = '\0';
  size_t u = 0;
  const unsigned long t10 = r.t;
  if (r.type == static_cast<uint8_t>(Type::Sample)) {
    const uint8_t* d = r.data;
    const int16_t soc = getI16(d + 8);
    u = add(buf, n, u, "S,%lu,%u,%lu.%lu,%.3f,%.3f,%.3f,%.3f,", static_cast<unsigned long>(r.seq), r.boot, t10 / 10,
            t10 % 10, getU16(d + 0) / 1000.0, getU16(d + 2) / 1000.0, getU16(d + 4) / 1000.0, getI16(d + 6) / 1000.0);
    if (soc < 0) u = add(buf, n, u, ",");
    else u = add(buf, n, u, "%.1f,", soc / 10.0);
    u = add(buf, n, u, "%d,%u,%u,%s,%s,%d,%d,%d,0x%03x,%d\n", static_cast<int8_t>(d[10]), getU16(d + 11),
            getU16(d + 13), CHARGER_NAMES[r.code & 0x03], pick(DISPLAY_NAMES, (r.code >> 2) & 0x07),
            (r.code & Sample::FLAG_MAINS) ? 1 : 0, (r.code & Sample::FLAG_BATTERY) ? 1 : 0,
            (r.code & Sample::FLAG_INFUSING) ? 1 : 0, getU16(d + 15), static_cast<int8_t>(d[17]));
    return u;
  }
  int16_t v[7];
  memcpy(v, r.data, sizeof v);
  u = add(buf, n, u, "E,%lu,%u,%lu.%lu,%s,", static_cast<unsigned long>(r.seq), r.boot, t10 / 10, t10 % 10,
          eventName(r.code));
  const Ev e = static_cast<Ev>(r.code);
  switch (e) {  // names where a number alone says little
    case Ev::Mode:
      u = add(buf, n, u, "from=%s to=%s off_reason=%d", pick(MODE_NAMES, v[0]), pick(MODE_NAMES, v[1]), v[2]);
      break;
    case Ev::Charger: u = add(buf, n, u, "from=%s to=%s", pick(CHARGER_NAMES, v[0]), pick(CHARGER_NAMES, v[1])); break;
    case Ev::Display: u = add(buf, n, u, "from=%s to=%s", pick(DISPLAY_NAMES, v[0]), pick(DISPLAY_NAMES, v[1])); break;
    case Ev::Faults:
      u = add(buf, n, u, "new=0x%03x reported=0x%03x raw=0x%03x", static_cast<uint16_t>(v[0]),
              static_cast<uint16_t>(v[1]), static_cast<uint16_t>(v[2]));
      break;
    case Ev::Battery:
      u = add(buf, n, u, "kind=%s soc_before=%.1f soc_after=%.1f pack_v=%.3f current_a=%.3f cap_before=%d cap_after=%d",
              pick(BATTERY_KIND, v[0]), v[1] / 10.0, v[2] / 10.0, static_cast<uint16_t>(v[3]) / 1000.0, v[4] / 1000.0,
              v[5], v[6]);
      break;
    case Ev::Pump:
      u = add(buf, n, u, "from=%s to=%s", Pump::stateName(static_cast<PumpState>(v[0])),
              Pump::stateName(static_cast<PumpState>(v[1])));
      break;
    case Ev::Alarm: u = add(buf, n, u, "id=%s raised=%d", Alarms::name(static_cast<AlarmId>(v[0])), v[1]); break;
    case Ev::Fram: {
      const int32_t arg = static_cast<int32_t>((static_cast<uint32_t>(static_cast<uint16_t>(v[2])) << 16) |
                                               static_cast<uint16_t>(v[1]));
      u = add(buf, n, u, "code=%s arg=%ld", pick(FRAM_EVENT, v[0]), static_cast<long>(arg));
      break;
    }
    case Ev::Boot:
      u = add(buf, n, u, "reset=%d warm=%d mode=%s fw=%d.%d.%d devices=0x%x", v[0], v[1], pick(MODE_NAMES, v[2]), v[3], v[4],
              v[5], v[6]);
      break;
    case Ev::LoadCell: {
      u = add(buf, n, u, "cause=");
      bool any = false;
      for (uint8_t k = 0; k < 4; k++) {
        if (!(v[0] & (1 << k))) continue;
        u = add(buf, n, u, "%s%s", any ? "+" : "", LOAD_CELL_FAULT[k]);
        any = true;
      }
      const long raw = static_cast<long>(v[2]) * 256 + (v[3] & 0xFF);
      u = add(buf, n, u, "%s since_ms=%d raw=%ld rate_hz=%.1f nominal_hz=%d force_n=%.1f", any ? "" : "none", v[1], raw,
              v[4] / 10.0, v[5], v[6] / 10.0);
      break;
    }
    case Ev::LoadCellGap:
      u = add(buf, n, u, "gap_ms=%d count=%d longest_ms=%d rate_hz=%.1f nominal_hz=%d motor=%d", v[0], v[1], v[2],
              v[3] / 10.0, v[4], v[5]);
      break;
    case Ev::Approach: {
      static const char* const RESULTS[] = {"none", "contact", "not_found", "aborted", "sensor_error"};
      const auto ph = static_cast<PlungerApproach::Phase>(v[0]);
      u = add(buf, n, u, "phase=%s pos_mm=%.2f force_n=%.2f travel_mm=%.2f result=%s false_contacts=%d",
              PlungerApproach::phaseName(ph), v[1] / 100.0, v[2] / 100.0, v[3] / 100.0, pick(RESULTS, v[4]), v[5]);
      break;
    }
    case Ev::SwitchRelease:
      u = add(buf, n, u, "switch=%s travel_mm=%.2f limit_mm=%.2f freed=%d proven=%d bounces=%d",
              v[0] > 0 ? "right" : "left", v[1] / 100.0, v[2] / 100.0, v[3], v[4], v[5]);
      break;
    default: {
      const uint8_t k = r.code < sizeof(EVENTS) / sizeof(EVENTS[0]) ? EVENTS[r.code].n : 0;
      for (uint8_t i = 0; i < k; i++) u = add(buf, n, u, "%s%s=%d", i ? " " : "", EVENTS[r.code].keys[i], v[i]);
      break;
    }
  }
  u = add(buf, n, u, "\n");
  return u;
}

}  // namespace diag
