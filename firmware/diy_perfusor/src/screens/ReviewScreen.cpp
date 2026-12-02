#include "ReviewScreen.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "../app/Context.h"
#include "../app/Syringe.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "InfusionView.h"

using namespace theme;

namespace {
const char* const PRESSURE_WORDS[] = {"Niedrig", "Mittel", "Hoch", "Aus"};
}

bool ReviewScreen::onKey(const KeyEvent& e) {
  if (e.key != Key::Left) return false;
  // "Ändern": to the program screen, also when the summary was opened from the main screen.
  if (e.action == KeyAction::Press && program_) ctx_.ui.replace(program_);
  return e.action != KeyAction::Long;  // hold Left: back to the main screen
}

void ReviewScreen::update() {
  if (ctx_.pump.state() != PumpState::Ready && manager() && manager()->current() == this) manager()->pop();
}

void ReviewScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const Program& prog = pump.program();
  const PowerManager& pm = ctx_.power;
  infusion_view::wizardDots(p, body, infusion_view::WizardStep::Check);
  char size[24], content[40], vol[40], num[24], time[24], rate[24];

  const int16_t x = static_cast<int16_t>(body.x + MARGIN);
  const int16_t w = static_cast<int16_t>(body.w - 2 * MARGIN);
  const Rect card(x, static_cast<int16_t>(body.y + 20), w, 128);
  widgets::card(p, card);
  const Rect rows = card.inset(12, 3);
  constexpr uint8_t N = 5;

  // "Spritze 50 ml" -> "50 ml"
  infusion_view::syringeLabel(size, sizeof size, pump.capacityMl());
  const char* sz = strchr(size, ' ');
  sz = sz ? sz + 1 : size;
  if (pump.contentKnown()) {
    snprintf(content, sizeof content, "%s, Inhalt %s", sz, fmtVolume(num, sizeof num, pump.contentMl()));
  } else {
    snprintf(content, sizeof content, "%s", sz);
  }
  infusion_view::detailLine(p, rows.row(0, N), "Spritze", content);
  fmtVolume(vol, sizeof vol, prog.effectiveVolume(pump.contentMl()));
  // Highlight the primary dosing rate in white & title size so it stands out on Review (V3).
  {
    const Rect rr = rows.row(1, N);
    p.text(rr, "Rate", FONT_LABEL, TEXT);
    p.text(rr, fmtRate(rate, sizeof rate, prog.rateMlH()), FONT_TITLE, TEXT, Align::Right);
  }
  infusion_view::detailLine(p, rows.row(2, N), "Volumen", vol);
  infusion_view::detailLine(p, rows.row(3, N), "Zeit", fmtDuration(time, sizeof time, prog.timeS()));
  const SettingsData& sd = ctx_.settings.data();
  const uint8_t level = sd.pressureLevel;
  if (level == static_cast<uint8_t>(PressureLevel::Off)) {  // only the force limit (2026-11-28)
    infusion_view::detailLine(p, rows.row(4, N), "Druckalarm", "Aus", WARN);
  } else if (ctx_.loadCell.calibrated()) {
    char pr[32], pnum[16];
    const uint8_t idx = level < 3 ? level : 1;
    snprintf(pr, sizeof pr, "%s (%s)", PRESSURE_WORDS[idx],
             fmtPressure(pnum, sizeof pnum, syringe::psiFromForce(sd, sd.pressureLevelN[idx])));
    infusion_view::detailLine(p, rows.row(4, N), "Druckalarm", pr);
  } else {
    infusion_view::detailLine(p, rows.row(4, N), "Druckalarm", "Aus", WARN);
  }

  // Supply: on mains nothing to worry about; on the battery how long it lasts for this infusion.
  const Rect line(x, static_cast<int16_t>(card.bottom() + 6), w, 22);
  char msg[48], d[24];
  const uint32_t need = prog.timeS();
  if (pm.mains() && !pm.batteryPresent()) {
    infusion_view::iconLine(p, line, Icon::Plug, "Netz, Akku nicht erkannt", WARN);
  } else if (pm.mains()) {
    infusion_view::iconLine(p, line, Icon::Plug, "Netzbetrieb", TEXT_DIM);
  } else if (!pm.lastsFor(need + need / 5)) {  // the margin of the start warning (App)
    snprintf(msg, sizeof msg, "Akku reicht nur %s", fmtDuration(d, sizeof d, pm.runtimeInfusionS()));
    infusion_view::iconLine(p, line, Icon::Battery, msg, WARN);
  } else {
    snprintf(msg, sizeof msg, "Akku reicht etwa %s", fmtDuration(d, sizeof d, pm.runtimeInfusionS()));
    infusion_view::iconLine(p, line, Icon::Battery, msg, TEXT_DIM);
  }
}

uint8_t ReviewScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Ändern"}, {Key::StartStop, "Start", true}});
}
