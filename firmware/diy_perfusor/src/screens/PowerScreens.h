#pragma once
#include "../ui/Screen.h"
#include "../ui/Widgets.h"

struct Context;

// Charge display (pcb/Plan_Carrier_v2.md 4): switched off with the adapter plugged, or (JP_AUTOON)
// switched on by plugging it. Full screen: a big battery with its percentage, what the charger does and
// how long it will take; only the power key starts the pump. It stays cfg::CHARGE_SHOW_MS, then the pump
// switches off (the App, AppMode::ChargeOnly). No status bar, no power corner (decided by the user
// 2026-10-23).
class ChargeScreen : public Screen {
public:
  explicit ChargeScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Laden"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  bool fullScreen() const override { return true; }
  bool powerCorner() const override { return false; }  // the big battery says it all

private:
  Context& ctx_;
};

// "Akku" (main menu): charge level, what the charger does and how long the battery lasts, in words.
class BatteryScreen : public Screen {
public:
  explicit BatteryScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Akku"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  Context& ctx_;
};

// A full-screen notice without keys: switching off, switched off on USB, safe mode.
class NoticeScreen : public Screen {
public:
  NoticeScreen(Icon icon, uint16_t color, const char* title, const char* text, const char* hint = "")
      : icon_(icon), color_(color), title_(title), text_(text), hint_(hint) {}
  const char* title() const override { return title_; }
  void draw(Painter& p, const Rect& body) override;
  bool fullScreen() const override { return true; }

private:
  Icon icon_;
  uint16_t color_;
  const char* title_;
  const char* text_;
  const char* hint_;
};
