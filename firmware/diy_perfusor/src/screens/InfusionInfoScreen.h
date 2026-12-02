#pragma once
#include "../ui/Screen.h"

struct Context;

// Details of the running infusion: delivered, of which bolus, running time, time left, rate,
// volume limit, syringe content, pressure (DESIGN 3.2).
class InfusionInfoScreen : public Screen {
public:
  explicit InfusionInfoScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Infusion"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  Context& ctx_;
};
