#include "ServiceView.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include "../../ui/Format.h"
#include "../../ui/Icons.h"
#include "../../ui/Theme.h"

using namespace theme;

namespace service {

namespace {
constexpr uint32_t FAST_MS = 1500;    // x10 after holding this long
constexpr uint32_t FASTER_MS = 3000;  // x100
}  // namespace

void serviceStatus(StatusInfo& s) {
  if (s.alarm == StatusAlarm::None) s.mode = StatusMode::Service;
}

void infoTable(Painter& p, const Rect& r, const InfoRow* rows, uint8_t n) {
  widgets::card(p, r);
  if (n == 0) return;
  const Rect list = r.inset(0, 3);
  for (uint8_t i = 0; i < n; i++) {
    const Rect row = list.row(i, n);
    if (i > 0) p.hline(static_cast<int16_t>(row.x + 12), row.y, static_cast<int16_t>(row.w - 24), mix(SURFACE, LINE, 140));
    const Rect t = row.inset(12, 0);
    const char* value = rows[i].value ? rows[i].value : "";
    const int16_t lw = p.textWidth(rows[i].label, FONT_BODY);
    const GFXfont* vf = lw + 10 + p.textWidth(value, FONT_LABEL) <= t.w ? FONT_LABEL : FONT_BODY;
    const int16_t vw = static_cast<int16_t>(t.w - lw - 10);  // the label is never shortened
    p.text(Rect(t.x, t.y, lw + 1, t.h), rows[i].label, FONT_BODY, TEXT);
    p.text(Rect(t.right() - vw, t.y, vw, t.h), value, vf, rows[i].color, Align::Right);
  }
}

void headline(Painter& p, const Rect& r, const char* text, Icon icon, uint16_t color) {
  const int16_t badge = icon == Icon::None ? 0 : 24;
  const int16_t gap = badge ? 7 : 0;
  const int16_t room = static_cast<int16_t>(r.w - badge - gap);
  const GFXfont* f = p.textWidth(text, FONT_TITLE) <= room ? FONT_TITLE : FONT_LABEL;
  int16_t tw = p.textWidth(text, f);
  if (tw > room) tw = room;
  const int16_t x = static_cast<int16_t>(r.x + (r.w - badge - gap - tw) / 2);
  if (badge) widgets::iconBadge(p, static_cast<int16_t>(x + badge / 2), r.cy(), badge, icon, color, widgets::tintFor(color));
  p.text(Rect(x + badge + gap, r.y, tw, r.h), text, f, TEXT);
}

void hint(Painter& p, const Rect& r, const char* text, uint16_t color) {
  p.textBox(r, text, FONT_BODY, color, Align::Center);
}

void noticeCard(Painter& p, const Rect& body, Icon icon, uint16_t color, const char* title, const char* message,
                const char* detail) {
  const Rect c = widgets::titledCard(p, Rect(body.x + MARGIN, body.y + 8, body.w - 2 * MARGIN, body.h - 16), icon,
                                     title, color);
  const int16_t h = p.textBox(c, message, FONT_BODY, TEXT);
  if (detail && *detail) p.textBox(Rect(c.x, c.y + h + 8, c.w, c.h - h - 8), detail, FONT_BODY, TEXT_DIM);
}

void bigValue(Painter& p, int16_t cx, int16_t baseline, int16_t w, const char* value, const char* unit,
              uint16_t color) {
  const GFXfont* f = widgets::valueWithUnitWidth(p, value, FONT_HERO, unit, FONT_TITLE) <= w ? FONT_HERO : FONT_VALUE;
  widgets::valueWithUnit(p, cx, baseline, value, f, color, unit, FONT_TITLE, TEXT_DIM, Align::Center);
}

void dot(Painter& p, int16_t cx, int16_t cy, int16_t r, bool on, uint16_t color) {
  if (on) {
    p.disc(cx, cy, r, color);
  } else {
    p.ring(cx, cy, r - 0.5f, 2, LINE);
  }
}

const char* fmtSigned(char* buf, size_t n, float v, uint8_t decimals, const char* unit) {
  char num[20];
  fmtNumber(num, sizeof(num), fabsf(v), decimals);
  float half = 0.5f;
  for (uint8_t i = 0; i < decimals; i++) half *= 0.1f;
  const char* sign = fabsf(v) < half ? "" : (v < 0 ? "-" : "+");
  if (unit && *unit) snprintf(buf, n, "%s%s %s", sign, num, unit);
  else snprintf(buf, n, "%s%s", sign, num);
  return buf;
}

float HoldStep::step(const KeyEvent& e, float base) {
  if (e.key != Key::Up && e.key != Key::Down) return 0.0f;
  const float sign = e.key == Key::Up ? 1.0f : -1.0f;
  if (e.action == KeyAction::Press) {
    pressedAt_ = millis();
    return sign * base;
  }
  if (e.action != KeyAction::Repeat) return 0.0f;
  const uint32_t held = millis() - pressedAt_;
  const float mult = held >= FASTER_MS ? 100.0f : (held >= FAST_MS ? 10.0f : 1.0f);
  return sign * base * mult;
}

float HoldStep::apply(float value, float step, float base, float lo, float hi) {
  float v = value + step;
  const float st = fabsf(step);
  if (st > base * 1.5f) v = roundf(v / st) * st;  // accelerated: land on the coarser grid
  if (v < lo) v = lo;
  if (v > hi) v = hi;
  return v;
}

}  // namespace service
