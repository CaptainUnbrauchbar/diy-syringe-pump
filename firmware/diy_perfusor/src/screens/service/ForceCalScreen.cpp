#include "ForceCalScreen.h"
#include <Arduino.h>
#include <math.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../app/Syringe.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "../InfusionView.h"

using namespace theme;

namespace service {

namespace {
constexpr float MASS_MIN_G = 1.0f, MASS_MAX_G = 20000.0f;
constexpr uint8_t DOTS = 3;  // zero, mass, result

const char* fmtCounts(char* buf, size_t n, float counts) {
  snprintf(buf, n, "%ld", static_cast<long>(lroundf(counts)));
  return buf;
}

float newtonOf(float grams) { return grams / 1000.0f * cfg::GRAVITY; }
}  // namespace

void ForceCalScreen::onEnter() {
  if (enteredFresh()) setStep(Step::Zero);
}

void ForceCalScreen::setStep(Step s) {
  step_ = s;
  stepMs_ = millis();
  invalidate();
}

bool ForceCalScreen::blocked() const { return !ctx_.loadCell.online() || ctx_.pump.syringeLoaded(); }

void ForceCalScreen::measure(Step step) {
  ctx_.loadCell.startAverage(ctx_.loadCell.averageSamples());  // 0.4 s at 80 Hz, 1.2 s at 10 Hz
  setStep(step);
}

void ForceCalScreen::save() {
  SettingsData& s = ctx_.settings.data();
  s.loadCellOffset = offset_;
  s.loadCellCountsPerN = countsPerN_;
  ctx_.settings.validate();
  ctx_.loadCell.setCalibration(s.loadCellOffset, s.loadCellCountsPerN);
  ctx_.saveSettings();
  ctx_.ui.pop();
  ctx_.ui.toast("Kraftsensor kalibriert.", RUN, TOAST_MS, Icon::Check);
}

bool ForceCalScreen::onKey(const KeyEvent& e) {
  const bool press = e.action == KeyAction::Press;
  if (step_ == Step::Zero && blocked()) return false;  // only Back
  if (step_ == Step::Mass) {
    const float d = hold_.step(e, 1.0f);
    if (d != 0.0f) {
      massG_ = HoldStep::apply(massG_, d, 1.0f, MASS_MIN_G, MASS_MAX_G);
      invalidate();
      return true;
    }
  }
  if (e.key == Key::Ok) {
    if (!press) return true;
    switch (step_) {
      case Step::Zero:
        if (ctx_.switches.active(Switch::Flange)) {
          ctx_.ui.toast("Bitte zuerst die Spritze herausnehmen.", WARN, TOAST_MS, Icon::Warning);
        } else {
          measure(Step::Zeroing);
        }
        break;
      case Step::Mass: measure(Step::Measuring); break;
      case Step::Result: save(); break;
      case Step::Failed: setStep(Step::Zero); break;
      default: break;
    }
    return true;
  }
  if (e.key == Key::Left) {
    if (!press) return e.action != KeyAction::Long;  // hold Left: back to the main screen
    switch (step_) {
      case Step::Zeroing: setStep(Step::Zero); return true;
      case Step::Mass: setStep(Step::Zero); return true;
      case Step::Measuring: setStep(Step::Mass); return true;
      default: return false;  // Zero, Result (discard), Failed: back
    }
  }
  return e.key == Key::Up || e.key == Key::Down || e.key == Key::Right;
}

void ForceCalScreen::update() {
  if (step_ != Step::Zeroing && step_ != Step::Measuring) return;
  LoadCell& lc = ctx_.loadCell;
  if (lc.averaging()) {
    if (!lc.online() || millis() - stepMs_ > MEASURE_TIMEOUT_MS) {
      lc.startAverage(1);  // ends the pending mean, nothing uses it
      fail_ = Fail::Offline;
      setStep(Step::Failed);
    }
    return;
  }
  if (step_ == Step::Zeroing) {
    offset_ = static_cast<int32_t>(lroundf(lc.average()));
    setStep(Step::Mass);
    return;
  }
  counts_ = lc.average() - static_cast<float>(offset_);
  if (fabsf(counts_) < MIN_COUNTS) {
    fail_ = Fail::Signal;
    setStep(Step::Failed);
    return;
  }
  countsPerN_ = counts_ / newtonOf(massG_);
  setStep(Step::Result);
}

void ForceCalScreen::draw(Painter& p, const Rect& body) {
  const LoadCell& lc = ctx_.loadCell;
  if (step_ == Step::Zero && !lc.online()) {
    noticeCard(p, body, Icon::Scale, ALARM, "Keine Messwerte", "Der Kraftsensor antwortet nicht.",
               "Bitte Kabel und Messverstärker prüfen.");
    return;
  }
  if (step_ == Step::Zero && ctx_.pump.syringeLoaded()) {
    noticeCard(p, body, Icon::Syringe, WARN, "Spritze eingespannt",
               "Für die Kalibrierung muss die Gabel frei sein.",
               "Bitte zuerst die Spritze entnehmen (Spritzentaste).");
    return;
  }
  if (step_ == Step::Failed) {
    char n[16], msg[96];
    if (fail_ == Fail::Offline) {
      noticeCard(p, body, Icon::Scale, ALARM, "Keine Messwerte", "Der Kraftsensor hat die Messung nicht beendet.",
                 "Bitte Kabel und Messverstärker prüfen, dann erneut versuchen.");
    } else {
      snprintf(msg, sizeof(msg), "Das Gewicht ändert den Messwert kaum (Signal %s).", fmtCounts(n, sizeof(n), counts_));
      noticeCard(p, body, Icon::Scale, ALARM, "Zu wenig Signal", msg,
                 "Gewicht, Druckrichtung und Verkabelung prüfen, dann erneut versuchen.");
    }
    return;
  }
  drawSteps(p, body);
}

void ForceCalScreen::drawSteps(Painter& p, const Rect& body) {
  const LoadCell& lc = ctx_.loadCell;
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const Rect head(x, body.y + 22, w, 28);
  char a[24], b[24], line[48];
  uint8_t dot = 0;

  switch (step_) {
    case Step::Zero: {
      headline(p, head, "Nullpunkt messen");
      if (ctx_.switches.active(Switch::Flange)) {
        hint(p, Rect(x + 8, body.y + 58, w - 16, 72), "In der Halterung steckt eine Spritze. Bitte herausnehmen.", TEXT);
        widgets::banner(p, Rect(x, body.y + 138, w, 32), Icon::Warning, "Gabel nicht frei", INK, WARN);
      } else {
        hint(p, Rect(x + 8, body.y + 58, w - 16, 72),
             "Die Gabel muss frei sein: keine Spritze, kein Gewicht. Dann OK drücken.");
        const Rect card(x, body.y + 136, w, 36);
        widgets::card(p, card);
        infusion_view::detailLine(p, card.inset(12, 0), "Rohwert", fmtCounts(a, sizeof(a), static_cast<float>(lc.raw())));
      }
      break;
    }
    case Step::Zeroing:
    case Step::Measuring: {
      dot = step_ == Step::Zeroing ? 0 : 1;
      headline(p, Rect(x, body.y + 46, w, 28), step_ == Step::Zeroing ? "Nullpunkt wird gemessen" : "Gewicht wird gemessen");
      const float rate = lc.rateHz() > 5.0f ? lc.rateHz() : lc.nominalRateHz();
      const float f = (millis() - stepMs_) / (lc.averageSamples() / rate * 1000.0f);
      widgets::progressBar(p, Rect(x + 50, body.y + 86, w - 100, 8), f > 1.0f ? 1.0f : f, INFO);
      hint(p, Rect(x + 8, body.y + 104, w - 16, 40), "Bitte nicht berühren.");
      break;
    }
    case Step::Mass: {
      dot = 1;
      headline(p, head, "Gewicht auflegen");
      hint(p, Rect(x + 8, body.y + 54, w - 16, 40), "Ein bekanntes Gewicht in Druckrichtung auflegen.");
      const Rect card(x, body.y + 98, w, 74);
      widgets::card(p, card, SURFACE_HI);
      p.frame(card, ACCENT, RADIUS, STROKE);
      bigValue(p, card.cx(), static_cast<int16_t>(card.y + 44), static_cast<int16_t>(card.w - 70),
               fmtNumber(a, sizeof(a), massG_, 0), "g", TEXT);
      snprintf(line, sizeof(line), "= %s PSI",
               fmtNumber(b, sizeof(b), syringe::psiFromForce(ctx_.settings.data(), newtonOf(massG_)), 2));
      p.text(Rect(card.x, card.y + 52, card.w, 18), line, FONT_BODY, TEXT_DIM, Align::Center);
      // Up / Down change the mass: the same marks as in the value editor.
      const float ty = card.y + 30.0f, lx = card.x + 22.0f, rx = card.right() - 22.0f;
      p.triangle(rx, ty - 5, rx + 7, ty + 3, rx - 7, ty + 3, TEXT_DIM);
      p.triangle(lx, ty + 5, lx - 7, ty - 3, lx + 7, ty - 3, TEXT_DIM);
      break;
    }
    case Step::Result: {
      dot = 2;
      headline(p, head, "Messung fertig", Icon::Check, RUN);
      const SettingsData& s = ctx_.settings.data();
      const float nPerPsi = syringe::forceFromPsi(s, 1.0f);
      char g[28], c[24], nw[24], old[24], off[16];
      snprintf(g, sizeof(g), "%s g = %s PSI", fmtNumber(a, sizeof(a), massG_, 0),
               fmtNumber(b, sizeof(b), syringe::psiFromForce(s, newtonOf(massG_)), 2));
      // Raw signal of the HX711 without a unit; the scale is shown per PSI for the current syringe.
      snprintf(c, sizeof(c), "%s", fmtCounts(a, sizeof(a), counts_));
      snprintf(nw, sizeof(nw), "%s /PSI", fmtNumber(a, sizeof(a), countsPerN_ * nPerPsi, 0));
      if (s.loadCellCountsPerN != 0.0f) {
        snprintf(old, sizeof(old), "%s /PSI", fmtNumber(b, sizeof(b), s.loadCellCountsPerN * nPerPsi, 0));
      } else {
        snprintf(old, sizeof(old), "nicht kalibriert");
      }
      const InfoRow rows[] = {
          {"Gewicht", g, INFO},
          {"Signal", c, INFO},
          {"Nullpunkt", fmtCounts(off, sizeof(off), static_cast<float>(offset_)), INFO},
          {"Neu", nw, RUN},
          {"Bisher", old, s.loadCellCountsPerN != 0.0f ? TEXT_DIM : WARN},
      };
      infoTable(p, Rect(x, body.y + 54, w, 122), rows, 5);
      break;
    }
    case Step::Failed: break;
  }
  widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 10), DOTS, dot);
}

uint8_t ForceCalScreen::softkeys(Softkey* out, uint8_t max) const {
  switch (step_) {
    case Step::Zero:
      if (blocked() || ctx_.switches.active(Switch::Flange)) return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
      return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Ok, "Messen", true}});
    case Step::Mass:
      return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Up, "Gewicht", false, Key::Down}, {Key::Ok, "Messen", true}});
    case Step::Zeroing:
    case Step::Measuring: return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}});
    case Step::Result: return setSoftkeys(out, max, {{Key::Left, "Verwerfen"}, {Key::Ok, "Speichern", true}});
    case Step::Failed: return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, "Erneut", true}});
  }
  return 0;
}

void ForceCalScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
