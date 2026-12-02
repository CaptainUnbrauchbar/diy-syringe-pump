#include "InfusionInfoScreen.h"
#include <Arduino.h>
#include <stdio.h>
#include "../app/Context.h"
#include "../ui/Format.h"
#include "InfusionView.h"

using namespace theme;

namespace {

constexpr uint8_t ROWS = 8;  // 8 rows (~22 px each) keep descenders clear of separator lines (V4)

// One line of the list: caption left (dim), value right (bold), thin separator below.
void line(Painter& p, const Rect& r, const char* caption, const char* value, uint16_t color, bool separator) {
  infusion_view::detailLine(p, r.inset(6, 0), caption, value, color);
  if (separator) p.hline(r.x, static_cast<int16_t>(r.bottom() - 1), r.w, mix(BG, LINE, 150));
}

}  // namespace

void InfusionInfoScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  char d[40], b[24], run[24], left[24], r[24], vol[24], c[24];
  const Rect area(body.x + MARGIN, body.y + 2, body.w - 2 * MARGIN, body.h - 4);
  const bool timeKnown = pump.hasVolumeLimit() || pump.contentKnown();
  const float totalVol = pump.targetVolumeMl();
  const bool hasTotal = totalVol > 0.0f;
  // One number of decimals for every volume of the list (2 only for a program below 1 ml).
  const float largest = hasTotal ? totalVol : (pump.contentKnown() ? pump.contentMl() : 99.0f);
  const uint8_t dec = infusion_view::volumeDecimalsFor(largest);
  using infusion_view::volumeText;

  if (pump.bolusTotalMl() >= 0.005f) {
    char d1[16];
    snprintf(d, sizeof d, "%s (Bol. %s)", volumeText(d1, sizeof d1, pump.deliveredMl(), dec),
             volumeText(b, sizeof b, pump.bolusTotalMl(), dec));
  } else {
    volumeText(d, sizeof d, pump.deliveredMl(), dec);
  }
  line(p, area.row(0, ROWS), "Abgegeben", d, TEXT, true);
  line(p, area.row(1, ROWS), "Laufzeit", fmtDuration(run, sizeof(run), pump.runningSeconds()), TEXT, true);
  line(p, area.row(2, ROWS), "Restzeit", timeKnown ? fmtDuration(left, sizeof(left), pump.secondsLeft()) : "--", TEXT,
       true);
  line(p, area.row(3, ROWS), "Rate", fmtRate(r, sizeof(r), pump.rateMlH()), INFO, true);
  line(p, area.row(4, ROWS), "Volumen gesamt",
       hasTotal ? volumeText(vol, sizeof(vol), totalVol, dec) : "--", hasTotal ? TEXT : TEXT_DIM, true);
  if (pump.contentKnown()) {
    line(p, area.row(5, ROWS), "Inhalt", volumeText(c, sizeof(c), pump.contentMl(), dec), TEXT, true);
  } else {
    line(p, area.row(5, ROWS), "Inhalt", infusion_view::VOLUME_UNKNOWN, TEXT_DIM, true);
  }

  // Supply (P2: "Versorgung" instead of "Akku: Netzbetrieb").
  const PowerManager& pm = ctx_.power;
  char bat[32], bt[24];
  if (pm.mains()) {
    line(p, area.row(6, ROWS), "Versorgung", "Netzbetrieb", TEXT_DIM, true);
  } else {
    snprintf(bat, sizeof bat, "Akku %s", fmtDuration(bt, sizeof bt, pm.runtimeInfusionS()));
    const bool lasts = !timeKnown || pm.lastsFor(pump.secondsLeft());
    line(p, area.row(6, ROWS), "Versorgung", bat, lasts ? TEXT : WARN, true);
  }

  // Pressure: gauge and the state word
  const Rect pr = area.row(7, ROWS).inset(6, 0);
  const infusion_view::Pressure ps = infusion_view::pressure(ctx_);
  p.text(pr, "Druck", FONT_BODY, TEXT_DIM);
  const int16_t ww = p.textWidth(ps.word, FONT_LABEL);
  p.text(pr, ps.word, FONT_LABEL, ps.color, Align::Right);
  if (ps.gauge) {
    const int16_t gw = 84;
    widgets::pressureGauge(p, Rect(pr.right() - ww - 10 - gw, pr.cy() - 4, gw, 8), ps.fraction, ps.state);
  }
}

uint8_t InfusionInfoScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}
