#pragma once
#include "../../ui/Screen.h"

struct Context;

namespace service {

// Motor test (DESIGN 3.2): hold Left/Right = jog (only after a Press on this screen), Up/Down =
// jog speed 0,05 mm/s up to the cap, OK = driver on/off, SYR = home (or stop), hold OK = back. Shows the
// position, the speed, the limit switches, the force and the last stop reason. The grippers are
// opened first; with a gripped syringe the screen refuses to move (it would pull the plunger).
// Stops the motor in onExit().
class MotorTestScreen : public Screen {
public:
  explicit MotorTestScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Motortest"; }
  void onEnter() override;
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 100; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  static constexpr uint8_t SPEED_COUNT = 13;
  static const float SPEEDS[SPEED_COUNT];  // mm/s

  bool refused() const;      // a syringe is gripped
  bool armsReady() const;    // grippers open and settled
  void openArms();
  void jog();
  void stopJog();

  Context& ctx_;
  uint8_t speedIdx_ = 4;     // 1 mm/s
  uint32_t modePollMs_ = 0;  // DRV_STATUS while moving: the driver mode
  bool modeKnown_ = false;
  bool modeStealth_ = true;
  int8_t jogDir_ = 0;        // key held on this screen: -1 Left, +1 Right, 0 none
  bool okLong_ = false;      // OK went long: no toggle on release
  uint32_t armsMs_ = 0;      // grippers commanded open at
};

}  // namespace service
