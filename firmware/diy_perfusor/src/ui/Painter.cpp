#include "Painter.h"
#include <math.h>
#include <string.h>
#include "Theme.h"

namespace {

constexpr int16_t CLASSIC_W = 6;  // built-in font: 5x7 glyph in a 6x8 cell
constexpr int16_t CLASSIC_H = 7;
constexpr size_t LINE_BUF = 96;   // longest line of wrapped text (bytes)
constexpr float BIG = 1e9f;
constexpr float DEG = 0.017453293f;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }

uint16_t blend565(uint16_t bg, uint16_t fg, uint8_t a) { return theme::mix(bg, fg, a); }

}  // namespace

// --- Rect ------------------------------------------------------------------------------------

Rect Rect::column(int i, int n, int gap) const {
  if (n <= 0) return *this;
  const int cw = (w - gap * (n - 1)) / n;
  const int cx0 = x + i * (cw + gap);
  const int cwi = i == n - 1 ? right() - cx0 : cw;
  return Rect(cx0, y, cwi, h);
}

Rect Rect::row(int i, int n, int gap) const {
  if (n <= 0) return *this;
  const int rh = (h - gap * (n - 1)) / n;
  const int ry0 = y + i * (rh + gap);
  const int rhi = i == n - 1 ? bottom() - ry0 : rh;
  return Rect(x, ry0, w, rhi);
}

// --- Shape -----------------------------------------------------------------------------------

Shape::Store Shape::store_;
bool Shape::busy_ = false;
uint16_t Shape::nestErrors_ = 0;

Shape::Shape(float originX, float originY, float scale)
    : st_(nullptr), ox_(originX), oy_(originY), scale_(scale) {
  if (busy_) {  // another Shape is alive: it owns the storage
    nestErrors_++;
    return;
  }
  busy_ = true;
  st_ = &store_;
}

Shape::~Shape() {
  if (st_) busy_ = false;
}

Shape::Prim* Shape::next(Kind k, float bx0, float by0, float bx1, float by1) {
  if (!st_ || n_ >= MAX_PRIMS) return nullptr;
  Prim& p = st_->prims[n_++];
  p.kind = k;
  p.cut = cut_;
  p.first = 0;
  p.count = 0;
  // Bounding box in pixels plus one pixel for the anti-aliased edge.
  p.x0 = ox_ + bx0 * scale_ - 1.0f;
  p.y0 = oy_ + by0 * scale_ - 1.0f;
  p.x1 = ox_ + bx1 * scale_ + 1.0f;
  p.y1 = oy_ + by1 * scale_ + 1.0f;
  return &p;
}

Shape& Shape::line(float x0, float y0, float x1, float y1, float width) {
  const float r = width / 2;
  Prim* p = next(Kind::Line, minf(x0, x1) - r, minf(y0, y1) - r, maxf(x0, x1) + r, maxf(y0, y1) + r);
  if (p) {
    p->a[0] = x0; p->a[1] = y0; p->a[2] = x1; p->a[3] = y1; p->a[4] = r;
  }
  return *this;
}

Shape& Shape::circle(float cx, float cy, float r) {
  Prim* p = next(Kind::Circle, cx - r, cy - r, cx + r, cy + r);
  if (p) {
    p->a[0] = cx; p->a[1] = cy; p->a[2] = r;
  }
  return *this;
}

Shape& Shape::ring(float cx, float cy, float r, float width) {
  const float o = r + width / 2;
  Prim* p = next(Kind::Ring, cx - o, cy - o, cx + o, cy + o);
  if (p) {
    p->a[0] = cx; p->a[1] = cy; p->a[2] = r; p->a[3] = width / 2;
  }
  return *this;
}

Shape& Shape::arc(float cx, float cy, float r, float width, float startDeg, float sweepDeg) {
  const float o = r + width / 2;
  Prim* p = next(Kind::Arc, cx - o, cy - o, cx + o, cy + o);
  if (p) {
    while (startDeg < 0) startDeg += 360;
    while (startDeg >= 360) startDeg -= 360;
    p->a[0] = cx; p->a[1] = cy; p->a[2] = r; p->a[3] = width / 2;
    p->a[4] = startDeg; p->a[5] = sweepDeg;
    // Centres of the round caps
    p->a[6] = cx + r * cosf(startDeg * DEG); p->a[7] = cy + r * sinf(startDeg * DEG);
    p->a[8] = cx + r * cosf((startDeg + sweepDeg) * DEG); p->a[9] = cy + r * sinf((startDeg + sweepDeg) * DEG);
  }
  return *this;
}

Shape& Shape::box(float x, float y, float w, float h, float radius) {
  Prim* p = next(Kind::Box, x, y, x + w, y + h);
  if (p) {
    p->a[0] = x + w / 2; p->a[1] = y + h / 2; p->a[2] = w / 2; p->a[3] = h / 2;
    p->a[4] = minf(radius, minf(w, h) / 2);
  }
  return *this;
}

Shape& Shape::boxOutline(float x, float y, float w, float h, float radius, float width) {
  Prim* p = next(Kind::BoxOutline, x, y, x + w, y + h);
  if (p) {
    p->a[0] = x + w / 2; p->a[1] = y + h / 2; p->a[2] = w / 2; p->a[3] = h / 2;
    p->a[4] = minf(radius, minf(w, h) / 2);
    p->a[5] = width / 2;
  }
  return *this;
}

Shape& Shape::poly(const float* xy, uint8_t n, float round) {
  if (!st_ || n < 3 || nPts_ + n > MAX_POINTS) return *this;
  float bx0 = xy[0], by0 = xy[1], bx1 = xy[0], by1 = xy[1];
  for (uint8_t i = 1; i < n; i++) {
    bx0 = minf(bx0, xy[2 * i]); bx1 = maxf(bx1, xy[2 * i]);
    by0 = minf(by0, xy[2 * i + 1]); by1 = maxf(by1, xy[2 * i + 1]);
  }
  Prim* p = next(Kind::Poly, bx0 - round, by0 - round, bx1 + round, by1 + round);
  if (p) {
    p->first = nPts_;
    p->count = n;
    p->a[0] = round;
    memcpy(&st_->pts[nPts_ * 2], xy, sizeof(float) * 2 * n);
    nPts_ = static_cast<uint8_t>(nPts_ + n);
  }
  return *this;
}

Shape& Shape::tri(float x0, float y0, float x1, float y1, float x2, float y2, float round) {
  const float xy[6] = {x0, y0, x1, y1, x2, y2};
  return poly(xy, 3, round);
}

Shape& Shape::cut() {
  cut_ = true;
  return *this;
}

Shape& Shape::add() {
  cut_ = false;
  return *this;
}

float Shape::distance(const Prim& pr, float u, float v) const {
  const float* a = pr.a;
  switch (pr.kind) {
    case Kind::Line: {
      const float pax = u - a[0], pay = v - a[1];
      const float bax = a[2] - a[0], bay = a[3] - a[1];
      const float bb = bax * bax + bay * bay;
      const float h = bb > 0 ? clampf((pax * bax + pay * bay) / bb, 0, 1) : 0;
      const float dx = pax - bax * h, dy = pay - bay * h;
      return sqrtf(dx * dx + dy * dy) - a[4];
    }
    case Kind::Circle: {
      const float dx = u - a[0], dy = v - a[1];
      return sqrtf(dx * dx + dy * dy) - a[2];
    }
    case Kind::Ring: {
      const float dx = u - a[0], dy = v - a[1];
      return fabsf(sqrtf(dx * dx + dy * dy) - a[2]) - a[3];
    }
    case Kind::Arc: {
      const float dx = u - a[0], dy = v - a[1];
      float ang = atan2f(dy, dx) / DEG;
      if (ang < 0) ang += 360;
      float rel = ang - a[4];
      if (rel < 0) rel += 360;
      if (rel <= a[5]) return fabsf(sqrtf(dx * dx + dy * dy) - a[2]) - a[3];
      // Outside the sweep: distance to the round caps at both ends.
      const float d0 = sqrtf((u - a[6]) * (u - a[6]) + (v - a[7]) * (v - a[7]));
      const float d1 = sqrtf((u - a[8]) * (u - a[8]) + (v - a[9]) * (v - a[9]));
      return minf(d0, d1) - a[3];
    }
    case Kind::Box:
    case Kind::BoxOutline: {
      const float r = a[4];
      const float qx = fabsf(u - a[0]) - a[2] + r;
      const float qy = fabsf(v - a[1]) - a[3] + r;
      const float mx = maxf(qx, 0), my = maxf(qy, 0);
      const float d = sqrtf(mx * mx + my * my) + minf(maxf(qx, qy), 0) - r;
      if (pr.kind == Kind::Box) return d;
      return fabsf(d + a[5]) - a[5];
    }
    case Kind::Poly: {
      const float* p = &st_->pts[pr.first * 2];
      const uint8_t n = pr.count;
      float d = (u - p[0]) * (u - p[0]) + (v - p[1]) * (v - p[1]);
      float s = 1;
      for (uint8_t i = 0, j = static_cast<uint8_t>(n - 1); i < n; j = i, i++) {
        const float ex = p[2 * j] - p[2 * i], ey = p[2 * j + 1] - p[2 * i + 1];
        const float wx = u - p[2 * i], wy = v - p[2 * i + 1];
        const float ee = ex * ex + ey * ey;
        const float h = ee > 0 ? clampf((wx * ex + wy * ey) / ee, 0, 1) : 0;
        const float bx = wx - ex * h, by = wy - ey * h;
        d = minf(d, bx * bx + by * by);
        const bool c1 = v >= p[2 * i + 1];
        const bool c2 = v < p[2 * j + 1];
        const bool c3 = ex * wy > ey * wx;
        if ((c1 && c2 && c3) || (!c1 && !c2 && !c3)) s = -s;
      }
      return s * sqrtf(d) - a[0];
    }
  }
  return BIG;
}

void Shape::draw(Painter& p, uint16_t color) const {
  if (!st_ || n_ == 0) return;
  const Prim* prims = st_->prims;
  // Pixel area: union of the added primitives, clipped to the canvas.
  float bx0 = BIG, by0 = BIG, bx1 = -BIG, by1 = -BIG;
  for (uint8_t i = 0; i < n_; i++) {
    const Prim& pr = prims[i];
    if (pr.cut) continue;
    bx0 = minf(bx0, pr.x0); by0 = minf(by0, pr.y0);
    bx1 = maxf(bx1, pr.x1); by1 = maxf(by1, pr.y1);
  }
  if (bx1 < bx0) return;
  const int16_t x0 = static_cast<int16_t>(maxf(0, floorf(bx0)));
  const int16_t y0 = static_cast<int16_t>(maxf(0, floorf(by0)));
  const int16_t x1 = static_cast<int16_t>(minf(static_cast<float>(p.width()), ceilf(bx1)));
  const int16_t y1 = static_cast<int16_t>(minf(static_cast<float>(p.height()), ceilf(by1)));
  const float inv = 1.0f / scale_;
  for (int16_t y = y0; y < y1; y++) {
    const float py = y + 0.5f;
    const float v = (py - oy_) * inv;
    for (int16_t x = x0; x < x1; x++) {
      const float px = x + 0.5f;
      const float u = (px - ox_) * inv;
      float d = BIG;
      for (uint8_t i = 0; i < n_; i++) {
        const Prim& pr = prims[i];
        // Outside its box a primitive cannot change the coverage (see the 1 px margin).
        if (px < pr.x0 || px > pr.x1 || py < pr.y0 || py > pr.y1) continue;
        const float di = distance(pr, u, v) * scale_;
        d = pr.cut ? maxf(d, -di) : minf(d, di);
      }
      if (d >= 0.5f) continue;
      const float cov = clampf(0.5f - d, 0, 1);
      p.blendPixel(x, y, color, static_cast<uint8_t>(cov * 255.0f + 0.5f));
    }
  }
}

// --- UTF-8 -----------------------------------------------------------------------------------

namespace utf8 {

namespace {
inline bool isCont(uint8_t b) { return (b & 0xC0) == 0x80; }
}  // namespace

uint8_t next(const char*& s, const char* end) {
  if (s >= end || *s == '\0') return 0;
  const uint8_t b = static_cast<uint8_t>(*s++);
  if (b < 0x80) return b;
  // Two-byte form of U+0080..U+00FF: lead byte C2 or C3. U+0080..U+009F are control codes.
  if ((b == 0xC2 || b == 0xC3) && s < end && isCont(static_cast<uint8_t>(*s))) {
    const uint8_t c = static_cast<uint8_t>(((b & 0x03) << 6) | (static_cast<uint8_t>(*s++) & 0x3F));
    return c >= 0xA0 ? c : '?';
  }
  // A few typographic characters of U+2010..U+203F (E2 80 xx): dashes, quotes, ellipsis.
  if (b == 0xE2 && end - s >= 2 && static_cast<uint8_t>(s[0]) == 0x80 && isCont(static_cast<uint8_t>(s[1]))) {
    const uint8_t c = static_cast<uint8_t>(s[1]);
    s += 2;
    switch (c) {
      case 0x93: case 0x94: return '-';
      case 0x98: case 0x99: return '\'';
      case 0x9C: case 0x9D: case 0x9E: return '"';
      case 0xA6: return ELLIPSIS;
      default: return '?';
    }
  }
  // Anything else (other lead byte, stray continuation byte): skip the whole sequence.
  while (s < end && isCont(static_cast<uint8_t>(*s))) s++;
  return '?';
}

size_t clip(const char* s, size_t len) {
  // s[len] is the first byte left out: it must not continue the character before it.
  while (len > 0 && isCont(static_cast<uint8_t>(s[len]))) len--;
  return len;
}

}  // namespace utf8

// --- Painter: text ---------------------------------------------------------------------------

namespace {

// Glyph code drawn for a decoded character. The GFX fonts hold Latin-1; the built-in font is
// CP437 (cp437(true) in the constructor), which has the German letters and a few symbols at other
// codes. Everything else outside ASCII gives '?' there.
inline uint8_t glyphFor(uint8_t ch, const GFXfont* font) {
  if (font || ch < 0x80) return ch;
  switch (ch) {
    case 0xE4: return 0x84;  // ä
    case 0xF6: return 0x94;  // ö
    case 0xFC: return 0x81;  // ü
    case 0xC4: return 0x8E;  // Ä
    case 0xD6: return 0x99;  // Ö
    case 0xDC: return 0x9A;  // Ü
    case 0xDF: return 0xE1;  // ß
    case 0xB0: return 0xF8;  // °
    case 0xB5: return 0xE6;  // µ
    case 0xB1: return 0xF1;  // ±
    default: return static_cast<uint8_t>('?');
  }
}

}  // namespace

Painter::Painter(GFXcanvas16& c) : c_(c) {
  c_.setTextWrap(false);
  c_.cp437(true);  // built-in font: real CP437 codes (see glyphFor)
}

int16_t Painter::textWidth(const char* s, const GFXfont* font) const {
  return s ? textWidth(s, strlen(s), font) : 0;
}

int16_t Painter::textWidth(const char* s, size_t len, const GFXfont* font) const {
  if (!s || len == 0) return 0;
  const char* end = s + len;
  int16_t w = 0;
  int16_t chars = 0;
  while (const uint8_t ch = utf8::next(s, end)) {
    const uint8_t g = ch == utf8::ELLIPSIS ? '.' : ch;
    const int16_t k = ch == utf8::ELLIPSIS ? 3 : 1;
    chars = static_cast<int16_t>(chars + k);
    if (!font || g < font->first || g > font->last) continue;
    w = static_cast<int16_t>(w + k * font->glyph[g - font->first].xAdvance);
  }
  if (!font) return chars ? static_cast<int16_t>(chars * CLASSIC_W - 1) : 0;
  return w;
}

int16_t Painter::capHeight(const GFXfont* font) const {
  if (!font) return CLASSIC_H;
  return font->glyph['H' - font->first].height;
}

int16_t Painter::descent(const GFXfont* font) const {
  if (!font) return 1;
  const GFXglyph& g = font->glyph['g' - font->first];
  return static_cast<int16_t>(g.yOffset + g.height);
}

int16_t Painter::lineHeight(const GFXfont* font) const {
  if (!font) return 10;
  return static_cast<int16_t>((font->yAdvance * 9 + 5) / 10);
}

void Painter::textAt(int16_t x, int16_t baseline, const char* s, const GFXfont* font, uint16_t color,
                     Align a) {
  if (!s || !*s) return;
  const int16_t w = textWidth(s, font);
  if (a == Align::Center) x = static_cast<int16_t>(x - w / 2);
  else if (a == Align::Right) x = static_cast<int16_t>(x - w);
  c_.setFont(font);
  c_.setTextSize(1);
  c_.setTextColor(color);
  c_.setCursor(x, font ? baseline : static_cast<int16_t>(baseline - CLASSIC_H));
  // Glyph by glyph: the UTF-8 text is decoded to the Latin-1 codes of the fonts.
  const char* end = s + strlen(s);
  while (const uint8_t ch = utf8::next(s, end)) {
    if (ch == '\n' || ch == '\r') continue;
    if (ch == utf8::ELLIPSIS) {
      for (int i = 0; i < 3; i++) c_.write('.');
      continue;
    }
    c_.write(glyphFor(ch, font));
  }
}

void Painter::text(const Rect& r, const char* s, const GFXfont* font, uint16_t color, Align a) {
  if (!s || !*s) return;
  char buf[LINE_BUF];
  const char* shown = s;
  if (textWidth(s, font) > r.w) shown = ellipsize(buf, sizeof(buf), s, font, r.w);
  const int16_t baseline = static_cast<int16_t>(r.y + (r.h + capHeight(font)) / 2);
  int16_t x = r.x;
  if (a == Align::Center) x = r.cx();
  else if (a == Align::Right) x = r.right();
  textAt(x, baseline, shown, font, color, a);
}

size_t Painter::fit(char* out, size_t n, const char* s, size_t len, const GFXfont* font, int16_t maxW,
                    bool forceDots) const {
  if (n == 0) return 0;
  if (n < 4) {  // no room for "..."
    out[0] = '\0';
    return 0;
  }
  if (len > n - 1) {
    len = utf8::clip(s, n - 1);
    forceDots = true;
  }
  memcpy(out, s, len);
  out[len] = '\0';
  if (!forceDots && textWidth(out, font) <= maxW) return len;
  const int16_t dots = textWidth("...", font);
  if (len > n - 4) len = utf8::clip(out, n - 4);
  // Drop whole characters (and trailing spaces) until the text and the dots fit.
  while (len > 0 && (textWidth(out, len, font) + dots > maxW || out[len - 1] == ' '))
    len = utf8::clip(out, len - 1);
  memcpy(out + len, "...", 4);
  return len + 3;
}

const char* Painter::ellipsize(char* out, size_t n, const char* s, const GFXfont* font, int16_t maxW) const {
  if (!s) s = "";
  fit(out, n, s, strlen(s), font, maxW, false);
  return out;
}

int16_t Painter::wrap(const Rect& r, const char* s, const GFXfont* font, uint16_t color, Align a,
                      int16_t lineH, bool draw) {
  if (!s || !*s) return 0;
  if (draw && r.h <= 0) return 0;  // no room (e.g. a computed rect that ran negative)
  const int16_t lh = lineH > 0 ? lineH : lineHeight(font);
  const int16_t cap = capHeight(font);
  const int16_t desc = descent(font);
  int16_t maxLines = 255;  // measureBox(): no height limit
  if (draw) maxLines = static_cast<int16_t>(max(1, (r.h - cap - desc) / lh + 1));
  int16_t lines = 0;
  const char* p = s;
  char buf[LINE_BUF];
  while (*p && lines < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    // Longest run of whole words that fits the width.
    const char* end = p;
    const char* q = p;
    while (*q && *q != '\n') {
      const char* wordEnd = q;
      while (*wordEnd && *wordEnd != ' ' && *wordEnd != '\n') wordEnd++;
      const int16_t w = textWidth(p, static_cast<size_t>(wordEnd - p), font);
      if (w > r.w && end != p) break;
      end = wordEnd;
      if (w > r.w) break;  // a single word wider than the box: shortened below
      q = wordEnd;
      while (*q == ' ') q++;
    }
    // Is there more text after this line?
    const char* rest = end;
    while (*rest == ' ') rest++;
    if (*rest == '\n') rest++;
    const char* more = rest;
    while (*more == ' ' || *more == '\n') more++;
    const bool last = lines + 1 >= maxLines && *more;
    if (draw) {
      fit(buf, sizeof(buf), p, static_cast<size_t>(end - p), font, r.w, last);
      const int16_t baseline = static_cast<int16_t>(r.y + cap + lines * lh);
      int16_t x = r.x;
      if (a == Align::Center) x = r.cx();
      else if (a == Align::Right) x = r.right();
      textAt(x, baseline, buf, font, color, a);
    }
    lines++;
    p = rest;
  }
  return lines ? static_cast<int16_t>(cap + desc + (lines - 1) * lh) : 0;
}

int16_t Painter::textBox(const Rect& r, const char* s, const GFXfont* font, uint16_t color, Align a,
                         int16_t lineH) {
  return wrap(r, s, font, color, a, lineH, true);
}

int16_t Painter::measureBox(int16_t w, const char* s, const GFXfont* font, int16_t lineH) {
  return wrap(Rect(0, 0, w, 0), s, font, 0, Align::Left, lineH, false);
}

// --- Painter: shapes -------------------------------------------------------------------------

void Painter::blendPixel(int16_t x, int16_t y, uint16_t color, uint8_t alpha) {
  if (alpha == 0 || x < 0 || y < 0 || x >= c_.width() || y >= c_.height()) return;
  if (c_.getRotation() != 0) {
    c_.drawPixel(x, y, alpha == 255 ? color : blend565(c_.getPixel(x, y), color, alpha));
    return;
  }
  uint16_t& px = c_.getBuffer()[static_cast<int32_t>(y) * c_.width() + x];
  px = alpha == 255 ? color : blend565(px, color, alpha);
}

void Painter::fill(const Rect& r, uint16_t color) {
  if (r.w > 0 && r.h > 0) c_.fillRect(r.x, r.y, r.w, r.h, color);
}

// Anti-aliased quarter circles of a rounded rect: filled (thick = 0) or a stroke of `thick` px.
void Painter::corners(const Rect& r, int16_t radius, int16_t thick, uint16_t color) {
  const float rf = static_cast<float>(radius);
  const float ri = thick > 0 ? rf - thick : -1.0f;
  for (int16_t j = 0; j < radius; j++) {
    for (int16_t i = 0; i < radius; i++) {
      const float dx = rf - (i + 0.5f), dy = rf - (j + 0.5f);
      const float d = sqrtf(dx * dx + dy * dy);
      float cov = clampf(rf - d + 0.5f, 0, 1);
      if (ri >= 0) cov -= clampf(ri - d + 0.5f, 0, 1);
      if (cov <= 0) continue;
      const uint8_t al = static_cast<uint8_t>(cov * 255.0f + 0.5f);
      blendPixel(static_cast<int16_t>(r.x + i), static_cast<int16_t>(r.y + j), color, al);
      blendPixel(static_cast<int16_t>(r.right() - 1 - i), static_cast<int16_t>(r.y + j), color, al);
      blendPixel(static_cast<int16_t>(r.x + i), static_cast<int16_t>(r.bottom() - 1 - j), color, al);
      blendPixel(static_cast<int16_t>(r.right() - 1 - i), static_cast<int16_t>(r.bottom() - 1 - j), color, al);
    }
  }
}

void Painter::panel(const Rect& r, uint16_t color, int16_t radius) {
  if (r.w <= 0 || r.h <= 0) return;
  int16_t rad = radius < 0 ? theme::RADIUS : radius;
  rad = min<int16_t>(rad, min(r.w, r.h) / 2);
  if (rad <= 0) {
    fill(r, color);
    return;
  }
  fill(Rect(r.x + rad, r.y, r.w - 2 * rad, r.h), color);
  fill(Rect(r.x, r.y + rad, rad, r.h - 2 * rad), color);
  fill(Rect(r.right() - rad, r.y + rad, rad, r.h - 2 * rad), color);
  corners(r, rad, 0, color);
}

void Painter::frame(const Rect& r, uint16_t color, int16_t radius, int16_t thick) {
  if (r.w <= 0 || r.h <= 0 || thick <= 0) return;
  int16_t rad = radius < 0 ? theme::RADIUS : radius;
  rad = min<int16_t>(rad, min(r.w, r.h) / 2);
  if (rad < thick) {
    fill(Rect(r.x, r.y, r.w, thick), color);
    fill(Rect(r.x, r.bottom() - thick, r.w, thick), color);
    fill(Rect(r.x, r.y + thick, thick, r.h - 2 * thick), color);
    fill(Rect(r.right() - thick, r.y + thick, thick, r.h - 2 * thick), color);
    return;
  }
  fill(Rect(r.x + rad, r.y, r.w - 2 * rad, thick), color);
  fill(Rect(r.x + rad, r.bottom() - thick, r.w - 2 * rad, thick), color);
  fill(Rect(r.x, r.y + rad, thick, r.h - 2 * rad), color);
  fill(Rect(r.right() - thick, r.y + rad, thick, r.h - 2 * rad), color);
  corners(r, rad, thick, color);
}

void Painter::disc(float cx, float cy, float r, uint16_t color) {
  Shape(0, 0, 1).circle(cx, cy, r).draw(*this, color);
}

void Painter::ring(float cx, float cy, float r, float thick, uint16_t color) {
  Shape(0, 0, 1).ring(cx, cy, r - thick / 2, thick).draw(*this, color);
}

void Painter::line(float x0, float y0, float x1, float y1, float width, uint16_t color) {
  Shape(0, 0, 1).line(x0, y0, x1, y1, width).draw(*this, color);
}

void Painter::triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t color) {
  Shape(0, 0, 1).tri(x0, y0, x1, y1, x2, y2).draw(*this, color);
}
