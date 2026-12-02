#include "Switches.h"
#include "../Config.h"
#include "../Pins.h"

namespace {
constexpr uint16_t DEBOUNCE_MS = 10;
}

uint8_t Switches::pin(Switch s) {
  switch (s) {
    case Switch::LimitRight: return pins::LIMIT_RIGHT;
    case Switch::LimitLeft: return pins::LIMIT_LEFT;
    default: return pins::FLANGE;
  }
}

const char* Switches::name(Switch s) {
  switch (s) {
    case Switch::LimitRight: return "Limit right";
    case Switch::LimitLeft: return "Limit left";
    default: return "Flange";
  }
}

void Switches::begin() {
  for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
    const Switch s = static_cast<Switch>(i);
    pinMode(pin(s), INPUT_PULLUP);
    active_[i] = last_[i] = rawActive(s);
  }
}

bool Switches::pinLevel(Switch s) const { return digitalRead(pin(s)) == HIGH; }

bool Switches::rawActive(Switch s) const {
  // Limit switches: HIGH = open = triggered. Flange switch: polarity from FLANGE_ACTIVE_HIGH.
  if (s == Switch::Flange) return pinLevel(s) == cfg::FLANGE_ACTIVE_HIGH;
  return pinLevel(s);
}

void Switches::update() {
  const uint32_t now = millis();
  for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
    const bool raw = rawActive(static_cast<Switch>(i));
    if (raw != last_[i]) {
      last_[i] = raw;
      since_[i] = now;
    } else if (raw != active_[i] && now - since_[i] >= DEBOUNCE_MS) {
      active_[i] = raw;
    }
  }
}
