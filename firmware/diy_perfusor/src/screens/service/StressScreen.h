#pragma once
#include "../../app/Context.h"
#include "../../app/StressTest.h"
#include "../../ui/Screen.h"

namespace service {

// Tests > "Belastungstest" and Energie > "Akku entladen" (2026-11-28, app/StressTest): OK = start/stop,
// Up/Down = quiet/loud (also while it runs), Left = back (stops). Shows the state, run time and cycles,
// battery voltage and current, what was taken from the battery, the driver temperature flags, the step
// loss at the right switch and the arm cycles. Stops in onExit().
class StressScreen : public Screen {
public:
  explicit StressScreen(Context& ctx) : ctx_(ctx), test_(ctx.devices, ctx.pump, ctx.settings) {}

  const char* title() const override { return "Belastung"; }
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 500; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

  static const char* failText(StressTest::Fail f);
  const StressTest& test() const { return test_; }

private:
  void toggle();

  Context& ctx_;
  StressTest test_;
};

}  // namespace service
