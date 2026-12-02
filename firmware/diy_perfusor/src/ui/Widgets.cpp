#include "Widgets.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

using namespace theme;

namespace widgets {

namespace {

constexpr uint16_t SEPARATOR = mix(BAR_BG, LINE, 110);
constexpr uint16_t ROW_LINE = mix(BG, LINE, 80);

// NaN (a sensor fault, 0/0) counts as 0.
inline float clamp01(float v) { return !(v > 0) ? 0 : (v > 1 ? 1 : v); }

bool pairable(Key a, Key b) {
  return (a == Key::Up && b == Key::Down) || (a == Key::Down && b == Key::Up) ||
         (a == Key::Left && b == Key::Right) || (a == Key::Right && b == Key::Left);
}

constexpr int16_t PAIR_CHIP_W = 29;

int16_t singleChipWidth(Key k) {
  switch (k) {
    case Key::Ok: return 25;
    case Key::Syringe: return 28;
    case Key::StartStop: return 26;
    default: return 20;
  }
}

// Filled arrow triangle of a direction key, centred on (cx, cy).
void arrowGlyph(Painter& p, float cx, float cy, Key k, uint16_t color) {
  const float a = 4.6f, b = 3.2f;  // half width, half height
  Shape s(0, 0, 1);
  switch (k) {
    case Key::Up: s.tri(cx, cy - b, cx + a, cy + b, cx - a, cy + b, 0.4f); break;
    case Key::Down: s.tri(cx, cy + b, cx - a, cy - b, cx + a, cy - b, 0.4f); break;
    case Key::Left: s.tri(cx - b, cy, cx + b, cy - a, cx + b, cy + a, 0.4f); break;
    case Key::Right: s.tri(cx + b, cy, cx - b, cy + a, cx - b, cy - a, 0.4f); break;
    default: return;
  }
  s.draw(p, color);
}

// "OK" as vector letters: crisper and narrower than the 9 pt font.
void okGlyph(Painter& p, float cx, float cy, uint16_t color) {
  const float w = 1.8f, h = 4.4f;
  Shape(0, 0, 1)
      .ring(cx - 4.4f, cy, 3.6f, w)
      .line(cx + 2.4f, cy - h, cx + 2.4f, cy + h, w)
      .line(cx + 7.2f, cy - h, cx + 3, cy + 0.2f, w)
      .line(cx + 4.4f, cy - 1.3f, cx + 7.4f, cy + h, w)
      .draw(p, color);
}

void chipGlyph(Painter& p, const Rect& r, Key k, uint16_t fg) {
  const float cx = r.x + r.w / 2.0f, cy = r.y + r.h / 2.0f;
  switch (k) {
    case Key::Ok: okGlyph(p, cx - 0.5f, cy, fg); break;
    case Key::Syringe: drawIcon(p, Icon::Syringe, r.cx(), r.cy(), 20, fg); break;
    case Key::StartStop: drawIcon(p, Icon::PlayPause, r.cx(), r.cy(), 14, fg); break;
    default: arrowGlyph(p, cx, cy, k, fg); break;
  }
}

}  // namespace

uint16_t onColor(uint16_t bg) {
  const uint32_t r = ((bg >> 11) & 0x1F) * 255 / 31;
  const uint32_t g = ((bg >> 5) & 0x3F) * 255 / 63;
  const uint32_t b = (bg & 0x1F) * 255 / 31;
  const uint32_t lum = (r * 299 + g * 587 + b * 114) / 1000;
  return lum > 135 ? INK : TEXT;  // 135 keeps RUN (lum ~149) high-contrast INK (8.65:1, V1)
}

float animPhase(uint32_t periodMs) {
  if (periodMs == 0) return 0;
  return static_cast<float>(millis() % periodMs) / static_cast<float>(periodMs);
}

// --- Bars ----------------------------------------------------------------------------------------

int16_t runChevrons(Painter& p, int16_t x, int16_t cy, int16_t h, uint8_t phase, uint16_t color, uint16_t bg) {
  const float cw = h * 0.5f, half = h / 2.0f, pitch = cw + 3.0f, sw = 2.4f;
  const int bright = 3 - (phase % 4);  // the wave moves left, towards the needle
  for (int i = 0; i < 4; i++) {
    uint16_t c = mix(bg, color, 70);
    if (i == bright) c = color;
    else if (i == bright + 1) c = mix(bg, color, 150);
    const float x0 = x + 1.2f + i * pitch;
    Shape(0, 0, 1).line(x0 + cw, cy - half, x0, cy, sw).line(x0, cy, x0 + cw, cy + half, sw).draw(p, c);
  }
  return static_cast<int16_t>(3 * pitch + cw + 2.4f);
}

void busyDots(Painter& p, int16_t cx, int16_t cy, int16_t dot, uint8_t phase, uint16_t color, uint16_t bg) {
  const float pitch = dot * 1.9f;
  for (int i = 0; i < 3; i++) {
    const uint16_t c = (phase % 3) == i ? color : mix(bg, color, 90);
    p.disc(cx + (i - 1) * pitch, cy, dot / 2.0f, c);
  }
}

namespace {

constexpr int16_t RUN_CHEVRON_H = 13;
constexpr int16_t BADGE_GAP = 6;      // between the power badge and the speaker or the title
constexpr int16_t SPEAKER_SLOT = 22;  // crossed speaker (about 15 px) + gap to the title
constexpr int16_t PLUG_W = 10;        // the plug icon at 18 px is about 10 px wide
constexpr int16_t PLUG_OFF_W = 15;
constexpr int16_t BAT_W = 22, BAT_H = 11;
constexpr int16_t PCT_GAP = 2;        // narrow space between the number and "%"

// Width of the mode indicator at the left including its gap to the title.
int16_t modeWidth(StatusMode m) {
  switch (m) {
    case StatusMode::Running: {
      const float cw = RUN_CHEVRON_H * 0.5f;
      return static_cast<int16_t>(static_cast<int16_t>(3 * (cw + 3.0f) + cw + 2.4f) + 5);
    }
    case StatusMode::Paused: return 22;
    case StatusMode::Warning:
    case StatusMode::Alarm: return 26;
    case StatusMode::Service: return 25;
    case StatusMode::Busy: return 30;
    case StatusMode::None: break;
  }
  return 0;
}

bool hasPlug(PowerBadge b) { return b != PowerBadge::Battery && b != PowerBadge::UsbOnly; }
bool hasBattery(PowerBadge b) { return b != PowerBadge::Mains && b != PowerBadge::UsbOnly; }
bool hasPercent(const StatusPowerInfo& pw) {
  return (pw.badge == PowerBadge::Charging || pw.badge == PowerBadge::MainsIdle || pw.badge == PowerBadge::Battery) &&
         pw.percent >= 0;
}

int16_t percentWidth(Painter& p, int8_t pct) {
  char n[8];
  snprintf(n, sizeof n, "%d", pct);
  return static_cast<int16_t>(p.textWidth(n, FONT_BODY) + PCT_GAP + p.textWidth("%", FONT_BODY));
}

}  // namespace

int16_t powerBadgeWidth(Painter& p, const StatusPowerInfo& pw) {
  if (pw.badge == PowerBadge::UsbOnly) return PLUG_OFF_W;
  int16_t w = 0;
  if (hasPlug(pw.badge)) w = PLUG_W;
  if (hasBattery(pw.badge)) w = static_cast<int16_t>(w + (w ? 3 : 0) + BAT_W);
  if (hasPercent(pw)) w = static_cast<int16_t>(w + 3 + percentWidth(p, pw.percent));
  return w;
}

int16_t powerBadge(Painter& p, int16_t right, int16_t cy, const StatusPowerInfo& pw, uint16_t dim, uint16_t fg,
                   bool colored) {
  const int16_t w = powerBadgeWidth(p, pw);
  int16_t x = static_cast<int16_t>(right - w);
  if (pw.badge == PowerBadge::UsbOnly) {
    drawIcon(p, Icon::PlugOff, static_cast<int16_t>(x + PLUG_OFF_W / 2), cy, 18, colored ? fg : WARN);
    return w;
  }
  if (hasPlug(pw.badge)) {
    drawIcon(p, Icon::Plug, static_cast<int16_t>(x + PLUG_W / 2), cy, 18, colored ? fg : dim);
    x = static_cast<int16_t>(x + PLUG_W + 3);
  }
  uint16_t c = dim;
  if (pw.badge == PowerBadge::ChargeFault || pw.badge == PowerBadge::NoBattery || pw.tone == PowerTone::Low) c = WARN;
  if (pw.tone == PowerTone::Critical) c = ALARM_TEXT;
  if (colored) c = fg;
  if (hasBattery(pw.badge)) {
    const float frac = pw.badge == PowerBadge::NoBattery || pw.percent < 0 ? -1.0f : pw.percent / 100.0f;
    const bool bolt = pw.badge == PowerBadge::Charging;
    battery(p, Rect(x, static_cast<int16_t>(cy - BAT_H / 2), BAT_W, BAT_H), frac, c, bolt, colored ? fg : INFO);
    x = static_cast<int16_t>(x + BAT_W + 3);
  }
  if (hasPercent(pw)) {
    char n[8];
    snprintf(n, sizeof n, "%d", pw.percent);
    const int16_t nw = p.textWidth(n, FONT_BODY);
    const Rect band(x, static_cast<int16_t>(cy - STATUS_H / 2), static_cast<int16_t>(right - x), STATUS_H);
    p.text(band, n, FONT_BODY, c);
    p.text(Rect(static_cast<int16_t>(x + nw + PCT_GAP), band.y, static_cast<int16_t>(band.w - nw - PCT_GAP), band.h),
           "%", FONT_BODY, c);
  }
  return w;
}

void powerCorner(Painter& p, const StatusPowerInfo& pw) {
  powerBadge(p, static_cast<int16_t>(SCREEN_W - CORNER_SAFE), static_cast<int16_t>(STATUS_H / 2), pw, TEXT_DIM, TEXT,
             false);
}

int16_t statusTitleRoom(Painter& p, StatusMode mode) {
  StatusPowerInfo charging, onBattery;
  charging.badge = PowerBadge::Charging;
  charging.percent = 99;  // at most 99 % while charging (PowerManager)
  onBattery.badge = PowerBadge::Battery;
  onBattery.percent = 100;
  const int16_t a = powerBadgeWidth(p, charging), b = powerBadgeWidth(p, onBattery);
  const int16_t badge = a > b ? a : b;
  return static_cast<int16_t>(SCREEN_W - 2 * CORNER_SAFE - modeWidth(mode) - badge - BADGE_GAP - SPEAKER_SLOT);
}

void statusBar(Painter& p, const StatusInfo& s, const char* title) {
  const Rect r = STATUS_RECT;
  uint16_t bg = BAR_BG, fg = TEXT, dim = TEXT_DIM;
  const bool colored = s.alarm == StatusAlarm::High || s.alarm == StatusAlarm::Medium;
  if (s.alarm == StatusAlarm::High) {
    bg = s.flashOn ? ALARM : ALARM_DIM;
    dim = TEXT;
  } else if (s.alarm == StatusAlarm::Medium) {
    bg = WARN;
    fg = INK;
    dim = INK;
  }
  p.fill(r, bg);
  if (!colored) p.hline(0, static_cast<int16_t>(r.bottom() - 1), r.w, SEPARATOR);

  const int16_t cy = r.cy();
  const int16_t x0 = CORNER_SAFE;
  switch (s.mode) {
    case StatusMode::Running: runChevrons(p, x0, cy, RUN_CHEVRON_H, s.phase, colored ? fg : RUN, bg); break;
    case StatusMode::Paused: drawIcon(p, Icon::Pause, static_cast<int16_t>(x0 + 7), cy, 15, colored ? fg : WARN); break;
    case StatusMode::Warning:
      drawIcon(p, Icon::Warning, static_cast<int16_t>(x0 + 9), cy, 18, colored ? fg : WARN);
      break;
    case StatusMode::Alarm: drawIcon(p, Icon::Bell, static_cast<int16_t>(x0 + 9), cy, 18, colored ? fg : ALARM); break;
    case StatusMode::Service:
      drawIcon(p, Icon::Wrench, static_cast<int16_t>(x0 + 8), cy, 16, colored ? fg : INFO);
      break;
    case StatusMode::Busy:
      // Dot pitch 9.5, radius 2.5: centred at x + 12 the left dot starts exactly at CORNER_SAFE.
      busyDots(p, static_cast<int16_t>(x0 + 12), cy, 5, s.phase, colored ? fg : INFO, bg);
      break;
    case StatusMode::None:
      break;
  }
  const int16_t x = static_cast<int16_t>(x0 + modeWidth(s.mode));

  int16_t rx = static_cast<int16_t>(r.w - CORNER_SAFE);
  rx = static_cast<int16_t>(rx - powerBadge(p, rx, cy, s.power, dim, fg, colored) - BADGE_GAP);
  if (s.audioPaused) {
    drawIcon(p, Icon::BellOff, static_cast<int16_t>(rx - 8), cy, 17, colored ? fg : WARN);
    rx = static_cast<int16_t>(rx - SPEAKER_SLOT);
  } else if (s.muted) {
    drawIcon(p, Icon::SpeakerOff, static_cast<int16_t>(rx - 8), cy, 18, dim);
    rx = static_cast<int16_t>(rx - SPEAKER_SLOT);
  } else if (s.nightMode && !colored) {
    drawIcon(p, Icon::Moon, static_cast<int16_t>(rx - 8), cy, 15, INFO);
    rx = static_cast<int16_t>(rx - SPEAKER_SLOT);
  }
  // Title bold, regular if that is too wide, shortened only as the last resort.
  const char* t = s.title ? s.title : title;
  const int16_t room = static_cast<int16_t>(rx - x);  // the icon slots keep their own gap
  p.text(Rect(x, 0, room, r.h), t, p.textWidth(t, FONT_LABEL) <= room ? FONT_LABEL : FONT_BODY, fg);
}

int16_t keyChipWidth(Key key, Key key2) {
  if (key2 == Key::Count) return singleChipWidth(key);
  if (pairable(key, key2)) return PAIR_CHIP_W;
  return static_cast<int16_t>(singleChipWidth(key) + 3 + singleChipWidth(key2));
}

int16_t keyChip(Painter& p, int16_t x, int16_t cy, Key key, Key key2, bool primary) {
  const uint16_t bg = primary ? ACCENT : SURFACE_HI;
  const uint16_t fg = primary ? INK : TEXT;
  const int16_t y = static_cast<int16_t>(cy - CHIP_H / 2);
  if (key2 != Key::Count && pairable(key, key2)) {
    const Rect r(x, y, PAIR_CHIP_W, CHIP_H);
    p.panel(r, bg, 5);
    arrowGlyph(p, r.x + 8.5f, cy, key, fg);
    arrowGlyph(p, r.x + 20.5f, cy, key2, fg);
    return r.w;
  }
  const Rect r(x, y, singleChipWidth(key), CHIP_H);
  p.panel(r, bg, 5);
  chipGlyph(p, r, key, fg);
  if (key2 == Key::Count) return r.w;
  const Rect r2(r.right() + 3, y, singleChipWidth(key2), CHIP_H);
  p.panel(r2, bg, 5);
  chipGlyph(p, r2, key2, fg);
  return static_cast<int16_t>(r2.right() - x);
}

void softkeyBar(Painter& p, const Softkey* keys, uint8_t n, const char* hint) {
  const Rect r = SOFTKEY_RECT;
  p.fill(r, BAR_BG);
  p.hline(0, r.y, r.w, SEPARATOR);
  if (!keys || n == 0) {
    if (hint && *hint) p.text(r, hint, FONT_BODY, TEXT_DIM, Align::Center);
    return;
  }
  if (n > 4) n = 4;
  const Rect area(CORNER_SAFE, r.y, r.w - 2 * CORNER_SAFE, r.h);
  const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
  // A chip belongs to its label (3 px), groups stay clearly apart (14 px, at least 8 px when
  // that saves a label from being shortened).
  const int16_t labelGap = 3, minSpaceTight = 8;
  int16_t minSpace = 14;

  int16_t chipW[4], labelW[4];
  int16_t total = 0;
  for (uint8_t i = 0; i < n; i++) {
    chipW[i] = keyChipWidth(keys[i].key, keys[i].key2);
    labelW[i] = keys[i].label && *keys[i].label ? p.textWidth(keys[i].label, FONT_BODY) : 0;
    total = static_cast<int16_t>(total + chipW[i] + (labelW[i] ? labelGap + labelW[i] : 0));
  }
  // Too wide: an Up/Down chip loses its label first (its meaning is obvious on every screen),
  // then the longest label gets shorter step by step (it gets "..." when drawn).
  for (uint8_t i = 0; i < n && total + (n - 1) * minSpace > area.w; i++) {
    const bool upDown = (keys[i].key == Key::Up || keys[i].key == Key::Down) && pairable(keys[i].key, keys[i].key2);
    if (upDown && labelW[i]) {
      total = static_cast<int16_t>(total - labelW[i] - labelGap);
      labelW[i] = 0;
    }
  }
  while (n > 1 && minSpace > minSpaceTight && total + (n - 1) * minSpace > area.w) minSpace--;
  while (total + (n - 1) * minSpace > area.w) {
    uint8_t li = 0;
    for (uint8_t i = 1; i < n; i++)
      if (labelW[i] > labelW[li]) li = i;
    if (labelW[li] <= 12) break;
    labelW[li]--;
    total--;
  }
  int16_t content[4];
  bool equal = true;
  for (uint8_t i = 0; i < n; i++) {
    content[i] = static_cast<int16_t>(chipW[i] + (labelW[i] ? labelGap + labelW[i] : 0));
    if (content[i] + minSpace > area.w / n) equal = false;
  }
  // Equal cells, each centred, when every group fits its cell. Otherwise the spare space goes
  // mostly between the groups: gap = minSpace + extra / n, outer margins extra / 2n each.
  const int16_t extra = static_cast<int16_t>(max(0, area.w - total - (n - 1) * minSpace));
  const int16_t outer = static_cast<int16_t>(n > 1 ? extra / (2 * n) : (area.w - total) / 2);
  const int16_t between = static_cast<int16_t>(minSpace + (n > 1 ? extra / n : 0));
  int16_t x = static_cast<int16_t>(area.x + outer);
  for (uint8_t i = 0; i < n; i++) {
    const Softkey& k = keys[i];
    int16_t cx0 = x;
    if (equal) {
      const Rect cell = area.column(i, n);
      cx0 = static_cast<int16_t>(cell.x + (cell.w - content[i]) / 2);
    }
    keyChip(p, cx0, cy, k.key, k.key2, k.primary);
    if (labelW[i]) {
      const int16_t lx = static_cast<int16_t>(cx0 + chipW[i] + labelGap);
      p.text(Rect(lx, r.y, labelW[i] + 1, r.h), k.label, FONT_BODY, TEXT);
    }
    x = static_cast<int16_t>(x + content[i] + between);
  }
}

// --- Lists ---------------------------------------------------------------------------------------

void toggleSwitch(Painter& p, int16_t x, int16_t cy, bool on, bool enabled) {
  const Rect track(x, cy - 9, 34, 18);
  p.pill(track, on ? (enabled ? RUN : TEXT_FAINT) : LINE);
  p.disc(on ? track.right() - 9.0f : x + 9.0f, static_cast<float>(cy), 7.0f, on ? TEXT : TEXT_DIM);
}

void radioMark(Painter& p, int16_t cx, int16_t cy, bool on) {
  p.ring(cx, cy, 9, 2, on ? ACCENT : TEXT_DIM);
  if (on) p.disc(cx, cy, 4.5f, ACCENT);
}

namespace {

// Text area of a row between the icon (or radio mark) and the chevron or switch.
void rowTextArea(const Rect& r, Icon icon, RowKind kind, int16_t& x, int16_t& right) {
  x = static_cast<int16_t>(r.x + 12);
  if (kind == RowKind::Radio || icon != Icon::None) x = static_cast<int16_t>(x + 30);
  right = static_cast<int16_t>(r.right() - 10);
  if (kind == RowKind::Submenu) right = static_cast<int16_t>(right - 18);
  else if (kind == RowKind::Toggle) right = static_cast<int16_t>(right - 44);
}

constexpr int16_t DETAIL_GAP = 10;

}  // namespace

bool listRowFitsBold(Painter& p, const Rect& r, Icon icon, const char* label, const char* detail, RowKind kind) {
  if (!detail || !*detail) return true;
  int16_t x, right;
  rowTextArea(r, icon, kind, x, right);
  return p.textWidth(label, FONT_BODY) + DETAIL_GAP + p.textWidth(detail, FONT_LABEL) <= right - x;
}

void listRow(Painter& p, const Rect& r, Icon icon, const char* label, const char* detail, bool selected,
             RowKind kind, bool on, bool enabled, const GFXfont* detailFont, bool separator) {
  const int16_t cy = r.cy();
  if (selected) {
    p.panel(Rect(r.x, r.y + 2, r.w, r.h - 4), SURFACE_HI, 6);
    p.panel(Rect(r.x, r.y + 8, 4, r.h - 16), ACCENT, 2);
  } else if (separator) {
    p.hline(static_cast<int16_t>(r.x + 10), static_cast<int16_t>(r.bottom() - 1),
            static_cast<int16_t>(r.w - 20), ROW_LINE);
  }
  int16_t x, right;
  rowTextArea(r, icon, kind, x, right);
  const int16_t mark = static_cast<int16_t>(r.x + 22);
  if (kind == RowKind::Radio) radioMark(p, mark, cy, on);
  else if (icon != Icon::None) drawIcon(p, icon, mark, cy, 20, enabled ? INFO : TEXT_FAINT);
  const int16_t edge = static_cast<int16_t>(r.right() - 10);
  if (kind == RowKind::Submenu) drawIcon(p, Icon::Chevron, static_cast<int16_t>(edge - 5), cy, 14, selected ? TEXT : TEXT_DIM);
  else if (kind == RowKind::Toggle) toggleSwitch(p, static_cast<int16_t>(edge - 34), cy, on, enabled);

  const bool hasDetail = detail && *detail;
  const GFXfont* df = detailFont;
  if (!df) {
    df = kind == RowKind::Value && listRowFitsBold(p, r, icon, label, detail, kind) ? FONT_LABEL : FONT_BODY;
  }
  const uint16_t dc = !enabled ? TEXT_FAINT : (kind == RowKind::Value || kind == RowKind::Toggle ? INFO : TEXT_DIM);
  const int16_t avail = static_cast<int16_t>(right - x);
  int16_t lw = p.textWidth(label, FONT_BODY);
  int16_t dw = hasDetail ? p.textWidth(detail, df) : 0;
  const int16_t gap = hasDetail ? DETAIL_GAP : 0;
  if (lw + gap + dw > avail) {
    // Share the space: the label keeps at least 60 %.
    const int16_t keep = static_cast<int16_t>((avail - gap) * 6 / 10);
    if (dw > avail - gap - keep)
      dw = max<int16_t>(static_cast<int16_t>(avail - gap - keep), static_cast<int16_t>(avail - gap - lw));
    lw = static_cast<int16_t>(avail - gap - dw);
  }
  if (dw > 0) p.text(Rect(right - dw, r.y, dw, r.h), detail, df, dc, Align::Right);
  p.text(Rect(x, r.y, lw, r.h), label, FONT_BODY, enabled ? TEXT : TEXT_FAINT);
}

void scrollBar(Painter& p, const Rect& track, int first, int visible, int total) {
  if (total <= visible || visible <= 0) return;
  p.pill(track, SURFACE);
  const int th = max(14, track.h * visible / total);
  const int ty = track.y + (track.h - th) * first / max(1, total - visible);
  p.pill(Rect(track.x, ty, track.w, th), TEXT_FAINT);
}

// --- Progress and measurement --------------------------------------------------------------------

void progressBar(Painter& p, const Rect& r, float fraction, uint16_t color, uint16_t track) {
  p.pill(r, track);
  const int16_t fw = static_cast<int16_t>(r.w * clamp01(fraction) + 0.5f);
  if (fw > 0) p.pill(Rect(r.x, r.y, max(fw, r.h), r.h), color);
}

void busyBar(Painter& p, const Rect& r, float phase, uint16_t color) {
  p.pill(r, SURFACE);
  const float bw = r.w * 0.3f;
  const float pos = -bw + (r.w + bw) * (phase - floorf(phase));
  const int16_t x0 = static_cast<int16_t>(pos < 0 ? 0 : pos);
  const int16_t x1 = static_cast<int16_t>(pos + bw > r.w ? r.w : pos + bw);
  if (x1 - x0 >= 2) p.pill(Rect(r.x + x0, r.y, x1 - x0, r.h), color);
}

void pressureGauge(Painter& p, const Rect& r, float fraction, GaugeState state) {
  const int n = r.w >= 90 ? 10 : 8;
  const int markW = 3, gap = 2;
  const int segW = (r.w - markW - 4 - gap * (n - 1)) / n;
  int lit = 0;
  if (fraction > 0) lit = static_cast<int>(ceilf(fraction * n - 0.001f));
  if (lit > n) lit = n;
  int x = r.x;
  for (int i = 0; i < n; i++) {
    uint16_t zone = i < n * 6 / 10 ? RUN : (i < n * 8 / 10 ? WARN : ALARM);
    uint16_t c = zone;
    if (state == GaugeState::Warning && zone == RUN) c = WARN;
    if (state == GaugeState::Alarm) c = ALARM;
    // Unlit segments: a subtly muted tint of their zone (V5: gentle adjustment from 95 to 78).
    p.panel(Rect(x, r.y, segW, r.h), i < lit ? c : mix(SURFACE, zone, 78), 2);
    x += segW + gap;
  }
  // Alarm limit mark at the right end, a little taller than the segments.
  p.panel(Rect(x + 2 - gap, r.y - 3, markW, r.h + 6), state == GaugeState::Alarm ? ALARM : TEXT_DIM, 1);
}

void syringe(Painter& p, const Rect& r, float fill, uint16_t liquid, bool dim) {
  const bool unknown = !(fill >= 0);  // also NaN
  const float f = unknown ? 0.6f : clamp01(fill);
  const float W = r.w, H = r.h;
  const float cy = r.y + H / 2.0f;
  const float bh = roundf(H * 0.6f);                    // barrel outer height
  const float by = roundf(cy - bh / 2);
  const float needleW = roundf(W * 0.11f);
  const float hubW = roundf(W * 0.055f);
  const float flangeW = max(3.0f, roundf(W * 0.028f));
  const float plateW = max(4.0f, roundf(W * 0.04f));
  // The plunger rod travels less than the stopper, so the barrel can stay long.
  const float barrelL = roundf((W - needleW - hubW - flangeW - plateW - 3) / 1.42f);
  const float extMax = W - needleW - hubW - barrelL - flangeW - plateW - 3;
  const float t = max(2.0f, roundf(H / 26.0f));         // glass wall
  const uint16_t glass = dim ? TEXT_FAINT : TEXT_DIM;
  const uint16_t metal = dim ? LINE : TEXT_FAINT;
  const uint16_t liq = dim ? mix(BG, liquid, 120) : liquid;

  const float bx = r.x + needleW + hubW;               // barrel left
  const float bxr = bx + barrelL;                      // barrel right
  // Needle and luer cone
  const float nw = max(1.5f, H / 30.0f);
  p.line(r.x + 1.0f, cy, bx - hubW + 1, cy, nw, metal);
  {
    const float h0 = bh * 0.18f, h1 = bh * 0.34f;
    const float xy[8] = {bx - hubW, cy - h0, bx + 1, cy - h1, bx + 1, cy + h1, bx - hubW, cy + h0};
    Shape(0, 0, 1).poly(xy, 4, 0.5f).draw(p, glass);
  }
  // Barrel interior
  const Rect inner(static_cast<int>(bx + t), static_cast<int>(by + t), static_cast<int>(barrelL - 2 * t),
                   static_cast<int>(bh - 2 * t));
  p.fill(inner, mix(BG, SURFACE, 140));
  const float stopperW = max(4.0f, roundf(bh * 0.2f));
  const float travel = inner.w - stopperW;
  const float sx = inner.x + roundf(f * travel);       // stopper left = end of the liquid
  if (unknown) {
    // Hatched: content unknown
    for (int16_t yy = inner.y; yy < inner.bottom(); yy++)
      for (int16_t xx = inner.x; xx < static_cast<int16_t>(sx); xx++)
        if (((xx + yy) % 7) < 2) p.blendPixel(xx, yy, LINE, 255);
  } else if (sx > inner.x) {
    const Rect liqR(inner.x, inner.y, static_cast<int>(sx - inner.x), inner.h);
    p.fill(liqR, liq);
    p.fill(Rect(liqR.x, liqR.y + 2, liqR.w, max(1, inner.h / 9)), mix(liq, TEXT, 90));  // highlight
  }
  // Graduation ticks along the top of the barrel
  for (int k = 1; k < 10; k++) {
    const int16_t tx = static_cast<int16_t>(inner.x + roundf(k * travel / 10.0f + stopperW / 2));
    const int16_t th = static_cast<int16_t>(k % 5 == 0 ? inner.h * 0.38f : inner.h * 0.22f);
    p.vline(tx, inner.y, th, mix(BG, glass, tx < sx && !unknown ? 160 : 110));
  }
  // Stopper (rubber) with two ribs
  const Rect st(static_cast<int>(sx), inner.y, static_cast<int>(stopperW), inner.h);
  p.fill(st, RUBBER);
  p.vline(static_cast<int16_t>(st.x + 1), st.y, st.h, mix(RUBBER, BG, 120));
  p.vline(static_cast<int16_t>(st.right() - 2), st.y, st.h, mix(RUBBER, BG, 120));
  // Glass outline and finger flange
  p.frame(Rect(static_cast<int>(bx), static_cast<int>(by), static_cast<int>(barrelL), static_cast<int>(bh)),
          glass, static_cast<int16_t>(t + 1), static_cast<int16_t>(t));
  const float fh = bh * 1.5f;
  p.panel(Rect(static_cast<int>(bxr - 1), static_cast<int>(cy - fh / 2), static_cast<int>(flangeW),
               static_cast<int>(fh)), glass, 1);
  // Rod and thumb plate
  const float plateX = bxr + flangeW + 2 + roundf(f * extMax);
  const float rodH = max(3.0f, roundf(bh * 0.2f));
  p.fill(Rect(st.right(), static_cast<int>(cy - rodH / 2), static_cast<int>(plateX - st.right()),
              static_cast<int>(rodH)), RUBBER);
  const float ph = bh * 1.1f;
  p.panel(Rect(static_cast<int>(plateX), static_cast<int>(cy - ph / 2), static_cast<int>(plateW),
               static_cast<int>(ph)), dim ? LINE : RUBBER, 1);
  p.frame(Rect(static_cast<int>(plateX), static_cast<int>(cy - ph / 2), static_cast<int>(plateW),
               static_cast<int>(ph)), glass, 1, 1);
  if (unknown) {
    const Rect q(inner.x, inner.y, static_cast<int>(sx - inner.x), inner.h);
    p.text(q, "?", inner.h >= 26 ? FONT_TITLE : FONT_LABEL, TEXT, Align::Center);
  }
}

// --- Cards and text ------------------------------------------------------------------------------

void card(Painter& p, const Rect& r, uint16_t bg) { p.panel(r, bg, RADIUS); }

Rect titledCard(Painter& p, const Rect& r, Icon icon, const char* title, uint16_t accent, bool solid) {
  const int16_t hh = 40;
  p.panel(r, SURFACE, RADIUS);
  uint16_t titleC = TEXT, iconC = accent;
  if (solid) {
    p.panel(Rect(r.x, r.y, r.w, hh), accent, RADIUS);
    p.fill(Rect(r.x, r.y + hh - RADIUS, r.w, RADIUS), accent);
    titleC = iconC = onColor(accent);
  }
  int16_t x = static_cast<int16_t>(r.x + 12);
  if (icon != Icon::None) {
    drawIcon(p, icon, static_cast<int16_t>(x + 12), static_cast<int16_t>(r.y + hh / 2), 24, iconC);
    x = static_cast<int16_t>(x + 31);
  }
  // 12 pt bold, then 9 pt bold, then 9 pt regular; shortened only as the last resort.
  const int16_t room = static_cast<int16_t>(r.right() - 10 - x);
  const GFXfont* f = p.textWidth(title, FONT_TITLE) <= room   ? FONT_TITLE
                     : p.textWidth(title, FONT_LABEL) <= room ? FONT_LABEL
                                                              : FONT_BODY;
  p.text(Rect(x, r.y, room, hh), title, f, titleC);
  if (!solid) p.hline(static_cast<int16_t>(r.x + 12), static_cast<int16_t>(r.y + hh), static_cast<int16_t>(r.w - 24), LINE);
  return Rect(r.x + 12, r.y + hh + 8, r.w - 24, r.h - hh - 16);
}

namespace {

// Number runs ("12.5", "1:05", "--") use the big font, words and spaces ("h", " min", "< ") the
// small one. A text without any digit is all big ("Off").
bool numberChar(char c) {
  return (c >= '0' && c <= '9') || c == ',' || c == '.' || c == ':' || c == '-' || c == '+';
}

bool hasDigit(const char* s) {
  for (; s && *s; s++)
    if (*s >= '0' && *s <= '9') return true;
  return false;
}

// Calls fn(start, len, big) for every run of the text.
template <class Fn>
void forRuns(const char* s, Fn fn) {
  if (!s) return;
  const bool mixed = hasDigit(s);
  while (*s) {
    const bool big = !mixed || numberChar(*s);
    size_t len = 0;
    while (s[len] && (!mixed || numberChar(s[len]) == big)) len++;
    fn(s, len, big);
    s += len;
  }
}

}  // namespace

int16_t mixedWidth(Painter& p, const char* text, const GFXfont* bigFont, const GFXfont* smallFont) {
  int16_t w = 0;
  forRuns(text, [&](const char* s, size_t len, bool b) {
    w = static_cast<int16_t>(w + p.textWidth(s, len, b ? bigFont : smallFont));
  });
  return w;
}

int16_t mixedText(Painter& p, int16_t x, int16_t baseline, const char* text, const GFXfont* bigFont, const GFXfont* smallFont,
                  uint16_t color, uint16_t smallColor, Align a) {
  const int16_t w = mixedWidth(p, text, bigFont, smallFont);
  if (a == Align::Center) x = static_cast<int16_t>(x - w / 2);
  else if (a == Align::Right) x = static_cast<int16_t>(x - w);
  char run[32];
  forRuns(text, [&](const char* s, size_t len, bool b) {
    const size_t n = len < sizeof(run) - 1 ? len : utf8::clip(s, sizeof(run) - 1);
    memcpy(run, s, n);
    run[n] = '\0';
    p.textAt(x, baseline, run, b ? bigFont : smallFont, b ? color : smallColor);
    x = static_cast<int16_t>(x + p.textWidth(run, b ? bigFont : smallFont));
  });
  return w;
}

int16_t valueWithUnitWidth(Painter& p, const char* value, const GFXfont* valueFont, const char* unit,
                           const GFXfont* unitFont) {
  int16_t w = mixedWidth(p, value, valueFont, unitFont);
  if (unit && *unit) w = static_cast<int16_t>(w + 4 + p.textWidth(unit, unitFont));
  return w;
}

int16_t valueWithUnit(Painter& p, int16_t x, int16_t baseline, const char* value, const GFXfont* valueFont,
                      uint16_t valueColor, const char* unit, const GFXfont* unitFont, uint16_t unitColor,
                      Align a) {
  const int16_t w = valueWithUnitWidth(p, value, valueFont, unit, unitFont);
  if (a == Align::Center) x = static_cast<int16_t>(x - w / 2);
  else if (a == Align::Right) x = static_cast<int16_t>(x - w);
  const int16_t vw = mixedText(p, x, baseline, value, valueFont, unitFont, valueColor, unitColor);
  if (unit && *unit) p.textAt(static_cast<int16_t>(x + vw + 4), baseline, unit, unitFont, unitColor);
  return w;
}

void infoCell(Painter& p, const Rect& r, const char* caption, const char* value, const char* unit,
              uint16_t color, const GFXfont* font, bool background) {
  if (background) p.panel(r, SURFACE, RADIUS);
  const Rect in = r.inset(10, 0);
  const int16_t capBase = static_cast<int16_t>(r.y + 6 + p.capHeight(FONT_BODY));
  p.text(Rect(in.x, r.y + 6, in.w, p.capHeight(FONT_BODY)), caption, FONT_BODY, TEXT_DIM);
  const int16_t base = static_cast<int16_t>(r.bottom() - 8);
  // Largest font that fits, unless one was given.
  const GFXfont* f = font;
  if (!f) {
    const GFXfont* fonts[3] = {FONT_VALUE, FONT_TITLE, FONT_LABEL};
    f = FONT_LABEL;
    for (const GFXfont* c : fonts) {
      if (base - p.capHeight(c) - capBase >= 4 && valueWithUnitWidth(p, value, c, unit, FONT_BODY) <= in.w) {
        f = c;
        break;
      }
    }
  }
  valueWithUnit(p, in.x, base, value, f, color, unit, FONT_BODY, TEXT_DIM);
}

void valueCard(Painter& p, const Rect& r, Icon icon, const char* label, const char* value, const char* unit,
               bool selected, const char* tag, uint16_t valueColor, uint16_t tagColor) {
  p.panel(r, selected ? SURFACE_HI : SURFACE, RADIUS);
  if (selected) p.frame(r, ACCENT, RADIUS, STROKE);
  int16_t x = static_cast<int16_t>(r.x + 12);
  if (icon != Icon::None) {
    drawIcon(p, icon, static_cast<int16_t>(x + 11), r.cy(), 22, INFO);
    x = static_cast<int16_t>(x + 32);
  }
  // The label is never shortened: the value takes the largest font that fits beside it.
  const bool hasTag = tag && *tag;
  const int16_t lw = max(p.textWidth(label, FONT_LABEL), hasTag ? p.textWidth(tag, FONT_BODY) : static_cast<int16_t>(0));
  const int16_t room = static_cast<int16_t>(r.right() - 12 - x - lw - 6);
  const GFXfont* fonts[3] = {FONT_VALUE, FONT_TITLE, FONT_LABEL};
  const GFXfont* f = FONT_LABEL;
  for (const GFXfont* c : fonts) {
    if (valueWithUnitWidth(p, value, c, unit, FONT_BODY) <= room) {
      f = c;
      break;
    }
  }
  const int16_t base = static_cast<int16_t>(r.cy() + p.capHeight(f) / 2);
  valueWithUnit(p, static_cast<int16_t>(r.right() - 12), base, value, f, valueColor, unit, FONT_BODY, TEXT_DIM,
                Align::Right);
  const int16_t labelW = static_cast<int16_t>(r.right() - 12 - x);
  if (hasTag) {
    p.textAt(x, static_cast<int16_t>(r.cy() - 3), label, FONT_LABEL, TEXT);
    p.text(Rect(x, r.cy() + 2, labelW, 18), tag, FONT_BODY, tagColor);
  } else {
    p.text(Rect(x, r.y, labelW, r.h), label, FONT_LABEL, TEXT);
  }
}

namespace {

// Bold if it fits, else regular (then shortened by Painter::text).
const GFXfont* stripFont(Painter& p, const char* text, int16_t room) {
  return p.textWidth(text, FONT_LABEL) <= room ? FONT_LABEL : FONT_BODY;
}

}  // namespace

void banner(Painter& p, const Rect& r, Icon icon, const char* text, uint16_t fg, uint16_t bg) {
  p.panel(r, bg, 6);
  const int16_t is = static_cast<int16_t>(min<int16_t>(18, r.h - 8));
  const int16_t iw = icon != Icon::None ? static_cast<int16_t>(is + 8) : 0;
  const int16_t avail = static_cast<int16_t>(r.w - 20);
  const GFXfont* f = stripFont(p, text, static_cast<int16_t>(avail - iw));
  const int16_t tw = p.textWidth(text, f);
  const int16_t x = static_cast<int16_t>(iw + tw <= avail ? r.x + (r.w - iw - tw) / 2 : r.x + 10);
  if (iw) drawIcon(p, icon, static_cast<int16_t>(x + is / 2), r.cy(), is, fg);
  p.text(Rect(x + iw, r.y, r.right() - 10 - x - iw, r.h), text, f, fg);
}

void labelBar(Painter& p, const Rect& r, const char* text, Icon icon, uint16_t bg) {
  p.panel(r, bg, 4);
  const bool calm = bg == INFO_BG;
  if (calm) p.frame(r, mix(INFO_BG, INFO, 80), 4, 1);
  const uint16_t fg = calm ? TEXT : onColor(bg);
  const uint16_t ic = calm ? INFO : fg;
  int16_t x = static_cast<int16_t>(r.x + 8);
  if (icon != Icon::None) {
    const int16_t is = static_cast<int16_t>(min<int16_t>(18, r.h - 6));
    drawIcon(p, icon, static_cast<int16_t>(x + is / 2), r.cy(), is, ic);
    x = static_cast<int16_t>(x + is + 6);
  }
  const int16_t room = static_cast<int16_t>(r.right() - 8 - x);
  p.text(Rect(x, r.y, room, r.h), text, stripFont(p, text, room), fg);
}

void iconBadge(Painter& p, int16_t cx, int16_t cy, int16_t d, Icon icon, uint16_t fg, uint16_t bg) {
  p.disc(cx, cy, d / 2.0f, bg);
  drawIcon(p, icon, cx, cy, static_cast<int16_t>(d * 0.56f), fg);
}

void checkRow(Painter& p, const Rect& r, const char* label, CheckState st, const char* detail) {
  const int16_t cx = static_cast<int16_t>(r.x + 11), cy = r.cy();
  switch (st) {
    case CheckState::Ok: iconBadge(p, cx, cy, 22, Icon::Check, RUN, RUN_BG); break;
    case CheckState::Warn: iconBadge(p, cx, cy, 22, Icon::Warning, WARN, WARN_BG); break;
    case CheckState::Fail: iconBadge(p, cx, cy, 22, Icon::Cross, ALARM, ALARM_BG); break;
    case CheckState::Pending:
      p.ring(cx, cy, 10, 2, SURFACE_HI);
      busyDots(p, cx, cy, 3, static_cast<uint8_t>(millis() / BUSY_ANIM_MS), TEXT_DIM, BG);
      break;
  }
  const int16_t x = static_cast<int16_t>(r.x + 32);
  int16_t right = r.right();
  if (detail && *detail) {
    // The label keeps its full width when possible, the detail takes the rest (at least 40 %).
    const int16_t avail = static_cast<int16_t>(right - x - 8);
    const int16_t lw = p.textWidth(label, FONT_BODY);
    int16_t dw = p.textWidth(detail, FONT_BODY);
    if (lw + dw > avail) dw = max<int16_t>(static_cast<int16_t>(avail - lw), static_cast<int16_t>(avail * 4 / 10));
    const uint16_t dc = st == CheckState::Fail ? ALARM : (st == CheckState::Warn ? WARN : TEXT_DIM);
    p.text(Rect(right - dw, r.y, dw, r.h), detail, FONT_BODY, dc, Align::Right);
    right = static_cast<int16_t>(right - dw - 8);
  }
  p.text(Rect(x, r.y, right - x, r.h), label, FONT_BODY, st == CheckState::Pending ? TEXT_DIM : TEXT);
}

void battery(Painter& p, const Rect& r, float fraction, uint16_t color, bool bolt) {
  battery(p, r, fraction, color, bolt, color);
}

void battery(Painter& p, const Rect& r, float fraction, uint16_t color, bool bolt, uint16_t boltColor) {
  const float h = r.h, nub = r.w / 12.0f > 2.0f ? r.w / 12.0f : 2.0f;
  const float bw = r.w - nub - 1.0f;
  const float t = h / 9.0f > 1.4f ? h / 9.0f : 1.4f;  // outline
  const float gap = t > 2.0f ? t * 0.6f : 1.0f;
  const float cx = bw / 2, top = h * 0.08f, bot = h * 0.92f, wd = h * 0.42f;
  const float b[12] = {cx + wd * 0.25f, top, cx - wd * 0.55f, h * 0.55f, cx - wd * 0.02f, h * 0.55f,
                       cx - wd * 0.25f, bot, cx + wd * 0.55f, h * 0.45f, cx + wd * 0.02f, h * 0.45f};
  const bool ownBolt = bolt && boltColor != color;
  {
    Shape s(r.x, r.y, 1.0f);
    s.boxOutline(0, 0, bw, h, h / 5.0f, t).box(bw + 1.0f, h * 0.3f, nub, h * 0.4f, nub / 3.0f);
    const float ix = t + gap, iy = t + gap, iw = bw - 2 * (t + gap), ih = h - 2 * (t + gap);
    if (fraction < 0.0f) {
      s.line(bw * 0.38f, h / 2, bw * 0.62f, h / 2, t);
    } else {
      const float f = fraction > 1.0f ? 1.0f : fraction;
      if (f > 0.0f) s.box(ix, iy, iw * f < t ? t : iw * f, ih, h / 12.0f);
    }
    if (bolt) {
      s.cut().poly(b, 6, t * 0.9f).add();
      if (!ownBolt) s.poly(b, 6, 0.0f);
    }
    s.draw(p, color);
  }
  if (ownBolt) Shape(r.x, r.y, 1.0f).poly(b, 6, 0.0f).draw(p, boltColor);
}

void stepDots(Painter& p, int16_t cx, int16_t cy, uint8_t n, uint8_t current) {
  if (n == 0) return;
  const int16_t dot = 8, pill = 22, gap = 7;
  const int16_t total = static_cast<int16_t>((n - 1) * (dot + gap) + pill);
  int16_t x = static_cast<int16_t>(cx - total / 2);
  for (uint8_t i = 0; i < n; i++) {
    if (i == current) {
      p.pill(Rect(x, cy - dot / 2, pill, dot), ACCENT);
      x = static_cast<int16_t>(x + pill + gap);
    } else {
      p.disc(x + dot / 2.0f, static_cast<float>(cy), dot / 2.0f, i < current ? TEXT_DIM : SURFACE_HI);
      x = static_cast<int16_t>(x + dot + gap);
    }
  }
}

uint16_t tintFor(uint16_t color) {
  switch (color) {
    case ALARM: return ALARM_BG;
    case WARN: return WARN_BG;
    case RUN: return RUN_BG;
    case INFO: return INFO_BG;
    case ACCENT: return ACCENT_BG;
    default: return mix(BG, color, 60);
  }
}

void toast(Painter& p, const char* msg, uint16_t color, Icon icon, bool top) {
  if (!msg) msg = "";
  const int16_t pad = 16;
  const int16_t iw = icon != Icon::None ? 26 : 0;
  const int16_t maxW = static_cast<int16_t>(SCREEN_W - 2 * MARGIN);
  const int16_t room = static_cast<int16_t>(maxW - iw - 2 * pad);
  // One line (bold if it fits) in a pill; a longer message wraps to two lines in a rounded box.
  const GFXfont* f = stripFont(p, msg, room);
  const int16_t tw = p.textWidth(msg, f);
  const bool twoLines = tw > room;
  const int16_t lh = 18;
  const int16_t h = twoLines ? 52 : 34;
  const int16_t w = twoLines ? maxW : static_cast<int16_t>(tw + iw + 2 * pad);
  const int16_t rad = twoLines ? 14 : static_cast<int16_t>(h / 2);
  const Rect r((SCREEN_W - w) / 2, top ? BODY_RECT.y + 8 : SOFTKEY_RECT.y - 8 - h, w, h);
  p.panel(r.offset(0, 2), mix(BG, 0x0000, 160), rad);  // shadow
  p.panel(r, tintFor(color), rad);
  p.frame(r, color, rad, 2);
  int16_t x = static_cast<int16_t>(r.x + pad);
  if (iw) {
    drawIcon(p, icon, static_cast<int16_t>(x + 9), r.cy(), 18, color);
    x = static_cast<int16_t>(x + iw);
  }
  const int16_t tr = static_cast<int16_t>(r.right() - pad - x);
  if (!twoLines) {
    p.text(Rect(x, r.y, tr, r.h), msg, f, TEXT);
    return;
  }
  const int16_t th = p.measureBox(tr, msg, FONT_BODY, lh);
  const int16_t used = min<int16_t>(th, static_cast<int16_t>(p.capHeight(FONT_BODY) + p.descent(FONT_BODY) + lh));
  p.textBox(Rect(x, r.y + (r.h - used) / 2, tr, used), msg, FONT_BODY, TEXT, Align::Left, lh);
}

}  // namespace widgets
