#include "ScreenManager.h"
#include <Arduino.h>
#include <string.h>

// --- Screen ----------------------------------------------------------------------------------

void Screen::invalidate() {
  if (manager_) manager_->invalidate();
}

uint8_t Screen::setSoftkeys(Softkey* out, uint8_t max, std::initializer_list<Softkey> list) {
  uint8_t n = 0;
  for (const Softkey& k : list) {
    if (n >= max) break;
    out[n++] = k;
  }
  return n;
}

// --- Stack -----------------------------------------------------------------------------------

void ScreenManager::begin(Display& display) { display_ = &display; }

void ScreenManager::enter(Screen* s, bool fresh) {
  gen_++;
  dirty_ = true;
  if (!s) return;
  s->manager_ = this;
  s->fresh_ = fresh;
  s->onEnter();
}

bool ScreenManager::contains(const Screen* s) const {
  for (uint8_t i = 0; i < depth_; i++)
    if (stack_[i] == s) return true;
  return false;
}

Screen* ScreenManager::below(const Screen* s) const {
  for (uint8_t i = 1; i < depth_; i++)
    if (stack_[i] == s) return stack_[i - 1];
  return nullptr;
}

void ScreenManager::setRoot(Screen* s) {
  if (current()) current()->onExit();
  depth_ = 0;
  if (!s) {
    enter(nullptr, true);
    return;
  }
  stack_[depth_++] = s;
  enter(s, true);
}

void ScreenManager::push(Screen* s) {
  if (!s || depth_ >= MAX_DEPTH || contains(s)) return;
  if (current()) current()->onExit();
  stack_[depth_++] = s;
  enter(s, true);
}

void ScreenManager::pop() {
  if (depth_ <= 1) return;
  stack_[--depth_]->onExit();
  enter(current(), false);
}

void ScreenManager::popToRoot() {
  if (depth_ <= 1) return;
  current()->onExit();
  depth_ = 1;
  enter(current(), false);
}

void ScreenManager::popTo(Screen* s) {
  if (!contains(s) || current() == s) return;
  current()->onExit();
  while (current() != s) depth_--;
  enter(s, false);
}

void ScreenManager::replace(Screen* s) {
  if (!s) return;
  if (depth_ == 0) {
    setRoot(s);
    return;
  }
  if (current() == s) return;
  if (contains(s)) {  // already further down: go back to it instead of duplicating it
    popTo(s);
    return;
  }
  current()->onExit();
  stack_[depth_ - 1] = s;
  enter(s, true);
}

// --- Keys ------------------------------------------------------------------------------------

bool ScreenManager::handleKey(const KeyEvent& e) {
  const uint8_t k = static_cast<uint8_t>(e.key);
  if (k >= KEY_COUNT) return false;
  // Follow-up events of a press that happened on another screen are not delivered.
  bool fresh = true;
  if (e.action == KeyAction::Press) pressGen_[k] = gen_;
  else fresh = pressGen_[k] == gen_;

  Screen* s = current();
  if (s && fresh && s->onKey(e)) return true;

  if (e.key == Key::Left) {
    if (e.action == KeyAction::Press && depth_ > 1) {
      pop();
      return true;
    }
    if (e.action == KeyAction::Long && depth_ > 1) {
      popToRoot();
      return true;
    }
  }
  return !fresh;
}

// --- Frame -----------------------------------------------------------------------------------

void ScreenManager::collectStatus(StatusInfo& st) const {
  st = StatusInfo();
  if (provider_) provider_(st);
  const Screen* s = current();
  if (s) s->statusOverride(st);
  const uint32_t now = millis();
  st.phase = 0;
  if (st.mode == StatusMode::Running) st.phase = static_cast<uint8_t>((now / theme::RUN_ANIM_MS) & 0xFF);
  else if (st.mode == StatusMode::Busy) st.phase = static_cast<uint8_t>((now / theme::BUSY_ANIM_MS) & 0xFF);
  st.flashOn = st.alarm != StatusAlarm::High || ((now / theme::ALARM_FLASH_MS) & 1) == 0;
}

bool ScreenManager::sameState(const StatusInfo& a, const StatusInfo& b) {
  return a.mode == b.mode && a.alarm == b.alarm && a.power.badge == b.power.badge &&
         a.power.percent == b.power.percent && a.power.tone == b.power.tone && a.muted == b.muted &&
         a.audioPaused == b.audioPaused && a.nightMode == b.nightMode;
}

bool ScreenManager::sameAnim(const StatusInfo& a, const StatusInfo& b) {
  return a.phase == b.phase && a.flashOn == b.flashOn;
}

const char* ScreenManager::shownTitle(const StatusInfo& st) const {
  if (st.title) return st.title;
  const Screen* s = current();
  const char* t = s ? s->title() : nullptr;
  return t ? t : "";
}

void ScreenManager::toast(const char* msg, uint16_t color, uint16_t ms, Icon icon) {
  if (!msg) msg = "";
  const size_t len = utf8::clip(msg, min<size_t>(strlen(msg), sizeof(toast_) - 1));
  memcpy(toast_, msg, len);
  toast_[len] = '\0';
  toastColor_ = color;
  toastIcon_ = icon;
  toastOn_ = true;
  toastUntil_ = ms ? millis() + ms : 0;
  dirty_ = true;
}

void ScreenManager::clearToast() {
  if (!toastOn_) return;
  toastOn_ = false;
  dirty_ = true;
}

void ScreenManager::update() {
  Screen* s = current();
  if (s) s->update();
  s = current();  // update() may have changed the stack
  const uint32_t now = millis();
  if (toastOn_ && toastUntil_ && static_cast<int32_t>(now - toastUntil_) >= 0) {
    toastOn_ = false;
    dirty_ = true;
  }
  // A status or title change redraws everything, an animation step only the status bar.
  StatusInfo st;
  collectStatus(st);
  if (!sameState(st, status_) || strncmp(shownTitle(st), drawnTitle_, sizeof(drawnTitle_) - 1) != 0) dirty_ = true;

  // The refresh counts from the last full frame: the status bar animation (every RUN_ANIM_MS) must not
  // push it back, or a running infusion would never show its new values.
  const uint16_t refresh = s ? s->refreshMs() : 0;
  const uint32_t since = now - lastDraw_;
  const uint32_t sinceFull = now - lastFull_;
  const bool due = dirty_ || (refresh && sinceFull >= refresh) || sinceFull >= theme::STATUS_REFRESH_MS;
  if (since < theme::MIN_FRAME_MS) return;
  if (due) render();
  else if (!sameAnim(st, status_) && !(s && s->fullScreen())) renderStatus(st);
}

void ScreenManager::renderStatus(const StatusInfo& st) {
  lastDraw_ = millis();
  if (!display_ || !display_->hasCanvas()) return;
  // The canvas still holds the last frame; only the bar changes (nothing else draws over it).
  statusFrames_++;
  status_ = st;
  Painter p(display_->canvas());
  widgets::statusBar(p, status_, shownTitle(status_));
  display_->pushTop(theme::STATUS_H);
}

void ScreenManager::redraw() { render(); }

void ScreenManager::render() {
  dirty_ = false;
  lastDraw_ = millis();
  lastFull_ = lastDraw_;
  if (!display_ || !display_->hasCanvas()) return;
  frames_++;
  Screen* s = current();
  collectStatus(status_);
  const char* title = shownTitle(status_);
  strncpy(drawnTitle_, title, sizeof(drawnTitle_) - 1);
  drawnTitle_[sizeof(drawnTitle_) - 1] = '\0';

  Painter p(display_->canvas());
  p.fill(widgets::FULL_RECT, theme::BG);
  if (s && s->fullScreen()) {
    s->draw(p, widgets::FULL_RECT);
    if (s->powerCorner()) widgets::powerCorner(p, status_.power);
  } else {
    if (p.textWidth(title, theme::FONT_BODY) > widgets::statusTitleRoom(p, status_.mode)) {
      titleCuts_++;
      strncpy(cutTitle_, title, sizeof(cutTitle_) - 1);
    }
    // Body first, then the bars on top: a body that draws too far cannot cover them.
    if (s) s->draw(p, widgets::BODY_RECT);
    widgets::statusBar(p, status_, title);
    Softkey keys[MAX_SOFTKEYS];
    const uint8_t n = s ? s->softkeys(keys, MAX_SOFTKEYS) : 0;
    widgets::softkeyBar(p, keys, n, s ? s->footerHint() : nullptr);
  }
  if (toastOn_) widgets::toast(p, toast_, toastColor_, toastIcon_, s && !s->fullScreen() && s->toastOnTop());
  display_->push();
}
