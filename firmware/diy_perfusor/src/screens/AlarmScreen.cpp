#include "AlarmScreen.h"
#include <Arduino.h>
#include "../app/Context.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "InfusionView.h"

using namespace theme;

namespace {

uint16_t levelColor(AlarmLevel l) {
  switch (l) {
    case AlarmLevel::High: return ALARM;
    case AlarmLevel::Medium: return WARN;
    default: return RUN;
  }
}

Icon alarmIcon(AlarmId id) {
  switch (id) {
    case AlarmId::Occlusion: return Icon::Gauge;
    case AlarmId::SyringeEmpty:
    case AlarmId::SyringeOut: return Icon::Syringe;
    case AlarmId::SensorFault: return Icon::Scale;
    case AlarmId::DriveFault:
    case AlarmId::PositionLost:
    case AlarmId::WrongDirection: return Icon::Motor;
    case AlarmId::PowerLost: return Icon::PlugOff;
    case AlarmId::BatteryLow:
    case AlarmId::BatteryCritical:
    case AlarmId::BatteryEmpty: return Icon::Battery;
    case AlarmId::Restarted:
    case AlarmId::RestartResume:
    case AlarmId::RestartLost: return Icon::Reset;
    case AlarmId::PowerFailure:
    case AlarmId::WrongAdapter: return Icon::PlugOff;
    case AlarmId::ChargerFault:
    case AlarmId::NoBattery: return Icon::Battery;
    case AlarmId::DriverWarm: return Icon::Motor;
    case AlarmId::NearEnd: return Icon::Clock;
    case AlarmId::PausedTooLong: return Icon::Pause;
    case AlarmId::Complete: return Icon::Check;
    default: return Icon::Warning;
  }
}

constexpr int16_t HEADER_H_ONE = 36;
constexpr int16_t HEADER_H_TWO = 44;  // two-line titles ("Spritze nicht in der Halterung") need room (V4)

// Card with a solid header in the level colour: icon, title (bold 12 pt, bold 9 pt, or two bold lines)
// and optional right-side badge (audio pause countdown). Returns the content area.
Rect alarmCard(Painter& p, const Rect& r, Icon icon, const char* title, uint16_t color, const char* badge = nullptr) {
  const uint16_t fg = widgets::onColor(color);
  int16_t badgeW = 0;
  if (badge && *badge) badgeW = static_cast<int16_t>(16 + p.textWidth(badge, FONT_LABEL) + 8);
  const int16_t x = static_cast<int16_t>(r.x + 38);
  const int16_t room = static_cast<int16_t>(r.right() - 10 - badgeW - x);
  const bool single12 = p.textWidth(title, FONT_TITLE) <= room;
  const bool single9 = !single12 && p.textWidth(title, FONT_LABEL) <= room;
  const int16_t hh = (single12 || single9) ? HEADER_H_ONE : HEADER_H_TWO;

  p.panel(r, SURFACE, RADIUS);
  p.panel(Rect(r.x, r.y, r.w, hh), color, RADIUS);
  p.fill(Rect(r.x, r.y + hh - RADIUS, r.w, RADIUS), color);
  drawIcon(p, icon, static_cast<int16_t>(r.x + 21), static_cast<int16_t>(r.y + hh / 2), 20, fg);
  if (single12 || single9) {
    p.text(Rect(x, r.y, room, hh), title, single12 ? FONT_TITLE : FONT_LABEL, fg);
  } else {
    const int16_t lh = 17;
    const int16_t h = p.measureBox(room, title, FONT_LABEL, lh);
    p.textBox(Rect(x, r.y + (hh - h) / 2, room, h), title, FONT_LABEL, fg, Align::Left, lh);
  }
  if (badge && *badge) {
    const int16_t tw = p.textWidth(badge, FONT_LABEL);
    const int16_t bx = static_cast<int16_t>(r.right() - 10 - tw);
    drawIcon(p, Icon::BellOff, static_cast<int16_t>(bx - 10), static_cast<int16_t>(r.y + hh / 2), 14, fg);
    p.text(Rect(bx, r.y, tw, hh), badge, FONT_LABEL, fg);
  }
  return Rect(r.x + 12, r.y + hh + 8, r.w - 24, r.h - hh - 12);
}

// Alarms whose message is mainly a value: drawn large ("Noch etwa 3 min.", "20,0 ml abgegeben.").
bool valueAlarm(AlarmId id) { return id == AlarmId::NearEnd || id == AlarmId::Complete; }

}  // namespace

const char* AlarmScreen::title() const {
  const AlarmId id = ctx_.alarms.current();
  const char* base = (id == AlarmId::None || Alarms::level(id) == AlarmLevel::High) ? "Alarm" : "Hinweis";
  const uint8_t n = ctx_.alarms.count();
  if (n > 1) {
    snprintf(titleBuf_, sizeof titleBuf_, "%s 1/%u", base, static_cast<unsigned>(n));
    return titleBuf_;
  }
  return base;
}

void AlarmScreen::acknowledge() {
  // "Infusion beendet" is confirmed once: the summary card of the main screen goes with it.
  if (ctx_.alarms.current() == AlarmId::Complete) ctx_.pump.clearCompleted();
  ctx_.alarms.acknowledge();
}

bool AlarmScreen::onKey(const KeyEvent& e) {
  if (e.key == Key::Syringe) return false;
  if (e.key == Key::StartStop) {
    // Two-step resume after high alarms (S1): only the pause reminder resumes directly on S/S.
    if (canContinue()) {
      if (e.action == KeyAction::Press) acknowledge();
      return false;
    }
    return true;
  }
  if (e.key == Key::Right && e.action == KeyAction::Press && canPauseAudio()) {
    ctx_.alarms.pauseAudio(millis());
    invalidate();
    return true;
  }
  if (e.key == Key::Ok && e.action == KeyAction::Press) {
    acknowledge();
    if (!ctx_.alarms.pending()) ctx_.ui.pop();
    invalidate();
  }
  return true;  // an alarm is only closed by acknowledging it
}

void AlarmScreen::update() {
  if (!ctx_.alarms.pending() && manager() && manager()->current() == this) manager()->pop();
}

// Only the pause reminder (Medium) continues straight on S/S (S1); all high alarms require
// acknowledging first so S/S never restarts an infusion by reflex before checking the line.
bool AlarmScreen::canContinue() const {
  const Alarms& alarms = ctx_.alarms;
  if (alarms.current() != AlarmId::PausedTooLong || alarms.count() != 1) return false;
  const Pump& pump = ctx_.pump;
  if (pump.state() != PumpState::Paused || pump.motionActive()) return false;
  const StartCheck c = pump.checkStart();
  return c == StartCheck::Ok || c == StartCheck::SensorUncalibrated;
}

bool AlarmScreen::canPauseAudio() const {
  const AlarmId id = ctx_.alarms.current();
  if (id == AlarmId::None || Alarms::level(id) == AlarmLevel::Info) return false;
  const AlarmTone tone = Alarms::tone(id);
  if (tone != AlarmTone::High && tone != AlarmTone::Medium) return false;
  if (id == AlarmId::NearEnd && !ctx_.alarms.nearEndTone()) return false;
  return !ctx_.alarms.audioPaused(millis());
}

void AlarmScreen::draw(Painter& p, const Rect& body) {
  const Alarms& alarms = ctx_.alarms;
  const Pump& pump = ctx_.pump;
  const AlarmId id = alarms.current();
  if (id == AlarmId::None) return;
  const AlarmText t = Alarms::text(id);
  const uint16_t color = levelColor(Alarms::level(id));

  char value[24], msg[160], extra[80], tbuf[24], bbuf[24], pauseBadge[16];
  const char* valueText = nullptr;
  extra[0] = '\0';
  pauseBadge[0] = '\0';
  if (alarms.audioPaused(millis())) {
    const uint32_t s = alarms.audioPauseLeftS(millis());
    snprintf(pauseBadge, sizeof pauseBadge, "%u:%02u", static_cast<unsigned>(s / 60), static_cast<unsigned>(s % 60));
  }
  if (id == AlarmId::NearEnd || id == AlarmId::BatteryLow) {
    valueText = fmtDuration(value, sizeof(value), static_cast<uint32_t>(alarms.value(id) * 60.0f + 0.5f));
  } else if (id == AlarmId::Complete) {
    valueText = fmtVolume(value, sizeof(value), alarms.value(id));
    // The whole summary is here (the main screen does not ask again): time and the bolus share.
    const bool bolus = pump.bolusTotalMl() >= 0.005f;
    if (pump.runningSeconds() > 0 && bolus) {
      snprintf(extra, sizeof(extra), "Dauer %s\ndavon Bolus %s", fmtDuration(tbuf, sizeof(tbuf), pump.runningSeconds()),
               fmtVolume(bbuf, sizeof(bbuf), pump.bolusTotalMl()));
    } else if (pump.runningSeconds() > 0) {
      snprintf(extra, sizeof(extra), "Dauer %s", fmtDuration(tbuf, sizeof(tbuf), pump.runningSeconds()));
    } else if (bolus) {
      snprintf(extra, sizeof(extra), "davon Bolus %s", fmtVolume(bbuf, sizeof(bbuf), pump.bolusTotalMl()));
    }
  }
  alarms.formatMessage(id, msg, sizeof(msg), valueText);

  // Always show a clear running/paused state bar below the card whenever an infusion is active (S7),
  // so the clinician sees at a glance whether the pump is still delivering or stopped.
  char stateBuf[48];
  const char* stateText = nullptr;
  Icon stateIcon = Icon::None;
  uint16_t stateColor = TEXT_DIM;
  uint16_t stateBg = SURFACE;
  if (pump.state() == PumpState::Running) {
    char rb[24];
    snprintf(stateBuf, sizeof stateBuf, "Läuft weiter · %s", fmtRate(rb, sizeof rb, pump.rateMlH()));
    stateText = stateBuf;
    stateIcon = Icon::Play;
    stateColor = RUN;
    stateBg = RUN_BG;
  } else if (pump.state() == PumpState::Paused) {
    stateText = "Infusion gestoppt (Pause)";
    stateIcon = Icon::Pause;
    stateColor = WARN;
    stateBg = WARN_BG;
  }
  const int16_t cardW = static_cast<int16_t>(body.w - 2 * MARGIN);
  const int16_t stateH = 26;
  const bool showState = stateText != nullptr;
  const int16_t cardY = static_cast<int16_t>(body.y + 6);
  const int16_t cardH = static_cast<int16_t>(showState ? body.h - 12 - stateH - 6 : body.h - 12);

  const Rect card(body.x + MARGIN, cardY, cardW, cardH);
  const Rect c = alarmCard(p, card, alarmIcon(id), t.title, color, pauseBadge[0] ? pauseBadge : nullptr);
  const int16_t textW = c.w;
  const bool big = valueAlarm(id) && widgets::mixedWidth(p, msg, FONT_VALUE, FONT_TITLE) <= textW;
  const int16_t bigH = 34;
  const int16_t lineH = 17;
  const char* action = *t.action ? t.action : extra;
  const int16_t msgH = big ? bigH : p.measureBox(textW, msg, FONT_BODY, lineH);
  const int16_t actH = *action ? static_cast<int16_t>(6 + p.measureBox(textW, action, FONT_BODY, lineH)) : 0;

  int16_t y = c.y;
  if (big) y = static_cast<int16_t>(c.y + (c.h - msgH - actH) / 2 - 2);
  if (big) {
    widgets::mixedText(p, c.cx(), static_cast<int16_t>(y + p.capHeight(FONT_VALUE) + 2), msg, FONT_VALUE, FONT_TITLE, TEXT,
                       TEXT, Align::Center);
    y = static_cast<int16_t>(y + bigH);
  } else {
    y = static_cast<int16_t>(y + p.textBox(Rect(c.x, y, c.w, card.bottom() - 4 - y), msg, FONT_BODY, TEXT, Align::Left, lineH));
  }
  if (*action) {
    y = static_cast<int16_t>(y + 6);
    p.textBox(Rect(c.x, y, c.w, card.bottom() - 4 - y), action, FONT_BODY, TEXT_DIM, big ? Align::Center : Align::Left, lineH);
  }
  if (showState) {
    const Rect sr(body.x + MARGIN, body.bottom() - stateH - 4, cardW, stateH);
    p.panel(sr, stateBg, 6);
    p.frame(sr, stateColor, 6, 1);
    infusion_view::iconLine(p, sr, stateIcon, stateText, stateColor);
  }
}

uint8_t AlarmScreen::softkeys(Softkey* out, uint8_t max) const {
  const AlarmId id = ctx_.alarms.current();
  const char* ok = id != AlarmId::None && Alarms::level(id) == AlarmLevel::Info ? "Fertig" : "Quittieren";
  if (canContinue()) return setSoftkeys(out, max, {{Key::Ok, ok}, {Key::StartStop, "Weiter", true}});
  if (canPauseAudio()) return setSoftkeys(out, max, {{Key::Right, "Ton aus"}, {Key::Ok, ok, true}});
  return setSoftkeys(out, max, {{Key::Ok, ok, true}});
}
