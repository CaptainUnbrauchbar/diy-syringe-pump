#include "InfusionView.h"
#include <math.h>
#include <stdio.h>
#include "../app/Context.h"
#include "../ui/Format.h"
#include "../ui/Icons.h"
#include "../ui/Theme.h"

using namespace theme;

namespace infusion_view {

const char* syringeLabel(char* buf, size_t n, float capacityMl) {
  char v[16];
  const bool whole = fabsf(capacityMl - roundf(capacityMl)) < 0.05f;
  snprintf(buf, n, "Spritze %s ml", whole ? fmtNumber(v, sizeof(v), capacityMl, 0) : fmtVolumeNum(v, sizeof(v), capacityMl));
  return buf;
}

const char* volumeText(char* buf, size_t n, float ml, uint8_t decimals) {
  char v[16];
  snprintf(buf, n, "%s ml", fmtNumber(v, sizeof(v), ml, decimals));
  return buf;
}

Pressure pressure(const Context& ctx) {
  Pressure r;
  r.gauge = true;
  r.state = widgets::GaugeState::Normal;
  r.fraction = ctx.pump.pressureFraction();
  r.word = "normal";
  r.color = RUN;
  switch (ctx.pump.pressureState()) {
    case OcclusionState::Normal: break;
    case OcclusionState::Warning:
      r.state = widgets::GaugeState::Warning;
      r.word = "erhöht";
      r.color = WARN;
      break;
    case OcclusionState::Occlusion:
    case OcclusionState::HardLimit:
      r.state = widgets::GaugeState::Alarm;
      r.word = "zu hoch";
      r.color = ALARM;
      break;
    case OcclusionState::SensorFault:
      r.gauge = false;
      r.word = "gestört";
      r.color = ALARM;
      return r;
  }
  if (!ctx.loadCell.calibrated()) {  // no force reading: no occlusion alarm either (V3: clear amber warning)
    r.gauge = false;
    r.word = "Kein Alarm";
    r.color = WARN;
  }
  return r;
}

void holdCard(Painter& p, const Rect& r, const char* caption, const char* capText, float ml, float fraction,
              uint16_t color, bool active, uint8_t decimals) {
  widgets::card(p, r, active ? widgets::tintFor(color) : SURFACE);
  if (active) p.frame(r, color, RADIUS, STROKE);
  const Rect top(r.x + 14, r.y + 7, r.w - 28, 18);
  p.text(top, caption, FONT_BODY, TEXT_DIM);
  if (capText && *capText) p.text(top, capText, FONT_BODY, TEXT_DIM, Align::Right);
  char v[16];
  const int16_t valBase = static_cast<int16_t>(r.h <= 92 ? r.y + 60 : r.y + 66);
  widgets::valueWithUnit(p, r.cx(), valBase, fmtNumber(v, sizeof(v), ml, decimals), FONT_HERO,
                         active ? color : TEXT, "ml", FONT_TITLE, TEXT_DIM, Align::Center);
  widgets::progressBar(p, Rect(r.x + 14, r.bottom() - 16, r.w - 28, 8), fraction, color,
                       active ? mix(BG, color, 70) : SURFACE_HI);
}

void holdHint(Painter& p, const Rect& r, const char* text, uint16_t color) {
  const int16_t chipW = widgets::keyChipWidth(Key::Right);
  const int16_t tw = p.textWidth(text, FONT_LABEL);
  const int16_t w = static_cast<int16_t>(chipW + 6 + tw);
  const int16_t x = static_cast<int16_t>(r.x + (r.w - w) / 2);
  widgets::keyChip(p, x, r.cy(), Key::Right, Key::Count, true);
  p.text(Rect(x + chipW + 6, r.y, r.right() - x - chipW - 6, r.h), text, FONT_LABEL, color);
}

void iconLine(Painter& p, const Rect& r, Icon icon, const char* text, uint16_t color) {
  const int16_t is = 18;
  const int16_t tw = p.textWidth(text, FONT_LABEL);
  const int16_t x = static_cast<int16_t>(r.x + (r.w - is - 6 - tw) / 2);
  drawIcon(p, icon, static_cast<int16_t>(x + is / 2), r.cy(), is, color);
  p.text(Rect(x + is + 6, r.y, r.right() - x - is - 6, r.h), text, FONT_LABEL, color);
}

void detailLine(Painter& p, const Rect& r, const char* caption, const char* value, uint16_t color) {
  p.text(r, caption, FONT_BODY, TEXT_DIM);
  p.text(r, value, FONT_LABEL, color, Align::Right);
}

void wizardDots(Painter& p, const Rect& body, WizardStep step) {
  widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 10), static_cast<uint8_t>(WizardStep::Count),
                    static_cast<uint8_t>(step));
}

}  // namespace infusion_view
