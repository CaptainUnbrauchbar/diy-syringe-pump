#pragma once
#include "../ui/Screen.h"

struct Context;

// Hold Right to give a bolus (Running or Paused). Hold-to-run (DESIGN 6.4): starts only on a
// Press on this screen, stops on Release, when the key reads up in update() and in onExit().
// When a running infusion stops while the screen is open (S/S, an alarm) or the infusion ends, it
// returns to the main screen, which shows the paused state.
class BolusScreen : public Screen {
public:
  explicit BolusScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Bolus"; }
  void onEnter() override;
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 200; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  void stop();

  Context& ctx_;
  bool given_ = false;    // a bolus was started on this visit (else the amount shows 0)
  bool running_ = false;  // the infusion was running when last seen
};

// Bolus mode "Menge und Zeit" (2026-11-28): the summary after the amount and the time editors (the App
// opens them, App::openBolus). OK starts the bolus and returns to the main screen, which shows it
// running; Left goes back without a bolus. It closes itself when a bolus is no longer possible.
class BolusCheckScreen : public Screen {
public:
  using OnStart = void (*)(float ml);
  explicit BolusCheckScreen(Context& ctx) : ctx_(ctx) {}

  void setOnStart(OnStart fn) { onStart_ = fn; }
  void open(float ml, uint32_t seconds);  // pushes itself
  bool visible() const { return visible_; }
  const char* title() const override { return "Bolus prüfen"; }
  void onEnter() override { visible_ = true; }
  void onExit() override { visible_ = false; }
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

  float rateMlH() const { return seconds_ ? ml_ * 3600.0f / seconds_ : 0.0f; }

private:
  Context& ctx_;
  OnStart onStart_ = nullptr;
  float ml_ = 0.0f;
  uint32_t seconds_ = 0;
  volatile bool visible_ = false;
};
