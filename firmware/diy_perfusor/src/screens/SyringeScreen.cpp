#include "SyringeScreen.h"
#include <Arduino.h>
#include <math.h>
#include "../Config.h"
#include "../app/Context.h"
#include "../app/Syringe.h"
#include "../ui/DialogScreen.h"
#include "../ui/Format.h"
#include "../ui/ScreenManager.h"
#include "InfusionView.h"

using namespace theme;

namespace {

constexpr uint8_t UNLOAD_DOTS = 3;  // release, move back, take out
constexpr float DECOR_FILL = 0.6f;  // syringe picture while the content is not known yet
constexpr float GRIP_PROGRESS = 0.95f;  // search progress at the contact (the grippers do the rest)

float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
float blend(float a, float b, float t) { return a + (b - a) * t; }
float easeInOut(float t) { return t * t * (3.0f - 2.0f * t); }
constexpr float DEG = 3.14159265f / 180.0f;

// Geometry of widgets::syringe() (same formulas), so the drive head and the holder line up with
// the drawn syringe.
struct SyringeGeo {
  float cy, bh, by, bx, bxr, barrelL, flangeW, plateW, plateH, extMax;
  float plateRight(float f) const { return bxr + flangeW + 2 + roundf(clamp01(f) * extMax) + plateW; }
};

SyringeGeo syringeGeo(const Rect& r) {
  SyringeGeo g;
  const float W = r.w, H = r.h;
  g.cy = r.y + H / 2.0f;
  g.bh = roundf(H * 0.6f);
  g.by = roundf(g.cy - g.bh / 2);
  const float needleW = roundf(W * 0.11f);
  const float hubW = roundf(W * 0.055f);
  g.flangeW = fmaxf(3.0f, roundf(W * 0.028f));
  g.plateW = fmaxf(4.0f, roundf(W * 0.04f));
  g.barrelL = roundf((W - needleW - hubW - g.flangeW - g.plateW - 3) / 1.42f);
  g.extMax = W - needleW - hubW - g.barrelL - g.flangeW - g.plateW - 3;
  g.bx = r.x + needleW + hubW;
  g.bxr = g.bx + g.barrelL;
  g.plateH = g.bh * 1.1f;
  return g;
}

// Line with an open arrow head at (x1, y1), like Icon::ArrowDown.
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

// The picture of the pump front used by every step.
struct Scene {
  bool syringe = true;     // syringe in the picture
  float fill = DECOR_FILL; // fill of the drawn syringe (< 0 = unknown, hatched)
  float lift = 0;          // syringe this many px above the holder
  float head = 0;          // drive head: 0 = start position (right), 1 = at the thumb plate
  float grip = 0;          // gripper arms: 0 = open, 1 = closed
  float clamp = 1;         // spring clamp: 0 = lifted (swung up), 1 = down on the barrel (its rest)
  bool slotHi = false;     // flange slot highlighted
  uint16_t clampColor = TEXT_FAINT;
  uint16_t gripColor = TEXT_DIM;
  uint16_t liquid = INFO;
  bool locked = false;     // green check above the head (plunger gripped)
  int8_t headArrow = 0;    // arrow above the head: +1 = moves right, -1 = moves left
  int8_t syringeArrow = 0; // arrow above the flange: +1 = up (take out), -1 = down (insert)
};

// Syringe of the scene in body coordinates (the head needs room on the right).
Rect sceneSyringe(const Rect& body) { return Rect(body.x + 22, body.y + 40, 166, 38); }
constexpr int16_t HEAD_W = 20;
constexpr int16_t HEAD_HOME_X = 230;  // left edge of the head at its start position (body x)
constexpr int16_t SCENE_RIGHT = 262;

void drawScene(Painter& p, const Rect& body, const Scene& s) {
  const Rect sr = sceneSyringe(body);
  const SyringeGeo g = syringeGeo(sr);
  const float cy = g.cy;
  const int16_t railY = static_cast<int16_t>(cy + g.bh / 2 + 12);
  const float fillGeo = s.fill >= 0.0f ? s.fill : DECOR_FILL;

  // Rail and the holder under the barrel, with the slot for the barrel flange.
  p.fill(Rect(sr.x - 4, railY, body.x + SCENE_RIGHT - (sr.x - 4), 2), LINE);
  const int holderTop = static_cast<int>(cy + 2);
  const Rect holder(static_cast<int>(g.bx + 4), holderTop, static_cast<int>(g.barrelL + g.flangeW + 2), railY - holderTop);
  p.panel(holder, SURFACE_HI, 3);
  const Rect slot(static_cast<int>(g.bxr - 3), holderTop, static_cast<int>(g.flangeW + 4), railY - holderTop);
  p.fill(slot, BG);
  if (s.slotHi) {
    p.fill(Rect(slot.x - 2, slot.y, 2, slot.h), ACCENT);
    p.fill(Rect(slot.right(), slot.y, 2, slot.h), ACCENT);
  }

  // Drive head on its lead screw.
  const float contactX = g.plateRight(fillGeo);
  const float hx = roundf(blend(body.x + HEAD_HOME_X, contactX, clamp01(s.head)));
  p.line(hx + HEAD_W / 2, cy, body.x + SCENE_RIGHT, cy, 3, LINE);
  p.fill(Rect(body.x + SCENE_RIGHT - 3, static_cast<int>(cy - 9), 4, 18), LINE);

  if (s.syringe) widgets::syringe(p, sr.offset(0, -static_cast<int>(roundf(s.lift))), s.fill, s.liquid);

  const Rect head(static_cast<int>(hx), static_cast<int>(cy - 20), HEAD_W, 40);
  p.panel(head, SURFACE_HI, 3);
  p.frame(head, LINE, 3, 1);
  p.fill(Rect(head.x, static_cast<int>(cy - 8), 3, 16), TEXT_FAINT);  // push face

  // Gripper arms: pivots on the head, closed they reach behind the thumb plate.
  const float a = blend(38.0f, 0.0f, clamp01(s.grip)) * DEG;
  const float len = g.plateW + 7;
  for (int side = -1; side <= 1; side += 2) {
    const float px = hx + 3, py = cy + side * (g.plateH / 2 + 2.5f);
    const float tx = px - len * cosf(a), ty = py + side * len * sinf(a);
    const float nx = -sinf(a), ny = -side * cosf(a);  // towards the centre line
    Shape(0, 0, 1).line(px, py, tx, ty, 3).line(tx, ty, tx + 5 * nx, ty + 5 * ny, 3).draw(p, s.gripColor);
  }

  // Clamp: a bar hinged on the left, closed it lies on the barrel.
  const float hingeX = g.bx + g.barrelL * 0.22f, hingeY = g.by - 4;
  const float cl = g.barrelL * 0.5f;
  const float ca = -blend(50.0f, 0.0f, clamp01(s.clamp)) * DEG;
  p.line(hingeX, hingeY, hingeX + cl * cosf(ca), hingeY + cl * sinf(ca), 5, s.clampColor);
  p.disc(hingeX, hingeY, 3.5f, s.clampColor == ACCENT ? ACCENT : TEXT_FAINT);

  if (s.locked) widgets::iconBadge(p, static_cast<int16_t>(hx + HEAD_W / 2), static_cast<int16_t>(cy - 33), 22, Icon::Check, RUN, RUN_BG);

  // Hints: where the head moves, where the syringe goes.
  if (s.headArrow != 0) {
    const float ay = cy - 28, ax = hx + HEAD_W / 2;
    arrow(p, ax - 9 * s.headArrow, ay, ax + 9 * s.headArrow, ay, ACCENT);
  }
  if (s.syringeArrow != 0) {
    const float ax = g.bxr + g.flangeW / 2, top = body.y + 18, bottom = body.y + 32;
    if (s.syringeArrow < 0) arrow(p, ax, top, ax, bottom, ACCENT);
    else arrow(p, ax, bottom, ax, top, ACCENT);
  }
}

// Headline: FONT_TITLE (bold 9 pt if too wide), centred, optionally with an icon badge before it.
void headline(Painter& p, const Rect& r, const char* text, Icon icon = Icon::None, uint16_t color = TEXT) {
  const int16_t badge = icon == Icon::None ? 0 : 24;
  const int16_t gap = badge ? 7 : 0;
  const int16_t room = static_cast<int16_t>(r.w - badge - gap);
  const GFXfont* f = p.textWidth(text, FONT_TITLE) <= room ? FONT_TITLE : FONT_LABEL;
  int16_t tw = p.textWidth(text, f);
  if (tw > room) tw = room;
  const int16_t x = static_cast<int16_t>(r.x + (r.w - badge - gap - tw) / 2);
  if (badge) widgets::iconBadge(p, static_cast<int16_t>(x + badge / 2), r.cy(), badge, icon, color, widgets::tintFor(color));
  p.text(Rect(x + badge + gap, r.y, tw, r.h), text, f, TEXT);
}

// Layout below the picture.
Rect headRect(const Rect& body) { return Rect(body.x + 4, body.y + 90, body.w - 8, 26); }
Rect barRect(const Rect& body) { return Rect(body.x + 70, body.y + 124, body.w - 140, 8); }
Rect subRect(const Rect& body, bool belowBar) {
  const int16_t y = static_cast<int16_t>(body.y + (belowBar ? 140 : 122));
  return Rect(body.x + 18, y, body.w - 36, body.bottom() - y - 2);
}

// Syringe content from the head position (the head touches the plunger), -1 = unknown.
float headFill(const Context& ctx, float backMm) {
  const SettingsData& s = ctx.settings.data();
  if (!s.emptyPosValid || s.capacityMl <= 0.0f) return -1.0f;
  const float mm = ctx.motor.positionMm() - backMm - (s.emptyPosMm + cfg::EMPTY_MARGIN_MM);
  return clamp01(syringe::mlFromMm(s, mm > 0.0f ? mm : 0.0f) / s.capacityMl);
}

// Nominal size as a number: "50" (whole millilitres without decimals).
const char* sizeNum(char* buf, size_t n, float capacityMl) {
  const bool whole = fabsf(capacityMl - roundf(capacityMl)) < 0.05f;
  return whole ? fmtNumber(buf, n, capacityMl, 0) : fmtVolumeNum(buf, n, capacityMl);
}

// Nominal size: "50 ml".
const char* sizeText(char* buf, size_t n, float capacityMl) {
  char v[16];
  snprintf(buf, n, "%s ml", sizeNum(v, sizeof(v), capacityMl));
  return buf;
}

Icon failIcon(LoadFail f) {
  switch (f) {
    case LoadFail::SensorError:
    case LoadFail::SensorRate: return Icon::Scale;
    case LoadFail::NoPower: return Icon::PlugOff;
    case LoadFail::DriveFault:
    case LoadFail::WrongDirection: return Icon::Motor;
    default: return Icon::Syringe;
  }
}

// What to do after a failed attempt (the reason comes from Pump::loadFailText()).
const char* failHint(LoadFail f) {
  switch (f) {
    case LoadFail::SyringeLeft: return "Bitte die Spritze wieder einsetzen und OK drücken.";
    case LoadFail::NoPower: return "Danach OK drücken.";
    case LoadFail::SensorError: return "Bitte Service informieren (E10).";
    case LoadFail::DriveFault: return "Mit OK erneut versuchen, sonst Service informieren (E24).";
    case LoadFail::WrongDirection: return "Bitte Service informieren (E22).";
    case LoadFail::SensorRate: return "Bitte Service informieren (E11).";
    default: return "Mit OK erneut versuchen.";
  }
}

}  // namespace

// --- State ---------------------------------------------------------------------------------------

bool SyringeScreen::active() const {
  const Pump& pump = ctx_.pump;
  switch (pump.state()) {
    case PumpState::Loading: return true;
    case PumpState::Ready: return pump.loadStep() == LoadStep::Done;
    case PumpState::Unloading: return pump.unloadStep() != UnloadStep::Homing;
    default: return false;
  }
}

const char* SyringeScreen::title() const {
  return ctx_.pump.state() == PumpState::Unloading ? "Entnehmen" : "Einlegen";
}

uint8_t SyringeScreen::stepKey() const {
  const Pump& pump = ctx_.pump;
  if (pump.state() == PumpState::Unloading) return static_cast<uint8_t>(0x80 | static_cast<uint8_t>(pump.unloadStep()));
  uint8_t k = static_cast<uint8_t>(static_cast<uint8_t>(pump.loadStep()) << 3);
  if (pump.loadStep() == LoadStep::Approaching) k = static_cast<uint8_t>(k | static_cast<uint8_t>(pump.approachPhase()));
  return k;
}

uint32_t SyringeScreen::stepMs() const { return millis() - keyMs_; }

void SyringeScreen::track() {
  const Pump& pump = ctx_.pump;
  const uint8_t k = stepKey();
  const bool searching = pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Approaching;
  // A search continued after a stop keeps its progress (the head did not go back).
  const uint8_t was = static_cast<uint8_t>(key_ >> 3);
  const bool wasSearching = key_ != 0xFF && (key_ & 0x80) == 0 &&
                            (was == static_cast<uint8_t>(LoadStep::Approaching) ||
                             was == static_cast<uint8_t>(LoadStep::Stopped));
  if (k != key_) {
    // Before a search (new loading, retry after a failure): nothing found yet.
    const LoadStep st = pump.loadStep();
    if (pump.state() == PumpState::Loading &&
        (st == LoadStep::Retracting || st == LoadStep::WaitFlange || st == LoadStep::Detected)) {
      progress_ = 0.0f;
    }
    if (searching && (!wasSearching || progress_ <= 0.0f)) {  // a fresh search (also after a hold)
      progress_ = 0.0f;
      searchStartMm_ = ctx_.motor.positionMm();
    }
    if (searching && pump.approachPhase() == PlungerApproach::Phase::Slow) slowStartMm_ = ctx_.motor.positionMm();
    key_ = k;
    keyMs_ = millis();
  }
  // Search progress: grows with the travel, never goes back.
  if (searching) {
    float f = 0.05f;
    const float pos = ctx_.motor.positionMm();
    switch (pump.approachPhase()) {
      case PlungerApproach::Phase::Fast:
        f = 0.05f + 0.65f * (1.0f - expf(-fmaxf(0.0f, searchStartMm_ - pos) / 35.0f));
        break;
      case PlungerApproach::Phase::BackOff:
      case PlungerApproach::Phase::Settle: f = 0.75f; break;
      case PlungerApproach::Phase::Slow:
        f = 0.78f + 0.15f * clamp01((slowStartMm_ - pos) / (cfg::CLAMP_BACKOFF_MM * 1.5f));
        break;
      case PlungerApproach::Phase::Done: f = GRIP_PROGRESS; break;
      default: break;
    }
    if (f > progress_) progress_ = f;
  } else if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Gripping) {
    progress_ = fmaxf(progress_, GRIP_PROGRESS);
  }
  // Fill while unloading: taken when the grippers open (the head still touches the plunger).
  if (pump.state() == PumpState::Unloading) {
    if (pump.unloadStep() == UnloadStep::Releasing) unloadFill_ = headFill(ctx_, 0.0f);
    else if (unloadFill_ < 0.0f) unloadFill_ = headFill(ctx_, cfg::UNLOAD_RETRACT_MM);
  } else {
    unloadFill_ = -1.0f;
  }
}

void SyringeScreen::onEnter() {
  key_ = 0xFF;
  if (ctx_.pump.state() != PumpState::Unloading) unloadFill_ = -1.0f;
  track();
}

void SyringeScreen::update() {
  if (!active()) {
    if (manager() && manager()->current() == this) manager()->pop();
    return;
  }
  track();
}

uint16_t SyringeScreen::refreshMs() const {
  const Pump& pump = ctx_.pump;
  if (pump.state() == PumpState::Ready) return 500;  // Done: still picture
  if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Failed) return 500;
  return 100;  // animated picture or progress
}

void SyringeScreen::statusOverride(StatusInfo& s) const {
  if (s.alarm != StatusAlarm::None) return;
  const Pump& pump = ctx_.pump;
  if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Failed) s.mode = StatusMode::Warning;
}

// --- Keys ----------------------------------------------------------------------------------------

void SyringeScreen::finishLoading() {
  ctx_.pump.finishLoad();
  ScreenManager& ui = ctx_.ui;
  ui.pop();
  if (program_) ui.push(program_);  // the wizard goes on with the program
}

bool SyringeScreen::onKey(const KeyEvent& e) {
  Pump& pump = ctx_.pump;
  const bool press = e.action == KeyAction::Press;
  const bool unloading = pump.state() == PumpState::Unloading;
  if (e.key == Key::Left) {
    if (!press) return e.action != KeyAction::Long;  // hold Left: back to the main screen
    if (unloading) return true;
    if (pump.state() == PumpState::Ready && pump.loadStep() == LoadStep::Done) {
      pump.finishLoad();
      ctx_.ui.pop();
      return true;
    }
    pump.cancelLoad();
    invalidate();
    return true;
  }
  if (e.key == Key::Ok) {
    if (!press || unloading) return true;
    if (pump.state() == PumpState::Ready && pump.loadStep() == LoadStep::Done) {
      finishLoading();
      return true;
    }
    if (pump.state() != PumpState::Loading) return true;
    if (pump.loadStep() == LoadStep::Stopped) {
      if (!pump.continueLoad() && pump.loadStep() != LoadStep::Failed)
        ctx_.ui.toast("Keine Spritze erkannt.", WARN);
    } else if (pump.loadStep() == LoadStep::Failed) {
      pump.retryLoad();
    }
    invalidate();
    return true;
  }
  return e.key == Key::Up || e.key == Key::Down || e.key == Key::Right;
}

uint8_t SyringeScreen::softkeys(Softkey* out, uint8_t max) const {
  const Pump& pump = ctx_.pump;
  if (pump.state() == PumpState::Unloading) return 0;
  if (pump.state() == PumpState::Ready) return setSoftkeys(out, max, {{Key::Ok, "Weiter", true}});
  switch (pump.loadStep()) {
    case LoadStep::Retracting:
    case LoadStep::WaitFlange:
    case LoadStep::Detected: return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}});
    case LoadStep::Stopped:
      return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, "Weiter", true}});
    case LoadStep::Approaching: return setSoftkeys(out, max, {{Key::StartStop, "Stopp", false, Key::Left}});
    case LoadStep::Failed: return setSoftkeys(out, max, {{Key::Left, "Abbrechen"}, {Key::Ok, "Erneut", true}});
    default: return 0;
  }
}

const char* SyringeScreen::footerHint() const {
  const Pump& pump = ctx_.pump;
  if (pump.state() == PumpState::Unloading) {
    return pump.unloadStep() == UnloadStep::WaitRemoval ? "Wartet auf Entnahme …" : "Bitte warten …";
  }
  if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Gripping) return "Bitte warten …";
  return nullptr;
}

// --- Drawing -------------------------------------------------------------------------------------

void SyringeScreen::draw(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  if (pump.state() == PumpState::Unloading) drawUnload(p, body);
  else if (pump.state() == PumpState::Loading && pump.loadStep() == LoadStep::Failed) drawFailed(p, body);
  else drawLoad(p, body);
}

void SyringeScreen::drawLoad(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const LoadStep step = pump.state() == PumpState::Ready ? LoadStep::Done : pump.loadStep();
  const uint32_t t = stepMs();
  Scene s;
  switch (step) {
    case LoadStep::Retracting: {
      // No syringe yet: the head runs to its start position, the arms are open.
      // (The position is not known while homing: the picture loops.)
      s.syringe = false;
      s.head = 0.45f * (1.0f - easeInOut(static_cast<float>(t % 1600) / 1600.0f));
      s.headArrow = 1;
      drawScene(p, body, s);
      headline(p, headRect(body), "Wird vorbereitet …");
      widgets::busyBar(p, barRect(body), widgets::animPhase(1400));
      p.textBox(subRect(body, true), "Die Greifarme öffnen sich und der Antrieb fährt zurück.", FONT_BODY, TEXT_DIM,
                Align::Center);
      break;
    }
    case LoadStep::WaitFlange: {
      // Loop: the spring clamp swings up, the syringe drops into the holder, the clamp springs back
      // onto the barrel, rest, start again.
      const float ph = static_cast<float>(t % 2400) / 2400.0f;
      s.clamp = ph < 0.6f ? 1.0f - easeInOut(clamp01(ph / 0.12f)) : easeInOut(clamp01((ph - 0.6f) / 0.1f));
      s.clampColor = TEXT_DIM;
      s.lift = 9.0f * (1.0f - easeInOut(clamp01((ph - 0.12f) / 0.43f)));
      s.slotHi = true;
      s.syringeArrow = -1;
      drawScene(p, body, s);
      headline(p, headRect(body), "Spritze einlegen");
      // The syringe type the pump is set up for (Service > Spritze), e.g. "Nur 50-ml-Spritzen."
      char sub[96], size[16];
      snprintf(sub, sizeof(sub), "Nur %s-ml-Spritzen. Der Rand kommt in den Schlitz.",
               sizeNum(size, sizeof(size), pump.capacityMl()));
      p.textBox(subRect(body, false), sub, FONT_BODY, TEXT_DIM, Align::Center);
      break;
    }
    case LoadStep::Detected: {
      // The clamp holds the syringe by itself: nothing to do but let go, the search starts soon.
      s.clampColor = TEXT_DIM;
      drawScene(p, body, s);
      headline(p, headRect(body), "Spritze erkannt", Icon::Check, RUN);
      p.textBox(subRect(body, false), "Bitte loslassen. Gleich wird der Kolben gesucht.", FONT_BODY, TEXT_DIM,
                Align::Center);
      break;
    }
    case LoadStep::Stopped: {
      // The search was stopped: the head stands where it stopped.
      s.clampColor = TEXT_DIM;
      s.head = clamp01(progress_ / GRIP_PROGRESS);
      drawScene(p, body, s);
      headline(p, headRect(body), "Suche angehalten", Icon::Pause, WARN);
      if (progress_ > 0.0f) widgets::progressBar(p, barRect(body), progress_, TEXT_DIM);
      p.textBox(subRect(body, true), "Zum Fortfahren OK drücken.", FONT_BODY, TEXT_DIM, Align::Center);
      break;
    }
    case LoadStep::Approaching:
    case LoadStep::Gripping: {
      const bool gripping = step == LoadStep::Gripping;
      s.clampColor = TEXT_DIM;
      s.head = clamp01(progress_ / GRIP_PROGRESS);
      s.headArrow = !gripping && ctx_.motor.moving() && s.head < 0.97f ? -1 : 0;
      if (gripping) {
        s.grip = easeInOut(clamp01(static_cast<float>(t) / cfg::SERVO_MOVE_MS));
        s.gripColor = ACCENT;
      }
      drawScene(p, body, s);
      const bool gentle = !gripping && pump.approachPhase() >= PlungerApproach::Phase::BackOff;
      headline(p, headRect(body), gripping ? "Kolben wird gegriffen" : "Kolben wird gesucht");
      widgets::progressBar(p, barRect(body), gripping ? blend(GRIP_PROGRESS, 1.0f, s.grip) : progress_, INFO);
      const char* sub = gripping ? "Die Greifarme schließen sich."
                        : gentle ? "Der Kolben wird sanft berührt."
                                 : (pump.approachPhase() == PlungerApproach::Phase::Fast ? "Der Antrieb fährt zum Kolben."
                                                                                         : "Bitte warten.");
      p.textBox(subRect(body, true), sub, FONT_BODY, TEXT_DIM, Align::Center);
      break;
    }
    case LoadStep::Done: {
      s.fill = pump.fillFraction();
      s.clampColor = TEXT_DIM;
      s.head = 1.0f;
      s.grip = 1.0f;
      s.gripColor = RUN;
      s.locked = true;
      drawScene(p, body, s);
      headline(p, headRect(body), "Spritze eingespannt");
      const Rect card(body.x + 20, body.y + 122, body.w - 40, 52);
      widgets::card(p, card);
      const Rect rows = card.inset(12, 4);
      char b1[24], b2[24];
      infusion_view::detailLine(p, rows.row(0, 2), "Spritzengröße", sizeText(b1, sizeof(b1), pump.capacityMl()));
      if (pump.contentKnown()) infusion_view::detailLine(p, rows.row(1, 2), "Inhalt", fmtVolume(b2, sizeof(b2), pump.contentMl()));
      else p.text(rows.row(1, 2), infusion_view::VOLUME_UNKNOWN, FONT_BODY, TEXT_DIM);
      break;
    }
    case LoadStep::Failed: break;  // drawFailed()
  }
  infusion_view::wizardDots(p, body, infusion_view::WizardStep::Syringe);
}

void SyringeScreen::drawUnload(Painter& p, const Rect& body) {
  const UnloadStep step = ctx_.pump.unloadStep();
  const uint32_t t = stepMs();
  Scene s;
  s.fill = unloadFill_ >= 0.0f ? unloadFill_ : 0.5f;
  s.clamp = 1.0f;
  s.clampColor = TEXT_DIM;
  s.head = 1.0f;
  const float retractMs = cfg::UNLOAD_RETRACT_MM / cfg::UNLOAD_SPEED_MM_S * 1000.0f;
  const float backHead = 0.72f;  // head position in the picture after moving back
  uint8_t dot = 0;
  switch (step) {
    case UnloadStep::Releasing: {
      s.grip = 1.0f - easeInOut(clamp01(static_cast<float>(t) / cfg::SERVO_MOVE_MS));
      s.gripColor = ACCENT;
      drawScene(p, body, s);
      headline(p, headRect(body), "Spritze wird freigegeben");
      widgets::progressBar(p, barRect(body), 0.35f * clamp01(static_cast<float>(t) / cfg::SERVO_MOVE_MS), INFO);
      // The arms need the drive supply: without it they stay closed and the pump waits.
      if (ctx_.power.driveSupply()) {
        p.textBox(subRect(body, true), "Die Greifarme öffnen sich. Bitte warten.", FONT_BODY, TEXT_DIM, Align::Center);
      } else {
        p.textBox(subRect(body, true), "Bitte das Netzteil anschließen.", FONT_BODY, WARN, Align::Center);
      }
      break;
    }
    case UnloadStep::Retracting: {
      dot = 1;
      const float f = clamp01(static_cast<float>(t) / retractMs);
      s.head = blend(1.0f, backHead, f);
      s.headArrow = 1;
      drawScene(p, body, s);
      headline(p, headRect(body), "Antrieb fährt zurück");
      widgets::progressBar(p, barRect(body), blend(0.35f, 1.0f, f), INFO);
      p.textBox(subRect(body, true), "Gleich kann die Spritze entnommen werden.", FONT_BODY, TEXT_DIM, Align::Center);
      break;
    }
    case UnloadStep::WaitRemoval:
    case UnloadStep::Homing: {
      // Loop: the clamp opens, the syringe comes out, pause.
      dot = 2;
      const float ph = static_cast<float>(t % 2400) / 2400.0f;
      s.head = backHead;
      s.clamp = 1.0f - easeInOut(clamp01((ph - 0.05f) / 0.3f));
      s.clampColor = ACCENT;
      s.lift = 9.0f * easeInOut(clamp01((ph - 0.4f) / 0.35f));
      s.syringeArrow = 1;
      drawScene(p, body, s);
      headline(p, headRect(body), "Spritze entnehmen");
      p.textBox(subRect(body, false),
                ctx_.pump.offAfterUnload() ? "Nach dem Herausnehmen schaltet die Pumpe aus."
                                           : "Klemme anheben und die Spritze herausnehmen.",
                FONT_BODY, TEXT_DIM, Align::Center);
      break;
    }
  }
  widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 10), UNLOAD_DOTS, dot);
}

void SyringeScreen::drawFailed(Painter& p, const Rect& body) {
  const Pump& pump = ctx_.pump;
  const Rect c = widgets::titledCard(p, Rect(body.x + MARGIN, body.y + 8, body.w - 2 * MARGIN, body.h - 16),
                                     failIcon(pump.loadFail()), "Fehler beim Einlegen", ALARM);
  const int16_t h = p.textBox(c, pump.loadFailText(), FONT_BODY, TEXT);
  p.textBox(Rect(c.x, c.y + h + 8, c.w, c.h - h - 8), failHint(pump.loadFail()), FONT_BODY, TEXT_DIM);
}
