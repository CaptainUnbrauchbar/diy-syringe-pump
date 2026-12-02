#pragma once
#include <functional>
#include "Display.h"
#include "Screen.h"
#include "Theme.h"
#include "Widgets.h"

// Screen stack plus frame composition: status bar, body, softkey bar, toast overlay. The whole
// frame is drawn into the canvas of ui/Display and pushed in one go. When only the status bar
// animation moves (chevrons, busy dots, alarm flash), only the status bar is redrawn and pushed.
// A redraw happens when the screen calls invalidate(), its refreshMs() is due, the status or the
// shown title text changes, or STATUS_REFRESH_MS has passed.
class ScreenManager {
public:
  // Fills the status bar data every loop (pump state, alarm, power, sound). The manager sets the
  // animation fields (phase, flashOn) itself.
  using StatusProvider = std::function<void(StatusInfo&)>;
  static constexpr uint8_t MAX_DEPTH = 10;
  static constexpr uint8_t MAX_SOFTKEYS = 4;

  void begin(Display& display);
  void setStatusProvider(StatusProvider f) { provider_ = f; }

  // --- Stack ---
  void setRoot(Screen* s);       // clears the stack
  void push(Screen* s);          // ignored when s is already on the stack or the stack is full
  void pop();                    // never removes the root
  void popToRoot();
  void popTo(Screen* s);         // pop until s is on top; nothing if s is not on the stack
  void replace(Screen* s);       // swap the top screen (also the root)
  Screen* current() const { return depth_ ? stack_[depth_ - 1] : nullptr; }
  Screen* root() const { return depth_ ? stack_[0] : nullptr; }
  Screen* below(const Screen* s) const;  // the screen under s, nullptr if none
  uint8_t depth() const { return depth_; }
  bool contains(const Screen* s) const;

  // --- Loop ---
  // The top screen gets the event first; unused events get the default navigation (Left press =
  // pop if not at the root, Left long = popToRoot). Returns true if the event was used (also when
  // it was swallowed as a leftover of a key pressed on another screen); false = the App applies
  // its global defaults (SYR, S/S).
  bool handleKey(const KeyEvent& e);
  void update();                 // every loop: screen update, status check, redraw when due
  void invalidate() { dirty_ = true; }
  void redraw();                 // render now, ignoring the frame cap

  // --- Overlay ---
  // ms = 0: stays until clearToast() or the next toast.
  void toast(const char* msg, uint16_t color = theme::INFO, uint16_t ms = theme::TOAST_MS, Icon icon = Icon::None);
  void clearToast();
  bool toastVisible() const { return toastOn_; }

  uint32_t frames() const { return frames_; }      // full frames rendered (boot diagnostics)
  uint32_t statusFrames() const { return statusFrames_; }  // status-bar-only updates
  const StatusInfo& status() const { return status_; }  // as last drawn
  // Title check (UI preview): frames whose title would be shortened with the widest badges on the
  // right (charging, muted), and the last such title.
  uint32_t titleCuts() const { return titleCuts_; }
  const char* cutTitle() const { return cutTitle_; }

private:
  void render();
  void renderStatus(const StatusInfo& st);
  void enter(Screen* s, bool fresh);
  void collectStatus(StatusInfo& st) const;
  const char* shownTitle(const StatusInfo& st) const;  // override or screen title, never null
  static bool sameState(const StatusInfo& a, const StatusInfo& b);  // all but the animation
  static bool sameAnim(const StatusInfo& a, const StatusInfo& b);

  Display* display_ = nullptr;
  StatusProvider provider_;
  Screen* stack_[MAX_DEPTH] = {};
  uint8_t depth_ = 0;
  uint32_t gen_ = 0;                    // changes with every stack change
  uint32_t pressGen_[KEY_COUNT] = {};   // gen_ at the last Press of each key
  bool dirty_ = true;
  uint32_t lastDraw_ = 0;   // any frame, also the status bar alone (frame rate cap)
  uint32_t lastFull_ = 0;   // the last full frame (refresh of the screen)
  uint32_t frames_ = 0;
  uint32_t statusFrames_ = 0;
  StatusInfo status_;
  char drawnTitle_[48] = {};  // copy: a screen may rewrite its title buffer
  uint32_t titleCuts_ = 0;
  char cutTitle_[48] = {};
  char toast_[72] = {};  // up to two lines
  uint16_t toastColor_ = 0;
  Icon toastIcon_ = Icon::None;
  uint32_t toastUntil_ = 0;
  bool toastOn_ = false;
};
