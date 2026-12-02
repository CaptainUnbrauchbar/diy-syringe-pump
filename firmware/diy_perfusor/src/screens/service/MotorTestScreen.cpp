#include "MotorTestScreen.h"
#include <Arduino.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../app/Syringe.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

// Up to the motor speed cap (5 mm/s), from 1 mm/s in 0.5 mm/s steps (2026-10-29: the quiet limit lies
// between 2 and 3 mm/s).
const float MotorTestScreen::SPEEDS[SPEED_COUNT] = {0.05f, 0.1f, 0.2f, 0.5f, 1.0f, 1.5f, 2.0f,
                                                    2.5f,  3.0f, 3.5f, 4.0f, 4.5f, 5.0f};
static_assert(5.0f <= cfg::MOTOR_MAX_SPEED_MM_S, "motor test faster than the cap");

namespace {

const char* stopWord(StopReason r) {
  switch (r) {
    case StopReason::None: return "-";
    case StopReason::User:
    case StopReason::Halt: return "angehalten";
    case StopReason::LimitRight: return "Endschalter rechts";
    case StopReason::LimitLeft: return "Endschalter links";
    case StopReason::Emergency: return "Not-Halt";
    case StopReason::ForceLimit: return "Druckgrenze";
    case StopReason::Disabled: return "Treiber aus";
    case StopReason::Target: return "Ziel erreicht";
    case StopReason::StopKey: return "Taste S/S";
    case StopReason::WrongDirection: return "Richtung falsch";
    default: return "?";
  }
}

}  // namespace

bool MotorTestScreen::refused() const { return ctx_.pump.syringeLoaded(); }

bool MotorTestScreen::armsReady() const {
  const SettingsData& s = ctx_.settings.data();
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (!ctx_.grippers.attached(i) || ctx_.grippers.angle(i) != s.servoOpen[i]) return false;
  }
  return millis() - armsMs_ >= cfg::SERVO_MOVE_MS;
}

void MotorTestScreen::openArms() {
  const SettingsData& s = ctx_.settings.data();
  bool moved = false;
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (!ctx_.grippers.attached(i) || ctx_.grippers.angle(i) != s.servoOpen[i]) {
      ctx_.grippers.setAngle(i, s.servoOpen[i]);
      moved = true;
    }
  }
  armsMs_ = millis() - (moved ? 0 : cfg::SERVO_MOVE_MS);
}

void MotorTestScreen::onEnter() {
  jogDir_ = 0;
  if (!refused()) openArms();  // never move the head with closed arms
}

void MotorTestScreen::onExit() {
  jogDir_ = 0;
  if (ctx_.motor.moving() && !ctx_.pump.motionActive()) ctx_.motor.stopNow(StopReason::User);
}

void MotorTestScreen::jog() { ctx_.motor.jog(jogDir_ * SPEEDS[speedIdx_]); }

void MotorTestScreen::stopJog() {
  jogDir_ = 0;
  ctx_.motor.stop();  // ramp down
}

bool MotorTestScreen::onKey(const KeyEvent& e) {
  if (refused()) return false;  // only Back
  const bool press = e.action == KeyAction::Press;
  Motor& m = ctx_.motor;
  switch (e.key) {
    case Key::Left:
    case Key::Right: {
      const int8_t dir = e.key == Key::Right ? 1 : -1;
      if (press) {
        if (!armsReady()) {
          ctx_.ui.toast("Die Greifarme öffnen sich …", WARN);
        } else {
          if (m.homing()) m.stopNow(StopReason::User);
          jogDir_ = dir;
          jog();
        }
      } else if (e.action == KeyAction::Release && jogDir_ == dir) {
        stopJog();
      }
      invalidate();
      return true;
    }
    case Key::Up:
    case Key::Down:
      if (press) {
        if (e.key == Key::Up && speedIdx_ + 1 < SPEED_COUNT) speedIdx_++;
        if (e.key == Key::Down && speedIdx_ > 0) speedIdx_--;
        if (jogDir_ != 0) jog();
        invalidate();
      }
      return true;
    case Key::Syringe:
      if (press) {
        if (m.moving()) {
          jogDir_ = 0;
          m.stopNow(StopReason::User);
        } else if (armsReady()) {
          m.home();
        } else {
          ctx_.ui.toast("Die Greifarme öffnen sich …", WARN);
        }
        invalidate();
      }
      return true;
    case Key::Ok:
      if (press) okLong_ = false;
      if (e.action == KeyAction::Long) {
        okLong_ = true;
        ctx_.ui.pop();  // hold OK = back
      }
      if (e.action == KeyAction::Release && !okLong_) {
        jogDir_ = 0;
        m.setEnabled(!m.enabled());
        invalidate();
      }
      return true;
    case Key::StartStop: return true;  // the interrupt already stopped a motion
    default: return false;
  }
}

void MotorTestScreen::update() {
  // The driver mode while it moves (StealthChop / SpreadCycle, "Leise bis"): DRV_STATUS every 300 ms.
  Motor& m = ctx_.motor;
  if (m.moving() && m.driverConnected() && millis() - modePollMs_ >= 300) {
    modePollMs_ = millis();
    const bool stealth = (m.driverStatus() & Motor::DRV_STEALTH) != 0;
    if (stealth != modeStealth_ || !modeKnown_) invalidate();
    modeStealth_ = stealth;
    modeKnown_ = true;
  } else if (!m.moving()) {
    modeKnown_ = false;
  }
  if (jogDir_ == 0) return;
  const Key k = jogDir_ > 0 ? Key::Right : Key::Left;
  if (!ctx_.buttons.isDown(k)) {  // lost Release
    stopJog();
    invalidate();
  } else if (!ctx_.motor.moving()) {
    jogDir_ = 0;  // stopped by a limit switch, S/S or the force limit: needs a new Press
    invalidate();
  }
}

void MotorTestScreen::draw(Painter& p, const Rect& body) {
  if (refused()) {
    noticeCard(p, body, Icon::Syringe, WARN, "Spritze eingespannt",
               "Der Motortest würde den Kolben bewegen.", "Bitte zuerst die Spritze entnehmen (Spritzentaste).");
    return;
  }
  const Motor& m = ctx_.motor;
  const LoadCell& lc = ctx_.loadCell;
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  char a[24], b[24], speed[32], force[24], limits[40];

  // Position
  const Rect hero(x, body.y + 4, w, 50);
  widgets::card(p, hero, m.moving() ? INFO_BG : SURFACE);
  if (m.moving()) p.frame(hero, INFO, RADIUS, STROKE);
  p.text(Rect(hero.x + 12, hero.y + 3, 100, 16), "Position", FONT_BODY, TEXT_DIM);
  p.text(Rect(hero.x + 12, hero.y + 3, hero.w - 24, 16), m.homed() ? "referenziert" : "nicht referenziert", FONT_BODY,
         m.homed() ? RUN : WARN, Align::Right);
  widgets::valueWithUnit(p, hero.cx(), static_cast<int16_t>(hero.y + 45), fmtNumber(a, sizeof(a), m.positionMm(), 3),
                         FONT_VALUE, m.moving() ? INFO : TEXT, "mm", FONT_BODY, TEXT_DIM, Align::Center);

  // Details
  if (m.moving()) {
    snprintf(speed, sizeof(speed), "%s (jetzt %s)", fmtNumber(a, sizeof(a), SPEEDS[speedIdx_], 2),
             fmtNumber(b, sizeof(b), m.speedMmS(), 2));
  } else {
    snprintf(speed, sizeof(speed), "%s mm/s", fmtNumber(a, sizeof(a), SPEEDS[speedIdx_], 2));
  }
  const char* drv = m.homing()   ? "Referenzfahrt"
                    : m.moving()   ? (!modeKnown_ ? "fährt" : modeStealth_ ? "fährt, leise" : "fährt, SpreadCycle")
                    : m.enabled() ? "ein (hält)"
                                   : "aus";
  const bool l = ctx_.switches.active(Switch::LimitLeft), r = ctx_.switches.active(Switch::LimitRight);
  snprintf(limits, sizeof(limits), "%s", l && r ? "beide aktiv" : l ? "links aktiv" : r ? "rechts aktiv" : "frei");
  if (!lc.online()) snprintf(force, sizeof(force), "keine Antwort");
  else if (lc.calibrated()) fmtPressure(force, sizeof(force), syringe::psiFromForce(ctx_.settings.data(), lc.forceN()));
  else snprintf(force, sizeof(force), "nicht kalibriert");
  const StopReason last = m.lastStop();
  const InfoRow rows[] = {
      {"Fahrtempo", speed, ACCENT},
      {"Treiber", drv, m.enabled() ? RUN : TEXT_DIM},
      {"Endschalter", limits, l || r ? WARN : INFO},
      {"Druck", force, lc.online() && lc.calibrated() ? INFO : WARN},
      {"Gestoppt", stopWord(last),
       last == StopReason::None || last == StopReason::User || last == StopReason::Halt ? INFO : WARN},
  };
  infoTable(p, Rect(x, body.y + 58, w, 98), rows, 5);
  const Rect hintR(x, body.y + 158, w, 20);
  if (!armsReady()) {
    p.text(hintR, "Die Greifarme öffnen sich …", FONT_BODY, WARN, Align::Center);
    return;
  }
  // [SYR] Referenz   [OK] halten: Zurück
  const char* t1 = "Referenz";
  const char* t2 = "halten: Zurück";
  const int16_t c1 = widgets::keyChipWidth(Key::Syringe), c2 = widgets::keyChipWidth(Key::Ok);
  const int16_t w1 = p.textWidth(t1, FONT_BODY), w2 = p.textWidth(t2, FONT_BODY);
  int16_t hx = static_cast<int16_t>(hintR.x + (hintR.w - (c1 + 4 + w1 + 12 + c2 + 4 + w2)) / 2);
  widgets::keyChip(p, hx, hintR.cy(), Key::Syringe);
  p.text(Rect(hx + c1 + 4, hintR.y, w1 + 1, hintR.h), t1, FONT_BODY, TEXT_DIM);
  hx = static_cast<int16_t>(hx + c1 + 4 + w1 + 12);
  widgets::keyChip(p, hx, hintR.cy(), Key::Ok);
  p.text(Rect(hx + c2 + 4, hintR.y, w2 + 1, hintR.h), t2, FONT_BODY, TEXT_DIM);
}

uint8_t MotorTestScreen::softkeys(Softkey* out, uint8_t max) const {
  if (refused()) return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
  return setSoftkeys(out, max, {{Key::Left, "Fahren", false, Key::Right}, {Key::Up, "Tempo", false, Key::Down},
                                {Key::Ok, ctx_.motor.enabled() ? "Aus" : "Ein"}});
}

void MotorTestScreen::statusOverride(StatusInfo& s) const {
  serviceStatus(s);
  if (s.alarm == StatusAlarm::None && ctx_.motor.moving()) s.mode = StatusMode::Busy;
}

}  // namespace service
