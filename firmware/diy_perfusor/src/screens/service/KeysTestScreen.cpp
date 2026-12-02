#include "KeysTestScreen.h"
#include <Arduino.h>
#include "../../app/Context.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {

constexpr int16_t KEY_W = 48, KEY_H = 28, KEY_GAP = 4;

const char* actionWord(KeyAction a) {
  switch (a) {
    case KeyAction::Press: return "gedrückt";
    case KeyAction::Release: return "losgelassen";
    case KeyAction::Long: return "lang";
    default: return "wiederholt";
  }
}

const char* switchWord(Switch s) {
  switch (s) {
    case Switch::LimitRight: return "Referenz rechts";
    case Switch::LimitLeft: return "Endschalter links";
    default: return "Spritzenhalter";
  }
}

// Key symbol centred on (cx, cy).
void glyph(Painter& p, Key k, int16_t cx, int16_t cy, uint16_t color) {
  const float x = cx, y = cy, s = 6.0f;
  switch (k) {
    case Key::Up: p.triangle(x - s, y + s * 0.6f, x + s, y + s * 0.6f, x, y - s * 0.7f, color); break;
    case Key::Down: p.triangle(x - s, y - s * 0.6f, x + s, y - s * 0.6f, x, y + s * 0.7f, color); break;
    case Key::Left: p.triangle(x + s * 0.6f, y - s, x + s * 0.6f, y + s, x - s * 0.7f, y, color); break;
    case Key::Right: p.triangle(x - s * 0.6f, y - s, x - s * 0.6f, y + s, x + s * 0.7f, y, color); break;
    case Key::Ok: p.text(Rect(cx - 14, cy - 9, 28, 18), "OK", FONT_LABEL, color, Align::Center); break;
    case Key::Syringe: drawIcon(p, Icon::Syringe, cx, cy, 16, color); break;
    case Key::StartStop: drawIcon(p, Icon::PlayPause, cx, cy, 15, color); break;
    default: break;
  }
}

}  // namespace

void KeysTestScreen::onEnter() {
  if (!enteredFresh()) return;
  for (uint8_t i = 0; i < KEY_COUNT; i++) presses_[i] = 0;
  last_.key = Key::Count;
  isrStart_ = ctx_.buttons.isrEdges();
}

bool KeysTestScreen::onKey(const KeyEvent& e) {
  if (e.key == Key::Left && e.action == KeyAction::Long) {
    ctx_.ui.pop();
    return true;
  }
  const uint8_t k = static_cast<uint8_t>(e.key);
  if (e.action == KeyAction::Press && k < KEY_COUNT && presses_[k] < 999) presses_[k]++;
  if (e.action != KeyAction::Repeat) last_ = e;
  invalidate();
  return true;
}

void KeysTestScreen::keyBox(Painter& p, const Rect& r, Key k) {
  const bool down = ctx_.buttons.isDown(k);
  p.panel(r, down ? RUN : SURFACE_HI, 5);
  glyph(p, k, static_cast<int16_t>(r.x + 14), r.cy(), down ? INK : TEXT);
  char n[8];
  snprintf(n, sizeof(n), "%u", static_cast<unsigned>(presses_[static_cast<uint8_t>(k)]));
  p.text(Rect(r.x + 28, r.y, r.w - 32, r.h), n, FONT_BODY, down ? INK : TEXT_DIM, Align::Right);
}

void KeysTestScreen::draw(Painter& p, const Rect& body) {
  // Front panel in five columns: the cross (Left | Up/Down | Right), SYR over OK, LED over S/S.
  const int16_t x0 = static_cast<int16_t>(body.x + (body.w - 5 * KEY_W - 4 * KEY_GAP) / 2);
  const int16_t y0 = static_cast<int16_t>(body.y + 6);
  auto col = [x0](int i) { return static_cast<int16_t>(x0 + i * (KEY_W + KEY_GAP)); };
  auto row = [y0](int i) { return static_cast<int16_t>(y0 + i * (KEY_H + KEY_GAP)); };
  keyBox(p, Rect(col(1), row(0), KEY_W, KEY_H), Key::Up);
  keyBox(p, Rect(col(0), row(1), KEY_W, KEY_H), Key::Left);
  keyBox(p, Rect(col(2), row(1), KEY_W, KEY_H), Key::Right);
  keyBox(p, Rect(col(1), row(2), KEY_W, KEY_H), Key::Down);
  keyBox(p, Rect(col(3), row(0), KEY_W, KEY_H), Key::Syringe);
  keyBox(p, Rect(col(3), row(2), KEY_W, KEY_H), Key::Ok);
  keyBox(p, Rect(col(4), row(2), KEY_W, KEY_H), Key::StartStop);

  // Duo LED as it is lit right now.
  const Indicators& ind = ctx_.indicators;
  const bool lit = ind.green() || ind.red();
  const uint16_t led = ind.green() && ind.red() ? WARN : ind.green() ? RUN : ALARM;
  const Rect ledBox(col(4), row(0), KEY_W, KEY_H);
  p.frame(ledBox, LINE, 5, 1);
  dot(p, ledBox.cx(), ledBox.cy(), 7, lit, led);

  // Last event and the S/S interrupt count, between SYR and OK.
  const Rect info(col(3), row(1) - 5, col(4) + KEY_W - col(3), KEY_H + 10);
  if (last_.key == Key::Count) {
    p.text(info.topPart(info.h / 2), "Taste drücken", FONT_BODY, TEXT_DIM, Align::Center);
  } else {
    glyph(p, last_.key, static_cast<int16_t>(info.x + 12), static_cast<int16_t>(info.y + info.h / 4), ACCENT);
    p.text(Rect(info.x + 26, info.y, info.w - 26, info.h / 2), actionWord(last_.action), FONT_BODY, ACCENT);
  }
  char isr[32];
  snprintf(isr, sizeof(isr), "Interrupt: %lu", static_cast<unsigned long>(ctx_.buttons.isrEdges() - isrStart_));
  p.text(info.bottomPart(info.h / 2), isr, FONT_BODY, TEXT_DIM, Align::Center);

  // Switches with their pin level.
  const int16_t cardY = static_cast<int16_t>(row(2) + KEY_H + 8);
  const Rect card(body.x + MARGIN - 4, cardY, body.w - 2 * MARGIN + 8, body.bottom() - cardY - 4);
  widgets::card(p, card);
  const Rect rows = card.inset(0, 2);
  for (uint8_t i = 0; i < SWITCH_COUNT; i++) {
    const Switch s = static_cast<Switch>(i);
    const Rect r = rows.row(i, SWITCH_COUNT);
    const bool on = ctx_.switches.active(s);
    const uint16_t c = s == Switch::Flange ? RUN : WARN;
    dot(p, static_cast<int16_t>(r.x + 11), r.cy(), 5, on, c);
    p.text(Rect(r.x + 21, r.y, 140, r.h), switchWord(s), FONT_BODY, on ? TEXT : TEXT_DIM);
    char lv[20];
    snprintf(lv, sizeof(lv), "GP%u %s", static_cast<unsigned>(Switches::pin(s)), ctx_.switches.pinLevel(s) ? "HIGH" : "LOW");
    p.text(Rect(r.x, r.y, r.w - 7, r.h), lv, FONT_BODY, on ? c : TEXT_DIM, Align::Right);
  }
}

uint8_t KeysTestScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "halten: Zurück"}});
}

void KeysTestScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
