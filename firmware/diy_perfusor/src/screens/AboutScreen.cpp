#include "AboutScreen.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include "../Config.h"
#include "../app/Context.h"
#include "../app/ErrorCodes.h"
#include "../ui/Format.h"

using namespace theme;

namespace {

constexpr uint8_t ROWS = 6;

struct Row {
  Icon icon;
  const char* label;
  const char* value;
  uint16_t color;
};

// "Bereit", or every code the service has to look at, ascending and in yellow: "E10, E13" (decided by
// the user 2026-10-29; "Service nötig (E10)" did not fit beside the label). The power faults E30-E35
// stay in the service menu (2026-10-28); E36 and E40 are named in the rows "Versorgung" and "Akku".
const char* readiness(const Context& ctx, char* buf, size_t n, uint16_t& color) {
  constexpr uint8_t MAX = 5;
  ErrorCode codes[MAX];
  uint8_t k = 0;
  const auto add = [&](ErrorCode c) {
    if (k < MAX) codes[k++] = c;
  };
  if (!ctx.loadCell.online()) add(ErrorCode::SensorOffline);
  else if (ctx.loadCell.rateMismatch()) add(ErrorCode::SensorRate);
  if (!ctx.loadCell.calibrated()) add(ErrorCode::SensorUncalibrated);
  if (!ctx.settings.data().emptyPosValid) add(ErrorCode::EmptyPosUnset);
  if (ctx.pump.driveIssueCode()) add(static_cast<ErrorCode>(ctx.pump.driveIssueCode()));
  else if (!ctx.motor.driverConnected()) add(ErrorCode::DriveNoAnswer);
  if (k == 0) {
    color = RUN;
    return "Bereit";
  }
  color = WARN;
  size_t u = 0;
  buf[0] = '\0';
  for (uint8_t i = 0; i < k && u < n; i++) {
    const int w = snprintf(buf + u, n - u, "%sE%u", i ? ", " : "", errorNumber(codes[i]));
    if (w < 0) break;
    u += static_cast<size_t>(w);
  }
  return buf;
}

const char* batteryState(const PowerManager& pm, char* buf, size_t n, uint16_t& color) {
  color = INFO;
  if (pm.mains()) {
    switch (pm.charge()) {
      case ChargeUi::Full: color = RUN; return "voll";
      case ChargeUi::NoBattery:
        color = WARN;
        snprintf(buf, n, "nicht erkannt (E%u)", errorNumber(ErrorCode::NoBattery));
        return buf;
      default: break;
    }
  }
  if (pm.percent() < 0) return "unbekannt";
  const char* how = !pm.mains() ? "" : pm.charge() == ChargeUi::Charging ? ", lädt" : ", lädt gerade nicht";
  snprintf(buf, n, "%d %%%s", pm.percent(), how);
  if (pm.level() == BatteryLevel::Low) color = WARN;
  else if (pm.onBattery() && pm.level() != BatteryLevel::Ok) color = ALARM;
  return buf;
}

// --- Easter egg ---
struct Note {
  uint16_t hz;     // 0 = rest
  uint8_t eighths;
};
constexpr uint16_t C5 = 523, D5 = 587, E5 = 659, F5 = 698, G5 = 784;
// "Ode an die Freude" (Beethoven), the first line: 16 beats, one arm movement per beat.
constexpr Note TUNE[] = {{E5, 2}, {E5, 2}, {F5, 2}, {G5, 2}, {G5, 2}, {F5, 2}, {E5, 2}, {D5, 2},
                         {C5, 2}, {C5, 2}, {D5, 2}, {E5, 2}, {E5, 3}, {D5, 1}, {D5, 4}};
constexpr uint32_t EIGHTH_MS = 225;  // a beat (a quarter) = 450 ms
constexpr uint32_t BEAT_MS = 2 * EIGHTH_MS;
constexpr uint32_t NOTE_GAP_MS = 40;  // silence at the end of every note, so repeated notes stay apart

// The arm swings from open half way towards closed.
int16_t waveAngle(const SettingsData& s, uint8_t arm) {
  return static_cast<int16_t>(s.servoOpen[arm] + (s.servoClosed[arm] - s.servoOpen[arm]) / 2);
}

}  // namespace

bool AboutScreen::showAllowed() const {
  return ctx_.pump.state() == PumpState::NoSyringe && !ctx_.switches.active(Switch::Flange) &&
         !ctx_.motor.moving() && ctx_.alarms.current() == AlarmId::None;
}

bool AboutScreen::onKey(const KeyEvent& e) {
  if (e.key != Key::Ok) return false;
  if (e.action == KeyAction::Press) {
    if (show_) stopShow();
    else if (showAllowed()) startShow();
  }
  return true;
}

void AboutScreen::startShow() {
  show_ = true;
  showStart_ = millis();
  beat_ = -1;
  note_ = 0xFFFF;
  ctx_.pump.setLedAuto(false);
  update();
}

void AboutScreen::stopShow() {
  if (!show_) return;
  show_ = false;
  ctx_.indicators.endMelody();
  const SettingsData& s = ctx_.settings.data();
  for (uint8_t i = 0; i < Grippers::Count; i++) ctx_.grippers.setAngle(i, s.servoOpen[i]);
  ctx_.pump.setLedAuto(true);  // the pump sets the LED again in its next update
}

void AboutScreen::update() {
  if (!show_) return;
  // An alarm tone took the piezo, a syringe came, the head moves: the show ends.
  const bool silenced = note_ != 0xFFFF && !ctx_.indicators.melody();
  if (!showAllowed() || silenced) {
    stopShow();
    return;
  }
  const uint32_t t = millis() - showStart_;
  const uint32_t eighth = t / EIGHTH_MS;
  uint32_t at = 0;
  const Note* n = nullptr;
  for (const Note& k : TUNE) {
    if (eighth < at + k.eighths) {
      n = &k;
      break;
    }
    at += k.eighths;
  }
  if (!n) {
    stopShow();
    return;
  }
  const bool sounding = t - at * EIGHTH_MS < n->eighths * EIGHTH_MS - NOTE_GAP_MS;
  const uint16_t hz = sounding ? n->hz : 0;
  if (hz != note_) {
    note_ = hz;
    ctx_.indicators.melodyNote(hz);
  }

  const int32_t beat = static_cast<int32_t>(t / BEAT_MS);
  if (beat == beat_) return;
  beat_ = beat;
  const bool front = beat % 2 == 0;  // the arms wave in turn: front with green, rear with red
  const SettingsData& s = ctx_.settings.data();
  ctx_.grippers.setAngle(Grippers::Front, front ? waveAngle(s, Grippers::Front) : s.servoOpen[Grippers::Front]);
  ctx_.grippers.setAngle(Grippers::Rear, front ? s.servoOpen[Grippers::Rear] : waveAngle(s, Grippers::Rear));
  ctx_.indicators.setLed(front ? Led::Green : Led::Red);
}

void AboutScreen::draw(Painter& p, const Rect& body) {
  const SettingsData& s = ctx_.settings.data();
  char size[24], num[16], ready[32], bat[32];

  const bool whole = fabsf(s.capacityMl - roundf(s.capacityMl)) < 0.05f;
  snprintf(size, sizeof(size), "%s ml",
           whole ? fmtNumber(num, sizeof(num), s.capacityMl, 0) : fmtVolumeNum(num, sizeof(num), s.capacityMl));
  const PowerManager& pm = ctx_.power;
  char wrong[32];
  snprintf(wrong, sizeof wrong, "Netzteil falsch (E%u)", errorNumber(ErrorCode::WrongAdapter));
  const char* supply = pm.adapterWrong() ? wrong : pm.mains() ? "Netzteil" : pm.batteryPresent() ? "Akku" : "USB";

  Row rows[ROWS] = {
      {Icon::Info, "Gerät", cfg::FW_NAME, INFO},
      {Icon::Chip, "Firmware", cfg::FW_VERSION, INFO},
      {Icon::Syringe, "Spritzengröße", size, INFO},
      {Icon::Check, "Zustand", nullptr, INFO},
      {Icon::Battery, "Akku", nullptr, INFO},
      {Icon::Plug, "Versorgung", supply, pm.adapterWrong() ? WARN : INFO},
  };
  rows[3].value = readiness(ctx_, ready, sizeof ready, rows[3].color);
  rows[4].value = batteryState(pm, bat, sizeof bat, rows[4].color);

  const Rect card(body.x + MARGIN, body.y + 6, body.w - 2 * MARGIN, body.h - 12);
  widgets::card(p, card);
  const Rect list = card.inset(0, 3);
  for (uint8_t i = 0; i < ROWS; i++) {
    const Rect r = list.row(i, ROWS);
    if (i > 0) p.hline(static_cast<int16_t>(r.x + 12), r.y, static_cast<int16_t>(r.w - 24), mix(SURFACE, LINE, 140));
    drawIcon(p, rows[i].icon, static_cast<int16_t>(r.x + 18), r.cy(), 14, TEXT_DIM);
    const Rect t(r.x + 32, r.y, r.w - 40, r.h);
    // Value in bold when label and value fit side by side, else regular.
    const int16_t lw = p.textWidth(rows[i].label, FONT_BODY);
    const GFXfont* vf = lw + 8 + p.textWidth(rows[i].value, FONT_LABEL) <= t.w ? FONT_LABEL : FONT_BODY;
    const int16_t vw = static_cast<int16_t>(t.w - lw - 8);
    p.text(Rect(t.x, t.y, lw, t.h), rows[i].label, FONT_BODY, TEXT);
    p.text(Rect(t.right() - vw, t.y, vw, t.h), rows[i].value, vf, rows[i].color, Align::Right);
  }
}

uint8_t AboutScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}});
}
