#include "Grippers.h"
#include "../Config.h"
#include "../Pins.h"

namespace {
uint8_t pinOf(uint8_t id) { return id == Grippers::Front ? pins::SERVO_FRONT : pins::SERVO_REAR; }
int16_t clampDeg(int v) { return static_cast<int16_t>(constrain(v, 0, 180)); }
}

void Grippers::begin() {
  // Servos stay detached until the first command, so they do not jump at power-up.
}

const char* Grippers::name(uint8_t id) { return id == Front ? "Front" : "Rear"; }

uint16_t Grippers::pulseUs(uint8_t id) const {
  return map(out_[id], 0, 180, cfg::SERVO_MIN_US, cfg::SERVO_MAX_US);
}

void Grippers::attach(uint8_t id) {
  if (attached_[id]) return;
  servo_[id].attach(pinOf(id), cfg::SERVO_MIN_US, cfg::SERVO_MAX_US, out_[id]);
  attached_[id] = true;
}

void Grippers::detach(uint8_t id) {
  settleSince_[id] = 0;
  closeDir_[id] = 0;  // limp: the next close() starts over
  if (!attached_[id]) return;
  servo_[id].detach();
  attached_[id] = false;
}

void Grippers::write(uint8_t id, int16_t deg) {
  out_[id] = deg;
  attach(id);
  servo_[id].write(deg);
}

void Grippers::setAngle(uint8_t id, int16_t deg) {
  angle_[id] = clampDeg(deg);
  closeDir_[id] = 0;
  settleSince_[id] = 0;
  write(id, angle_[id]);
}

void Grippers::close(uint8_t id, int16_t deg, int16_t openDeg) {
  const int16_t target = clampDeg(deg);
  const int8_t dir = target > openDeg ? 1 : (target < openDeg ? -1 : 0);
  if (attached_[id] && angle_[id] == target && closeDir_[id] == dir) return;  // closed (or closing) already
  angle_[id] = target;
  closeDir_[id] = dir;
  startSettle(id, millis());
}

void Grippers::startSettle(uint8_t id, uint32_t now) {
  const int16_t over = clampDeg(angle_[id] + closeDir_[id] * cfg::SERVO_SETTLE_DEG);
  write(id, over);
  settleSince_[id] = over == angle_[id] ? 0 : (now ? now : 1);  // at 0 or 180 there is no beyond
}

void Grippers::update(uint32_t now) {
  for (uint8_t i = 0; i < Count; i++) {
    if (!settleSince_[i] || now - settleSince_[i] < cfg::SERVO_SETTLE_HOLD_MS) continue;
    settleSince_[i] = 0;
    write(i, angle_[i]);
  }
}

void Grippers::resettle(uint32_t now) {
  for (uint8_t i = 0; i < Count; i++) {
    if (attached_[i] && closeDir_[i] != 0) startSettle(i, now);
  }
}
