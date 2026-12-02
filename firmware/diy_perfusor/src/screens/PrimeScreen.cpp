#include "PrimeScreen.h"
#include <Arduino.h>
#include "../Config.h"
#include "../app/Context.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "InfusionView.h"

using namespace theme;

void PrimeScreen::onEnter() {
  if (enteredFresh()) pressed_ = false;
}

void PrimeScreen::stop() {
  if (ctx_.pump.primeActive()) ctx_.pump.primeStop();
}

void PrimeScreen::onExit() { stop(); }

float PrimeScreen::pressMl() const {
  if (!pressed_) return 0.0f;
  const float v = ctx_.pump.primedMl() - pressStartMl_;
  return v > 0.0f ? v : 0.0f;
}

bool PrimeScreen::onKey(const KeyEvent& e) {
  if (e.key == Key::Ok) {
    if (e.action == KeyAction::Press) {
      stop();
      ctx_.ui.pop();
    }
    return true;
  }
  if (e.key != Key::Right) return false;
  // Only a Press on this screen starts (see BolusScreen).
  if (e.action == KeyAction::Press) {
    const float before = ctx_.pump.primedMl();
    if (ctx_.pump.primeStart()) {
      pressed_ = true;
      pressStartMl_ = before;
    } else {
      ctx_.ui.toast("Füllen ist gerade nicht möglich.", WARN, theme::TOAST_MS, Icon::Warning);
    }
    invalidate();
  } else if (e.action == KeyAction::Release) {
    stop();
    invalidate();
  }
  return true;
}

void PrimeScreen::update() {
  if (ctx_.pump.primeActive() && !ctx_.buttons.isDown(Key::Right)) {  // lost Release
    stop();
    invalidate();
  }
}

void PrimeScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const bool active = pump.primeActive();
  const float now = pressMl();
  const bool capHit = pressed_ && !active && now >= cfg::PRIME_MAX_ML - 0.01f;
  char cap[24], b[24], line[64];
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  constexpr uint8_t VOL_DECIMALS = 1;  // PRIME_MAX_ML = 2 ml: one decimal for every volume of the screen

  // The cap holds per key press (motor window), like the bolus cap: "max. 2,0 ml" on the card (V4 spacing).
  snprintf(line, sizeof(line), "max. %s", infusion_view::volumeText(cap, sizeof(cap), cfg::PRIME_MAX_ML, VOL_DECIMALS));
  infusion_view::holdCard(p, Rect(x, body.y + 6, w, 90), "Gefüllt", line, pump.primedMl(),
                          now / cfg::PRIME_MAX_ML, INFO, active, VOL_DECIMALS);

  const Rect hint(x, body.y + 102, w, 24);
  if (capHit) {
    infusion_view::iconLine(p, hint, Icon::Check, "Höchstmenge erreicht", RUN);
  } else {
    infusion_view::holdHint(p, hint, "gedrückt halten", active ? INFO : TEXT);
  }
  p.text(Rect(x, body.y + 128, w, 18), "bis Tropfen austreten.", FONT_BODY, TEXT_DIM, Align::Center);
  const Rect row(x + 4, body.y + 152, w - 8, 20);
  if (pump.contentKnown()) {
    infusion_view::detailLine(p, row, "Inhalt", infusion_view::volumeText(b, sizeof(b), pump.contentMl(), VOL_DECIMALS));
  } else {
    infusion_view::detailLine(p, row, "Inhalt", infusion_view::VOLUME_UNKNOWN, TEXT_DIM);
  }
}

uint8_t PrimeScreen::softkeys(Softkey* out, uint8_t max) const {
  // After a prime the next step is usually "Fertig": then OK is the primary key.
  const bool primed = pressed_ && !ctx_.pump.primeActive();
  return setSoftkeys(out, max, {{Key::Right, "Füllen", !primed}, {Key::Ok, "Fertig", primed}});
}
