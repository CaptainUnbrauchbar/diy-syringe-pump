#include "ForceLiveScreen.h"
#include <Arduino.h>
#include <math.h>
#include "../../app/Context.h"
#include "../../app/Syringe.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {
constexpr float RAW_SPAN = 100000.0f;  // bar range without calibration (counts above the zero)

// Bar from the centre: right = push, left = pull. fraction -1..1.
void centreBar(Painter& p, const Rect& r, float fraction) {
  const float f = fraction < -1.0f ? -1.0f : (fraction > 1.0f ? 1.0f : fraction);
  p.pill(r, SURFACE_HI);
  const int16_t cx = r.cx();
  const int16_t len = static_cast<int16_t>(lroundf(fabsf(f) * (r.w / 2)));
  const uint16_t c = fabsf(f) > 0.8f ? ALARM : ACCENT;
  if (len > 0) p.fill(f > 0 ? Rect(cx, r.y, len, r.h) : Rect(cx - len, r.y, len, r.h), c);
  p.fill(Rect(cx - 1, r.y - 3, 2, r.h + 6), TEXT_DIM);
}
}  // namespace

void ForceLiveScreen::onEnter() { taring_ = false; }

bool ForceLiveScreen::onKey(const KeyEvent& e) {
  if (e.key == Key::Ok) {
    if (e.action == KeyAction::Press) {
      if (!ctx_.loadCell.online()) {
        ctx_.ui.toast("Der Kraftsensor antwortet nicht.", WARN, TOAST_MS, Icon::Warning);
      } else if (ctx_.pump.syringeLoaded()) {
        // The zero of the pressure measurement: only the plunger search sets it with a syringe.
        ctx_.ui.toast("Nicht mit eingespannter Spritze.", WARN, TOAST_MS, Icon::Warning);
      } else {
        ctx_.loadCell.tare();
        taring_ = true;
      }
      invalidate();
    }
    return true;
  }
  if (e.key == Key::Right) {
    if (e.action == KeyAction::Press && forceCal_) ctx_.ui.push(forceCal_);
    return true;
  }
  return false;
}

void ForceLiveScreen::update() {
  if (taring_ && !ctx_.loadCell.taring()) {
    taring_ = false;
    ctx_.ui.toast("Genullt (nicht gespeichert).", RUN, TOAST_MS, Icon::Check);
  }
}

void ForceLiveScreen::draw(Painter& p, const Rect& body) {
  const LoadCell& lc = ctx_.loadCell;
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  char a[24], b[24], raw[24], off[24], scale[32], rate[32];

  const Rect hero(x, body.y + 6, w, 72);
  widgets::card(p, hero);
  const float counts = lc.filtered() - static_cast<float>(lc.offset());
  float fraction = 0.0f;
  const SettingsData& sd = ctx_.settings.data();
  if (!lc.online()) {
    p.text(Rect(hero.x, hero.y, hero.w, 50), "keine Antwort", FONT_TITLE, ALARM_TEXT, Align::Center);
  } else if (lc.calibrated()) {
    const float n = lc.forceN();
    const float psi = syringe::psiFromForce(sd, n);
    bigValue(p, hero.cx(), static_cast<int16_t>(hero.y + 44), static_cast<int16_t>(hero.w - 24),
             fmtNumber(a, sizeof(a), psi, 2), "PSI", TEXT);
    const float limit = sd.hardLimitN;
    fraction = limit > 0.0f ? n / limit : 0.0f;
  } else {
    // Not calibrated: the raw signal above the zero, without a unit.
    p.text(Rect(hero.x + 12, hero.y + 4, hero.w - 24, 16), "Signal", FONT_BODY, TEXT_DIM);
    bigValue(p, hero.cx(), static_cast<int16_t>(hero.y + 44), static_cast<int16_t>(hero.w - 24),
             fmtNumber(a, sizeof(a), counts, 0), "", TEXT);
    fraction = counts / RAW_SPAN;
  }
  centreBar(p, Rect(hero.x + 16, hero.bottom() - 18, hero.w - 32, 8), fraction);
  if (taring_) p.text(Rect(hero.x + 12, hero.y + 4, hero.w - 24, 16), "Nullen …", FONT_BODY, ACCENT, Align::Right);

  snprintf(raw, sizeof(raw), "%ld", static_cast<long>(lc.raw()));
  snprintf(off, sizeof(off), "%ld", static_cast<long>(lc.offset()));
  if (lc.calibrated()) {
    const float countsPerPsi = lc.countsPerN() * syringe::forceFromPsi(sd, 1.0f);
    snprintf(scale, sizeof(scale), "%s /PSI", fmtNumber(a, sizeof(a), countsPerPsi, 0));
  } else {
    snprintf(scale, sizeof(scale), "nicht kalibriert");
  }
  // Measured against the selected rate (Service > Kalibrierung > Kraftsensor-Rate): a mismatch means
  // the jumper on the HX711 board and the setting disagree.
  snprintf(rate, sizeof(rate), "%s Hz (Soll %s)", fmtNumber(a, sizeof(a), lc.rateHz(), 0),
           fmtNumber(b, sizeof(b), lc.nominalRateHz(), 0));
  const InfoRow rows[] = {
      {"Rohwert", lc.saturated() ? "übersteuert" : raw, lc.saturated() ? ALARM_TEXT : INFO},
      {"Nullpunkt", off, INFO},
      {"Skalierung", scale, lc.calibrated() ? INFO : WARN},
      {"Abtastrate", rate, lc.rateMismatch() ? WARN : INFO},
  };
  infoTable(p, Rect(x, body.y + 84, w, 92), rows, 4);
}

uint8_t ForceLiveScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Ok, "Nullen"}, {Key::Right, "Kalibrieren"}});
}

void ForceLiveScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
