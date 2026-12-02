#include "VolumeCalScreen.h"
#include <Arduino.h>
#include <math.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../app/Syringe.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "../../ui/ValueEditScreen.h"
#include "../InfusionView.h"

using namespace theme;

namespace service {

namespace {
constexpr float SPEED_MM_S = cfg::PRIME_SPEED_MM_S;  // gentle on the line, no splashing
constexpr float WEIGHT_MIN_G = 0.1f, WEIGHT_MAX_G = 70.0f;
constexpr float DEVIATION_WARN = 0.10f;  // larger change than this: check the measurement
constexpr uint8_t DOTS = 4;              // prepare, dispense, weigh, result
constexpr uint8_t DOTS_FILL = 3;         // prepare, weigh, result
constexpr uint8_t CHOICES = sizeof(cfg::CALIBRATION_DISPENSE_CHOICES_ML) / sizeof(cfg::CALIBRATION_DISPENSE_CHOICES_ML[0]);
}  // namespace

// --- State ---------------------------------------------------------------------------------------

void VolumeCalScreen::onEnter() {
  if (!enteredFresh()) return;
  step_ = Step::Prepare;
  doneMm_ = targetMm_ = 0.0f;
  weightG_ = 0.0f;
  if (!fits(dispenseMl_)) dispenseMl_ = cfg::CALIBRATION_DISPENSE_ML;  // the last choice when it still fits
}

bool VolumeCalScreen::fits(float ml) const {
  const Pump& pump = ctx_.pump;
  if (ml > pump.capacityMl() + 1e-3f) return false;
  return !pump.contentKnown() || pump.contentMl() >= ml + 0.5f;
}

void VolumeCalScreen::chooseVolume(int8_t dir) {
  int8_t i = 0;
  for (uint8_t k = 0; k < CHOICES; k++)
    if (fabsf(cfg::CALIBRATION_DISPENSE_CHOICES_ML[k] - dispenseMl_) < 1e-3f) i = static_cast<int8_t>(k);
  for (int8_t k = static_cast<int8_t>(i + dir); k >= 0 && k < static_cast<int8_t>(CHOICES); k += dir) {
    if (!fits(cfg::CALIBRATION_DISPENSE_CHOICES_ML[k])) continue;
    dispenseMl_ = cfg::CALIBRATION_DISPENSE_CHOICES_ML[k];
    invalidate();
    return;
  }
}

float VolumeCalScreen::fillMm() const {
  const SettingsData& s = ctx_.settings.data();
  if (!s.emptyPosValid) return 0.0f;
  return ctx_.motor.positionSteps() / cfg::STEPS_PER_MM - s.emptyPosMm;
}

void VolumeCalScreen::onExit() {
  if (step_ != Step::Dispensing) return;
  ctx_.pump.serviceStop();
  endSegment();
}

// The running dispense has stopped: count its travel, then weigh or wait for "Weiter".
void VolumeCalScreen::endSegment() {
  doneMm_ += ctx_.pump.serviceMovedMm();
  if (doneMm_ >= targetMm_ - 0.005f) toWeigh();
  else setStep(Step::Stopped);
}

void VolumeCalScreen::setStep(Step s) {
  step_ = s;
  invalidate();
}

const char* VolumeCalScreen::blockReason(const char** detail) const {
  const Pump& pump = ctx_.pump;
  if (mode_ == Mode::Fill) {
    if (pump.state() != PumpState::Ready) {
      *detail = "Bitte eine gewogene, mit Wasser gefüllte Spritze ohne Luftblasen einlegen.";
      return "Keine Spritze";
    }
    if (!ctx_.settings.data().emptyPosValid) {
      *detail = "Bitte zuerst die Leerposition kalibrieren.";
      return "Leerposition fehlt";
    }
    if (fillMm() < cfg::CALIBRATION_FILL_MIN_MM) {
      char v[16];
      snprintf(detail_, sizeof(detail_), "Für eine genaue Messung braucht es mindestens %s mm Kolbenweg.",
               fmtNumber(v, sizeof(v), cfg::CALIBRATION_FILL_MIN_MM, 0));
      *detail = detail_;
      return "Zu wenig Inhalt";
    }
    return nullptr;
  }
  if (pump.state() != PumpState::Ready) {
    *detail = "Bitte eine mit Wasser gefüllte Spritze einlegen und die Leitung füllen.";
    return "Keine Spritze";
  }
  if (pump.contentKnown() && pump.contentMl() < cfg::CALIBRATION_DISPENSE_ML + 0.5f) {
    char v[16];
    snprintf(detail_, sizeof(detail_), "Die Kalibrierung gibt %s ab. Bitte eine vollere Spritze einlegen.",
             fmtVolume(v, sizeof(v), cfg::CALIBRATION_DISPENSE_ML));
    *detail = detail_;
    return "Zu wenig Inhalt";
  }
  if (!ctx_.power.driveSupply()) {
    *detail = "Bitte das Netzteil anschließen.";
    return "Keine Stromversorgung";
  }
  if (!pump.driverReady()) {
    *detail = "Der Motortreiber antwortet nicht. Bitte die Motorversorgung prüfen.";
    return "Antrieb nicht bereit";
  }
  return nullptr;
}

float VolumeCalScreen::targetMm() const { return syringe::mmFromMl(ctx_.settings.data(), dispenseMl_); }

float VolumeCalScreen::movedMm() const {
  return step_ == Step::Dispensing ? doneMm_ + ctx_.pump.serviceMovedMm() : doneMm_;
}

float VolumeCalScreen::newMlPerCm() const {
  return doneMm_ > 0.0f ? weightG_ / cfg::WATER_G_PER_ML / (doneMm_ / 10.0f) : 0.0f;
}

bool VolumeCalScreen::startDispense() {
  const float seg = targetMm_ - doneMm_;
  if (seg < 0.01f || !ctx_.pump.serviceDispense(seg, SPEED_MM_S)) return false;
  setStep(Step::Dispensing);
  return true;
}

void VolumeCalScreen::toWeigh() {
  // Start value: what the old calibration says was given (the scale usually shows about that).
  weightG_ = roundf(syringe::mlFromMm(ctx_.settings.data(), doneMm_) * cfg::WATER_G_PER_ML * 100.0f) / 100.0f;
  setStep(Step::Weigh);
}

void VolumeCalScreen::openEditor() {
  ValueEditScreen::Spec s;
  s.title = "Gewogen";
  s.value = weightG_;
  s.min = WEIGHT_MIN_G;
  s.max = WEIGHT_MAX_G;
  s.step = 0.01f;
  s.decimals = 2;
  s.unit = "g";
  s.caption = "Wasser: 0,998 g pro ml";
  s.okLabel = "Fertig";
  ctx_.valueEdit.open(ctx_.ui, s, [this](float v) {
    weightG_ = v;
    setStep(Step::Result);
  });
}

void VolumeCalScreen::save() {
  const float v = newMlPerCm();
  if (v < cfg::ML_PER_CM_MIN || v > cfg::ML_PER_CM_MAX) return;
  ctx_.settings.data().mlPerCm = v;
  ctx_.settings.validate();
  ctx_.saveSettings();
  ctx_.ui.pop();
  ctx_.ui.toast("Volumen pro cm gespeichert.", RUN, TOAST_MS, Icon::Check);
}

void VolumeCalScreen::update() {
  if (step_ == Step::Dispensing && !ctx_.pump.serviceBusy()) endSegment();
}

// --- Keys ----------------------------------------------------------------------------------------

bool VolumeCalScreen::onKey(const KeyEvent& e) {
  const bool press = e.action == KeyAction::Press;
  const char* detail = nullptr;
  if (step_ == Step::Prepare && blockReason(&detail)) return false;  // only Back
  // S/S belongs to the dispense here (it must not start an infusion): in Stopped it continues.
  if (e.key == Key::StartStop) {
    if (press && step_ == Step::Stopped && !startDispense())
      ctx_.ui.toast("Weiter ist nicht möglich.", WARN, TOAST_MS, Icon::Warning);
    return true;
  }
  switch (step_) {
    case Step::Prepare:
      if (mode_ == Mode::Fill) {
        if (e.key == Key::Ok) {
          if (!press) return true;
          doneMm_ = fillMm();  // the travel at this moment (nothing moves until the result is saved)
          toWeigh();
          return true;
        }
        break;
      }
      if ((e.key == Key::Up || e.key == Key::Down) && (press || e.action == KeyAction::Repeat)) {
        chooseVolume(e.key == Key::Up ? 1 : -1);
        return true;
      }
      if (e.key == Key::Ok) {
        if (!press) return true;
        targetMm_ = targetMm();
        doneMm_ = 0.0f;
        if (!startDispense()) ctx_.ui.toast("Abgabe ist gerade nicht möglich.", WARN, TOAST_MS, Icon::Warning);
        return true;
      }
      break;
    case Step::Dispensing:
      if (e.key == Key::Left) {
        if (press) ctx_.pump.serviceStop();  // update() goes to Stopped
        return true;
      }
      break;
    case Step::Stopped:
      if (e.key == Key::Ok) {
        if (press && !startDispense()) ctx_.ui.toast("Weiter ist nicht möglich.", WARN, TOAST_MS, Icon::Warning);
        return true;
      }
      if (e.key == Key::Right) {
        if (press && doneMm_ >= MIN_WEIGH_MM) toWeigh();
        return true;
      }
      if (e.key == Key::Left && press) {
        setStep(Step::Prepare);  // the scale has to be zeroed again
        return true;
      }
      break;
    case Step::Weigh: {
      const float d = hold_.step(e, 0.01f);
      if (d != 0.0f) {
        weightG_ = HoldStep::apply(weightG_, d, 0.01f, WEIGHT_MIN_G, WEIGHT_MAX_G);
        invalidate();
        return true;
      }
      if (e.key == Key::Right) {
        if (press) openEditor();
        return true;
      }
      if (e.key == Key::Ok) {
        if (press) setStep(Step::Result);
        return true;
      }
      break;
    }
    case Step::Result:
      if (e.key == Key::Ok) {
        if (press) save();
        return true;
      }
      if (e.key == Key::Left && press) {
        setStep(Step::Weigh);
        return true;
      }
      break;
  }
  if (step_ == Step::Weigh && mode_ == Mode::Fill && e.key == Key::Left && press) {
    setStep(Step::Prepare);
    return true;
  }
  if (e.key == Key::Left) return !press && e.action != KeyAction::Long;  // hold Left: main screen
  return e.key == Key::Up || e.key == Key::Down || e.key == Key::Right || e.key == Key::Ok;
}

uint8_t VolumeCalScreen::softkeys(Softkey* out, uint8_t max) const {
  const char* detail = nullptr;
  switch (step_) {
    case Step::Prepare:
      if (blockReason(&detail)) return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
      if (mode_ == Mode::Fill) return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Ok, "Wiegen", true}});
      return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Up, "Menge", false, Key::Down}, {Key::Ok, "Abgeben", true}});
    case Step::Dispensing: return setSoftkeys(out, max, {{Key::StartStop, "Stopp", false, Key::Left}});
    case Step::Stopped:
      if (doneMm_ >= MIN_WEIGH_MM)
        return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Right, "Wiegen"}, {Key::Ok, "Weiter", true}});
      return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, "Weiter", true}});
    case Step::Weigh:
      return setSoftkeys(out, max, {{Key::Up, "", false, Key::Down}, {Key::Right, "Eingabe"}, {Key::Ok, "Weiter", true}});
    case Step::Result: {
      const float v = newMlPerCm();
      if (v < cfg::ML_PER_CM_MIN || v > cfg::ML_PER_CM_MAX) return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
      return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Ok, "Speichern", true}});
    }
  }
  return 0;
}

void VolumeCalScreen::statusOverride(StatusInfo& s) const {
  serviceStatus(s);
  if (s.alarm == StatusAlarm::None && step_ == Step::Dispensing) s.mode = StatusMode::Running;
}

// --- Drawing -------------------------------------------------------------------------------------

void VolumeCalScreen::draw(Painter& p, const Rect& body) {
  const SettingsData& s = ctx_.settings.data();
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const Rect head(x, body.y + 22, w, 28);
  char a[24], b[24], c[24], line[64];
  uint8_t dot = 0;

  switch (step_) {
    case Step::Prepare: {
      const char* detail = nullptr;
      const char* why = blockReason(&detail);
      if (why) {
        // What is needed only matters before a syringe is in (the other refusals are about the pump).
        noticeCard(p, body, Icon::Volume, WARN, why, detail,
                   ctx_.pump.state() != PumpState::Ready
                       ? (mode_ == Mode::Fill ? "Dazu: Feinwaage (0,01 g)." : "Dazu: Becher und Feinwaage.")
                       : nullptr);
        return;
      }
      if (mode_ == Mode::Fill) {
        headline(p, head, "Füllung wiegen");
        hint(p, Rect(x + 4, body.y + 54, w - 8, 66),
             "Gewicht des Wassers: Spritze gefüllt minus ganz ausgedrückt (Konus nass).");
        const Rect card(x, body.y + 126, w, 48);
        widgets::card(p, card);
        const Rect rows = card.inset(12, 4);
        snprintf(line, sizeof(line), "%s mm", fmtNumber(b, sizeof(b), fillMm(), 2));
        infusion_view::detailLine(p, rows.row(0, 2), "Kolbenweg", line);
        snprintf(c, sizeof(c), "%s ml/cm", fmtNumber(a, sizeof(a), s.mlPerCm, 3));
        infusion_view::detailLine(p, rows.row(1, 2), "Bisher", c);
        break;
      }
      headline(p, head, "Waage vorbereiten");
      hint(p, Rect(x + 4, body.y + 54, w - 8, 66),
           "Leitung in einen Becher auf der Waage legen, Waage auf null stellen, dann OK drücken.");
      const Rect card(x, body.y + 126, w, 48);
      widgets::card(p, card);
      const Rect rows = card.inset(12, 4);
      snprintf(line, sizeof(line), "%s = %s mm", fmtVolume(a, sizeof(a), dispenseMl_),
               fmtNumber(b, sizeof(b), targetMm(), 2));
      infusion_view::detailLine(p, rows.row(0, 2), "Abgabe", line);
      snprintf(c, sizeof(c), "%s ml/cm", fmtNumber(a, sizeof(a), s.mlPerCm, 3));
      infusion_view::detailLine(p, rows.row(1, 2), "Bisher", c);
      break;
    }
    case Step::Dispensing:
    case Step::Stopped: {
      dot = 1;
      const bool running = step_ == Step::Dispensing;
      const float mm = movedMm();
      const float target = targetMm_ > 0.0f ? targetMm_ : 1.0f;
      if (running) headline(p, head, "Wird abgegeben …");
      else headline(p, head, "Angehalten", Icon::Pause, WARN);
      const Rect card(x, body.y + 56, w, 80);
      widgets::card(p, card, running ? INFO_BG : SURFACE);
      if (running) p.frame(card, INFO, RADIUS, STROKE);
      bigValue(p, card.cx(), static_cast<int16_t>(card.y + 46), static_cast<int16_t>(card.w - 24),
               fmtNumber(a, sizeof(a), syringe::mlFromMm(s, mm), 2), "ml", running ? INFO : TEXT);
      widgets::progressBar(p, Rect(card.x + 14, card.bottom() - 18, card.w - 28, 8), mm / target, INFO,
                           running ? mix(BG, INFO, 70) : SURFACE_HI);
      snprintf(line, sizeof(line), "%s von %s mm", fmtNumber(a, sizeof(a), mm, 2), fmtNumber(b, sizeof(b), targetMm_, 2));
      p.text(Rect(x, body.y + 142, w, 18), line, FONT_BODY, TEXT_DIM, Align::Center);
      if (!running) {
        p.text(Rect(x, body.y + 160, w, 18),
               doneMm_ >= MIN_WEIGH_MM ? "Weiter abgeben oder jetzt wiegen." : "OK gibt den Rest ab.", FONT_BODY,
               TEXT_DIM, Align::Center);
      }
      break;
    }
    case Step::Weigh: {
      dot = mode_ == Mode::Fill ? 1 : 2;
      headline(p, head, mode_ == Mode::Fill ? "Gewicht eingeben" : "Gewicht ablesen");
      hint(p, Rect(x + 4, body.y + 54, w - 8, 40),
           mode_ == Mode::Fill ? "Gewicht des Wassers eingeben." : "Gewicht von der Waage eingeben.");
      const Rect card(x, body.y + 98, w, 74);
      widgets::card(p, card, SURFACE_HI);
      p.frame(card, ACCENT, RADIUS, STROKE);
      bigValue(p, card.cx(), static_cast<int16_t>(card.y + 44), static_cast<int16_t>(card.w - 70),
               fmtNumber(a, sizeof(a), weightG_, 2), "g", TEXT);
      snprintf(line, sizeof(line), "Bisher %s g",
               fmtNumber(b, sizeof(b), syringe::mlFromMm(s, doneMm_) * cfg::WATER_G_PER_ML, 2));
      p.text(Rect(card.x, card.y + 52, card.w, 18), line, FONT_BODY, TEXT_DIM, Align::Center);
      // Up / Down change the weight: same triangle marks as ForceCalScreen and ValueEditScreen (P2).
      const float ty = card.y + 30.0f, lx = card.x + 22.0f, rx = card.right() - 22.0f;
      p.triangle(rx, ty - 5, rx + 7, ty + 3, rx - 7, ty + 3, TEXT_DIM);
      p.triangle(lx, ty + 5, lx - 7, ty - 3, lx + 7, ty - 3, TEXT_DIM);
      break;
    }
    case Step::Result: {
      dot = mode_ == Mode::Fill ? 2 : 3;
      const float v = newMlPerCm();
      const float dev = s.mlPerCm > 0.0f ? v / s.mlPerCm - 1.0f : 0.0f;
      const bool valid = v >= cfg::ML_PER_CM_MIN && v <= cfg::ML_PER_CM_MAX;
      const bool large = fabsf(dev) > DEVIATION_WARN;
      if (!valid) headline(p, head, "Wert ungültig", Icon::Cross, ALARM);
      else if (large) headline(p, head, "Große Abweichung", Icon::Warning, WARN);
      else headline(p, head, "Ergebnis", Icon::Check, RUN);
      char mm[24], g[24], old[24], nw[24], d[24];
      snprintf(mm, sizeof(mm), "%s mm", fmtNumber(a, sizeof(a), doneMm_, 2));
      snprintf(g, sizeof(g), "%s g", fmtNumber(b, sizeof(b), weightG_, 2));
      snprintf(old, sizeof(old), "%s ml/cm", fmtNumber(a, sizeof(a), s.mlPerCm, 3));
      snprintf(nw, sizeof(nw), "%s ml/cm", fmtNumber(b, sizeof(b), v, 3));
      const InfoRow rows[] = {
          {"Weg", mm, INFO},
          {"Gewogen", g, INFO},
          {"Bisher", old, TEXT_DIM},
          {"Neu", nw, !valid ? ALARM_TEXT : (large ? WARN : RUN)},
          {"Abweichung", fmtSigned(d, sizeof(d), dev * 100.0f, 1, "%"), large ? WARN : INFO},
      };
      infoTable(p, Rect(x, body.y + 54, w, 122), rows, 5);
      break;
    }
  }
  widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 10), mode_ == Mode::Fill ? DOTS_FILL : DOTS, dot);
}

}  // namespace service
