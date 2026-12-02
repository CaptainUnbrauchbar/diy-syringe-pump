#pragma once
#include "../ui/Screen.h"

struct Context;

// Dashboard and root screen, content by pump state (DESIGN 3.3). OK = menu (or clears the
// "infusion complete" card; with an empty syringe: switch off, see setOffAction()), Right = bolus while infusing (also paused, unless the pump cannot
// continue), the program screen when Ready, retry in a fault. SYR and S/S are the App's global keys.
class MainScreen : public Screen {
public:
  MainScreen(Context& ctx, Screen* menu, Screen* bolus, Screen* program)
      : ctx_(ctx), menu_(menu), bolus_(bolus), program_(program) {}

  // OK on the empty-syringe screen (decided by the user 2026-10-31: "OK Aus" instead of "OK Menü"): the App asks, then unloads and switches off. Without an action OK opens the menu.
  void setOffAction(void (*action)()) { offAction_ = action; }
  // Right while infusing (2026-11-28): the App picks the bolus mode (hold screen, or amount and time) and
  // stops a running timed bolus. Without an action Right opens the bolus screen.
  void setBolusAction(void (*action)()) { bolusAction_ = action; }

  const char* title() const override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override;
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  // Hints (S/S refusals, "Infusion beendet.") go to the top, away from the program card and the
  // instructions; while infusing the top banner matters more, they stay at the bottom.
  bool toastOnTop() const override;

private:
  bool busy() const;       // preparing: busy bar animation
  bool nearEnd() const;    // running inside the pre-alarm time
  bool batteryShort() const;  // running on the battery, and it will not last until the end
  bool syringeEmpty() const;
  bool pausedBlocked() const;  // paused, and Continue would be refused (no power, syringe out, ...)
  bool bolusOffered() const;   // Right opens the bolus screen (the softkey is shown)
  bool programOffered() const; // Ready: Right opens the program screen
  void drawBusy(Painter& p, const Rect& body, const char* text);
  void drawFault(Painter& p, const Rect& body);
  void drawNoSyringe(Painter& p, const Rect& body);
  void drawMessage(Painter& p, const Rect& body, Icon icon, uint16_t color, const char* head, const char* text);
  void drawReady(Painter& p, const Rect& body);
  void drawComplete(Painter& p, const Rect& body);
  void drawInfusing(Painter& p, const Rect& body);

  Context& ctx_;
  Screen* menu_;
  Screen* bolus_;
  Screen* program_;
  void (*offAction_)() = nullptr;
  void (*bolusAction_)() = nullptr;
};
