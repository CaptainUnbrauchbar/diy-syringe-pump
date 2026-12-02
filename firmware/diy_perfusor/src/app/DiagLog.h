#pragma once
#include <stddef.h>
#include <stdint.h>

// Diagnostic log in the Pico flash (decided by the user 2026-10-28): measured values every 60 s
// (10 s in transitions, DiagRecorder) and events, read out over the USB serial port (AppDiag, script
// tools/log_reader). A ring of 32-byte records in the region of hw/LogFlash (1 MB = 32768 records);
// when it is full the oldest sector (128 records) is erased.
//
// Every record has a running number (seq) and a CRC: a record half written at a power loss is
// skipped, the ring is found again at the start by the highest valid number. Times are internal: the
// boot number (FRAM counters) and the time since that boot in 0.1 s; there is no clock.
//
// Flash writes stop the chip (hw/LogFlash), so records wait in a RAM queue until the caller allows
// writing (update): a page (about 1 ms) while the motor stands or moves slowly, an erase (30-400 ms)
// only while it stands. Up to ERASE_AHEAD sectors are erased ahead while the motor stands, so a long
// infusion never needs an erase; only when none is left an erase runs during slow motion.
namespace diag {

enum class Type : uint8_t { Sample = 1, Event = 2 };

// Events. Arguments are up to 9 int16 values; formatted with names in DiagLog::format().
enum class Ev : uint8_t {
  Boot = 1,     // reset reason, warm, mode, fw major, minor, patch, devices (bit0 FRAM, bit1 INA226, bit2 expander)
  Mode,         // AppMode old, new, off reason
  Mains,        // plugged (1/0), VIN mV, pack mV (INA226 or ADC)
  Charger,      // STAT old, new (0 unknown, 1 charging, 2 not charging, 3 blinking)
  Display,      // ChargeUi old, new
  Faults,       // newly reported bits, all reported, raw
  Battery,      // kind (1 boot estimate, 2 rough estimate without INA226, 3 full, 4 empty, 5 boot estimate
                // below the saved state: kept, soc after = the estimate; 6 lowered to the limit of the
                // charging voltage; 7 boot estimate not taken on the adapter), soc before x10, soc after x10,
                // pack mV, current mA, capacity before mAh, after mAh
  Pump,         // PumpState old, new
  Alarm,        // AlarmId, 1 raised / 0 acknowledged or gone
  Fram,         // the FRAM event log mirrored: Event code, arg low 16 bits, arg high 16 bits
  Dropped,      // records lost because the queue was full: count
  Cleared,      // the log was cleared (the first record afterwards)
  AdcGain,      // VIN gain x10000, VBAT gain x10000
  LoadCell,     // E10 appeared (app/DiagLoadCell): cause bits (LoadCell::FAULT_*), ms since the last sample,
                // last value read (>> 8, & 0xFF), measured rate x10, nominal Hz, fast force x10 N
  LoadCellGap,  // samples missing longer than LoadCell::gapMs(): this gap ms, gaps since the record before,
                // longest of them ms, measured rate x10, nominal Hz, motor moving at one of them
  SwitchRelease,  // a motion started on a limit switch (Motor::lastRelease()): switch (1 right, -1 left),
                  // travel until it freed x100 mm, limit x100 mm, freed (0 = WrongDirection), proven,
                  // bounces (pressed again after it had freed)
  Approach,       // plunger search phase change (PlungerApproach::lastEvent, 2026-11-28): new phase, head x100 mm,
                  // fast force x100 N, travel of the phase that ended x100 mm, result (at done), false contacts
};

#pragma pack(push, 1)
struct Record {
  uint32_t seq;      // running number from 1; 0xFFFFFFFF = erased
  uint8_t type;      // Type
  uint8_t code;      // Ev for an event, flags for a sample (Sample::FLAG_*)
  uint16_t boot;     // boot number (low 16 bits)
  uint32_t t;        // since this boot, 0.1 s
  uint8_t data[18];  // Sample: the packed values; Event: 9 x int16
  uint16_t crc;      // CRC-16/CCITT over the 30 bytes before
};
#pragma pack(pop)
static_assert(sizeof(Record) == 32, "a record is 32 bytes");

// One set of measured values (DiagRecorder fills it).
struct Sample {
  static constexpr uint8_t FLAG_MAINS = 1u << 5, FLAG_BATTERY = 1u << 6, FLAG_INFUSING = 1u << 7;
  float vinV = 0.0f;       // VIN_SENSE
  float vbatAdcV = 0.0f;   // VBAT_SENSE (before the fuse)
  float inaV = 0.0f;       // INA226 bus (behind the fuse)
  float inaA = 0.0f;       // INA226, + = discharge
  float socPct = -1.0f;    // battery model, -1 = unknown
  int8_t shownPct = -1;    // on the screens
  float remainingMah = 0.0f;
  float capacityMah = 0.0f;
  uint8_t charger = 0;     // STAT: 0 unknown, 1 charging, 2 not charging, 3 blinking
  uint8_t display = 0;     // ChargeUi
  bool mains = false, battery = false, infusing = false;
  uint16_t rawFaults = 0;  // pwrfault bits detected now
  float tempC = 0.0f;      // RP2350 sensor
};

class DiagLog {
public:
  static constexpr uint8_t QUEUE = 64;
  static constexpr uint8_t ERASE_AHEAD = 8;  // sectors kept erased while the motor stands (1024 records)

  // Finds the ring again (highest valid number). Off without the flash region.
  void begin(uint16_t boot);
  bool enabled() const { return enabled_; }

  void sample(const Sample& s);
  void event(Ev e, int16_t a = 0, int16_t b = 0, int16_t c = 0, int16_t d = 0, int16_t f = 0, int16_t g = 0,
             int16_t h = 0);
  // Writes queued records and erases ahead. program: a page write is allowed now; erase: an erase too.
  void update(bool program, bool erase);
  void flush();  // everything queued now (switching off: the motor stands)
  void clear();  // erases the whole region in update() (one sector per call, erase allowed only)
  bool clearing() const { return clearing_; }
  // While a dump reads the ring: nothing is written or erased (records wait in the queue).
  void hold(bool on) { held_ = on; }

  uint32_t capacity() const { return slots_; }
  uint32_t used() const { return used_; }
  uint32_t firstSeq() const { return used_ ? firstSeq_ : 0; }
  uint32_t lastSeq() const { return nextSeq_ - 1; }
  uint8_t queued() const { return qn_; }
  uint32_t dropped() const { return droppedTotal_; }

  // Reading in order (oldest first), records with seq >= from.
  class Reader {
  public:
    void begin(const DiagLog& log, uint32_t from);
    bool next(Record& r);  // false = the end
  private:
    const DiagLog* log_ = nullptr;
    uint32_t slot_ = 0, left_ = 0, from_ = 0;
  };

  // One CSV line (with "\n"); header lines for the dump.
  static size_t format(const Record& r, char* buf, size_t n);
  static const char* sampleHeader();
  static const char* eventHeader();
  static const char* eventName(uint8_t code);
  static bool valid(const Record& r);
  static uint16_t crc16(const uint8_t* p, size_t n);

private:
  const Record* slot(uint32_t i) const;
  bool slotErased(uint32_t i) const;
  bool sectorErased(uint32_t sector) const;
  uint32_t sectorOf(uint32_t i) const { return i / PER_SECTOR; }
  void push(Record& r);
  bool writeOne(bool erase);
  void eraseSector(uint32_t sector);
  void countAhead();
  void findFirst();

  static constexpr uint32_t PER_SECTOR = 4096 / sizeof(Record);
  bool enabled_ = false;
  uint16_t boot_ = 0;
  uint32_t slots_ = 0, sectors_ = 0;
  uint32_t head_ = 0;          // next slot to write
  uint32_t nextSeq_ = 1;
  uint32_t used_ = 0, firstSeq_ = 0;
  uint8_t ahead_ = 0;          // erased sectors after the head's sector
  Record q_[QUEUE];
  uint8_t qHead_ = 0, qn_ = 0;
  uint16_t dropped_ = 0;       // since the last Dropped event
  uint32_t droppedTotal_ = 0;
  bool clearing_ = false;
  bool held_ = false;
  uint32_t clearSector_ = 0;
};

}  // namespace diag
