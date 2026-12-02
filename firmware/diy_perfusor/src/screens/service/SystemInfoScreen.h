#pragma once
#include "../../ui/Screen.h"

struct Context;

namespace service {

// System info (DESIGN 3.2): firmware version, build date, uptime, main loop rate, CPU clock, free
// heap, chip temperature, where the settings came from.
class SystemInfoScreen : public Screen {
public:
  explicit SystemInfoScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Systeminfo"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  Context& ctx_;
};

}  // namespace service
