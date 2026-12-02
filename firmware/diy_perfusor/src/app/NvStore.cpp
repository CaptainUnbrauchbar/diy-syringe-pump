#include "NvStore.h"
#include <string.h>
#include "../hw/Fram.h"

namespace nv {

namespace {
constexpr uint32_t MAGIC = 0x31524650;  // "PFR1"
constexpr uint16_t MAX_PAYLOAD = 240;
}  // namespace

uint32_t crc32(const void* data, size_t n, uint32_t crc) {
  const uint8_t* p = static_cast<const uint8_t*>(data);
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

bool Record::readSlot(Fram& fram, uint8_t slot, void* payload, uint16_t len, uint32_t& seq) {
  uint8_t buf[HEADER + MAX_PAYLOAD + 4];
  if (len > MAX_PAYLOAD || HEADER + len + 4 > slot_) return false;
  const uint16_t at = static_cast<uint16_t>(base_ + slot * slot_);
  if (!fram.read(at, buf, HEADER + len + 4)) return false;
  uint32_t magic, crc;
  uint16_t l;
  memcpy(&magic, buf, 4);
  memcpy(&l, buf + 6, 2);
  memcpy(&seq, buf + 8, 4);
  memcpy(&crc, buf + HEADER + len, 4);
  if (magic != MAGIC || buf[4] != static_cast<uint8_t>(type_) || buf[5] != version_ || l != len) return false;
  if (crc != crc32(buf, HEADER + len)) return false;
  memcpy(payload, buf + HEADER, len);
  return true;
}

bool Record::load(Fram& fram, void* payload, uint16_t len) {
  if (!fram.present()) return false;
  uint8_t tmp[MAX_PAYLOAD];
  uint32_t s0 = 0, s1 = 0;
  const bool v0 = readSlot(fram, 0, tmp, len, s0);
  if (v0) memcpy(payload, tmp, len);
  const bool v1 = readSlot(fram, 1, tmp, len, s1);
  if (v1 && (!v0 || static_cast<int32_t>(s1 - s0) > 0)) {
    memcpy(payload, tmp, len);
    seq_ = s1;
    newest_ = 1;
    return true;
  }
  if (!v0) return false;
  seq_ = s0;
  newest_ = 0;
  return true;
}

bool Record::save(Fram& fram, const void* payload, uint16_t len) {
  if (!fram.present() || len > MAX_PAYLOAD || HEADER + len + 4 > slot_) return false;
  uint8_t buf[HEADER + MAX_PAYLOAD + 4];
  const uint32_t seq = seq_ + 1;
  memcpy(buf, &MAGIC, 4);
  buf[4] = static_cast<uint8_t>(type_);
  buf[5] = version_;
  memcpy(buf + 6, &len, 2);
  memcpy(buf + 8, &seq, 4);
  memcpy(buf + HEADER, payload, len);
  const uint32_t crc = crc32(buf, HEADER + len);
  memcpy(buf + HEADER + len, &crc, 4);
  const uint8_t slot = static_cast<uint8_t>(newest_ ^ 1u);
  if (!fram.write(static_cast<uint16_t>(base_ + slot * slot_), buf, HEADER + len + 4)) return false;
  seq_ = seq;
  newest_ = slot;
  return true;
}

}  // namespace nv
