#pragma once
#include <stddef.h>
#include <stdint.h>

class Fram;

// Records in the FRAM (FM24CL64B, 8 KB, Plan 3.11). Every record has two slots; a slot holds
// {magic, type, version, length, sequence number, payload, CRC32}. load() takes the valid slot with
// the higher sequence number, save() writes the other one: a write cut by a power loss leaves the
// previous copy intact.
//
// Layout (bytes):
//   0x0000  reserved
//   0x0010  settings v8        2 x 256
//   0x0210  battery            2 x 64
//   0x0290  counters           2 x 64
//   0x0310  journal (static)   2 x 128
//   0x0410  journal (progress) 2 x 64
//   0x0500  event ring         431 x 16 (up to 0x1FEF; the last byte is the FRAM presence test)
namespace nv {

constexpr uint16_t SETTINGS = 0x0010, SETTINGS_SLOT = 256;
constexpr uint16_t BATTERY = 0x0210, BATTERY_SLOT = 64;
constexpr uint16_t COUNTERS = 0x0290, COUNTERS_SLOT = 64;
constexpr uint16_t JOURNAL = 0x0310, JOURNAL_SLOT = 128;
constexpr uint16_t PROGRESS = 0x0410, PROGRESS_SLOT = 64;
constexpr uint16_t EVENTS = 0x0500, EVENT_SIZE = 16, EVENT_COUNT = 431;

enum class Type : uint8_t { Settings = 1, Battery, Counters, Journal, Progress };

uint32_t crc32(const void* data, size_t n, uint32_t crc = 0);
constexpr size_t HEADER = 12;  // magic, type, version, length, sequence

class Record {
public:
  Record(uint16_t base, uint16_t slot, Type type, uint8_t version) : base_(base), slot_(slot), type_(type), version_(version) {}
  // Newest valid copy into payload (exactly len bytes, the version must match). False = none.
  bool load(Fram& fram, void* payload, uint16_t len);
  bool save(Fram& fram, const void* payload, uint16_t len);
  uint32_t sequence() const { return seq_; }

private:
  bool readSlot(Fram& fram, uint8_t slot, void* payload, uint16_t len, uint32_t& seq);

  uint16_t base_, slot_;
  Type type_;
  uint8_t version_;
  uint32_t seq_ = 0;     // of the newest copy
  uint8_t newest_ = 1;   // slot of the newest copy (the first save goes to slot 0)
};

}  // namespace nv
