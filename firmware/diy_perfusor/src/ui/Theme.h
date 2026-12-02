#pragma once
#include <Adafruit_GFX.h>
#include "../Config.h"

// Visual design in one place: colours, fonts and layout metrics (DESIGN.md 2.2 - 2.4). Screens and
// widgets only use these names, never raw colours, so a new look means editing this file.
namespace theme {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// Mixes two RGB565 colours: t = 0 gives a, t = 255 gives b. For derived tints and fades.
constexpr uint16_t mixChannel(uint16_t a, uint16_t b, uint8_t t, uint8_t shift, uint16_t mask) {
  return static_cast<uint16_t>(
      ((((a >> shift) & mask) * (255 - t) + ((b >> shift) & mask) * t + 127) / 255) << shift);
}
constexpr uint16_t mix(uint16_t a, uint16_t b, uint8_t t) {
  return static_cast<uint16_t>(mixChannel(a, b, t, 11, 0x1F) | mixChannel(a, b, t, 5, 0x3F) |
                               mixChannel(a, b, t, 0, 0x1F));
}

// --- Colours (dark theme like the Perfusor Space display) ------------------------------------
constexpr uint16_t BG = rgb(16, 17, 19);           // body background
constexpr uint16_t BAR_BG = rgb(32, 34, 38);       // status and softkey bar
constexpr uint16_t SURFACE = rgb(40, 43, 48);      // cards, rows
constexpr uint16_t SURFACE_HI = rgb(62, 66, 73);   // selected row, chips
constexpr uint16_t LINE = rgb(74, 78, 86);         // borders, separators
constexpr uint16_t TEXT = rgb(245, 246, 247);      // main text
constexpr uint16_t TEXT_DIM = rgb(165, 170, 178);  // captions, units
constexpr uint16_t TEXT_FAINT = rgb(112, 117, 125);  // disabled, hints
constexpr uint16_t ACCENT = rgb(245, 140, 30);     // orange: focus, primary action, bolus
constexpr uint16_t INFO = rgb(140, 205, 240);      // light blue: labels, values in lists
constexpr uint16_t RUN = rgb(70, 200, 90);         // green: running, OK, checks
constexpr uint16_t WARN = rgb(250, 190, 40);       // amber: pre-alarm, paused
constexpr uint16_t ALARM = rgb(208, 36, 36);       // red: alarm, stop (>= 4.8:1 with TEXT, V1)
constexpr uint16_t ALARM_TEXT = rgb(255, 105, 97); // bright coral-red text on dark BG/BAR_BG/SURFACE (V1)

// Derived tints: dark card backgrounds in the colour of a state.
constexpr uint16_t ALARM_BG = rgb(72, 24, 24);
constexpr uint16_t WARN_BG = rgb(66, 52, 20);
constexpr uint16_t RUN_BG = rgb(24, 58, 32);
constexpr uint16_t INFO_BG = rgb(30, 54, 70);
constexpr uint16_t ACCENT_BG = rgb(72, 44, 16);
constexpr uint16_t ALARM_DIM = rgb(150, 30, 28);   // second phase of a flashing alarm bar
constexpr uint16_t INK = rgb(22, 22, 24);          // dark text on light fills (amber, orange, blue)
constexpr uint16_t RUBBER = rgb(70, 72, 78);       // syringe stopper and plunger parts

// --- Fonts (FreeSans with Latin-1, src/fonts/*8b.h; defined in Theme.cpp) ----------------------
// Strings are UTF-8; Painter decodes them to the Latin-1 glyphs (umlauts, sharp s, degree, micro).
extern const GFXfont* const FONT_BODY;   // FreeSans9pt8b: lists, instructions, captions
extern const GFXfont* const FONT_LABEL;  // FreeSansBold9pt8b: bar titles, labels, small values
extern const GFXfont* const FONT_TITLE;  // FreeSansBold12pt8b: card titles, medium values
extern const GFXfont* const FONT_VALUE;  // FreeSansBold18pt8b: values in editors and info cells
extern const GFXfont* const FONT_HERO;   // FreeSansBold24pt8b: the rate on the main screen
extern const GFXfont* const FONT_TINY;   // nullptr = built-in 6x8 font (CP437), dense service tables

// --- Metrics ---------------------------------------------------------------------------------
constexpr int16_t SCREEN_W = cfg::DISPLAY_NATIVE_H;  // landscape: 280 (1.69") or 320 (2.4")
constexpr int16_t SCREEN_H = 240;
constexpr int16_t STATUS_H = 30;
constexpr int16_t SOFTKEY_H = 30;
constexpr int16_t BODY_Y = STATUS_H;
constexpr int16_t BODY_H = SCREEN_H - STATUS_H - SOFTKEY_H;  // 180
constexpr int16_t MARGIN = 10;       // body side margin
constexpr int16_t CORNER_SAFE = 16;  // keep-out from the left/right edge in the top/bottom 30 px
constexpr int16_t RADIUS = 8;        // cards
constexpr int16_t ROW_H = 36;        // menu rows, 5 visible
constexpr int16_t GAP = 6;
constexpr int16_t CHIP_H = 20;       // key chips in the softkey bar
constexpr int16_t STROKE = 2;        // outlines of cards and selected items

// --- Timing ----------------------------------------------------------------------------------
constexpr uint16_t STATUS_REFRESH_MS = 1000;  // redraw even static screens this often
constexpr uint16_t MIN_FRAME_MS = 33;         // frame rate cap
constexpr uint16_t RUN_ANIM_MS = 200;         // running chevrons: one step per this time
constexpr uint16_t BUSY_ANIM_MS = 120;        // busy spinner in the status bar
constexpr uint16_t ALARM_FLASH_MS = 500;      // high alarm bar: on/off half period
constexpr uint16_t TOAST_MS = 1800;

}  // namespace theme
