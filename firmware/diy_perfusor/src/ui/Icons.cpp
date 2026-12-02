#include "Icons.h"
#include <math.h>
#include "Painter.h"

namespace {

constexpr float DEG = 0.017453293f;

inline float maxf(float a, float b) { return a > b ? a : b; }

// Teardrop: tip at (cx, tipY), round part centred at (cx, cy) with radius r.
void drop(Shape& s, float cx, float tipY, float cy, float r) {
  const float d = cy - tipY;
  const float sinT = r / d;
  const float cosT = sqrtf(1 - sinT * sinT);
  // Tangent points seen from the tip
  const float tx = r * cosT, ty = cy - r * sinT;
  const float xy[6] = {cx, tipY, cx + tx, ty, cx - tx, ty};
  s.circle(cx, cy, r).poly(xy, 3);
}

// Slash for the "off" variants: a gap in the background colour, then the slash itself.
void slash(Shape& s, float w) {
  s.cut().line(3.5f, 2.5f, 21.5f, 20.5f, w * 2.4f).add().line(4, 3, 21, 20, w);
}

void bell(Shape& s) {
  const float body[8] = {6.2f, 9.8f, 17.8f, 9.8f, 19.2f, 16.6f, 4.8f, 16.6f};
  s.circle(12, 9.8f, 5.8f).poly(body, 4).box(3.4f, 15.9f, 17.2f, 2.7f, 1.35f);
  s.circle(12, 20.3f, 2.1f).circle(12, 3.7f, 1.5f);
}

void speaker(Shape& s) {
  const float body[12] = {3, 9, 7.5f, 9, 12.5f, 4.5f, 12.5f, 19.5f, 7.5f, 15, 3, 15};
  s.poly(body, 6, 0.6f);
}

// Battery lying on its side, pole to the right, filled three quarters; bolt = charging.
void batteryIcon(Shape& s, float w, bool bolt) {
  s.boxOutline(1.5f, 6.5f, 18.5f, 11, 2, w).box(20.5f, 9.5f, 2.2f, 5, 0.8f);
  s.box(1.5f + w + 1, 6.5f + w + 1, (18.5f - 2 * w - 2) * 0.75f, 11 - 2 * w - 2, 0.6f);
  if (!bolt) return;
  const float b[12] = {12.5f, 4, 7.5f, 13, 11, 13, 9.5f, 20, 14.5f, 11, 11, 11};
  s.cut().poly(b, 6, 1.6f).add().poly(b, 6, 0.2f);
}

void plug(Shape& s, float w) {
  const float body[12] = {6, 7, 18, 7, 18, 12, 14.5f, 16.5f, 9.5f, 16.5f, 6, 12};
  s.line(9.3f, 2.5f, 9.3f, 7, w).line(14.7f, 2.5f, 14.7f, 7, w).poly(body, 6, 0.8f).line(12, 16, 12, 22, w);
}

}  // namespace

void drawIcon(Painter& p, Icon icon, int16_t cx, int16_t cy, int16_t size, uint16_t color) {
  if (icon == Icon::None || size <= 0) return;
  const float sc = size / 24.0f;
  Shape s(cx - 12 * sc, cy - 12 * sc, sc);
  // Stroke width in grid units, never thinner than 1.5 px.
  const float w = maxf(2.2f, 1.5f / sc);

  switch (icon) {
    case Icon::Syringe:
      // Needle left, barrel filled from the hub up to the stopper, rod and thumb plate right.
      // The finger flange is the extended right wall of the barrel (no extra line at small sizes).
      s.line(0.4f, 12, 3.4f, 12, maxf(1.6f, 1.3f / sc));           // needle
      s.box(2.8f, 9.7f, 2.4f, 4.6f, 0.6f);                         // hub
      s.boxOutline(4.8f, 6.6f, 13.8f, 10.8f, 1.4f, w);             // barrel
      s.box(4.8f, 6.6f, 7.8f, 10.8f, 1.4f);                        // liquid up to the stopper
      s.line(18.6f - w / 2, 3.6f, 18.6f - w / 2, 20.4f, w);        // finger flange
      s.line(12.6f, 12, 21.6f, 12, w * 0.9f);                      // rod
      s.line(22.4f, 7.8f, 22.4f, 16.2f, w);                        // thumb plate
      break;
    case Icon::Drop:
      drop(s, 12, 2.2f, 14.6f, 6.8f);
      break;
    case Icon::Clock:
      s.ring(12, 12, 8.8f, w).line(12, 12, 12, 6.8f, w * 0.9f).line(12, 12, 15.6f, 14, w * 0.9f);
      break;
    case Icon::Gauge:
      s.arc(12, 13.5f, 8.6f, w, 150, 240);
      s.line(12, 13.5f, 12 + 6.2f * cosf(305 * DEG), 13.5f + 6.2f * sinf(305 * DEG), w * 0.9f);
      s.circle(12, 13.5f, 2.3f);
      break;
    case Icon::Bell:
      bell(s);
      break;
    case Icon::BellOff:
      bell(s);
      slash(s, w);
      break;
    case Icon::Speaker:
      speaker(s);
      s.arc(13, 12, 4.2f, w * 0.85f, -45, 90).arc(13, 12, 7.8f, w * 0.85f, -50, 100);
      break;
    case Icon::SpeakerOff:
      speaker(s);
      s.line(15.5f, 9, 21.5f, 15, w).line(21.5f, 9, 15.5f, 15, w);
      break;
    case Icon::Plug:
      plug(s, w);
      break;
    case Icon::Battery:
      batteryIcon(s, w, false);
      break;
    case Icon::BatteryCharging:
      batteryIcon(s, w, true);
      break;
    case Icon::PlugOff:
      plug(s, w);
      slash(s, w);
      break;
    case Icon::Gear:
      s.circle(12, 12, 7.2f);
      for (int k = 0; k < 8; k++) {
        const float a = (k * 45 + 22.5f) * DEG;
        s.line(12 + 6 * cosf(a), 12 + 6 * sinf(a), 12 + 9 * cosf(a), 12 + 9 * sinf(a), 3.6f);
      }
      s.cut().circle(12, 12, 3);
      break;
    case Icon::Wrench:
      s.line(4.5f, 19.5f, 13.5f, 10.5f, w * 1.6f).circle(15.6f, 8.4f, 5.6f);
      s.cut().circle(15.6f, 8.4f, 2.3f).line(15.6f, 8.4f, 21, 3, 4.6f);
      break;
    case Icon::Info:
      s.circle(12, 12, 10).cut().circle(12, 7.2f, 1.6f).line(12, 11, 12, 17.2f, 2.8f);
      break;
    case Icon::Check:
      s.line(4.5f, 12.5f, 9.5f, 17.5f, w * 1.25f).line(9.5f, 17.5f, 19.5f, 6.5f, w * 1.25f);
      break;
    case Icon::Cross:
      s.line(6, 6, 18, 18, w * 1.25f).line(18, 6, 6, 18, w * 1.25f);
      break;
    case Icon::Warning:
      s.tri(12, 4, 21, 19.6f, 3, 19.6f, 1.6f);
      s.cut().line(12, 9.4f, 12, 13.8f, 2.5f).circle(12, 16.9f, 1.45f);
      break;
    case Icon::Play:
      s.tri(7.5f, 4.8f, 19, 12, 7.5f, 19.2f, 1.2f);
      break;
    case Icon::Pause:
      s.box(5.6f, 4.5f, 4.6f, 15, 1.2f).box(13.8f, 4.5f, 4.6f, 15, 1.2f);
      break;
    case Icon::Stop:
      s.box(5, 5, 14, 14, 2);
      break;
    case Icon::PlayPause:
      s.tri(2.8f, 6.2f, 11, 12, 2.8f, 17.8f, 0.8f).box(13.6f, 6, 3.2f, 12, 0.8f).box(18.6f, 6, 3.2f, 12, 0.8f);
      break;
    case Icon::Home:
      s.tri(12, 3.2f, 21.5f, 11.8f, 2.5f, 11.8f, 0.8f).box(5.5f, 10.5f, 13, 10, 1);
      s.cut().box(10.2f, 14.4f, 3.6f, 7.5f, 0.8f);
      break;
    case Icon::Bolus:
      drop(s, 12, 1.8f, 14.4f, 7.4f);
      s.cut().line(12, 11.2f, 12, 17.6f, 2.2f).line(8.8f, 14.4f, 15.2f, 14.4f, 2.2f);
      break;
    case Icon::Prime:
      // A drop falling from the needle tip (the line gets filled).
      s.tri(7.6f, 1, 16.4f, 1, 12, 5.4f, 0.6f);                   // hub (cone)
      s.line(12, 4, 12, 8.6f, maxf(1.6f, 1.3f / sc));             // needle
      drop(s, 12, 10.6f, 17.4f, 4.8f);
      break;
    case Icon::Lock:
      s.arc(12, 9.6f, 4.6f, w, 180, 180).line(7.4f, 9.6f, 7.4f, 11.5f, w).line(16.6f, 9.6f, 16.6f, 11.5f, w);
      s.box(5, 11, 14, 10.5f, 2);
      s.cut().circle(12, 15.2f, 1.7f).line(12, 15.5f, 12, 18.4f, 1.6f);
      break;
    case Icon::Sliders:
      s.line(3, 6, 21, 6, w * 0.8f).line(3, 12, 21, 12, w * 0.8f).line(3, 18, 21, 18, w * 0.8f);
      s.cut().circle(8, 6, 4).circle(16, 12, 4).circle(10.5f, 18, 4);
      s.add().circle(8, 6, 2.7f).circle(16, 12, 2.7f).circle(10.5f, 18, 2.7f);
      break;
    case Icon::Scale:
    {
      // Calibration weight: trapezoid with a ring on top.
      const float body[8] = {7, 9.4f, 17, 9.4f, 20.2f, 21, 3.8f, 21};
      s.ring(12, 5.6f, 2.9f, w).poly(body, 4, 1);
    }
      break;
    case Icon::Gripper:
      // Tongs holding the plunger: two jaws around a round part, handles below the pivot.
      s.line(12, 13, 8, 8.6f, w).line(8, 8.6f, 9.6f, 2.6f, w);
      s.line(12, 13, 16, 8.6f, w).line(16, 8.6f, 14.4f, 2.6f, w);
      s.circle(12, 6.6f, 2.5f);
      s.line(12, 13, 6.4f, 22, w * 1.15f).line(12, 13, 17.6f, 22, w * 1.15f);
      s.circle(12, 13, 2.3f);
      break;
    case Icon::Motor:
      s.box(2.5f, 6, 13, 12, 1.6f).box(15.6f, 7.5f, 2.4f, 9, 0.6f).line(17.5f, 12, 21.5f, 12, w);
      s.cut().line(6.5f, 9, 6.5f, 15, 1.4f).line(10, 9, 10, 15, 1.4f);
      break;
    case Icon::Keypad:
      for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++) s.box(3.4f + 6.2f * i, 3.4f + 6.2f * j, 4.8f, 4.8f, 1.2f);
      break;
    case Icon::Chip:
      s.boxOutline(6, 6, 12, 12, 1.5f, w * 0.85f).box(9.6f, 9.6f, 4.8f, 4.8f, 0.6f);
      for (int k = 0; k < 3; k++) {
        const float t = 9 + 3 * k;
        s.line(t, 2.6f, t, 6, 1.6f).line(t, 18, t, 21.4f, 1.6f);
        s.line(2.6f, t, 6, t, 1.6f).line(18, t, 21.4f, t, 1.6f);
      }
      break;
    case Icon::Chevron:
      s.line(9, 5, 16, 12, w * 1.2f).line(16, 12, 9, 19, w * 1.2f);
      break;
    case Icon::Back:
      s.line(4.5f, 12, 20, 12, w).line(11, 5.5f, 4.5f, 12, w).line(4.5f, 12, 11, 18.5f, w);
      break;
    case Icon::Rate:
      drop(s, 16, 3.2f, 14.6f, 5.8f);
      s.line(2.5f, 9.5f, 7, 9.5f, w * 0.9f).line(1.5f, 14, 7.5f, 14, w * 0.9f).line(3, 18.5f, 7.5f, 18.5f, w * 0.9f);
      break;
    case Icon::Volume:
      // Graduated cylinder: open top with a lip, liquid in the lower half, scale marks.
      s.boxOutline(6, 1.5f, 12, 20.5f, 2, w).cut().box(4, 0, 16, 3.2f).add();
      s.line(4.6f, 3.2f, 6 + w / 2, 3.2f, w * 0.8f).line(18 - w / 2, 3.2f, 19.4f, 3.2f, w * 0.8f);  // lip
      s.box(6, 12.5f, 12, 9.5f, 2);                                // liquid
      s.line(6, 6.5f, 10.5f, 6.5f, w * 0.7f).line(6, 9.5f, 12.5f, 9.5f, w * 0.7f);  // marks
      s.cut().line(6 + w, 15.5f, 10.5f, 15.5f, w * 0.7f).line(6 + w, 18.5f, 12.5f, 18.5f, w * 0.7f);
      break;
    case Icon::Power:
      s.arc(12, 13, 7.8f, w, 300, 300).line(12, 2.5f, 12, 11, w);
      break;
    case Icon::Reset: {
      const float r = 7.6f, a0 = 300;
      s.arc(12, 12.5f, r, w, a0, 270);
      const float px = 12 + r * cosf(a0 * DEG), py = 12.5f + r * sinf(a0 * DEG);
      const float dx = sinf(a0 * DEG), dy = -cosf(a0 * DEG);  // direction of the arrow
      const float nx = cosf(a0 * DEG), ny = sinf(a0 * DEG);
      const float hs = 3.6f;
      s.tri(px + dx * hs * 1.1f, py + dy * hs * 1.1f, px + nx * hs - dx, py + ny * hs - dy,
            px - nx * hs - dx, py - ny * hs - dy, 0.3f);
      break;
    }
    case Icon::List:
      for (int k = 0; k < 3; k++) {
        const float y = 6 + 6 * k;
        s.circle(4.5f, y, 1.8f).line(9, y, 21, y, w * 0.9f);
      }
      break;
    case Icon::ArrowDown:
      s.line(12, 3, 12, 19.5f, w * 1.1f).line(5.5f, 13, 12, 19.5f, w * 1.1f).line(18.5f, 13, 12, 19.5f, w * 1.1f);
      break;
    case Icon::Hourglass:
      s.line(5.5f, 3, 18.5f, 3, w).line(5.5f, 21, 18.5f, 21, w);
      s.tri(7.5f, 4.5f, 16.5f, 4.5f, 12, 11.4f, 0.4f).tri(12, 12.6f, 16.5f, 19.5f, 7.5f, 19.5f, 0.4f);
      break;
    case Icon::Plus:
      s.line(12, 4.5f, 12, 19.5f, w * 1.2f).line(4.5f, 12, 19.5f, 12, w * 1.2f);
      break;
    case Icon::Minus:
      s.line(4.5f, 12, 19.5f, 12, w * 1.2f);
      break;
    case Icon::Moon:  // crescent (Nachtmodus)
      s.circle(11, 12.5f, 8.8f).cut().circle(16, 8.5f, 7.6f);
      break;
    default:
      return;
  }
  s.draw(p, color);
}

const char* iconName(Icon icon) {
  static const char* const NAMES[] = {
      "None",    "Syringe", "Drop",      "Clock",   "Gauge",   "Bell",    "BellOff", "Speaker",
      "SpeakerOff", "Plug", "PlugOff",   "Gear",    "Wrench",  "Info",    "Check",   "Cross",
      "Warning", "Play",    "Pause",     "Stop",    "PlayPause", "Home",  "Bolus",   "Prime",
      "Lock",    "Sliders", "Scale",     "Gripper", "Motor",   "Keypad",  "Chip",    "Chevron",
      "Back",    "Rate",    "Volume",    "Power",   "Reset",   "List",    "ArrowDown", "Hourglass",
      "Plus",    "Minus",    "Battery",  "BatteryCharging", "Moon"};
  static_assert(sizeof(NAMES) / sizeof(NAMES[0]) == static_cast<size_t>(Icon::Count), "icon names");
  const uint8_t i = static_cast<uint8_t>(icon);
  return i < static_cast<uint8_t>(Icon::Count) ? NAMES[i] : "?";
}
