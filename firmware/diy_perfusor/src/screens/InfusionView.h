#pragma once
#include <stddef.h>
#include "../ui/Painter.h"
#include "../ui/Widgets.h"

struct Context;

// Drawing helpers shared by the infusion screens (main, bolus, prime, infusion details).
namespace infusion_view {

// Shown instead of the syringe content while the empty position is not calibrated.
constexpr const char* VOLUME_UNKNOWN = "Volumen unbekannt";

// "Spritze 50 ml" (whole millilitres without decimals).
const char* syringeLabel(char* buf, size_t n, float capacityMl);

// Fixed decimals for all volumes of one screen (so a value does not change its format while it
// grows): 2 when the largest volume of the screen is below 1 ml, else 1.
inline uint8_t volumeDecimalsFor(float largestMl) { return largestMl < 0.995f ? 2 : 1; }
// Volume with a fixed number of decimals: "1,4 ml".
const char* volumeText(char* buf, size_t n, float ml, uint8_t decimals);

// Pressure readout: the gauge state, or a word when there is no gauge to show (sensor offline,
// force sensor not calibrated = no occlusion alarm). word() is also the short state for lists.
struct Pressure {
  bool gauge;                 // false: show word instead of the gauge
  widgets::GaugeState state;
  float fraction;
  const char* word;           // "normal", "erhöht", "zu hoch", "Sensorfehler", "aus"
  uint16_t color;             // colour of the word
};
Pressure pressure(const Context& ctx);

// Hold-to-run screens (bolus, prime): card with the caption, the big volume with its unit and a
// progress bar towards the cap (highlighted while active). decimals: fixed decimals of the volume.
void holdCard(Painter& p, const Rect& r, const char* caption, const char* capText, float ml, float fraction,
              uint16_t color, bool active, uint8_t decimals);
// "[>] gedrückt halten …" hint line: key chip then the text, centred in r.
void holdHint(Painter& p, const Rect& r, const char* text, uint16_t color);
// Icon and bold text, centred in r.
void iconLine(Painter& p, const Rect& r, Icon icon, const char* text, uint16_t color);
// Caption left (dim), value right (INFO, bold) on one line.
void detailLine(Painter& p, const Rect& r, const char* caption, const char* value, uint16_t color = theme::INFO);

// The infusion wizard (DESIGN 3.5): syringe, values, check (priming the line is in the menu). Its pages show the step as dots at
// the top of the body (centre 10 px below its top; the content starts 20 px below).
enum class WizardStep : uint8_t { Syringe, Values, Check, Count };
void wizardDots(Painter& p, const Rect& body, WizardStep step);

}  // namespace infusion_view
