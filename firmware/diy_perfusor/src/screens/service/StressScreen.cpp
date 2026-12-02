#include "StressScreen.h"
#include <Arduino.h>
#include "../../Config.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

using Phase = StressTest::Phase;
using Fail = StressTest::Fail;
using Variant = StressTest::Variant;

const char* StressScreen::failText(Fail f) {
  switch (f) {
    case Fail::Syringe: return "Spritze im Halter";
    case Fail::Supply: return "Keine Antriebsspannung";
    case Fail::Driver: return "Treiber antwortet nicht";
    case Fail::DriverHot: return "Treiber überhitzt";
    case Fail::DriverShort: return "Kurzschluss am Motor";
    case Fail::Homing: return "Referenzfahrt fehlgeschlagen";
    case Fail::NoLeftSwitch: return "Linker Endschalter fehlt";
    case Fail::ShortTravel: return "Fahrweg zu kurz";
    case Fail::SwitchEarly: return "Endschalter zu früh";
    case Fail::WrongDirection: return "Falsche Richtung";
    case Fail::StepLoss: return "Schrittverlust";
    case Fail::Motor: return "Motor gestoppt";
    default: return "";
  }
}

void StressScreen::onExit() { test_.stop(); }

void StressScreen::toggle() {
  if (test_.active()) {
    test_.stop();
  } else if (!test_.start(test_.variant(), millis())) {
    const Fail f = test_.fail() != Fail::None ? test_.fail() : Fail::Motor;
    ctx_.ui.toast(f == Fail::Motor ? "Der Antrieb ist beschäftigt." : failText(f), WARN);
  }
  invalidate();
}

bool StressScreen::onKey(const KeyEvent& e) {
  const bool press = e.action == KeyAction::Press;
  switch (e.key) {
    case Key::Ok:
      if (press) toggle();
      return true;
    case Key::Up:
    case Key::Down:
      if (press) {
        test_.setVariant(test_.variant() == Variant::Quiet ? Variant::Loud : Variant::Quiet);
        invalidate();
      }
      return true;
    case Key::StartStop: return true;  // the interrupt already stopped the motor: update() ends the test
    default: return false;             // Left = back (onExit stops)
  }
}

void StressScreen::update() {
  const Phase before = test_.phase();
  test_.update(millis());
  if (test_.phase() != before) invalidate();
}

void StressScreen::draw(Painter& p, const Rect& body) {
  const StressTest::Stats& st = test_.stats();
  const PowerManager& pm = ctx_.power;
  const Motor& m = ctx_.motor;
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  char a[16], b[16], speed[32], run[32], bat[32], taken[32], drvS[32], loss[32], arms[24];

  // State card: the variant on the left, the phase on the right; a fault takes the whole card.
  const bool on = test_.active();
  const Phase ph = test_.phase();
  const bool failed = ph == Phase::Failed;
  const Rect card(x, body.y + 4, w, 26);
  widgets::card(p, card, failed ? ALARM_BG : on ? INFO_BG : SURFACE);
  if (on || failed) p.frame(card, failed ? ALARM : INFO, RADIUS, STROKE);
  const Rect inner(card.x + 10, card.y, card.w - 20, card.h);
  if (failed) {
    p.text(inner, failText(test_.fail()), FONT_LABEL, ALARM_TEXT, Align::Center);
  } else {
    p.text(inner, test_.variant() == Variant::Loud ? "Laut" : "Leise", FONT_LABEL, TEXT);
    const char* state = "bereit";
    uint16_t stateC = TEXT_DIM;
    switch (ph) {
      case Phase::Arms: state = "Greifarme auf"; stateC = INFO; break;
      case Phase::Homing: state = "Referenzfahrt"; stateC = INFO; break;
      case Phase::FindLeft: state = "Weg messen"; stateC = INFO; break;
      case Phase::Shuttle: state = "läuft"; stateC = RUN; break;
      case Phase::Check: state = "Prüffahrt"; stateC = INFO; break;
      case Phase::ArmsCycle: state = "Greifarme"; stateC = RUN; break;
      case Phase::Stopped: state = "angehalten"; break;
      case Phase::Empty: state = "Akku leer"; stateC = WARN; break;
      default: break;
    }
    p.text(inner, state, FONT_BODY, stateC, Align::Right);
  }

  // Rows
  snprintf(speed, sizeof speed, "%s mm/s · %s", fmtNumber(a, sizeof a, test_.speedMmS(), 1),
           test_.variant() == Variant::Loud ? "laut" : "leise");
  const uint32_t s = st.runMs / 1000;
  snprintf(run, sizeof run, "%lu:%02lu:%02lu · %lu Zykl.", static_cast<unsigned long>(s / 3600),
           static_cast<unsigned long>(s / 60 % 60), static_cast<unsigned long>(s % 60),
           static_cast<unsigned long>(st.cycles));
  uint16_t batC = INFO;
  if (!pm.batteryPresent()) {
    snprintf(bat, sizeof bat, "kein Akku");
    batC = WARN;
  } else if (pm.mains()) {
    snprintf(bat, sizeof bat, "Netzteil steckt");  // the charger feeds the pump: nothing is drained
    batC = WARN;
  } else {
    snprintf(bat, sizeof bat, "%s V · %s A", fmtNumber(a, sizeof a, pm.packV(), 2), fmtNumber(b, sizeof b, pm.currentA(), 2));
  }
  snprintf(taken, sizeof taken, "%s mAh · %s Wh", fmtNumber(a, sizeof a, st.mah, 0), fmtNumber(b, sizeof b, st.wh, 1));
  const uint32_t drv = test_.driverStatus();
  uint16_t drvC = RUN;
  if (!m.driverConnected()) {
    snprintf(drvS, sizeof drvS, "keine Antwort");
    drvC = ALARM_TEXT;
  } else if (drv & StressTest::DRV_OT) {
    snprintf(drvS, sizeof drvS, "zu heiß");
    drvC = ALARM_TEXT;
  } else if (st.otpwS) {  // the pre-warning (about 120 °C) at some time
    snprintf(drvS, sizeof drvS, "%s, %lu s warm", (drv & StressTest::DRV_OTPW) ? "warm" : "normal",
             static_cast<unsigned long>(st.otpwS));
    drvC = WARN;
  } else {
    snprintf(drvS, sizeof drvS, "%u mA · normal", static_cast<unsigned>(m.current()));
  }
  if (st.checks == 0) {
    snprintf(loss, sizeof loss, "Prüfung alle %u", static_cast<unsigned>(cfg::STRESS_CHECK_EVERY));
  } else {
    snprintf(loss, sizeof loss, "%s mm (max %s)", fmtSigned(a, sizeof a, st.lastLossMm, 2, ""),
             fmtNumber(b, sizeof b, st.maxLossMm, 2));
  }
  const uint16_t lossC = st.maxLossMm > cfg::STRESS_MAX_LOSS_MM ? ALARM_TEXT : st.checks ? RUN : TEXT_DIM;
  if (test_.variant() == Variant::Loud || st.armCycles) {
    snprintf(arms, sizeof arms, "%lu × zu/auf", static_cast<unsigned long>(st.armCycles));
  } else {
    snprintf(arms, sizeof arms, "bleiben offen");
  }
  const InfoRow rows[] = {
      {"Tempo", speed, on ? INFO : TEXT_DIM},
      {"Laufzeit", run, on ? INFO : TEXT_DIM},
      {"Akku", bat, batC},
      {"Entnommen", taken, INFO},
      {"Treiber", drvS, drvC},
      {"Schritte", loss, lossC},
      {"Greifarme", arms, INFO},
  };
  infoTable(p, Rect(x, body.y + 33, w, body.h - 36), rows, 7);
}

uint8_t StressScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Up, "Modus", false, Key::Down},
                                {Key::Ok, test_.active() ? "Stopp" : "Start"}});
}

void StressScreen::statusOverride(StatusInfo& s) const {
  serviceStatus(s);
  if (s.alarm == StatusAlarm::None && test_.active()) s.mode = StatusMode::Busy;
}

}  // namespace service
