#pragma once
#include <initializer_list>
#include "Painter.h"
#include "Widgets.h"

class ScreenManager;

// Base class of every screen (DESIGN.md 5.2). A screen draws only its body (between status bar and
// softkey bar); the ScreenManager draws both bars. fullScreen() screens get the whole display.
//
// Keys: onKey() gets every event first and returns true if it used it. Unused events get the
// default navigation (Left press = back, Left long = back to the root), then the App's global
// defaults (SYR, S/S). A screen that uses Left press itself must also consume Left long/repeat,
// unless it wants "hold = home". Release/Long/Repeat of a key that was pressed while another
// screen was on top are not delivered (no accidental actions after a screen change).
class Screen {
public:
  virtual ~Screen() = default;

  virtual const char* title() const = 0;
  virtual void onEnter() {}                         // becomes visible (pushed or uncovered)
  virtual void onExit() {}                          // gets covered or removed
  virtual bool onKey(const KeyEvent&) { return false; }
  virtual void update() {}                          // every loop while on top
  virtual void draw(Painter& p, const Rect& body) = 0;
  virtual uint16_t refreshMs() const { return 0; }  // > 0: redraw at least this often (live values)
  virtual uint8_t softkeys(Softkey*, uint8_t) const { return 0; }
  // Calm centered status text shown inside the softkey bar when softkeys() returns 0 (P4).
  virtual const char* footerHint() const { return nullptr; }
  virtual bool fullScreen() const { return false; } // true: no bars, draw() gets the whole display
  // Full-screen screens: the power badge is drawn at the top right over draw() (false = none).
  virtual bool powerCorner() const { return true; }
  // Adjust the status bar after the App filled it (e.g. the service wrench, another title).
  virtual void statusOverride(StatusInfo&) const {}
  // True: toasts appear at the top of the body instead of above the softkey bar (screens whose
  // important text sits at the bottom, e.g. the wizards with a picture on top).
  virtual bool toastOnTop() const { return false; }

  void invalidate();  // redraw at the next frame

protected:
  ScreenManager* manager() const { return manager_; }
  // True inside onEnter() when the screen was pushed (or set as root), false when it was uncovered
  // by a pop. Menus use it to start at the top only when opened fresh.
  bool enteredFresh() const { return fresh_; }
  static uint8_t setSoftkeys(Softkey* out, uint8_t max, std::initializer_list<Softkey> list);

private:
  friend class ScreenManager;
  ScreenManager* manager_ = nullptr;
  bool fresh_ = true;
};
