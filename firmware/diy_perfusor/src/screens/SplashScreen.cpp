#include "SplashScreen.h"
#include <Arduino.h>
#include "../Config.h"
#include "../app/Context.h"

using namespace theme;
using widgets::CheckState;

void SplashScreen::onEnter() { enteredMs_ = millis(); }

CheckState SplashScreen::check(uint8_t i, uint32_t ms, const char** detail) const {
  *detail = nullptr;
  if (ms < STEP_MS * (i + 1u)) return CheckState::Pending;
  switch (i) {
    case 0:
    case 1: return CheckState::Ok;  // settings (defaults on a first start are normal), this screen is drawn
    case 2:
      if (ctx_.motor.driverConnected()) return CheckState::Ok;
      *detail = "Der Antrieb antwortet nicht. Bitte Service informieren (E24).";
      return CheckState::Fail;
    case 3:
      if (!ctx_.loadCell.online()) {
        if (ms < SENSOR_WAIT_MS) return CheckState::Pending;
        *detail = "Die Pumpe kann den Druck nicht messen. Bitte Service informieren (E10).";
        return CheckState::Fail;
      }
      if (ctx_.loadCell.rateMismatch()) {  // jumper on the HX711 board and setting disagree
        *detail = "Die Druckmessung ist falsch eingestellt. Bitte Service informieren (E11).";
        return CheckState::Warn;
      }
      if (ctx_.loadCell.calibrated()) return CheckState::Ok;
      *detail = "Die Druckmessung ist nicht eingerichtet. Bitte Service informieren (E12).";
      return CheckState::Warn;
    default:
      if (ctx_.power.driveSupply()) return CheckState::Ok;
      *detail = "Der Antrieb hat keinen Strom. Bitte das Netzteil anschließen.";
      return CheckState::Fail;
  }
}

bool SplashScreen::finished() const {
  const uint32_t ms = millis() - enteredMs_;
  if (ms < MIN_MS) return false;
  const char* d;
  for (uint8_t i = 0; i < CHECKS; i++) {
    const CheckState st = check(i, ms, &d);
    if (st == CheckState::Pending) return false;
    if (st == CheckState::Fail && ms < FAIL_MS) return false;
  }
  return true;
}

void SplashScreen::draw(Painter& p, const Rect& full) {
  const uint32_t ms = millis() - enteredMs_;
  p.fill(full, BG);
  drawIcon(p, Icon::Syringe, full.cx(), 50, 48, INFO);
  p.text(Rect(0, 78, full.w, 28), cfg::FW_NAME, FONT_TITLE, TEXT, Align::Center);
  char v[32];
  snprintf(v, sizeof(v), "Version %s", cfg::FW_VERSION);
  p.text(Rect(0, 106, full.w, 18), v, FONT_BODY, TEXT_DIM, Align::Center);

  // The first problem (a failure before a warning), else the progress.
  const char* problem = nullptr;
  bool fail = false, pending = false;
  for (uint8_t i = 0; i < CHECKS; i++) {
    const char* detail;
    const CheckState st = check(i, ms, &detail);
    if (st == CheckState::Pending) pending = true;
    if (st == CheckState::Fail && !fail) {
      problem = detail;
      fail = true;
    } else if (st == CheckState::Warn && !problem) {
      problem = detail;
    }
  }
  float f = static_cast<float>(ms) / MIN_MS;
  if (f > 0.95f && (pending || ms < MIN_MS)) f = 0.95f;
  if (f > 1.0f) f = 1.0f;
  const Rect bar(60, 140, static_cast<int16_t>(full.w - 120), 6);
  widgets::progressBar(p, bar, f, problem ? (fail ? ALARM : WARN) : INFO);
  if (problem) {
    p.textBox(Rect(24, 156, full.w - 48, 70), problem, FONT_BODY, fail ? ALARM_TEXT : WARN, Align::Center);
  } else {
    p.text(Rect(0, 156, full.w, 20), "Wird gestartet …", FONT_BODY, TEXT_DIM, Align::Center);
  }
}
