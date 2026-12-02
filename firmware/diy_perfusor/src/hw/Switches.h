#pragma once
#include <Arduino.h>

// Mechanical switches of the pump, all to GND with the internal pull-up. Limit switches are wired
// normally closed (a broken wire reads as "triggered"). The flange switch polarity comes from
// cfg::FLANGE_ACTIVE_HIGH; with the current wiring (true) a broken wire reads as "syringe in place"
// (not fail-safe, see Config.h and the README).
enum class Switch : uint8_t { LimitRight, LimitLeft, Flange, Count };

constexpr uint8_t SWITCH_COUNT = static_cast<uint8_t>(Switch::Count);

class Switches {
public:
  void begin();
  void update();
  bool active(Switch s) const { return active_[idx(s)]; }   // debounced, logical state
  bool pinLevel(Switch s) const;                             // raw pin level (HIGH/LOW)
  bool rawActive(Switch s) const;                            // logical state now, not debounced
  static const char* name(Switch s);
  static uint8_t pin(Switch s);

private:
  static uint8_t idx(Switch s) { return static_cast<uint8_t>(s); }

  bool active_[SWITCH_COUNT] = {};
  bool last_[SWITCH_COUNT] = {};
  uint32_t since_[SWITCH_COUNT] = {};
};
