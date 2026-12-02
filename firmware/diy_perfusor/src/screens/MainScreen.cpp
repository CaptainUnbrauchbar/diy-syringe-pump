#include "MainScreen.h"
#include <Arduino.h>
#include <stdio.h>
#include "../Config.h"
#include "../app/Board.h"
#include "../app/Context.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "InfusionView.h"

using namespace theme;

namespace {

constexpr int16_t STRIP_H = 26;  // label bar / banner at the top of the body

// Two centred lines in a card: icon + bold headline, then a dim hint.
void cardNote(Painter& p, const Rect& card, Icon icon, uint16_t iconColor, const char* head, const char* hint) {
  const int16_t is = 18;
  const int16_t room = static_cast<int16_t>(card.w - 24 - is - 8);
  const GFXfont* hf = p.textWidth(head, FONT_LABEL) <= room ? FONT_LABEL : FONT_BODY;
  const int16_t tw = p.textWidth(head, hf);
  const int16_t w = static_cast<int16_t>(is + 8 + (tw < room ? tw : room));
  const int16_t x = static_cast<int16_t>(card.x + (card.w - w) / 2);
  const int16_t y1 = static_cast<int16_t>(card.y + 14);
  drawIcon(p, icon, static_cast<int16_t>(x + is / 2), static_cast<int16_t>(y1 + 10), is, iconColor);
  p.text(Rect(x + is + 8, y1, room, 20), head, hf, TEXT);
  if (hint) p.text(Rect(card.x + 12, y1 + 28, card.w - 24, 20), hint, FONT_BODY, TEXT_DIM, Align::Center);
}

// One centred dim line with a key chip inside: "Zum Einstellen [>] drücken."
void keyHint(Painter& p, const Rect& r, const char* before, Key key, const char* after) {
  const int16_t gap = 5;
  const int16_t bw = p.textWidth(before, FONT_BODY), aw = p.textWidth(after, FONT_BODY);
  const int16_t cw = widgets::keyChipWidth(key);
  int16_t x = static_cast<int16_t>(r.x + (r.w - bw - gap - cw - gap - aw) / 2);
  p.text(Rect(x, r.y, bw, r.h), before, FONT_BODY, TEXT_DIM);
  x = static_cast<int16_t>(x + bw + gap);
  widgets::keyChip(p, x, r.cy(), key);
  x = static_cast<int16_t>(x + cw + gap);
  p.text(Rect(x, r.y, aw, r.h), after, FONT_BODY, TEXT_DIM);
}

// The next step in the paused banner when Continue does not work, nullptr = it would.
const char* blockedText(const Pump& pump, StartCheck c) {
  static char drive[32];
  switch (c) {
    case StartCheck::NoPower: return "Netzteil anschließen";
    case StartCheck::SyringeOut: return "Spritze wieder einsetzen";
    case StartCheck::SensorOffline: return "Druckmessung gestört (E10)";
    case StartCheck::DriveFault:
      snprintf(drive, sizeof drive, "Antrieb gestört (E%u)", pump.driveIssueCode() ? pump.driveIssueCode() : 24);
      return drive;
    case StartCheck::PositionLost: return "Spritze neu einlegen";
    default: return nullptr;
  }
}

}  // namespace

const char* MainScreen::title() const {
  const Pump& pump = ctx_.pump;
  switch (pump.state()) {
    case PumpState::Starting:
    case PumpState::Homing: return "Bitte warten";
    case PumpState::Fault: return "Störung";
    case PumpState::NoSyringe: return "Spritze einlegen";
    case PumpState::Loading: return "Einlegen";
    case PumpState::Unloading: return pump.unloadStep() == UnloadStep::Homing ? "Bitte warten" : "Entnehmen";
    case PumpState::Ready:
      if (pump.justCompleted()) return "Infusion beendet";
      return syringeEmpty() ? "Spritze leer" : "Bereit";
    case PumpState::Running: return "Infusion läuft";
    case PumpState::Paused: return "Pausiert";
  }
  return "";
}

bool MainScreen::onKey(const KeyEvent& e) {
  Pump& pump = ctx_.pump;
  const PumpState st = pump.state();
  if (e.key == Key::Ok) {
    if (e.action != KeyAction::Press) return true;
    if (st == PumpState::Starting || st == PumpState::Homing) return true;
    if (st == PumpState::Ready && pump.justCompleted()) {
      pump.clearCompleted();
      invalidate();
      return true;
    }
    if (syringeEmpty() && offAction_) {
      offAction_();
      return true;
    }
    if (menu_) ctx_.ui.push(menu_);
    return true;
  }
  if (e.key == Key::Right && e.action == KeyAction::Press) {
    if (bolusOffered()) {
      if (bolusAction_) bolusAction_();
      else ctx_.ui.push(bolus_);
      invalidate();
      return true;
    }
    if (programOffered()) {
      ctx_.ui.push(program_);
      return true;
    }
    if (st == PumpState::Fault) {
      pump.retry();
      invalidate();
      return true;
    }
  }
  return false;
}

bool MainScreen::busy() const {
  const Pump& pump = ctx_.pump;
  switch (pump.state()) {
    case PumpState::Starting:
    case PumpState::Homing: return true;
    case PumpState::Loading: return pump.motionActive();
    case PumpState::Unloading: return pump.unloadStep() != UnloadStep::WaitRemoval;
    default: return false;
  }
}

bool MainScreen::nearEnd() const {
  const Pump& pump = ctx_.pump;
  if (pump.state() != PumpState::Running || !pump.nearEndEnabled()) return false;
  if (!pump.hasVolumeLimit() && !pump.contentKnown()) return false;
  const uint32_t left = pump.secondsLeft();
  return left > 0 && left <= ctx_.settings.data().nearEndMin * 60u;
}

bool MainScreen::batteryShort() const {
  const Pump& pump = ctx_.pump;
  if (pump.state() != PumpState::Running || !ctx_.power.onBattery()) return false;
  if (!pump.hasVolumeLimit() && !pump.contentKnown()) return false;
  return !ctx_.power.lastsFor(pump.secondsLeft());
}

bool MainScreen::syringeEmpty() const {
  const Pump& pump = ctx_.pump;
  return pump.state() == PumpState::Ready && pump.contentKnown() && pump.contentMl() < cfg::VOLUME_MIN_ML;
}

bool MainScreen::pausedBlocked() const {
  const Pump& pump = ctx_.pump;
  return pump.state() == PumpState::Paused && blockedText(pump, pump.checkStart()) != nullptr;
}

// A bolus needs the same conditions as continuing, and not the pressure relief after an occlusion.
bool MainScreen::bolusOffered() const {
  const Pump& pump = ctx_.pump;
  if (!bolus_) return false;
  if (pump.state() == PumpState::Running || pump.bolusTimed()) return true;  // a timed bolus: Right stops it
  return pump.state() == PumpState::Paused && !pump.reliefActive() && !pausedBlocked();
}

bool MainScreen::programOffered() const {
  const Pump& pump = ctx_.pump;
  return program_ && pump.state() == PumpState::Ready && !pump.justCompleted() && !syringeEmpty();
}

bool MainScreen::toastOnTop() const { return !ctx_.pump.infusing(); }

uint16_t MainScreen::refreshMs() const { return busy() || ctx_.pump.bolusTimed() ? 100 : 500; }

void MainScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  switch (pump.state()) {
    case PumpState::Starting:
    case PumpState::Homing: drawBusy(p, body, "Die Pumpe wird vorbereitet."); break;
    case PumpState::Fault: drawFault(p, body); break;
    case PumpState::NoSyringe: drawNoSyringe(p, body); break;
    case PumpState::Loading:
      if (busy()) drawBusy(p, body, "Die Spritze wird eingelegt.");
      else drawMessage(p, body, Icon::Syringe, INFO, "Spritze wird eingelegt", "Zum Fortfahren die Spritzentaste drücken.");
      break;
    case PumpState::Unloading:
      switch (pump.unloadStep()) {
        case UnloadStep::Releasing:
        case UnloadStep::Retracting: drawBusy(p, body, "Die Spritze wird freigegeben."); break;
        case UnloadStep::WaitRemoval:
          drawMessage(p, body, Icon::Syringe, INFO, "Spritze entnehmen", "Bitte die Spritze aus der Halterung nehmen.");
          break;
        case UnloadStep::Homing: drawBusy(p, body, "Der Antrieb fährt in die Startposition."); break;
      }
      break;
    case PumpState::Ready:
      if (pump.justCompleted()) drawComplete(p, body);
      else drawReady(p, body);
      break;
    case PumpState::Running:
    case PumpState::Paused: drawInfusing(p, body); break;
  }
}

// --- Without a syringe ---------------------------------------------------------------------------

void MainScreen::drawBusy(Painter& p, const Rect& body, const char* text) {
  widgets::iconBadge(p, body.cx(), static_cast<int16_t>(body.y + 42), 52, Icon::Hourglass, INFO, INFO_BG);
  p.text(Rect(body.x + MARGIN, body.y + 78, body.w - 2 * MARGIN, 28), "Bitte warten", FONT_TITLE, TEXT, Align::Center);
  widgets::busyBar(p, Rect(body.x + 70, body.y + 116, body.w - 140, 8), widgets::animPhase(1400));
  p.textBox(Rect(body.x + 20, body.y + 136, body.w - 40, 42), text, FONT_BODY, TEXT_DIM, Align::Center);
}

void MainScreen::drawMessage(Painter& p, const Rect& body, Icon icon, uint16_t color, const char* head,
                             const char* text) {
  widgets::iconBadge(p, body.cx(), static_cast<int16_t>(body.y + 42), 52, icon, color, widgets::tintFor(color));
  const Rect hr(body.x + MARGIN, body.y + 78, body.w - 2 * MARGIN, 28);
  p.text(hr, head, p.textWidth(head, FONT_TITLE) <= hr.w ? FONT_TITLE : FONT_LABEL, TEXT, Align::Center);
  p.textBox(Rect(body.x + 20, body.y + 114, body.w - 40, 62), text, FONT_BODY, TEXT_DIM, Align::Center);
}

void MainScreen::drawFault(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const bool power = pump.fault() == PumpFault::NoPower;
  const Rect c = widgets::titledCard(p, Rect(body.x + MARGIN, body.y + 8, body.w - 2 * MARGIN, body.h - 16),
                                     power ? Icon::PlugOff : Icon::Motor,
                                     power ? "Keine Stromversorgung" : "Antriebsfehler", ALARM);
  const int16_t h = p.textBox(c, pump.faultText(), FONT_BODY, TEXT);
  p.textBox(Rect(c.x, c.y + h + 8, c.w, c.h - h - 8), pump.faultHint(), FONT_BODY, TEXT_DIM);
}

void MainScreen::drawNoSyringe(Painter& p, const Rect& body) {
  const bool inHolder = ctx_.pump.flangePresent();
  if (inHolder) {
    widgets::iconBadge(p, body.cx(), static_cast<int16_t>(body.y + 22), 30, Icon::Check, RUN, RUN_BG);
  } else {
    drawIcon(p, Icon::ArrowDown, body.cx(), static_cast<int16_t>(body.y + 24), 28, ACCENT);
  }
  widgets::syringe(p, Rect(body.x + 50, body.y + 44, body.w - 100, 40), 0.0f, INFO, !inHolder);
  const char* head = inHolder ? "Spritze in der Halterung" : "Spritze einlegen";
  const Rect hr(body.x + MARGIN, body.y + 94, body.w - 2 * MARGIN, 28);
  p.text(hr, head, p.textWidth(head, FONT_TITLE) <= hr.w ? FONT_TITLE : FONT_LABEL, TEXT, Align::Center);
  // What the self check found and loading would refuse stays visible here (the splash is gone).
  char drive[32];
  snprintf(drive, sizeof drive, "Antrieb gestört (E%u)", ctx_.pump.driveIssueCode());
  const char* problem = !ctx_.power.driveSupply()       ? "Bitte das Netzteil anschließen."
                        : ctx_.pump.driveIssueCode()  ? drive
                        : !ctx_.loadCell.online()     ? "Druckmessung gestört (E10)"
                                                      : nullptr;
  const char* hint = inHolder ? "Zum Einspannen die Spritzentaste drücken." : "Bitte die Spritzentaste drücken.";
  if (problem) {
    p.text(Rect(body.x + 8, body.y + 126, body.w - 16, 20), hint, FONT_BODY, TEXT_DIM, Align::Center);
    infusion_view::iconLine(p, Rect(body.x + 16, body.y + 152, body.w - 32, 22), Icon::Warning, problem, WARN);
  } else {
    p.textBox(Rect(body.x + 20, body.y + 128, body.w - 40, 48), hint, FONT_BODY, TEXT_DIM, Align::Center);
  }
}

// --- Ready ----------------------------------------------------------------------------------------

void MainScreen::drawReady(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const Program& prog = pump.program();
  char b1[24], b2[24], b3[24];
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const int16_t by = body.y;

  if (pump.driveIssueCode()) {  // a fault of the drive: the start would be refused
    char d[32];
    snprintf(d, sizeof d, "Antrieb gestört (E%u)", pump.driveIssueCode());
    widgets::banner(p, Rect(x, by + 6, w, STRIP_H), Icon::Warning, d, TEXT, ALARM);
  } else if (!ctx_.board.expander.ok()) {
    widgets::banner(p, Rect(x, by + 6, w, STRIP_H), Icon::Keypad, "Tasten gestört (E60)", INK, WARN);
  } else {
    widgets::labelBar(p, Rect(x, by + 6, w, STRIP_H), infusion_view::syringeLabel(b1, sizeof(b1), pump.capacityMl()),
                      Icon::Syringe, INFO_BG);
  }
  // Syringe with its content
  widgets::syringe(p, Rect(x + 2, by + 42, 160, 46), pump.fillFraction(), INFO);
  const int16_t cx = static_cast<int16_t>(x + 172);
  if (pump.contentKnown()) {
    p.text(Rect(cx, by + 40, w - 172, 18), "Inhalt", FONT_BODY, TEXT_DIM);
    widgets::valueWithUnit(p, cx, static_cast<int16_t>(by + 82), fmtVolumeNum(b1, sizeof(b1), pump.contentMl()),
                           FONT_TITLE, syringeEmpty() ? WARN : TEXT, "ml", FONT_BODY, TEXT_DIM);
  } else {
    p.textBox(Rect(cx, by + 46, w - 172, 40), infusion_view::VOLUME_UNKNOWN, FONT_BODY, TEXT_DIM);
  }

  // Program card
  const Rect card(x, by + 98, w, 76);
  if (syringeEmpty()) {
    widgets::card(p, card, WARN_BG);
    cardNote(p, card, Icon::Warning, WARN, "Die Spritze ist leer.", "Bitte die Spritze wechseln.");
    return;
  }
  widgets::card(p, card);
  if (!prog.isSet()) {
    cardNote(p, card, Icon::Sliders, INFO, "Keine Infusion eingestellt", nullptr);
    keyHint(p, Rect(card.x + 12, card.y + 42, card.w - 24, 20), "Zum Einstellen", Key::Right, "drücken.");
    return;
  }
  const char* caps[3] = {"Rate", "Volumen", "Zeit"};
  const char* vals[3] = {fmtRate(b3, sizeof(b3), prog.rateMlH()),
                         prog.wholeSyringe() ? "Ganze Spritze" : fmtVolume(b1, sizeof(b1), prog.volumeMl()),
                         fmtDuration(b2, sizeof(b2), prog.timeS())};
  const Rect rows = card.inset(12, 4);
  for (int i = 0; i < 3; i++) {
    const Rect rr = rows.row(i, 3);
    p.text(rr, caps[i], FONT_BODY, TEXT_DIM);
    p.text(rr, vals[i], FONT_LABEL, INFO, Align::Right);
  }
}

void MainScreen::drawComplete(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  char v[24], t[24], line[64];
  widgets::iconBadge(p, body.cx(), static_cast<int16_t>(body.y + 48), 56, Icon::Check, RUN, RUN_BG);
  p.text(Rect(body.x, body.y + 88, body.w, 28), "Infusion beendet", FONT_TITLE, TEXT, Align::Center);
  snprintf(line, sizeof(line), "%s in %s", fmtVolume(v, sizeof(v), pump.deliveredMl()),
           fmtDuration(t, sizeof(t), pump.runningSeconds()));
  p.text(Rect(body.x, body.y + 122, body.w, 22), line, FONT_LABEL, INFO, Align::Center);
  if (pump.bolusTotalMl() >= 0.005f) {
    snprintf(line, sizeof(line), "davon Bolus %s", fmtVolume(v, sizeof(v), pump.bolusTotalMl()));
    p.text(Rect(body.x, body.y + 146, body.w, 20), line, FONT_BODY, TEXT_DIM, Align::Center);
  }
}

// --- Running and paused -----------------------------------------------------------------------

void MainScreen::drawInfusing(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const bool paused = pump.state() == PumpState::Paused;
  const bool late = nearEnd();
  char b1[24], b2[24];
  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const int16_t by = body.y;

  // Top strip: syringe label, or active status/warning banner (V2, V3, S7, P3)
  const Rect strip(x, by + 6, w, STRIP_H);
  const bool timedBolus = pump.bolusTimed();
  const bool batCrit = ctx_.power.onBattery() && ctx_.power.level() >= BatteryLevel::Critical;
  if (timedBolus) {
    // Bolus mode "Menge und Zeit" (S2): unambiguous remaining time in seconds/min.
    char g[16], t[16], msg[48];
    const float target = pump.bolusTargetMl();
    const uint8_t dec = infusion_view::volumeDecimalsFor(target);
    fmtNumber(g, sizeof g, pump.bolusGivenMl(), dec);
    snprintf(msg, sizeof msg, "Bolus %s/%s ml · %s", g, fmtNumber(b2, sizeof b2, target, dec),
             fmtDurationSec(t, sizeof t, pump.bolusSecondsLeft()));
    widgets::banner(p, strip, Icon::Bolus, msg, INK, ACCENT);
    const float f = target > 0.0f ? pump.bolusGivenMl() / target : 0.0f;
    p.fill(Rect(x, strip.bottom() + 1, static_cast<int16_t>(w * (f < 0 ? 0 : f > 1 ? 1 : f)), 3), ACCENT);
  } else if (paused) {
    const char* blocked = blockedText(pump, pump.checkStart());
    if (pump.reliefActive()) widgets::banner(p, strip, Icon::Gauge, "Druck wird abgebaut …", INK, WARN);
    else if (blocked) widgets::banner(p, strip, Icon::Warning, blocked, TEXT, ALARM);
    else widgets::banner(p, strip, Icon::Pause, "Pausiert – Start drücken", INK, WARN);
  } else if (batCrit) {
    // V2: Critical battery is a High alarm -> RED banner matching the red battery icon.
    char msg[48], d[24];
    snprintf(msg, sizeof msg, "Akku fast leer · %s", fmtDuration(d, sizeof d, ctx_.power.runtimeInfusionS()));
    widgets::banner(p, strip, Icon::Battery, msg, TEXT, ALARM);
  } else if (!ctx_.board.expander.ok()) {
    widgets::banner(p, strip, Icon::Keypad, "Tasten (E60) · nur S/S", INK, WARN);
  } else if (late) {
    widgets::banner(p, strip, Icon::Clock, "Infusion fast beendet", INK, WARN);
  } else if (batteryShort()) {
    char msg[48], d[24];
    snprintf(msg, sizeof msg, "Akku reicht nur %s", fmtDuration(d, sizeof d, ctx_.power.runtimeInfusionS()));
    widgets::banner(p, strip, Icon::Battery, msg, INK, WARN);
  } else if (ctx_.power.adapterWrong()) {
    widgets::banner(p, strip, Icon::PlugOff, "Falsches Netzteil (E36)", INK, WARN);
  } else if (ctx_.power.mains() && !ctx_.power.batteryPresent()) {
    widgets::banner(p, strip, Icon::Battery, "Akku nicht erkannt (E40)", INK, WARN);
  } else if (pump.driverWarm()) {
    widgets::banner(p, strip, Icon::Motor, "Antrieb wird warm (E25)", INK, WARN);
  } else {
    widgets::labelBar(p, strip, infusion_view::syringeLabel(b1, sizeof(b1), pump.capacityMl()), Icon::Syringe, INFO_BG);
  }

  // Rate (left)
  const int16_t rateW = 144;
  // During a timed bolus the rate that runs: the bolus rate, in the accent colour (with basal rate shown below, S2).
  p.text(Rect(x + 2, by + 38, rateW, 18), timedBolus ? "Bolusrate" : "Rate", FONT_BODY, timedBolus ? ACCENT : TEXT_DIM);
  fmtRateNum(b1, sizeof(b1), timedBolus ? pump.bolusRunRateMlH() : pump.rateMlH());
  const GFXfont* rf = p.textWidth(b1, FONT_HERO) <= rateW ? FONT_HERO : FONT_VALUE;
  p.textAt(x, static_cast<int16_t>(by + 91), b1, rf, timedBolus ? ACCENT : paused ? TEXT_FAINT : TEXT);
  p.textAt(static_cast<int16_t>(x + 2), static_cast<int16_t>(by + 116), "ml/h", FONT_LABEL, TEXT_DIM);
  if (timedBolus) {
    char base[24], num[16];
    snprintf(base, sizeof base, "Basis %s", fmtRateNum(num, sizeof num, pump.rateMlH()));
    p.textAt(static_cast<int16_t>(x + rateW), static_cast<int16_t>(by + 116), base, FONT_BODY, TEXT_DIM, Align::Right);
  }

  // Pressure (right): caption + active pressure level (V3), wide gauge below.
  const Rect pc(x + 150, by + 38, w - 150, 18);
  const infusion_view::Pressure pr = infusion_view::pressure(ctx_);
  p.text(pc, "Druck", FONT_BODY, TEXT_DIM);
  const bool alarmOff = Settings::pressureAlarmOff(ctx_.settings.data());
  if (pr.gauge) {
    if (!alarmOff) {
      static const char* const LEVELS[3] = {"Niedrig", "Mittel", "Hoch"};
      const uint8_t lv = ctx_.settings.data().pressureLevel;
      p.text(pc, LEVELS[lv < 3 ? lv : 1], FONT_BODY, TEXT_DIM, Align::Right);
    }
    widgets::pressureGauge(p, Rect(pc.x, by + 64, pc.w, 22), pr.fraction, pr.state);
    if (alarmOff) p.text(Rect(pc.x, by + 92, pc.w, 20), "Alarm aus", FONT_BODY, WARN);
  } else {
    p.text(Rect(pc.x, by + 64, pc.w, 22), pr.word, FONT_LABEL, pr.color);
  }

  // Time left and volume left (delivered without a volume limit)
  const Rect cells(x, by + 124, w, 52);
  // Time left to the second ("12 min 05 s", "2:05:30 h", decided by the user 2026-10-28); from 10 h on
  // the numbers go one size smaller when the line does not fit (infoCell: 10 px inset on each side).
  const bool timeKnown = pump.hasVolumeLimit() || pump.contentKnown();
  const Rect tc = cells.column(0, 2, 6);
  const char* left = timeKnown ? fmtDurationSec(b1, sizeof(b1), pump.secondsLeft()) : "--";
  const GFXfont* tf =
      widgets::valueWithUnitWidth(p, left, FONT_TITLE, "", FONT_BODY) <= tc.w - 20 ? FONT_TITLE : FONT_LABEL;
  widgets::infoCell(p, tc, "Restzeit", left, "", late ? WARN : TEXT, tf);
  // "Ganze Spritze" too (2026-11-28, wish of the user): what is left in the syringe; "Abgegeben" only while
  // the content is not known (no empty position).
  if (pump.hasVolumeLimit() || pump.contentKnown()) {
    widgets::infoCell(p, cells.column(1, 2, 6), "Restvolumen", fmtVolumeNum(b2, sizeof(b2), pump.volumeLeftMl()), "ml",
                      TEXT, FONT_TITLE);
  } else {
    widgets::infoCell(p, cells.column(1, 2, 6), "Abgegeben", fmtVolumeNum(b2, sizeof(b2), pump.deliveredMl()), "ml", TEXT,
                      FONT_TITLE);
  }
}

uint8_t MainScreen::softkeys(Softkey* out, uint8_t max) const {
  const Pump& pump = ctx_.pump;
  // Expander offline (E60, P3): only Start/Stop works, hide dead matrix softkeys.
  if (!ctx_.board.expander.ok()) {
    if (pump.state() == PumpState::Running) return setSoftkeys(out, max, {{Key::StartStop, "Stopp"}});
    if (pump.state() == PumpState::Paused && !pump.reliefActive() && !pausedBlocked())
      return setSoftkeys(out, max, {{Key::StartStop, "Weiter", true}});
    return 0;
  }
  switch (pump.state()) {
    case PumpState::Starting:
    case PumpState::Homing: return 0;
    case PumpState::Fault: return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Right, "Erneut", true}});
    case PumpState::NoSyringe:
      return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Syringe, "Einlegen", true}});
    case PumpState::Loading: return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Syringe, "Weiter", true}});
    case PumpState::Unloading:
      if (pump.unloadStep() == UnloadStep::Homing) return setSoftkeys(out, max, {{Key::Ok, "Menü"}});
      return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Syringe, "Weiter", true}});
    case PumpState::Ready:
      if (pump.justCompleted()) return setSoftkeys(out, max, {{Key::Ok, "Fertig", true}});
      // I4: OK stays "Menü" (never locked out on empty syringe; hardware power key turns off).
      if (syringeEmpty()) return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Syringe, "Entnehmen", true}});
      // Without a program S/S opens the program screen too, but a "Start" label would promise more.
      if (!pump.program().isSet()) return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Right, "Einstellen", true}});
      return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Right, "Ändern"}, {Key::StartStop, "Start", true}});
    case PumpState::Running:
      if (pump.bolusTimed()) return setSoftkeys(out, max, {{Key::Right, "Bolus Aus"}, {Key::StartStop, "Stopp"}});
      return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Right, "Bolus"}, {Key::StartStop, "Stopp"}});
    case PumpState::Paused:
      // S4: Hide "Weiter" while occlusion pressure relief is still retracting.
      if (pump.reliefActive()) return setSoftkeys(out, max, {{Key::Ok, "Menü"}});
      if (pausedBlocked()) {
        const bool lost = pump.checkStart() == StartCheck::PositionLost;
        return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Syringe, "Entnehmen", lost}});
      }
      if (!bolusOffered()) return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::StartStop, "Weiter", true}});
      if (pump.bolusTimed()) return setSoftkeys(out, max, {{Key::Right, "Bolus Aus"}, {Key::StartStop, "Weiter", true}});
      return setSoftkeys(out, max, {{Key::Ok, "Menü"}, {Key::Right, "Bolus"}, {Key::StartStop, "Weiter", true}});
  }
  return 0;
}
