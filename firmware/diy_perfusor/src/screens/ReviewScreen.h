#pragma once
#include "../ui/Screen.h"

struct Context;

// "Überprüfen" (DESIGN 1.3), the last page of the infusion wizard and the page before every new
// start: syringe and content, rate, volume, time, pressure level and the supply (how long the battery
// lasts). Left changes the values (the program screen), Start/Stopp starts (the App). It closes
// itself when the pump is no longer ready.
class ReviewScreen : public Screen {
public:
  ReviewScreen(Context& ctx, Screen* program) : ctx_(ctx), program_(program) {}

  const char* title() const override { return "Überprüfen"; }
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  Context& ctx_;
  Screen* program_;
};
