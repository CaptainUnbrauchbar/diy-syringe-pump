#include "EmptyCalScreen.h"
#include <Arduino.h>
#include <math.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../app/Syringe.h"
#include "../../ui/Format.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {

constexpr uint8_t DOTS = 3;  // insert, search, result

float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

// Picture: the empty syringe and the drive head (geometry as in widgets::syringe()).
Rect sceneSyringe(const Rect& body) { return Rect(body.x + 20, body.y + 30, 170, 36); }
constexpr int16_t HEAD_W = 18;
constexpr int16_t HEAD_HOME_X = 232;  // left edge of the head at home (body x)
constexpr int16_t SCENE_RIGHT = 262;

struct SceneGeo {
  float flangeX;     // centre of the barrel flange
  float plateRight;  // right edge of the thumb plate of an empty syringe
};

SceneGeo sceneGeo(const Rect& r) {
  const float W = r.w;
  const float needleW = roundf(W * 0.11f), hubW = roundf(W * 0.055f);
  const float flangeW = fmaxf(3.0f, roundf(W * 0.028f)), plateW = fmaxf(4.0f, roundf(W * 0.04f));
  const float barrelL = roundf((W - needleW - hubW - flangeW - plateW - 3) / 1.42f);
  const float bxr = r.x + needleW + hubW + barrelL;
  SceneGeo g;
  g.flangeX = bxr + flangeW / 2;
  g.plateRight = bxr + flangeW + 2 + plateW;
  return g;
}

float easeInOut(float t) { return t * t * (3.0f - 2.0f * t); }

// Line with an open arrow head at (x1, y1).
void arrow(Painter& p, float x0, float y0, float x1, float y1, uint16_t color) {
  const float dx = x1 - x0, dy = y1 - y0;
  const float len = sqrtf(dx * dx + dy * dy);
  if (len < 1.0f) return;
  const float ux = dx / len, uy = dy / len, h = 5.5f, w = 2.6f;
  Shape(0, 0, 1)
      .line(x0, y0, x1, y1, w)
      .line(x1 - h * ux - h * uy, y1 - h * uy + h * ux, x1, y1, w)
      .line(x1 - h * ux + h * uy, y1 - h * uy - h * ux, x1, y1, w)
      .draw(p, color);
}

}  // namespace

// --- State ---------------------------------------------------------------------------------------

const char* EmptyCalScreen::blockReason(const char** detail) const {
  const Pump& pump = ctx_.pump;
  if (pump.state() != PumpState::NoSyringe) {
    *detail = pump.syringeLoaded() ? "Bitte zuerst die Spritze entnehmen (Spritzentaste)."
                                   : "Die Pumpe ist noch nicht bereit. Bitte warten oder neu starten.";
    return pump.syringeLoaded() ? "Spritze eingespannt" : "Pumpe nicht bereit";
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

bool EmptyCalScreen::flange() const { return ctx_.pump.flangePresent(); }

void EmptyCalScreen::onEnter() {
  if (!approachReady_) {
    approach_.begin(ctx_.motor, ctx_.loadCell);
    approachReady_ = true;
  }
  const char* detail = nullptr;
  if (enteredFresh()) {
    saved_ = false;
    step_ = Step::Prepare;
    prepStarted_ = false;
    if (!blockReason(&detail)) startPrepare();
  } else if (step_ == Step::Prepare && !blockReason(&detail)) {
    startPrepare();  // homing was stopped while covered
  }
}

void EmptyCalScreen::onExit() {
  if (approach_.busy()) approach_.abort();
  if (pressing_) {
    pressing_ = false;
    ctx_.motor.clearWindow();
  }
  if (ctx_.motor.moving() && !ctx_.pump.motionActive()) ctx_.motor.stopNow(StopReason::User);
}

// The touch found the plunger: press on with the slow search speed until the set force, at most
// EMPTY_PRESS_MAX_MM. Without a calibrated force sensor the touch is the result (as before 2026-11-28).
void EmptyCalScreen::startPress() {
  touchMm_ = contactMm_;
  pressN_ = ctx_.loadCell.calibrated() ? ctx_.settings.data().emptyPressX10 / 10.0f : 0.0f;
  if (pressN_ <= 0.0f || ctx_.loadCell.forceFastN() >= pressN_) {
    step_ = Step::Result;
    invalidate();
    return;
  }
  ctx_.motor.setWindow(syringe::stepsFromMm(touchMm_ - cfg::EMPTY_PRESS_MAX_MM), INT32_MAX);
  ctx_.motor.jog(-approach_.slowMmS());
  pressing_ = true;
}

void EmptyCalScreen::stopSearch() {
  if (approach_.busy()) {
    approach_.abort();  // update() goes back to Insert
    return;
  }
  if (!pressing_) return;
  pressing_ = false;
  ctx_.motor.stopNow(StopReason::User);
  ctx_.motor.clearWindow();
  step_ = Step::Insert;
  invalidate();
  ctx_.ui.toast("Suche angehalten.", WARN);
}

// Grippers open (never move the head with closed arms), then home.
void EmptyCalScreen::startPrepare() {
  const SettingsData& s = ctx_.settings.data();
  bool moved = false;
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (!ctx_.grippers.attached(i) || ctx_.grippers.angle(i) != s.servoOpen[i]) {
      ctx_.grippers.setAngle(i, s.servoOpen[i]);
      moved = true;
    }
  }
  step_ = Step::Prepare;
  stepMs_ = millis() - (moved ? 0 : cfg::SERVO_MOVE_MS);
  prepStarted_ = true;
  homeStarted_ = false;
  invalidate();
}

void EmptyCalScreen::startSearch() {
  const char* detail = nullptr;
  if (blockReason(&detail)) {
    ctx_.ui.toast(detail, WARN, 2500, Icon::Warning);
    return;
  }
  if (!flange()) {
    ctx_.ui.toast("Keine Spritze erkannt.", WARN);
    return;
  }
  startMm_ = slowStartMm_ = ctx_.motor.positionMm();
  progress_ = 0.0f;
  approach_.start(ctx_.settings.data(), syringe::stepsFromMm(-cfg::TRAVEL_MAX_MM));
  step_ = Step::Search;
  stepMs_ = millis();
  invalidate();
}

void EmptyCalScreen::fail(Fail f) {
  fail_ = f;
  step_ = Step::Failed;
  invalidate();
}

void EmptyCalScreen::returnHome(bool saved) {
  saved_ = saved;
  if (ctx_.motor.moving()) ctx_.motor.stopNow(StopReason::User);
  returnFromMm_ = ctx_.motor.positionMm();
  ctx_.motor.home();  // the grippers are still open
  step_ = Step::Returning;
  stepMs_ = millis();
  invalidate();
}

void EmptyCalScreen::trackProgress() {
  const float pos = ctx_.motor.positionMm();
  const SettingsData& s = ctx_.settings.data();
  float f = 0.05f;
  switch (approach_.phase()) {
    case PlungerApproach::Phase::Fast:
      if (s.emptyPosValid && startMm_ - s.emptyPosMm > 1.0f) {
        f = 0.05f + 0.7f * clamp01((startMm_ - pos) / (startMm_ - s.emptyPosMm));
      } else {
        f = 0.05f + 0.65f * (1.0f - expf(-fmaxf(0.0f, startMm_ - pos) / 60.0f));
      }
      slowStartMm_ = pos;
      break;
    case PlungerApproach::Phase::BackOff:
    case PlungerApproach::Phase::Settle:
      f = 0.8f;
      slowStartMm_ = pos;
      break;
    case PlungerApproach::Phase::Slow:
      f = 0.82f + 0.16f * clamp01((slowStartMm_ - pos) / (cfg::CLAMP_BACKOFF_MM * 1.5f));
      break;
    case PlungerApproach::Phase::Done: f = 1.0f; break;
    default: break;
  }
  if (f > progress_) progress_ = f;
}

void EmptyCalScreen::update() {
  const uint32_t now = millis();
  const char* detail = nullptr;
  switch (step_) {
    case Step::Prepare:
      if (blockReason(&detail)) return;
      if (!prepStarted_) {  // was blocked when the screen opened
        startPrepare();
        return;
      }
      if (!homeStarted_) {
        if (now - stepMs_ < cfg::SERVO_MOVE_MS) return;
        ctx_.motor.home();
        homeStarted_ = true;
        stepMs_ = now;
        return;
      }
      if (ctx_.motor.moving()) {
        if (now - stepMs_ < cfg::HOMING_TIMEOUT_MS) return;
        ctx_.motor.stopNow(StopReason::User);  // the head does not reach the switch (blocked, stalled)
      }
      if (ctx_.motor.homed()) {
        step_ = Step::Insert;
        stepMs_ = now;
        invalidate();
      } else {
        fail(Fail::Home);
      }
      return;

    case Step::Search:
      if (!flange() || !ctx_.power.driveSupply()) {
        approach_.abort();
        if (pressing_) {
          pressing_ = false;
          ctx_.motor.stopNow(StopReason::User);
          ctx_.motor.clearWindow();
        }
        fail(flange() ? Fail::NoPower : Fail::SyringeLeft);
        return;
      }
      if (pressing_) {
        if (ctx_.loadCell.forceFastN() >= pressN_) {
          ctx_.motor.stopNow(StopReason::Halt);
          ctx_.motor.clearWindow();
          pressing_ = false;
          contactMm_ = ctx_.motor.positionMm();
          Serial.printf("empty position: touch %.2f mm, pressed with %.1f N to %.2f mm (%.2f mm further)\n",
                        static_cast<double>(touchMm_), static_cast<double>(pressN_), static_cast<double>(contactMm_),
                        static_cast<double>(touchMm_ - contactMm_));
          step_ = Step::Result;
          invalidate();
        } else if (!ctx_.motor.moving()) {  // EMPTY_PRESS_MAX_MM without the force: no firm bottom
          ctx_.motor.clearWindow();
          pressing_ = false;
          fail(Fail::NoBottom);
        }
        return;
      }
      approach_.update();
      trackProgress();
      if (approach_.busy()) return;
      switch (approach_.result()) {
        case PlungerApproach::Result::Contact:
          contactMm_ = approach_.contactMm();
          startPress();
          break;
        case PlungerApproach::Result::NotFound: fail(Fail::NoPlunger); break;
        case PlungerApproach::Result::SensorError: fail(Fail::Sensor); break;
        default:  // stopped (S/S, Left, SYR)
          step_ = Step::Insert;
          invalidate();
          ctx_.ui.toast("Suche angehalten.", WARN);
          break;
      }
      return;

    case Step::Returning:
      if (ctx_.motor.moving()) {
        if (now - stepMs_ < cfg::HOMING_TIMEOUT_MS) return;
        ctx_.motor.stopNow(StopReason::User);
      }
      ctx_.ui.pop();
      if (!ctx_.motor.homed()) {
        ctx_.ui.toast("Der Antrieb hat die Startposition nicht erreicht.", WARN, 3000, Icon::Warning);
      } else if (saved_) {
        ctx_.ui.toast("Leerposition gespeichert.", RUN, TOAST_MS, Icon::Check);
      }
      return;

    default:
      return;
  }
}

// --- Keys ----------------------------------------------------------------------------------------

bool EmptyCalScreen::onKey(const KeyEvent& e) {
  const bool press = e.action == KeyAction::Press;
  const char* detail = nullptr;
  if (step_ == Step::Prepare && blockReason(&detail)) return false;  // only Back
  // SYR would start the loading wizard: here it only stops the search.
  if (e.key == Key::Syringe || e.key == Key::StartStop) {
    if (step_ == Step::Search && press) stopSearch();
    return e.key == Key::Syringe || step_ == Step::Search;
  }
  switch (step_) {
    case Step::Insert:
      if (e.key == Key::Ok) {
        if (press) startSearch();
        return true;
      }
      break;
    case Step::Search:
      if (e.key == Key::Left && press) stopSearch();
      return e.key != Key::StartStop;
    case Step::Result:
      if (e.key == Key::Ok) {
        if (!press) return true;
        SettingsData& s = ctx_.settings.data();
        s.emptyPosMm = contactMm_;
        s.emptyPosValid = 1;
        ctx_.settings.validate();
        ctx_.saveSettings();
        returnHome(s.emptyPosValid != 0);
        return true;
      }
      if (e.key == Key::Left) {
        if (press) returnHome(false);
        return true;
      }
      break;
    case Step::Failed:
      if (e.key == Key::Ok) {
        if (press) startPrepare();
        return true;
      }
      if (e.key == Key::Left) {
        if (press) returnHome(false);
        return true;
      }
      break;
    case Step::Returning: return true;  // finishes by itself
    default: break;
  }
  if (e.key == Key::Left) return !press && e.action != KeyAction::Long;  // hold Left: main screen
  return e.key == Key::Up || e.key == Key::Down || e.key == Key::Right || e.key == Key::Ok;
}

uint8_t EmptyCalScreen::softkeys(Softkey* out, uint8_t max) const {
  const char* detail = nullptr;
  switch (step_) {
    case Step::Prepare:
      return setSoftkeys(out, max, {{Key::Left, blockReason(&detail) ? "Zurück" : "Abbrechen"}});
    case Step::Insert:
      if (flange()) return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, "Suchen", true}});
      return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}});
    case Step::Search: return setSoftkeys(out, max, {{Key::StartStop, "Stopp", false, Key::Left}});
    case Step::Result: return setSoftkeys(out, max, {{Key::Left, "Verwerfen"}, {Key::Ok, "Speichern", true}});
    case Step::Failed: return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, "Erneut", true}});
    case Step::Returning: return 0;
  }
  return 0;
}

void EmptyCalScreen::statusOverride(StatusInfo& s) const {
  serviceStatus(s);
  if (s.alarm != StatusAlarm::None) return;
  if (step_ == Step::Failed) s.mode = StatusMode::Warning;
  else if (ctx_.motor.moving() || approach_.busy()) s.mode = StatusMode::Busy;
}

// --- Drawing -------------------------------------------------------------------------------------

void EmptyCalScreen::drawScene(Painter& p, const Rect& body, float head, bool moveArrow) const {
  const Rect sr = sceneSyringe(body);
  const float cy = sr.y + sr.h / 2.0f;
  const int16_t railY = static_cast<int16_t>(cy + roundf(sr.h * 0.6f) / 2 + 10);
  p.fill(Rect(sr.x - 4, railY, body.x + SCENE_RIGHT - (sr.x - 4), 2), LINE);
  const SceneGeo g = sceneGeo(sr);
  const float hx = roundf(body.x + HEAD_HOME_X + (g.plateRight - (body.x + HEAD_HOME_X)) * clamp01(head));
  p.line(hx + HEAD_W / 2, cy, body.x + SCENE_RIGHT, cy, 3, LINE);
  p.fill(Rect(body.x + SCENE_RIGHT - 3, static_cast<int>(cy - 9), 4, 18), LINE);
  if (flange()) {
    widgets::syringe(p, sr, 0.0f);
  } else if (step_ == Step::Insert) {
    // Not inserted yet: the empty syringe drops into the holder (loop), the flange slot is marked.
    const float ph = static_cast<float>((millis() - stepMs_) % 1800) / 1800.0f;
    const int lift = static_cast<int>(roundf(9.0f * (1.0f - easeInOut(clamp01(ph / 0.55f)))));
    widgets::syringe(p, sr.offset(0, -lift), 0.0f, INFO, true);
    p.fill(Rect(static_cast<int>(g.flangeX) - 4, railY - 3, 8, 3), ACCENT);
  }
  const Rect hr(static_cast<int>(hx), static_cast<int>(cy - 18), HEAD_W, 36);
  p.panel(hr, SURFACE_HI, 3);
  p.frame(hr, LINE, 3, 1);
  p.fill(Rect(hr.x, static_cast<int>(cy - 7), 3, 14), TEXT_FAINT);  // push face
  if (moveArrow) {
    const float ay = cy - 26, ax = hx + HEAD_W / 2.0f;
    arrow(p, ax + 9, ay, ax - 9, ay, ACCENT);
  }
}

void EmptyCalScreen::draw(Painter& p, const Rect& body) {
  const char* detail = nullptr;
  const char* why = step_ == Step::Prepare || step_ == Step::Insert ? blockReason(&detail) : nullptr;
  if (why) {
    noticeCard(p, body, Icon::Syringe, WARN, why, detail, "Gemessen wird mit einer leeren Spritze.");
    return;
  }
  if (step_ == Step::Result) {
    drawResult(p, body);
    return;
  }
  if (step_ == Step::Failed) {
    drawFailed(p, body);
    return;
  }

  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const Rect head(x, body.y + 84, w, 26);
  const Rect sub(x + 8, body.y + 132, w - 16, body.bottom() - body.y - 134);
  const Rect bar(body.x + 70, body.y + 118, body.w - 140, 8);
  uint8_t dot = 0;
  switch (step_) {
    case Step::Prepare:
      drawScene(p, body, 0.0f, false);
      headline(p, head, "Wird vorbereitet …");
      widgets::busyBar(p, bar, widgets::animPhase(1400));
      hint(p, sub, "Die Greifarme öffnen sich und der Antrieb fährt zurück.");
      break;
    case Step::Insert:
      drawScene(p, body, 0.0f, false);
      if (flange()) {
        headline(p, Rect(x, body.y + 82, w, 26), "Spritze erkannt", Icon::Check, RUN);
        hint(p, Rect(x + 8, body.y + 114, w - 16, 60), "Den Kolben ganz hineinschieben, dann OK drücken.");
      } else {
        headline(p, Rect(x, body.y + 82, w, 26), "Leere Spritze einlegen");
        hint(p, Rect(x + 8, body.y + 114, w - 16, 60), "Den Kolben ganz hineinschieben. Der Rand gehört in den Schlitz.");
      }
      break;
    case Step::Search: {
      dot = 1;
      const bool gentle = approach_.phase() >= PlungerApproach::Phase::BackOff;
      // Picture: from the travel when the old empty position is known, else from the progress.
      const SettingsData& s = ctx_.settings.data();
      const float span = startMm_ - s.emptyPosMm;
      const float headF = s.emptyPosValid && span > 1.0f ? (startMm_ - ctx_.motor.positionMm()) / span : progress_;
      drawScene(p, body, headF, ctx_.motor.moving() && approach_.phase() == PlungerApproach::Phase::Fast);
      headline(p, head, "Kolben wird gesucht");
      widgets::progressBar(p, bar, progress_, INFO);
      hint(p, sub, pressing_ ? "Der Kolben wird angedrückt." : gentle ? "Der Kolben wird sanft berührt." : "Der Antrieb fährt zum Kolben.");
      break;
    }
    case Step::Returning:
      dot = 2;
      drawScene(p, body, returnFromMm_ < -0.5f ? ctx_.motor.positionMm() / returnFromMm_ : 0.0f, false);
      headline(p, head, "Antrieb fährt zurück");
      widgets::busyBar(p, bar, widgets::animPhase(1400));
      hint(p, sub, saved_ ? "Die Leerposition ist gespeichert." : "Nichts gespeichert.");
      break;
    default: break;
  }
  widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 10), DOTS, dot);
}

void EmptyCalScreen::drawResult(Painter& p, const Rect& body) {
  const SettingsData& s = ctx_.settings.data();
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  char a[24], old[32], diff[24], dml[24], reach[24];
  // Content the pump can measure: from the start position (0) down to the empty position.
  const float reachMl = syringe::mlFromMm(s, -contactMm_ - cfg::EMPTY_MARGIN_MM);
  const bool fits = reachMl >= s.capacityMl;

  headline(p, Rect(x, body.y + 2, w, 26), "Kolben gefunden", Icon::Check, RUN);
  const Rect card(x, body.y + 32, w, 56);
  widgets::card(p, card);
  char cap[40], fN[12], fMm[12];
  if (pressN_ > 0.0f) {  // where the press ended, how far past the touch
    snprintf(cap, sizeof(cap), "Mit %s PSI (+%s mm)",
             fmtPressureNum(fN, sizeof(fN), syringe::psiFromForce(s, pressN_)),
             fmtNumber(fMm, sizeof(fMm), touchMm_ - contactMm_, 2));
  } else {
    snprintf(cap, sizeof(cap), "Leerposition (angetippt)");
  }
  p.text(Rect(card.x + 12, card.y + 3, card.w - 24, 16), cap, FONT_BODY, TEXT_DIM);
  widgets::valueWithUnit(p, card.cx(), static_cast<int16_t>(card.bottom() - 8), fmtNumber(a, sizeof(a), contactMm_, 2),
                         FONT_VALUE, TEXT, "mm", FONT_TITLE, TEXT_DIM, Align::Center);

  if (s.emptyPosValid) {
    snprintf(old, sizeof(old), "%s mm", fmtNumber(a, sizeof(a), s.emptyPosMm, 2));
    // A higher empty position means less content for the same head position.
    const float d = contactMm_ - s.emptyPosMm;
    fmtSigned(diff, sizeof(diff), d, 2, "mm");
    fmtSigned(dml, sizeof(dml), d >= 0.0f ? -syringe::mlFromMm(s, d) : syringe::mlFromMm(s, -d), 2, "ml");
  } else {
    snprintf(old, sizeof(old), "nicht gesetzt");
    snprintf(diff, sizeof(diff), "--");
    snprintf(dml, sizeof(dml), "--");
  }
  snprintf(reach, sizeof(reach), "bis %s", fmtVolume(a, sizeof(a), reachMl));
  const InfoRow rows[] = {
      {"Bisher", old, s.emptyPosValid ? TEXT_DIM : WARN},
      {"Änderung", diff, INFO},
      {"Inhaltsanzeige", dml, INFO},
      {"Inhalt messbar", reach, fits ? RUN : WARN},
  };
  infoTable(p, Rect(x, body.y + 92, w, 86), rows, 4);
}

void EmptyCalScreen::drawFailed(Painter& p, const Rect& body) {
  const char* title = "Suche fehlgeschlagen";
  const char* msg = "";
  const char* what = "Mit OK erneut versuchen.";
  Icon icon = Icon::Syringe;
  switch (fail_) {
    case Fail::NoPlunger:
      msg = "Kein Kolben gefunden.";
      what = "Ist die Spritze eingelegt und der Kolben ganz hineingeschoben? Mit OK erneut versuchen.";
      break;
    case Fail::SyringeLeft:
      msg = "Die Spritze hat die Halterung verlassen.";
      what = "Bitte wieder einsetzen und mit OK erneut versuchen.";
      break;
    case Fail::Sensor: {
      // The exact cause, so a fault can be told from a wrong setting or calibration.
      static char buf[64], buf2[80];
      char a[16], b[16];
      icon = Icon::Scale;
      what = "Kraftsensor prüfen (Tests > Kraftsensor), dann erneut versuchen.";
      switch (approach_.sensorFault()) {
        case PlungerApproach::SensorFault::Offline:
          msg = "Vom Kraftsensor kommen keine Messwerte.";
          break;
        case PlungerApproach::SensorFault::SlowRate:
          snprintf(buf, sizeof(buf), "Der Kraftsensor misst mit %s Hz statt 80 Hz.",
                   fmtNumber(a, sizeof(a), ctx_.loadCell.rateHz(), 0));
          msg = buf;
          what = "Jumper RATE und die Einstellung der Messrate prüfen.";
          break;
        case PlungerApproach::SensorFault::TareTimeout:
          msg = "Der Kraftsensor ließ sich nicht nullen.";
          break;
        case PlungerApproach::SensorFault::WrongSign:
          snprintf(buf, sizeof(buf), "Beim Vorfahren: %s PSI (Zug statt Druck).",
                   fmtPressureNum(a, sizeof(a), syringe::psiFromForce(ctx_.settings.data(), approach_.faultForceN())));
          snprintf(buf2, sizeof(buf2), "Kopf bei %s mm. Kalibrierung prüfen (Tests > Kraftsensor).",
                   fmtNumber(b, sizeof(b), approach_.faultMm(), 1));
          msg = buf;
          what = buf2;
          break;
        default:
          msg = "Der Kraftsensor antwortet nicht oder misst falsch.";
          break;
      }
      break;
    }
    case Fail::NoPower:
      msg = "Der Motor hat keine Stromversorgung.";
      what = "Bitte das Netzteil anschließen, dann OK drücken.";
      icon = Icon::PlugOff;
      break;
    case Fail::NoBottom:
      msg = "Der Kolben gibt nach, kein fester Anschlag.";
      what = "Ist die Spritze leer? Druck Leerpos. (Spritze) prüfen, dann mit OK erneut versuchen.";
      break;
    case Fail::Home:
      title = "Antriebsfehler";
      msg = "Der Antrieb hat seine Startposition nicht erreicht.";
      what = "Endschalter und Motor prüfen, dann mit OK erneut versuchen.";
      icon = Icon::Motor;
      break;
  }
  noticeCard(p, body, icon, ALARM, title, msg, what);
}

}  // namespace service
