#pragma once
#include "../hw/Buttons.h"
#include "Icons.h"
#include "Painter.h"
#include "Theme.h"

// --- Status bar data ---------------------------------------------------------------------------

// State indicator at the left of the status bar.
enum class StatusMode : uint8_t {
  None,     // nothing
  Busy,     // animated dots (preparing, moving)
  Running,  // moving green chevrons pointing left (flow towards the needle)
  Paused,   // amber pause bars
  Warning,  // amber warning triangle
  Alarm,    // red bell
  Service   // wrench (service and calibration screens)
};

// Colour of the whole bar: High = red and flashing, Medium = amber with dark text.
enum class StatusAlarm : uint8_t { None, Info, Medium, High };

// Power badge at the top right, shown on every screen.
enum class PowerBadge : uint8_t {
  Mains,        // adapter, battery full: plug
  Charging,     // adapter, charging: plug + battery with a bolt + percent
  MainsIdle,    // adapter, the charger does not charge (yet), battery not full: plug + battery + percent
  Battery,      // on the battery: battery with its fill + percent
  ChargeFault,  // adapter, charger fault: plug + amber battery
  NoBattery,    // adapter, no battery: plug + amber battery with a dash
  UsbOnly       // neither adapter nor battery (USB test bench): amber crossed plug
};
// Colour of the battery: dim, amber (low), red (almost empty, empty).
enum class PowerTone : uint8_t { Normal, Low, Critical };

struct StatusPowerInfo {
  PowerBadge badge = PowerBadge::Mains;
  int8_t percent = -1;  // -1 = unknown: a dash in the battery, no number
  PowerTone tone = PowerTone::Normal;
};

// Filled every frame by the App's StatusProvider; a screen may adjust it (Screen::statusOverride).
struct StatusInfo {
  StatusMode mode = StatusMode::None;
  StatusAlarm alarm = StatusAlarm::None;
  StatusPowerInfo power;
  bool muted = false;          // info beeps off: crossed speaker
  bool audioPaused = false;    // alarm tone paused for 2 min: crossed bell (S7)
  bool nightMode = false;      // night mode active during infusion: moon (I6)
  const char* title = nullptr; // replaces the screen title when set
  uint8_t phase = 0;           // animation step, set by the ScreenManager
  bool flashOn = true;         // high alarm flash phase, set by the ScreenManager
};

// --- Softkeys ----------------------------------------------------------------------------------

// One cell of the softkey bar: key chip(s) plus a short label. key2 = second chip (e.g. Up + Down
// gives one combined chip). primary = orange chip (the main action, e.g. Start).
struct Softkey {
  Key key;
  const char* label;
  bool primary = false;
  Key key2 = Key::Count;
};

namespace widgets {

// Standard frame areas (DESIGN.md 2.1).
constexpr Rect STATUS_RECT(0, 0, theme::SCREEN_W, theme::STATUS_H);
constexpr Rect BODY_RECT(0, theme::BODY_Y, theme::SCREEN_W, theme::BODY_H);
constexpr Rect SOFTKEY_RECT(0, theme::SCREEN_H - theme::SOFTKEY_H, theme::SCREEN_W, theme::SOFTKEY_H);
constexpr Rect FULL_RECT(0, 0, theme::SCREEN_W, theme::SCREEN_H);
// Body without the side margins.
constexpr Rect CONTENT_RECT(theme::MARGIN, theme::BODY_Y, theme::SCREEN_W - 2 * theme::MARGIN, theme::BODY_H);

// Dark or light text for a filled background (INK on amber/orange/light blue, TEXT on red/green).
uint16_t onColor(uint16_t bg);
// Dark tint of a state colour for card and toast backgrounds (ALARM -> ALARM_BG, WARN -> WARN_BG,
// RUN, INFO, ACCENT likewise; other colours mixed into BG).
uint16_t tintFor(uint16_t color);
// Animation phase 0..1 from millis(), repeating every periodMs.
float animPhase(uint32_t periodMs);

// --- Bars ---
void statusBar(Painter& p, const StatusInfo& s, const char* title);
// Room of the status bar title with the widest badges that can appear on the right (charging, muted)
// and the indicator of mode on the left. A title wider than this in FONT_BODY would be shortened.
int16_t statusTitleRoom(Painter& p, StatusMode mode);
// Power badge with its right edge at `right`, centred on cy. dim = colour of the normal parts, fg =
// colour of everything on a coloured (alarm) bar (colored = true). Returns the width.
int16_t powerBadge(Painter& p, int16_t right, int16_t cy, const StatusPowerInfo& pw, uint16_t dim, uint16_t fg,
                   bool colored);
int16_t powerBadgeWidth(Painter& p, const StatusPowerInfo& pw);
// The badge on a full-screen screen: top right like in the status bar, on the screen background.
void powerCorner(Painter& p, const StatusPowerInfo& pw);
void softkeyBar(Painter& p, const Softkey* keys, uint8_t n, const char* hint = nullptr);
int16_t keyChipWidth(Key key, Key key2 = Key::Count);
// Chip with its left edge at x, vertically centred on cy. Returns the width.
int16_t keyChip(Painter& p, int16_t x, int16_t cy, Key key, Key key2 = Key::Count, bool primary = false);
// Four chevrons pointing left; the bright one moves with phase. Returns the width.
int16_t runChevrons(Painter& p, int16_t x, int16_t cy, int16_t h, uint8_t phase, uint16_t color, uint16_t bg);

// --- Lists ---
enum class RowKind : uint8_t {
  Plain,    // label (+ detail)
  Submenu,  // chevron on the right
  Toggle,   // pill switch on the right (on = state)
  Value,    // detail as a value in INFO
  Radio     // radio circle on the left instead of the icon (on = chosen)
};
// Menu row: icon, label, right-aligned detail (INFO for Value rows, dim for the others).
// detailFont nullptr = bold for Value rows when it fits, else regular (a list that wants one font
// for all its rows checks listRowFitsBold() first). separator = thin line under the row (pass
// false for the last row above the softkey bar).
void listRow(Painter& p, const Rect& r, Icon icon, const char* label, const char* detail, bool selected,
             RowKind kind = RowKind::Plain, bool on = false, bool enabled = true,
             const GFXfont* detailFont = nullptr, bool separator = true);
// True if label and detail fit the row unshortened with the detail in bold (FONT_LABEL).
bool listRowFitsBold(Painter& p, const Rect& r, Icon icon, const char* label, const char* detail, RowKind kind);
void toggleSwitch(Painter& p, int16_t x, int16_t cy, bool on, bool enabled = true);  // 34 x 18, left at x
void radioMark(Painter& p, int16_t cx, int16_t cy, bool on);
void scrollBar(Painter& p, const Rect& track, int first, int visible, int total);

// --- Progress and measurement ---
void progressBar(Painter& p, const Rect& r, float fraction, uint16_t color, uint16_t track = theme::SURFACE);
// Indeterminate: a block sweeping across the track; phase 0..1 (see animPhase).
void busyBar(Painter& p, const Rect& r, float phase, uint16_t color = theme::INFO);
// Three pulsing dots centred on (cx, cy).
void busyDots(Painter& p, int16_t cx, int16_t cy, int16_t dot, uint8_t phase, uint16_t color, uint16_t bg);

enum class GaugeState : uint8_t { Normal, Warning, Alarm };
// Segmented bar 0..1 (1 = alarm limit, marked at the right end), green / amber / red zones.
void pressureGauge(Painter& p, const Rect& r, float fraction, GaugeState state);

// Horizontal syringe, needle on the LEFT, plunger and thumb plate on the right.
// fill 0..1 = liquid content (the plunger follows), fill < 0 = unknown (hatched, "?").
// dim = paused look (muted liquid colour).
void syringe(Painter& p, const Rect& r, float fill, uint16_t liquid = theme::INFO, bool dim = false);

// --- Cards and text blocks ---
void card(Painter& p, const Rect& r, uint16_t bg = theme::SURFACE);
// Card with a header (icon + title). solid = header filled with accent, else accent icon on the
// card. Returns the content area below the header (already inset).
Rect titledCard(Painter& p, const Rect& r, Icon icon, const char* title, uint16_t accent, bool solid = false);
// Caption above a value with its unit. font nullptr = chosen by the height of r.
void infoCell(Painter& p, const Rect& r, const char* caption, const char* value, const char* unit,
              uint16_t color = theme::TEXT, const GFXfont* font = nullptr, bool background = true);
// Large selectable row of the program screen: icon, label (+ tag line), value with unit.
void valueCard(Painter& p, const Rect& r, Icon icon, const char* label, const char* value, const char* unit,
               bool selected, const char* tag = nullptr, uint16_t valueColor = theme::TEXT,
               uint16_t tagColor = theme::INFO);
// One-line coloured strip, content centred.
void banner(Painter& p, const Rect& r, Icon icon, const char* text, uint16_t fg, uint16_t bg);
// Light-blue label bar (syringe type, program name), dark bold text.
void labelBar(Painter& p, const Rect& r, const char* text, Icon icon = Icon::None, uint16_t bg = theme::INFO);
// Icon in a filled circle of diameter d.
void iconBadge(Painter& p, int16_t cx, int16_t cy, int16_t d, Icon icon, uint16_t fg, uint16_t bg);

enum class CheckState : uint8_t { Pending, Ok, Warn, Fail };
// Self check line: status badge, label, optional detail on the right.
void checkRow(Painter& p, const Rect& r, const char* label, CheckState st, const char* detail = nullptr);
// Wizard progress: n dots, the current one is an orange pill, done ones are light.
void stepDots(Painter& p, int16_t cx, int16_t cy, uint8_t n, uint8_t current);

// Battery lying on its side, pole to the right, in r (the pole takes about a twelfth of the width).
// fraction 0..1 fills it from the left, < 0 = unknown (a dash inside); bolt = charging (cut out of the
// fill, so it shows on every background), in boltColor in the second form.
void battery(Painter& p, const Rect& r, float fraction, uint16_t color, bool bolt = false);
void battery(Painter& p, const Rect& r, float fraction, uint16_t color, bool bolt, uint16_t boltColor);

// Value text with the numbers in bigFont and the words in smallFont ("1 h 25 min": 1 and 25 big).
// Returns the width.
int16_t mixedText(Painter& p, int16_t x, int16_t baseline, const char* text, const GFXfont* bigFont, const GFXfont* smallFont,
                  uint16_t color, uint16_t smallColor, Align a = Align::Left);
int16_t mixedWidth(Painter& p, const char* text, const GFXfont* bigFont, const GFXfont* smallFont);

// Value (mixed, see above) and unit on one baseline (unit smaller, dim, 4 px gap). Returns the width.
int16_t valueWithUnit(Painter& p, int16_t x, int16_t baseline, const char* value, const GFXfont* valueFont,
                      uint16_t valueColor, const char* unit, const GFXfont* unitFont, uint16_t unitColor,
                      Align a = Align::Left);
int16_t valueWithUnitWidth(Painter& p, const char* value, const GFXfont* valueFont, const char* unit,
                           const GFXfont* unitFont);

// Rounded message pill above the softkey bar, or at the top of the body (top = true; drawn by the
// ScreenManager, see Screen::toastOnTop()). A message too long for one line wraps to two lines in a
// rounded box.
void toast(Painter& p, const char* msg, uint16_t color, Icon icon = Icon::None, bool top = false);

}  // namespace widgets
