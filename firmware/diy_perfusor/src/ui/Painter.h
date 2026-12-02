#pragma once
#include <Adafruit_GFX.h>
#include <stddef.h>

// Rectangle in display pixels. The constructor takes int so expressions need no casts.
struct Rect {
  int16_t x, y, w, h;
  constexpr Rect() : x(0), y(0), w(0), h(0) {}
  constexpr Rect(int x_, int y_, int w_, int h_)
      : x(static_cast<int16_t>(x_)), y(static_cast<int16_t>(y_)), w(static_cast<int16_t>(w_)),
        h(static_cast<int16_t>(h_)) {}

  constexpr int16_t right() const { return static_cast<int16_t>(x + w); }
  constexpr int16_t bottom() const { return static_cast<int16_t>(y + h); }
  constexpr int16_t cx() const { return static_cast<int16_t>(x + w / 2); }
  constexpr int16_t cy() const { return static_cast<int16_t>(y + h / 2); }
  constexpr bool empty() const { return w <= 0 || h <= 0; }

  constexpr Rect inset(int d) const { return Rect(x + d, y + d, w - 2 * d, h - 2 * d); }
  constexpr Rect inset(int dx, int dy) const { return Rect(x + dx, y + dy, w - 2 * dx, h - 2 * dy); }
  constexpr Rect offset(int dx, int dy) const { return Rect(x + dx, y + dy, w, h); }
  // Strips along one edge (full width or height of this rect).
  constexpr Rect topPart(int hh) const { return Rect(x, y, w, hh); }
  constexpr Rect bottomPart(int hh) const { return Rect(x, y + h - hh, w, hh); }
  constexpr Rect leftPart(int ww) const { return Rect(x, y, ww, h); }
  constexpr Rect rightPart(int ww) const { return Rect(x + w - ww, y, ww, h); }
  // Cell i of n equal columns (the last one takes the rounding rest).
  Rect column(int i, int n, int gap = 0) const;
  Rect row(int i, int n, int gap = 0) const;
};

enum class Align : uint8_t { Left, Center, Right };

class Painter;

// UTF-8 text (DESIGN.md 2.3): strings in the firmware are UTF-8, the fonts hold the Latin-1 glyphs.
namespace utf8 {
constexpr uint8_t ELLIPSIS = 0x85;  // code returned for U+2026, drawn as "..." (no glyph in the fonts)
// Decodes the character at s (never reading at or past end) to its Latin-1 code and advances s.
// Typographic dashes and quotes become '-', '\'', '"'; the ellipsis gives ELLIPSIS. Other
// characters outside Latin-1 and broken sequences give '?'. Returns 0 at the end of the text.
uint8_t next(const char*& s, const char* end);
// Largest length <= len that does not split a multi-byte character of s (s has at least len bytes).
size_t clip(const char* s, size_t len);
}  // namespace utf8

// Anti-aliased vector shape: a list of primitives combined by union (add) or subtraction (cut),
// rasterised with coverage blending (signed distance per pixel). Coordinates are design units:
// pixel = origin + unit * scale. Icons use a 24 unit grid; Painter::line() etc. use scale 1.
//
// The primitive storage (about 1.6 kB) is one static buffer shared by all shapes, so drawing does
// not load the small core 0 stack. Drawing is single-threaded and a Shape lives only while one
// figure is built and drawn: build and draw it in one go, never create a second Shape while one is
// alive. A nested Shape gets no storage and draws nothing (counted in nestingErrors()).
class Shape {
public:
  Shape(float originX, float originY, float scale);
  ~Shape();
  Shape(const Shape&) = delete;
  Shape& operator=(const Shape&) = delete;

  Shape& line(float x0, float y0, float x1, float y1, float width);  // round caps
  Shape& circle(float cx, float cy, float r);
  Shape& ring(float cx, float cy, float r, float width);
  // Arc of a ring with round caps. Angles in degrees, 0 = right, positive = clockwise on screen.
  Shape& arc(float cx, float cy, float r, float width, float startDeg, float sweepDeg);
  Shape& box(float x, float y, float w, float h, float radius = 0);
  Shape& boxOutline(float x, float y, float w, float h, float radius, float width);  // stroke inside the box
  // Simple polygon (x, y pairs, up to MAX_POINTS points in all), grown outwards by `round`.
  Shape& poly(const float* xy, uint8_t n, float round = 0);
  Shape& tri(float x0, float y0, float x1, float y1, float x2, float y2, float round = 0);

  Shape& cut();  // primitives after this subtract (holes, gaps around a slash)
  Shape& add();  // primitives after this add again (default)

  void draw(Painter& p, uint16_t color) const;

  static uint16_t nestingErrors() { return nestErrors_; }

private:
  enum class Kind : uint8_t { Line, Circle, Ring, Arc, Box, BoxOutline, Poly };
  struct Prim {
    Kind kind;
    bool cut;
    uint8_t first, count;  // polygon points in Store::pts
    float a[10];
    float x0, y0, x1, y1;  // bounding box in pixels
  };
  static constexpr uint8_t MAX_PRIMS = 20;
  static constexpr uint8_t MAX_POINTS = 48;
  struct Store {
    Prim prims[MAX_PRIMS];
    float pts[MAX_POINTS * 2];
  };

  Prim* next(Kind k, float bx0, float by0, float bx1, float by1);
  float distance(const Prim& pr, float u, float v) const;

  static Store store_;
  static bool busy_;
  static uint16_t nestErrors_;

  Store* st_;  // nullptr = nested shape without storage
  float ox_, oy_, scale_;
  uint8_t n_ = 0;
  uint8_t nPts_ = 0;
  bool cut_ = false;
};

// Drawing helpers on top of Adafruit GFX: text with alignment, wrapping and truncation, and
// shapes with anti-aliased edges. Colours and fonts come from Theme.h. Every text function takes
// UTF-8 (see utf8::next); FONT_TINY (built-in CP437 font) shows ASCII, the German letters and
// ° µ ±, other characters as '?'.
class Painter {
public:
  explicit Painter(GFXcanvas16& c);
  GFXcanvas16& gfx() { return c_; }
  int16_t width() const { return c_.width(); }
  int16_t height() const { return c_.height(); }

  // --- Text ---
  int16_t textWidth(const char* s, const GFXfont* font) const;
  int16_t textWidth(const char* s, size_t len, const GFXfont* font) const;  // first len bytes
  int16_t capHeight(const GFXfont* font) const;   // height of 'H'
  int16_t descent(const GFXfont* font) const;     // pixels below the baseline ('g')
  int16_t lineHeight(const GFXfont* font) const;  // baseline distance in wrapped text
  // Text with its baseline at y. No width limit.
  void textAt(int16_t x, int16_t baseline, const char* s, const GFXfont* font, uint16_t color,
              Align a = Align::Left);
  // One line in r, vertically centred on the cap height; shortened with "..." if wider than r.
  void text(const Rect& r, const char* s, const GFXfont* font, uint16_t color, Align a = Align::Left);
  // Word-wrapped text from the top of r (first baseline at r.y + cap height). Breaks at spaces
  // and '\n'. Lines that do not fit r.h are dropped, the last shown one ends in "...".
  // Returns the used height (top of the first line to the descent of the last).
  int16_t textBox(const Rect& r, const char* s, const GFXfont* font, uint16_t color,
                  Align a = Align::Left, int16_t lineH = 0);
  // Height textBox() would use for width w, without drawing and without a height limit.
  int16_t measureBox(int16_t w, const char* s, const GFXfont* font, int16_t lineH = 0);
  // Copies s into out, shortened with "..." so it fits maxW (never splitting a UTF-8 character).
  // Returns out; out is empty if n < 4.
  const char* ellipsize(char* out, size_t n, const char* s, const GFXfont* font, int16_t maxW) const;

  // --- Shapes ---
  void fill(const Rect& r, uint16_t color);
  void hline(int16_t x, int16_t y, int16_t w, uint16_t color) { c_.drawFastHLine(x, y, w, color); }
  void vline(int16_t x, int16_t y, int16_t h, uint16_t color) { c_.drawFastVLine(x, y, h, color); }
  void panel(const Rect& r, uint16_t color, int16_t radius = -1);  // filled, rounded (theme::RADIUS)
  void frame(const Rect& r, uint16_t color, int16_t radius = -1, int16_t thick = 1);
  void pill(const Rect& r, uint16_t color) { panel(r, color, r.h / 2); }
  void disc(float cx, float cy, float r, uint16_t color);
  void ring(float cx, float cy, float r, float thick, uint16_t color);
  void line(float x0, float y0, float x1, float y1, float width, uint16_t color);
  void triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t color);

  // Blends color over the pixel with alpha 0..255 (edge coverage).
  void blendPixel(int16_t x, int16_t y, uint16_t color, uint8_t alpha);

private:
  int16_t wrap(const Rect& r, const char* s, const GFXfont* font, uint16_t color, Align a,
               int16_t lineH, bool draw);
  void corners(const Rect& r, int16_t radius, int16_t thick, uint16_t color);
  size_t fit(char* out, size_t n, const char* s, size_t len, const GFXfont* font, int16_t maxW,
             bool forceDots) const;

  GFXcanvas16& c_;
};
