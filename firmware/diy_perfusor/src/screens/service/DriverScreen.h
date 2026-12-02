#pragma once
#include "../../ui/Screen.h"

struct Context;

namespace service {

// TMC2209 status (DESIGN 3.2): UART connection and version, ready for dosing, current, mode,
// microsteps, temperature and coil flags (DRV_STATUS), StallGuard and the actual current scale.
// Polled twice a second while on top. OK = connect again (only while the motor stands still).
class DriverScreen : public Screen {
public:
  explicit DriverScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Treiberstatus"; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 500; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  void poll();

  Context& ctx_;
  uint32_t lastPoll_ = 0;
  uint8_t version_ = 0;
  uint32_t status_ = 0;
  uint16_t sg_ = 0;
};

}  // namespace service
