#pragma once
#include "../ui/Screen.h"

struct Context;

// Hold Right to prime the line (Ready only), OK = done. Hold-to-run like the bolus screen; the
// cap PRIME_MAX_ML holds per press. Opened from the menu only.
class PrimeScreen : public Screen {
public:
  explicit PrimeScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Leitung"; }
  void onEnter() override;
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 200; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  void stop();
  float pressMl() const;  // primed by the current (or last) press

  Context& ctx_;
  bool pressed_ = false;   // a press on this visit started the prime
  float pressStartMl_ = 0; // primedMl() when that press started
};
