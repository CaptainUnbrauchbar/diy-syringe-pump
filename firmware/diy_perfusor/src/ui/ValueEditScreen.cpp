#include "ValueEditScreen.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <utility>
#include "Format.h"
#include "ScreenManager.h"

using namespace theme;

namespace {

constexpr uint32_t FAST_MS = 1500;     // x10 after holding this long
constexpr uint32_t FASTER_MS = 3000;   // x100

// Value just below v when moving down, so a decade boundary uses the finer step.
inline float probe(float v, int8_t dir) { return dir < 0 ? v - 1e-4f : v; }

// Range labels under the slider: trailing zeros beyond the first decimal go ("0,10" -> "0,1"), so
// the ends read like the values elsewhere.
void trimZeros(char* s) {
  char* comma = strchr(s, ',');
  if (!comma) return;
  char* end = s + strlen(s);
  while (end > comma + 2 && end[-1] == '0') *--end = '\0';
}

}  // namespace

// --- Spec helpers ----------------------------------------------------------------------------

float ValueEditScreen::rateStep(float mlH, int8_t dir) { return valueGrid(probe(mlH, dir)); }

float ValueEditScreen::volumeStep(float ml, int8_t dir) { return valueGrid(probe(ml, dir)); }

float ValueEditScreen::minuteStep(float min, int8_t dir) {
  const float x = probe(min, dir);
  return x < 60 ? 1.0f : (x < 600 ? 5.0f : 15.0f);
}

float ValueEditScreen::stepOf(const Spec& s, float v, int8_t dir) {
  const float st = s.stepFn ? s.stepFn(v, dir) : s.step;
  return st > 0 ? st : 1.0f;
}

uint8_t ValueEditScreen::decimalsOf(const Spec& s, float v) {
  if (s.decimals != AUTO_DECIMALS) return s.decimals;
  const float st = stepOf(s, v, 1);
  return st >= 0.999f ? 0 : (st >= 0.0999f ? 1 : (st >= 0.00999f ? 2 : 3));
}

const char* ValueEditScreen::formatValue(char* buf, size_t n, const Spec& s, float v, bool withUnit) {
  if (n == 0) return buf;
  if (s.offLabel && fabsf(v - s.offValue) < 1e-4f) {
    snprintf(buf, n, "%s", s.offLabel);
    return buf;
  }
  if (s.format) s.format(buf, n, v);
  else fmtNumber(buf, n, v, decimalsOf(s, v));
  if (withUnit && s.unit && *s.unit) {
    const size_t len = strlen(buf);
    if (len + 1 < n) snprintf(buf + len, n - len, " %s", s.unit);
  }
  return buf;
}

// --- Screen ----------------------------------------------------------------------------------

void ValueEditScreen::open(ScreenManager& ui, const Spec& spec, Done onDone) {
  spec_ = spec;
  if (!isOff(spec_.value)) spec_.value = constrain(spec_.value, spec_.min, spec_.max);
  done_ = std::move(onDone);
  // The ones digit first (the hours with a clock), within the digits of this value and range.
  const int8_t hi = highestPos();
  const int8_t lo = lowestPos(isOff(spec_.value) ? spec_.min : spec_.value);
  pos_ = static_cast<int8_t>(spec_.clock && hi >= 2 ? 2 : 0);
  if (pos_ < lo) pos_ = lo;
  if (pos_ > hi) pos_ = hi;
  if (ui.contains(this)) {
    ui.popTo(this);
    invalidate();
  } else {
    ui.push(this);
  }
}

bool ValueEditScreen::isOff(float v) const {
  return spec_.offLabel && fabsf(v - spec_.offValue) < 1e-4f;
}

void ValueEditScreen::change(int8_t dir, float mult, bool press) {
  const Spec& s = spec_;
  const float v = s.value;
  const bool offBelow = s.offLabel && s.offValue < s.min;
  const bool offAbove = s.offLabel && s.offValue > s.max;
  float nv;
  if (isOff(v) && (offBelow || offAbove)) {
    if (offBelow && dir > 0) nv = s.min;
    else if (offAbove && dir < 0) nv = s.max;
    else return;
  } else {
    const float base = stepOf(s, v, dir);
    const float st = base * mult;
    // Next point of the grid of the current step in the direction of travel (even jumps).
    if (dir > 0) nv = (floorf(v / st + 1e-4f) + 1) * st;
    else nv = (ceilf(v / st - 1e-4f) - 1) * st;
    const float eps = base * 0.01f;
    // The off stop is only entered by a single press at the end of the range, never while holding.
    if (nv < s.min) nv = (offBelow && press && v <= s.min + eps) ? s.offValue : s.min;
    if (nv > s.max) nv = (offAbove && press && v >= s.max - eps) ? s.offValue : s.max;
  }
  if (nv != v) {
    spec_.value = nv;
    invalidate();
    if (spec_.onChange) spec_.onChange(nv);
  }
}

// --- Digit by digit ----------------------------------------------------------------------------

int8_t ValueEditScreen::lowestPos(float v) const {
  const Spec& s = spec_;
  if (s.clock) return 0;
  if (s.stepFn) return static_cast<int8_t>(-decimalsOf(s, v));  // the display grid of Format
  const float st = s.step > 0 ? s.step : 1.0f;
  return static_cast<int8_t>(floorf(log10f(st) + 1e-4f));      // 0.5 -> tenths (in steps of 0.5)
}

int8_t ValueEditScreen::highestPos() const {
  const Spec& s = spec_;
  if (s.clock) return static_cast<int8_t>(s.max >= 600 ? 3 : (s.max >= 60 ? 2 : (s.max >= 10 ? 1 : 0)));
  const float a = fmaxf(fabsf(s.min), fabsf(s.max));
  const int8_t hi = static_cast<int8_t>(a >= 1.0f ? floorf(log10f(a) + 1e-4f) : 0);
  const int8_t lo = lowestPos(s.min);
  return hi > lo ? hi : lo;
}

float ValueEditScreen::posStep(int8_t pos) const {
  const Spec& s = spec_;
  if (s.clock) {
    static const float MINUTES[4] = {1, 10, 60, 600};
    return MINUTES[pos < 0 ? 0 : (pos > 3 ? 3 : pos)];
  }
  float d = 1.0f;
  for (int8_t i = 0; i < pos; i++) d *= 10.0f;
  for (int8_t i = 0; i > pos; i--) d /= 10.0f;
  if (!s.stepFn && s.step > d) d = s.step;  // a step of 0.5 on the tenths
  return d;
}

void ValueEditScreen::changeDigit(int8_t dir, bool press) {
  const Spec& s = spec_;
  const float v = s.value;
  const bool offBelow = s.offLabel && s.offValue < s.min;
  const bool offAbove = s.offLabel && s.offValue > s.max;
  float nv;
  if (isOff(v) && (offBelow || offAbove)) {
    if (offBelow && dir > 0) nv = s.min;
    else if (offAbove && dir < 0) nv = s.max;
    else return;
  } else {
    nv = v + dir * posStep(pos_);
    // Back onto the grid of the spec (float noise, the finer grid below 1).
    const float grid = s.clock ? 1.0f : (s.stepFn ? s.stepFn(nv, dir) : s.step);
    if (grid > 0) nv = roundf(nv / grid) * grid;
    const float eps = stepOf(s, v, dir) * 0.01f;
    // Past the range: to its end; the off stop only by a single press from the end itself.
    if (nv < s.min) nv = (offBelow && press && v <= s.min + eps && nv < s.min - eps) ? s.offValue : s.min;
    if (nv > s.max) nv = (offAbove && press && v >= s.max - eps && nv > s.max + eps) ? s.offValue : s.max;
  }
  if (nv != v) {
    spec_.value = nv;
    const int8_t lo = lowestPos(isOff(nv) ? s.min : nv);
    if (pos_ < lo) pos_ = lo;  // 0,99 -> 1,0: the hundredths are gone
    invalidate();
    if (spec_.onChange) spec_.onChange(nv);
  }
}

bool ValueEditScreen::digitKey(const KeyEvent& e) {
  if (e.key == Key::Left || e.key == Key::Right) {
    // At an off stop ("Ganze Spritze", "Aus") there are no digits to step through: short Left cancels directly (I3).
    if (e.key == Key::Left && (e.action == KeyAction::Long || (e.action == KeyAction::Press && isOff(spec_.value)))) {
      done_ = nullptr;
      manager()->pop();
      return true;
    }
    if (e.action == KeyAction::Press && !isOff(spec_.value)) {
      const int8_t to = static_cast<int8_t>(pos_ + (e.key == Key::Left ? 1 : -1));
      if (to <= highestPos() && to >= lowestPos(spec_.value)) {
        pos_ = to;
        invalidate();
      }
    }
    return true;  // also Long/Repeat of Right and Repeat of Left: never "hold = home"
  }
  if (e.key == Key::Up || e.key == Key::Down) {
    const int8_t dir = e.key == Key::Up ? 1 : -1;
    if (e.action == KeyAction::Press) changeDigit(dir, true);
    else if (e.action == KeyAction::Long || e.action == KeyAction::Repeat) changeDigit(dir, false);
    return true;
  }
  return false;
}

void ValueEditScreen::digitText(char* buf, size_t n, int16_t& sel) const {
  const Spec& s = spec_;
  const float v = s.value;
  if (s.clock) {
    const uint32_t m = static_cast<uint32_t>(v + 0.5f);
    const unsigned h = static_cast<unsigned>(m / 60), mm = static_cast<unsigned>(m % 60);
    char hours[8];
    snprintf(hours, sizeof hours, pos_ == 3 && h < 10 ? "%02u" : "%u", h);
    snprintf(buf, n, "%s h %02u min", hours, mm);
    const int16_t hl = static_cast<int16_t>(strlen(hours));
    static const int8_t AT[4] = {4, 3, -1, -2};  // minutes after "<h> h ", hours from their end
    sel = static_cast<int16_t>(hl + AT[pos_ < 0 ? 0 : (pos_ > 3 ? 3 : pos_)]);
    return;
  }
  char num[24];
  fmtNumber(num, sizeof num, v, decimalsOf(s, v));
  const bool neg = num[0] == '-';
  const char* digits = num + (neg ? 1 : 0);
  const char* comma = strchr(digits, ',');
  const int16_t intDigits = static_cast<int16_t>(comma ? comma - digits : static_cast<int16_t>(strlen(digits)));
  const int16_t zeros = static_cast<int16_t>(pos_ >= intDigits ? pos_ + 1 - intDigits : 0);
  size_t k = 0;
  if (neg && k + 1 < n) buf[k++] = '-';
  for (int16_t i = 0; i < zeros && k + 1 < n; i++) buf[k++] = '0';
  snprintf(buf + k, n - k, "%s", digits);
  const int16_t commaAt = static_cast<int16_t>((neg ? 1 : 0) + zeros + intDigits);
  sel = static_cast<int16_t>(pos_ >= 0 ? commaAt - 1 - pos_ : commaAt - pos_);
}

void ValueEditScreen::drawDigits(Painter& p, const Rect& box) {
  const Spec& s = spec_;
  char num[32];
  int16_t sel = 0;
  digitText(num, sizeof num, sel);
  const char* unit = s.clock ? "" : s.unit;
  const GFXfont* f =
      widgets::valueWithUnitWidth(p, num, FONT_HERO, unit, FONT_TITLE) <= box.w - 24 ? FONT_HERO : FONT_VALUE;
  const int16_t w = widgets::valueWithUnitWidth(p, num, f, unit, FONT_TITLE);
  const int16_t x0 = static_cast<int16_t>(box.cx() - w / 2);
  const int16_t cap = p.capHeight(f);
  const int16_t base = static_cast<int16_t>(box.cy() + cap / 2);
  widgets::valueWithUnit(p, x0, base, num, f, TEXT, unit, FONT_TITLE, TEXT_DIM, Align::Left);

  // The selected digit: light on an accent field, the up/down marks above and below it.
  char prefix[32];
  const size_t len = static_cast<size_t>(sel > 0 ? sel : 0);
  memcpy(prefix, num, len);
  prefix[len] = '\0';
  const int16_t px = static_cast<int16_t>(x0 + (len ? widgets::mixedWidth(p, prefix, f, FONT_TITLE) : 0));
  const char digit[2] = {num[sel], '\0'};
  const int16_t dw = p.textWidth(digit, f);
  p.panel(Rect(px - 2, base - cap - 5, dw + 4, cap + 10), ACCENT, 4);
  p.textAt(px, base, digit, f, BG);

  const float v = s.value;
  const float eps = stepOf(s, v, 1) * 0.01f;
  const bool offBelow = s.offLabel && s.offValue < s.min;
  const bool offAbove = s.offLabel && s.offValue > s.max;
  const bool canUp = v < s.max - eps || offAbove;
  const bool canDown = v > s.min + eps || offBelow;
  const float ax = px + dw / 2.0f;
  const uint16_t on = TEXT_DIM, dimC = mix(SURFACE, TEXT_FAINT, 110);
  p.triangle(ax, box.y + 6.0f, ax + 6, box.y + 12.0f, ax - 6, box.y + 12.0f, canUp ? on : dimC);
  p.triangle(ax, box.bottom() - 6.0f, ax - 6, box.bottom() - 12.0f, ax + 6, box.bottom() - 12.0f, canDown ? on : dimC);
}

// --- Keys ------------------------------------------------------------------------------------

bool ValueEditScreen::onKey(const KeyEvent& e) {
  if (spec_.digits && e.key != Key::Ok) return digitKey(e);
  if (e.key == Key::Up || e.key == Key::Down) {
    const int8_t dir = e.key == Key::Up ? 1 : -1;
    if (e.action == KeyAction::Press) {
      pressedAt_ = millis();
      change(dir, 1, true);
    } else if (e.action == KeyAction::Long || e.action == KeyAction::Repeat) {
      const uint32_t held = millis() - pressedAt_;
      change(dir, held >= FASTER_MS ? 100.0f : (held >= FAST_MS ? 10.0f : 1.0f), false);
    }
    return true;
  }
  if (e.key == Key::Ok) {
    if (e.action == KeyAction::Press) {
      Done done = std::move(done_);
      const float v = spec_.value;
      manager()->pop();
      if (done) done(v);
    }
    return true;
  }
  return false;  // Left = cancel (default back)
}

float ValueEditScreen::sliderPos(const Spec& s, float v) {
  if (s.max <= s.min) return 0;
  // Wide ranges (rates 0.1 ... 1200) on a log scale, so small values still move the knob.
  if (s.min > 0 && s.max / s.min >= 100 && v > 0) return logf(v / s.min) / logf(s.max / s.min);
  return (v - s.min) / (s.max - s.min);
}

void ValueEditScreen::draw(Painter& p, const Rect& body) {
  const Spec& s = spec_;
  const float v = s.value;
  const bool off = isOff(v);
  const bool offBelow = s.offLabel && s.offValue < s.min;
  const bool offAbove = s.offLabel && s.offValue > s.max;
  const bool caption = s.caption && *s.caption;
  const bool digits = s.digits && !off;
  const int16_t shorter = digits ? 14 : 0;  // room for the cancel hint at the bottom

  int16_t y = static_cast<int16_t>(body.y + (digits ? 10 : 14));
  if (caption) {
    p.text(Rect(body.x + MARGIN, body.y + 6, body.w - 2 * MARGIN, 20), s.caption, FONT_BODY, TEXT_DIM, Align::Center);
    y = static_cast<int16_t>(body.y + 32);
  }
  const Rect box(body.x + 28, y, body.w - 56, (caption ? 86 : 98) - shorter);
  p.panel(box, SURFACE, 12);
  p.frame(box, ACCENT, 12, 2);
  if (digits) {  // hold Left = cancel (only when digit navigation is active; TEXT_DIM for AA contrast, V1)
    const char* hint = "halten: Abbrechen";
    const int16_t cw = widgets::keyChipWidth(Key::Left);
    const int16_t hw = static_cast<int16_t>(cw + 4 + p.textWidth(hint, FONT_BODY));
    const int16_t hx = static_cast<int16_t>(body.cx() - hw / 2), hcy = static_cast<int16_t>(body.bottom() - 11);
    widgets::keyChip(p, hx, hcy, Key::Left);
    p.text(Rect(hx + cw + 4, hcy - 10, hw - cw - 4, 20), hint, FONT_BODY, TEXT_DIM);
  }

  // Up / down marks: dim when that direction is at its end.
  const float eps = stepOf(s, v, 1) * 0.01f;
  if (digits) {
    drawDigits(p, box);
  } else {
    const bool canUp = off ? offBelow : (v < s.max - eps || offAbove);
    const bool canDown = off ? offAbove : (v > s.min + eps || offBelow);
    const float ax = box.x + box.w / 2.0f;
    const uint16_t on = TEXT_DIM, dimC = mix(SURFACE, TEXT_FAINT, 110);
    p.triangle(ax, box.y + 8.0f, ax + 7, box.y + 14.0f, ax - 7, box.y + 14.0f, canUp ? on : dimC);
    p.triangle(ax, box.bottom() - 8.0f, ax - 7, box.bottom() - 14.0f, ax + 7, box.bottom() - 14.0f, canDown ? on : dimC);

    char num[32];
    if (off) {
      const GFXfont* f = p.textWidth(s.offLabel, FONT_VALUE) <= box.w - 24 ? FONT_VALUE : FONT_TITLE;
      p.text(box.inset(12, 0), s.offLabel, f, TEXT, Align::Center);
    } else {
      formatValue(num, sizeof(num), s, v, false);
      const GFXfont* f =
          widgets::valueWithUnitWidth(p, num, FONT_HERO, s.unit, FONT_TITLE) <= box.w - 24 ? FONT_HERO : FONT_VALUE;
      const int16_t base = static_cast<int16_t>(box.cy() + p.capHeight(f) / 2);
      widgets::valueWithUnit(p, box.cx(), base, num, f, TEXT, s.unit, FONT_TITLE, TEXT_DIM, Align::Center);
    }
  }

  // Slider with the range below it
  const Rect track(box.x + 6, box.bottom() + (digits ? 16 : 20), box.w - 12, 6);
  float frac = off ? (offBelow ? 0.0f : 1.0f) : sliderPos(s, v);
  frac = constrain(frac, 0.0f, 1.0f);
  widgets::progressBar(p, track, frac, ACCENT, SURFACE_HI);
  p.disc(track.x + frac * track.w, track.y + track.h / 2.0f, 7, TEXT);

  char lo[24], hi[32];
  formatValue(lo, sizeof(lo), s, s.min, false);
  formatValue(hi, sizeof(hi), s, s.max, false);
  if (!s.format) {
    trimZeros(lo);
    trimZeros(hi);
  }
  if (s.unit && *s.unit) {
    const size_t len = strlen(hi);
    if (len + 1 < sizeof(hi)) snprintf(hi + len, sizeof(hi) - len, " %s", s.unit);
  }
  const Rect labels(track.x - 4, track.bottom() + (digits ? 5 : 8), track.w + 8, 20);
  p.text(labels.leftPart(labels.w / 2), lo, FONT_BODY, TEXT_DIM, Align::Left);
  p.text(labels.rightPart(labels.w / 2), hi, FONT_BODY, TEXT_DIM, Align::Right);
}

uint8_t ValueEditScreen::softkeys(Softkey* out, uint8_t max) const {
  // Left = back/cancel or digit navigation, Right = confirm (I1, I3).
  const char* ok = spec_.okLabel && *spec_.okLabel ? spec_.okLabel : "OK";
  if (spec_.digits && !isOff(spec_.value))
    return setSoftkeys(out, max, {{Key::Left, "Stelle", false, Key::Right}, {Key::Ok, ok, true}});
  return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, ok, true}});
}
