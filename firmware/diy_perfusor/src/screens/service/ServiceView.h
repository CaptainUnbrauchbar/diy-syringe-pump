#pragma once
#include <stddef.h>
#include <stdint.h>
#include "../../ui/Painter.h"
#include "../../ui/Widgets.h"

// Drawing and key helpers shared by the service screens.
namespace service {

// Service wrench in the status bar (an alarm keeps its own indicator).
void serviceStatus(StatusInfo& s);

// One row of a readout table.
struct InfoRow {
  const char* label;
  const char* value;
  uint16_t color;
};
// Card with label/value rows and thin separators (like the about screen). The value is bold when
// it fits beside the label, else regular.
void infoTable(Painter& p, const Rect& r, const InfoRow* rows, uint8_t n);

// Title in FONT_TITLE (bold 9 pt when too wide), centred in r, optionally after an icon badge.
void headline(Painter& p, const Rect& r, const char* text, Icon icon = Icon::None, uint16_t color = theme::TEXT);

// Word-wrapped dim text, centred.
void hint(Painter& p, const Rect& r, const char* text, uint16_t color = theme::TEXT_DIM);

// Card for a screen that cannot run now: icon and title in the header, the explanation below.
void noticeCard(Painter& p, const Rect& body, Icon icon, uint16_t color, const char* title, const char* message,
                const char* detail = nullptr);

// Big number with its unit centred on cx (FONT_HERO, FONT_VALUE when wider than w).
void bigValue(Painter& p, int16_t cx, int16_t baseline, int16_t w, const char* value, const char* unit,
              uint16_t color);

// Status dot of a switch or LED: filled when on.
void dot(Painter& p, int16_t cx, int16_t cy, int16_t r, bool on, uint16_t color);

// Signed number with a decimal comma and an optional unit: "+0,25 mm", "-1,3 %".
const char* fmtSigned(char* buf, size_t n, float v, uint8_t decimals, const char* unit);

// Up/Down with hold acceleration like the value editor: x1, x10 after 1.5 s, x100 after 3 s.
// step() gives the signed change for a Press or Repeat of Up/Down (0 for other events); larger
// steps snap the value to their grid (see apply()).
class HoldStep {
public:
  float step(const KeyEvent& e, float base);
  // value + step, snapped to the step grid when accelerating, clamped to [lo, hi].
  static float apply(float value, float step, float base, float lo, float hi);

private:
  uint32_t pressedAt_ = 0;
};

}  // namespace service
