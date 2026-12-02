#pragma once
#include "../../ui/Screen.h"

struct Context;

namespace service {

// Live force sensor (DESIGN 3.2): force (or counts above the zero when not calibrated) with a
// centre bar, raw value, zero offset, scale and sample rate. OK = tare (only in RAM, not saved),
// Right opens the calibration (forceCal).
class ForceLiveScreen : public Screen {
public:
  ForceLiveScreen(Context& ctx, Screen* forceCal) : ctx_(ctx), forceCal_(forceCal) {}

  const char* title() const override { return "Kraftsensor"; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 100; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  Context& ctx_;
  Screen* forceCal_;
  bool taring_ = false;
};

}  // namespace service
