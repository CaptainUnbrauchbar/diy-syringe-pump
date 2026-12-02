#include "BolusScreen.h"
#include <Arduino.h>
#include "../app/Context.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "InfusionView.h"

using namespace theme;

void BolusScreen::onEnter() {
  if (!enteredFresh()) return;  // uncovered (e.g. after an alarm): update() compares with before
  given_ = false;
  running_ = ctx_.pump.state() == PumpState::Running;
}

void BolusScreen::stop() {
  if (ctx_.pump.bolusActive()) ctx_.pump.bolusStop();
}

void BolusScreen::onExit() { stop(); }

bool BolusScreen::onKey(const KeyEvent& e) {
  if (e.key != Key::Right) return false;
  // Only a Press on this screen starts (the manager drops Long/Repeat/Release of a key pressed
  // on another screen, so a key held while the screen opened never counts).
  if (e.action == KeyAction::Press) {
    if (ctx_.pump.bolusStart()) given_ = true;
    else ctx_.ui.toast("Bolus ist gerade nicht möglich.", WARN, theme::TOAST_MS, Icon::Warning);
    invalidate();
  } else if (e.action == KeyAction::Release) {
    stop();
    invalidate();
  }
  return true;
}

void BolusScreen::update() {
  const Pump& pump = ctx_.pump;
  const bool running = pump.state() == PumpState::Running;
  if (!pump.infusing() || (running_ && !running)) {
    stop();
    ctx_.ui.popToRoot();
    return;
  }
  running_ = running;
  if (ctx_.pump.bolusActive() && !ctx_.buttons.isDown(Key::Right)) {  // lost Release
    stop();
    invalidate();
  }
}

void BolusScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const bool active = pump.bolusActive();
  const float limit = pump.bolusLimitMl();
  const float given = given_ ? pump.bolusGivenMl() : 0.0f;
  const bool capHit = given_ && !active && given >= limit - 0.01f;
  char cap[24], b[24], line[32];
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);

  // One number of decimals for every volume of the screen (2 only for a cap below 1 ml); the bolus
  // rate without decimals, as in the settings.
  const uint8_t dec = infusion_view::volumeDecimalsFor(limit);
  snprintf(line, sizeof(line), "max. %s", infusion_view::volumeText(cap, sizeof(cap), limit, dec));
  infusion_view::holdCard(p, Rect(x, body.y + 6, w, 90), "Bolus", line, given,
                          limit > 0.0f ? given / limit : 0.0f, ACCENT, active, dec);

  const Rect hint(x, body.y + 102, w, 24);
  if (capHit) {
    infusion_view::iconLine(p, hint, Icon::Check, "Höchstmenge erreicht", RUN);
  } else {
    infusion_view::holdHint(p, hint, "gedrückt halten", active ? ACCENT : TEXT);
  }

  char num[16];
  const Rect rows(x + 4, body.y + 132, w - 8, 40);
  snprintf(b, sizeof(b), "%s ml/h", fmtNumber(num, sizeof(num), pump.bolusRateMlH(), 0));
  infusion_view::detailLine(p, rows.row(0, 2), "Bolusrate", b);
  infusion_view::detailLine(p, rows.row(1, 2), "Bolus gesamt", infusion_view::volumeText(b, sizeof(b), pump.bolusTotalMl(), dec));
}

uint8_t BolusScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Right, "Bolus", true}});
}

// --- Bolus mode "Menge und Zeit" ---------------------------------------------------------------

void BolusCheckScreen::open(float ml, uint32_t seconds) {
  ml_ = ml;
  seconds_ = seconds;
  if (ctx_.ui.contains(this)) ctx_.ui.popTo(this);
  else ctx_.ui.push(this);
  invalidate();
}

bool BolusCheckScreen::onKey(const KeyEvent& e) {
  // Ignore S/S here (S2): prevents accidentally stopping/resuming the basal infusion instead of starting the bolus.
  if (e.key == Key::StartStop) return true;
  if (e.key != Key::Ok) return false;  // Left: back without a bolus
  if (e.action != KeyAction::Press) return true;
  if (ctx_.pump.bolusStart(ml_, rateMlH())) {
    if (onStart_) onStart_(ml_);
    ctx_.ui.popToRoot();  // the main screen shows the bolus running
  } else {
    ctx_.ui.pop();
    ctx_.ui.toast("Bolus ist gerade nicht möglich.", WARN, theme::TOAST_MS, Icon::Warning);
  }
  return true;
}

// Ended or paused by an alarm meanwhile, or the amount no longer there (the infusion went on): back.
void BolusCheckScreen::update() {
  const Pump& pump = ctx_.pump;
  const bool possible = pump.infusing() && !pump.bolusActive() && pump.bolusAvailableMl() >= ml_ - 0.005f;
  if (!possible && manager() && manager()->current() == this) manager()->pop();
}

void BolusCheckScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  char vol[24], time[24], rate[24], after[32];
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const Rect card(x, static_cast<int16_t>(body.y + 10), w, 106);
  widgets::card(p, card);
  const Rect rows = card.inset(12, 3);
  constexpr uint8_t N = 4;
  infusion_view::detailLine(p, rows.row(0, N), "Bolusmenge", fmtVolume(vol, sizeof vol, ml_));
  infusion_view::detailLine(p, rows.row(1, N), "Abgabezeit", fmtDurationSec(time, sizeof time, seconds_));
  infusion_view::detailLine(p, rows.row(2, N), "Bolusrate", fmtRate(rate, sizeof rate, rateMlH()));
  // What follows the bolus: the infusion goes on (running) or stays paused.
  snprintf(after, sizeof after, "%s", pump.state() == PumpState::Running ? fmtRate(vol, sizeof vol, pump.rateMlH())
                                                                         : "pausiert");
  infusion_view::detailLine(p, rows.row(3, N), "Danach", after, TEXT);
  infusion_view::iconLine(p, Rect(x, static_cast<int16_t>(card.bottom() + 10), w, 22), Icon::Bolus,
                          "Bolus jetzt geben?", TEXT);
}

uint8_t BolusCheckScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Ok, "Starten", true}});
}
