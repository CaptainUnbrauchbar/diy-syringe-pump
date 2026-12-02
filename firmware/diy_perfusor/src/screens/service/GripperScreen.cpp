#include "GripperScreen.h"
#include <Arduino.h>
#include "../../Config.h"
#include "../../app/Context.h"
#include "../../ui/ScreenManager.h"
#include "ServiceView.h"

using namespace theme;

namespace service {

namespace {
constexpr int16_t ANGLE_MAX = 180;
constexpr uint32_t FAST_MS = 1200;   // hold Left/Right this long: 5 degrees per repeat
constexpr uint32_t SAVED_MS = 1500;  // "Gespeichert." stays this long in the footer
constexpr int16_t ROW_HEIGHT = 24;

int16_t clampAngle(int v) { return static_cast<int16_t>(v < 0 ? 0 : (v > ANGLE_MAX ? ANGLE_MAX : v)); }
}  // namespace

int16_t GripperScreen::value(uint8_t row) const {
  const uint8_t arm = armOf(row);
  return openRow(row) ? open_[arm] : closed_[arm];
}

uint8_t GripperScreen::stored(uint8_t row) const {
  const SettingsData& s = ctx_.settings.data();
  const uint8_t arm = armOf(row);
  return openRow(row) ? s.servoOpen[arm] : s.servoClosed[arm];
}

// Settings::validate() would replace an arm whose angles (almost) agree by the defaults.
bool GripperScreen::spanOk(uint8_t arm) const {
  const int span = open_[arm] - closed_[arm];
  return span >= cfg::SERVO_MIN_SPAN_DEG || span <= -cfg::SERVO_MIN_SPAN_DEG;
}

bool GripperScreen::closeBlocked() {
  if (!ctx_.pump.infusing()) return false;
  ctx_.ui.toast("Nicht während einer Infusion.", WARN, TOAST_MS, Icon::Warning);
  return true;
}

void GripperScreen::onEnter() {
  if (!enteredFresh()) return;
  const SettingsData& s = ctx_.settings.data();
  for (uint8_t i = 0; i < 2; i++) {
    open_[i] = s.servoOpen[i];
    closed_[i] = s.servoClosed[i];
  }
  row_ = FrontOpen;
  savedAt_ = 0;
}

// A change still pending (the screen closed before the key was released) is saved when valid; angles
// too close together are dropped. The arms go back to what the pump expects.
void GripperScreen::onExit() {
  SettingsData& s = ctx_.settings.data();
  bool save = false, dropped = false;
  for (uint8_t i = 0; i < 2; i++) {
    if (open_[i] == s.servoOpen[i] && closed_[i] == s.servoClosed[i]) continue;
    if (spanOk(i)) {
      s.servoOpen[i] = static_cast<uint8_t>(open_[i]);
      s.servoClosed[i] = static_cast<uint8_t>(closed_[i]);
      save = true;
    } else {
      open_[i] = s.servoOpen[i];
      closed_[i] = s.servoClosed[i];
      dropped = true;
    }
  }
  if (save) {
    ctx_.settings.validate();
    ctx_.saveSettings();
  }
  if (dropped) ctx_.ui.toast("Nicht gespeichert: zu wenig Abstand zwischen offen und geschlossen.", WARN, TOAST_MS,
                             Icon::Warning);
  const bool closed = ctx_.pump.syringeLoaded();
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (closed) ctx_.grippers.close(i, s.servoClosed[i], s.servoOpen[i]);
    else ctx_.grippers.setAngle(i, s.servoOpen[i]);
  }
}

void GripperScreen::moveBoth(bool open) {
  if (!open && closeBlocked()) return;
  for (uint8_t i = 0; i < Grippers::Count; i++) {
    if (open) ctx_.grippers.setAngle(i, open_[i]);
    else ctx_.grippers.close(i, closed_[i], open_[i]);
  }
}

// The arm follows the edited angle at once; the save follows on the release of the key, and a closed angle
// is then approached from beyond (commit()), as when closing.
void GripperScreen::adjust(int8_t dir, int16_t step) {
  if (row_ == Both) return;
  if (!openRow(row_) && closeBlocked()) return;
  const uint8_t arm = armOf(row_);
  int16_t& a = openRow(row_) ? open_[arm] : closed_[arm];
  a = clampAngle(a + dir * step);
  ctx_.grippers.setAngle(arm, a);
  invalidate();
}

void GripperScreen::commit() {
  if (row_ == Both) return;
  const uint8_t arm = armOf(row_);
  if (!openRow(row_)) ctx_.grippers.close(arm, closed_[arm], open_[arm]);
  SettingsData& s = ctx_.settings.data();
  if (open_[arm] == s.servoOpen[arm] && closed_[arm] == s.servoClosed[arm]) return;
  if (!spanOk(arm)) {  // shown in amber, the footer says why
    invalidate();
    return;
  }
  s.servoOpen[arm] = static_cast<uint8_t>(open_[arm]);
  s.servoClosed[arm] = static_cast<uint8_t>(closed_[arm]);
  ctx_.settings.validate();
  ctx_.saveSettings();
  savedAt_ = millis() ? millis() : 1;
  invalidate();
}

void GripperScreen::act() {
  Grippers& g = ctx_.grippers;
  if (row_ == Both) {
    for (uint8_t i = 0; i < Grippers::Count; i++) g.detach(i);
  } else if (openRow(row_) || !closeBlocked()) {
    const uint8_t arm = armOf(row_);  // move the arm to the angle of the row
    if (openRow(row_)) g.setAngle(arm, open_[arm]);
    else g.close(arm, closed_[arm], open_[arm]);
  }
  invalidate();
}

bool GripperScreen::onKey(const KeyEvent& e) {
  const bool step = e.action == KeyAction::Press || e.action == KeyAction::Repeat;
  switch (e.key) {
    case Key::Up:
      if (step && row_ > 0) row_--;
      invalidate();
      return true;
    case Key::Down:
      if (step && row_ + 1 < RowCount) row_++;
      invalidate();
      return true;
    case Key::Left:
    case Key::Right: {
      const int8_t dir = e.key == Key::Right ? 1 : -1;
      if (row_ == Both) {
        if (e.action == KeyAction::Press) moveBoth(dir > 0);
        invalidate();
        return true;
      }
      if (e.action == KeyAction::Press) adjustAt_ = millis();
      if (step) adjust(dir, e.action == KeyAction::Repeat && millis() - adjustAt_ >= FAST_MS ? 5 : 1);
      if (e.action == KeyAction::Release) commit();
      return true;
    }
    case Key::Ok:
      if (e.action == KeyAction::Press) okLong_ = false;
      if (e.action == KeyAction::Long) {
        okLong_ = true;
        ctx_.ui.pop();  // hold OK = back
      }
      if (e.action == KeyAction::Release && !okLong_) act();
      return true;
    case Key::StartStop: return true;  // no infusion start from here (the arms may be open)
    default:
      return false;
  }
}

// --- Drawing -------------------------------------------------------------------------------------

void GripperScreen::drawRow(Painter& p, const Rect& r, uint8_t row) {
  const Grippers& g = ctx_.grippers;
  const bool sel = row == row_;
  if (sel) {
    p.panel(Rect(r.x, r.y + 1, r.w, r.h - 2), SURFACE_HI, 5);
    p.panel(Rect(r.x, r.y + 5, 4, r.h - 10), ACCENT, 2);
  }
  const Rect t = r.inset(12, 0);
  if (row == Both) {
    p.text(t, "Beide", FONT_BODY, TEXT);
    // Beide      [<] schließen  [>] öffnen
    const int16_t chip = widgets::keyChipWidth(Key::Left);
    const int16_t w1 = p.textWidth("schließen", FONT_BODY), w2 = p.textWidth("öffnen", FONT_BODY);
    int16_t x = static_cast<int16_t>(t.right() - (chip + 4 + w2));
    widgets::keyChip(p, x, r.cy(), Key::Right, Key::Count, sel);
    p.text(Rect(x + chip + 4, r.y, w2 + 1, r.h), "öffnen", FONT_BODY, TEXT);
    x = static_cast<int16_t>(x - 10 - (chip + 4 + w1));
    widgets::keyChip(p, x, r.cy(), Key::Left, Key::Count, sel);
    p.text(Rect(x + chip + 4, r.y, w1 + 1, r.h), "schließen", FONT_BODY, TEXT);
    return;
  }
  const uint8_t arm = armOf(row);
  if (openRow(row)) p.text(t, arm == 0 ? "Vorne" : "Hinten", FONT_LABEL, TEXT);
  p.text(Rect(t.x + 64, t.y, 100, t.h), openRow(row) ? "offen" : "geschlossen", FONT_BODY, sel ? TEXT : TEXT_DIM);
  const int16_t a = value(row);
  char v[12];
  snprintf(v, sizeof(v), "%d°", a);
  // amber: too close to the other angle of the arm (not saved); orange: changing, saved on release
  const uint16_t color = !spanOk(arm) ? WARN : (a != stored(row) ? ACCENT : TEXT);
  p.text(t, v, FONT_LABEL, color, Align::Right);
  // The arm stands at this angle: dot before the value.
  if (g.attached(arm) && g.angle(arm) == a) {
    dot(p, static_cast<int16_t>(t.right() - p.textWidth(v, FONT_LABEL) - 10), r.cy(), 4, true, RUN);
  }
}

void GripperScreen::draw(Painter& p, const Rect& body) {
  const Rect list(body.x + MARGIN, body.y + 4, body.w - 2 * MARGIN, ROW_HEIGHT * RowCount);
  for (uint8_t i = 0; i < RowCount; i++) {
    const Rect r(list.x, list.y + i * ROW_HEIGHT, list.w, ROW_HEIGHT);
    if (i == RearOpen || i == Both) p.hline(static_cast<int16_t>(r.x + 8), r.y, static_cast<int16_t>(r.w - 16), LINE);
    drawRow(p, r, i);
  }
  // Two centred lines below the list.
  const int16_t lineH = static_cast<int16_t>((body.bottom() - list.bottom() - 4) / 2);
  const Rect l1(body.x + MARGIN, list.bottom() + 2, body.w - 2 * MARGIN, lineH);
  const Rect l2(l1.x, static_cast<int16_t>(l1.bottom()), l1.w, lineH);
  if (!spanOk(0) || !spanOk(1)) {
    char msg[40];
    snprintf(msg, sizeof(msg), "Mindestens %d° Abstand nötig.", cfg::SERVO_MIN_SPAN_DEG);
    p.text(l1, msg, FONT_BODY, WARN, Align::Center);
    p.text(l2, "Nicht gespeichert.", FONT_BODY, WARN, Align::Center);
  } else if (savedAt_ != 0 && millis() - savedAt_ < SAVED_MS) {
    p.text(l1, "Gespeichert.", FONT_BODY, RUN, Align::Center);
    p.text(l2, "OK halten: Zurück", FONT_BODY, TEXT_DIM, Align::Center);
  } else {
    p.text(l1, "Wird sofort gespeichert.", FONT_BODY, TEXT_DIM, Align::Center);
    p.text(l2, "OK halten: Zurück", FONT_BODY, TEXT_DIM, Align::Center);
  }
}

uint8_t GripperScreen::softkeys(Softkey* out, uint8_t max) const {
  if (row_ == Both) return setSoftkeys(out, max, {{Key::Left, "Testen", false, Key::Right}, {Key::Ok, "Aus", false}});
  return setSoftkeys(out, max, {{Key::Left, "Ändern", false, Key::Right}, {Key::Ok, "Anfahren", false}});
}

void GripperScreen::statusOverride(StatusInfo& s) const { serviceStatus(s); }

}  // namespace service
