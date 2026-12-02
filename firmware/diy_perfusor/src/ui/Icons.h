#pragma once
#include <stdint.h>

class Painter;

// Vector icons (DESIGN.md 2.6), drawn anti-aliased from primitives on a 24 unit grid, so they stay
// crisp at every size (typical 14 - 40 px). Cut-outs (the "!" of Warning, the hole of Gear ...)
// show the background, so icons work on any card colour.
enum class Icon : uint8_t {
  None,
  Syringe, Drop, Clock, Gauge, Bell, BellOff, Speaker, SpeakerOff, Plug, PlugOff, Gear, Wrench,
  Info, Check, Cross, Warning, Play, Pause, Stop, PlayPause, Home, Bolus, Prime, Lock, Sliders,
  Scale, Gripper, Motor, Keypad, Chip, Chevron, Back, Rate, Volume, Power, Reset, List,
  // Additions to the design list
  ArrowDown, Hourglass, Plus, Minus, Battery, BatteryCharging, Moon,
  Count
};

// size = icon height in px; the icon is centred on (cx, cy).
void drawIcon(Painter& p, Icon icon, int16_t cx, int16_t cy, int16_t size, uint16_t color);
const char* iconName(Icon icon);
