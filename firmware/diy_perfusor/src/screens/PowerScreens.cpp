#include "PowerScreens.h"
#include <Arduino.h>
#include <stdio.h>
#include "../app/Context.h"
#include "../app/ErrorCodes.h"
#include "../ui/Format.h"

using namespace theme;

void ChargeScreen::draw(Painter& p, const Rect& body) {
  const PowerManager& pm = ctx_.power;
  const ChargeUi ch = pm.charge();
  const int8_t pct = pm.percent();
  char pctText[8];
  if (pct >= 0) {
    snprintf(pctText, sizeof pctText, "%d %%", pct);
  } else {
    snprintf(pctText, sizeof pctText, "-- %%");
  }
  p.fill(body, BG);
  const float frac = pct >= 0 ? pct / 100.0f : -1.0f;
  const bool bolt = ch == ChargeUi::Charging;
  const bool wrong = pm.adapterWrong();
  const bool problem = wrong || ch == ChargeUi::NoBattery;
  const uint16_t accent = problem ? WARN : ch == ChargeUi::Full ? RUN : TEXT;

  widgets::battery(p, Rect(body.cx() - 66, 46, 132, 62), frac, accent, bolt);
  p.text(Rect(0, 116, body.w, 40), pctText, FONT_HERO, TEXT, Align::Center);

  const char* state = "Akku wird geladen";
  char detail[64] = "";
  switch (ch) {
    case ChargeUi::Full: state = "Akku ist voll"; break;
    case ChargeUi::NoBattery:
      state = "Akku nicht erkannt";
      snprintf(detail, sizeof detail, "Akku und Stecker prüfen (E%u).", errorNumber(ErrorCode::NoBattery));
      break;
    case ChargeUi::Idle:
      state = "Netzteil verbunden";
      snprintf(detail, sizeof detail, "Laden pausiert.");
      break;
    default: {
      const uint32_t s = pm.secondsToFull();
      if (s > 0) {
        char t[24];
        snprintf(detail, sizeof detail, "Voll in etwa %s", fmtDuration(t, sizeof t, s));
      }
      break;
    }
  }
  if (wrong) {  // the charger cut the adapter off: the pump runs from the battery
    state = "Falsches Netzteil";
    snprintf(detail, sizeof detail, "Spannung zu hoch (E%u).", errorNumber(ErrorCode::WrongAdapter));
  }
  p.text(Rect(0, 162, body.w, 26), state, FONT_TITLE, problem ? WARN : TEXT, Align::Center);
  if (*detail) p.text(Rect(0, 188, body.w, 20), detail, FONT_BODY, TEXT_DIM, Align::Center);
}

void BatteryScreen::draw(Painter& p, const Rect& body) {
  const PowerManager& pm = ctx_.power;
  const int8_t pct = pm.percent();
  const ChargeUi ch = pm.charge();
  char pctText[8], t[24], detail[64] = "";
  snprintf(pctText, sizeof pctText, pct >= 0 ? "%d %%" : "-- %%", pct);

  const char* state = "Akkubetrieb";
  uint16_t color = TEXT;
  if (pm.mains()) {
    switch (ch) {
      case ChargeUi::Full:
        state = "Akku ist voll";
        color = RUN;
        snprintf(detail, sizeof detail, "Die Pumpe läuft am Netzteil.");
        break;
      case ChargeUi::NoBattery:
        state = "Akku nicht erkannt";
        color = WARN;
        snprintf(detail, sizeof detail, "Akku und Stecker prüfen (E%u).", errorNumber(ErrorCode::NoBattery));
        break;
      case ChargeUi::Idle:
        state = "Netzbetrieb";
        snprintf(detail, sizeof detail, "Der Akku wird gerade nicht geladen.");
        break;
      default: {
        state = "Akku wird geladen";
        const uint32_t s = pm.secondsToFull();
        if (s > 0) snprintf(detail, sizeof detail, "Voll in etwa %s", fmtDuration(t, sizeof t, s));
        break;
      }
    }
  } else if (pm.adapterWrong()) {
    state = "Falsches Netzteil";
    color = WARN;
    snprintf(detail, sizeof detail, "Spannung zu hoch, die Pumpe läuft aus dem Akku (E%u).",
             errorNumber(ErrorCode::WrongAdapter));
  } else {
    if (pm.level() == BatteryLevel::Low) {
      state = "Akku schwach";
      color = WARN;
    } else if (pm.level() != BatteryLevel::Ok) {
      state = "Akku fast leer";
      color = ALARM_TEXT;
    }
    // During an infusion at the learnt infusion current, else at the present load.
    const uint32_t s = ctx_.pump.infusing() ? pm.runtimeInfusionS() : pm.runtimeS();
    if (pm.battery().known()) snprintf(detail, sizeof detail, "Reicht etwa %s", fmtDuration(t, sizeof t, s));
  }

  const float frac = pct >= 0 ? pct / 100.0f : -1.0f;
  const bool bolt = ch == ChargeUi::Charging;
  widgets::battery(p, Rect(body.cx() - 50, body.y + 14, 100, 46), frac, color == TEXT ? TEXT_DIM : color, bolt,
                   INFO);
  p.text(Rect(0, body.y + 64, body.w, 36), pctText, FONT_VALUE, TEXT, Align::Center);
  p.text(Rect(MARGIN, body.y + 106, body.w - 2 * MARGIN, 24), state, FONT_TITLE, color, Align::Center);
  if (*detail) p.textBox(Rect(MARGIN + 6, body.y + 134, body.w - 2 * MARGIN - 12, 40), detail, FONT_BODY, TEXT_DIM,
                         Align::Center);
}

uint8_t BatteryScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}

void NoticeScreen::draw(Painter& p, const Rect& body) {
  p.fill(body, BG);
  widgets::iconBadge(p, body.cx(), 62, 64, icon_, BG, color_);
  const int16_t tw = static_cast<int16_t>(body.w - 2 * MARGIN);
  p.text(Rect(MARGIN, 104, tw, 30), title_, p.textWidth(title_, FONT_TITLE) <= tw ? FONT_TITLE : FONT_LABEL, TEXT,
         Align::Center);
  const Rect box(MARGIN + 6, 138, body.w - 2 * MARGIN - 12, 58);
  p.textBox(box, text_, FONT_BODY, TEXT_DIM, Align::Center);
  if (*hint_) p.text(Rect(CORNER_SAFE, 200, body.w - 2 * CORNER_SAFE, 20), hint_, FONT_BODY, TEXT_DIM, Align::Center);
}
