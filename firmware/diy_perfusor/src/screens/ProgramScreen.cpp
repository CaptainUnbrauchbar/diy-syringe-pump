#include "ProgramScreen.h"
#include <Arduino.h>
#include <math.h>
#include "../Config.h"
#include "../app/Context.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "../ui/ValueEditScreen.h"
#include "InfusionView.h"

using namespace theme;

namespace {

// The time editor shows durations as everywhere else: "8 min", "2 h 05 min".
void minutesText(char* buf, size_t n, float minutes) {
  fmtDuration(buf, n, static_cast<uint32_t>(minutes + 0.5f) * 60u);
}

// "Ganze Spritze" is the stop above the largest volume (Up past the content), see ValueEditScreen.
constexpr float WHOLE_ABOVE_ML = 1.0f;

bool near(float a, float b) { return fabsf(a - b) <= 1e-3f * (fabsf(b) > 1.0f ? fabsf(b) : 1.0f); }

// Toast text after a setter clamped something: name the limit and what followed (DESIGN 3.4).
// Returns the row that was limited (tagged "begrenzt") and optionally sets adjusted ("angepasst").
uint8_t clampMessage(char* buf, size_t n, const Program& pr, float entered, uint8_t row, uint8_t& adjusted) {
  enum : uint8_t { RATE, VOLUME, TIME, NONE = 0xFF };  // the rows of the screen
  adjusted = NONE;
  char v[24];
  if (row == VOLUME && entered > 0.0f && !near(pr.volumeMl(), entered)) {
    snprintf(buf, n, "Volumen auf %s begrenzt.", fmtVolume(v, sizeof(v), pr.volumeMl()));
    return VOLUME;
  }
  if (pr.rateCalculated() && (near(pr.rateMlH(), pr.rateMax()) || near(pr.rateMlH(), pr.rateMin()))) {
    snprintf(buf, n, "%s %s. Zeit angepasst.", near(pr.rateMlH(), pr.rateMax()) ? "Höchstrate" : "Mindestrate",
             fmtRate(v, sizeof(v), pr.rateMlH()));
    adjusted = TIME;
    return RATE;
  }
  if (pr.timeCalculated() && pr.timeS() >= Program::timeMaxS()) {
    snprintf(buf, n, "Zeit höchstens %s. Rate angepasst.", fmtDuration(v, sizeof(v), pr.timeS()));
    adjusted = RATE;
    return TIME;
  }
  if (row == TIME) {
    snprintf(buf, n, "Zeit auf %s begrenzt.", fmtDuration(v, sizeof(v), pr.timeS()));
    return TIME;
  }
  snprintf(buf, n, "An den Grenzwert angepasst.");
  return row;
}

}  // namespace

void ProgramScreen::onEnter() {
  if (!enteredFresh()) return;
  sel_ = 0;
  limited_ = NONE;
  adjusted_ = NONE;
}

// Keep the selected row visible beneath/above toasts (V4: when Time was just edited and clamped, toast goes on top).
bool ProgramScreen::toastOnTop() const { return sel_ != Rate; }

bool ProgramScreen::onKey(const KeyEvent& e) {
  const bool step = e.action == KeyAction::Press || e.action == KeyAction::Repeat;
  if (e.key == Key::Up || e.key == Key::Down) {
    if (step) {
      sel_ = static_cast<uint8_t>((sel_ + (e.key == Key::Down ? 1 : ROWS - 1)) % ROWS);
      invalidate();
    }
    return true;
  }
  if (e.key == Key::Ok) {
    if (e.action == KeyAction::Press) edit(sel_);
    return true;
  }
  if (e.key == Key::Right) {
    if (e.action == KeyAction::Press) {
      ctx_.pump.program().markSet();
      if (next_) next_();
    }
    return true;
  }
  if (e.key == Key::StartStop && e.action == KeyAction::Press) {
    ctx_.pump.program().markSet();  // the shown values count as confirmed; the App starts
    return false;
  }
  return false;
}

void ProgramScreen::edit(uint8_t row) {
  Pump& pump = ctx_.pump;
  const Program& prog = pump.program();
  const float content = pump.contentMl();
  ValueEditScreen::Spec s;
  s.okLabel = "Fertig";
  s.decimals = ValueEditScreen::AUTO_DECIMALS;
  switch (row) {
    case Volume:
      s.title = "Volumen";
      s.value = prog.volumeMl();
      s.min = cfg::VOLUME_MIN_ML;
      s.max = prog.maxVolume(content);
      s.stepFn = ValueEditScreen::volumeStep;
      s.unit = "ml";
      if (pump.contentKnown()) {
        s.offLabel = "Ganze Spritze";
        s.offValue = s.max + WHOLE_ABOVE_ML;
        if (s.value <= 0.0f) s.value = s.offValue;
      } else if (s.value <= 0.0f) {
        s.value = prog.effectiveVolume(content);
      }
      break;
    case Time:
      s.title = "Zeit";
      s.value = static_cast<float>((prog.timeS() + 30u) / 60u);
      if (s.value < cfg::TIME_MIN_MIN) s.value = cfg::TIME_MIN_MIN;
      s.min = cfg::TIME_MIN_MIN;
      s.max = cfg::TIME_MAX_MIN;
      s.stepFn = ValueEditScreen::minuteStep;
      s.decimals = 0;
      s.format = minutesText;
      s.clock = true;  // hours and minutes, digit by digit
      s.unit = "";
      break;
    default:
      s.title = "Rate";
      s.value = prog.rateMlH();
      s.min = prog.rateMin();
      s.max = prog.rateMax();
      s.stepFn = ValueEditScreen::rateStep;
      s.unit = "ml/h";
      break;
  }
  const float whole = s.offLabel ? s.offValue : -1.0f;
  ctx_.valueEdit.open(ctx_.ui, s, [this, row, whole](float v) {
    Pump& pmp = ctx_.pump;
    Program& pr = pmp.program();
    const float c = pmp.contentMl();
    if (row == Volume && whole > 0.0f && v >= whole - 0.5f * WHOLE_ABOVE_ML) v = 0.0f;  // "Ganze Spritze"
    bool clamped = false;
    if (row == Volume) clamped = pr.setVolume(v, c);
    else if (row == Time) clamped = pr.setTime(static_cast<uint32_t>(v + 0.5f) * 60u, c);
    else clamped = pr.setRate(v, c);
    limited_ = NONE;
    adjusted_ = NONE;
    if (clamped) {
      char msg[64];
      limited_ = clampMessage(msg, sizeof(msg), pr, v, row, adjusted_);
      ctx_.ui.toast(msg, WARN, 2500, Icon::Warning);
    }
    invalidate();
  });
}

void ProgramScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const Program& prog = pump.program();
  char v[24], t[24], r[24];
  infusion_view::wizardDots(p, body, infusion_view::WizardStep::Values);
  const Rect area(body.x + MARGIN, body.y + 20, body.w - 2 * MARGIN, body.h - 24);
  const bool defaults = !prog.isSet();
  const char* const LIMITED = "begrenzt";
  const char* const ADJUSTED = "angepasst";
  const char* const DEFAULT_TAG = "Standard";

  // Volume: "Ganze Spritze" shows the content it stands for, the words go into the tag line.
  const bool whole = prog.wholeSyringe();
  fmtVolumeNum(v, sizeof(v), whole ? prog.effectiveVolume(pump.contentMl()) : prog.volumeMl());
  const char* volTag = limited_ == Volume ? LIMITED
                       : adjusted_ == Volume ? ADJUSTED
                       : whole ? "Ganze Spritze"
                       : defaults ? DEFAULT_TAG
                       : nullptr;
  const uint16_t volTagC = (limited_ == Volume || adjusted_ == Volume) ? WARN : (whole ? INFO : TEXT_DIM);
  widgets::valueCard(p, area.row(Volume, ROWS, 6), Icon::Volume, "Volumen", v, "ml", sel_ == Volume, volTag, TEXT,
                     volTagC);

  fmtDuration(t, sizeof(t), prog.timeS());
  const bool timeCalc = prog.timeCalculated();
  const char* timeTag = limited_ == Time ? LIMITED
                        : adjusted_ == Time ? ADJUSTED
                        : timeCalc ? "berechnet"
                        : defaults ? DEFAULT_TAG
                        : nullptr;
  const uint16_t timeTagC = (limited_ == Time || adjusted_ == Time) ? WARN : (timeCalc ? INFO : TEXT_DIM);
  widgets::valueCard(p, area.row(Time, ROWS, 6), Icon::Clock, "Zeit", t, "", sel_ == Time, timeTag,
                     timeCalc ? INFO : TEXT, timeTagC);

  fmtRateNum(r, sizeof(r), prog.rateMlH());
  const bool rateCalc = prog.rateCalculated();
  const char* rateTag = limited_ == Rate ? LIMITED
                        : adjusted_ == Rate ? ADJUSTED
                        : rateCalc ? "berechnet"
                        : defaults ? DEFAULT_TAG
                        : nullptr;
  const uint16_t rateTagC = (limited_ == Rate || adjusted_ == Rate) ? WARN : (rateCalc ? INFO : TEXT_DIM);
  widgets::valueCard(p, area.row(Rate, ROWS, 6), Icon::Rate, "Rate", r, "ml/h", sel_ == Rate, rateTag,
                     rateCalc ? INFO : TEXT, rateTagC);
}

uint8_t ProgramScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max,
                     {{Key::Up, "Auswahl", false, Key::Down}, {Key::Ok, "Ändern"}, {Key::Right, "Weiter", true}});
}
