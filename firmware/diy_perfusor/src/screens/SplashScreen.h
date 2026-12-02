#pragma once
#include "../ui/Screen.h"
#include "../ui/Widgets.h"

struct Context;

// Full screen at power-on: name, version and a progress bar "Wird gestartet …" while the self check
// runs (settings, display, motor driver, force sensor, drive supply; the results go to the serial
// log). A problem is named in one plain sentence with its service code (app/ErrorCodes.h). Stays at
// least MIN_MS (FAIL_MS when a check failed, so it can be read); then finished() is true and the App
// sets the main screen as root (DESIGN 3.2).
class SplashScreen : public Screen {
public:
  static constexpr uint32_t MIN_MS = 1800;
  static constexpr uint32_t FAIL_MS = 4000;

  explicit SplashScreen(Context& ctx) : ctx_(ctx) {}
  bool finished() const;

  const char* title() const override { return "DIY Perfusor"; }
  void onEnter() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 100; }
  bool fullScreen() const override { return true; }

private:
  static constexpr uint8_t CHECKS = 5;
  static constexpr uint32_t STEP_MS = 220;          // one more row shows its result
  static constexpr uint32_t SENSOR_WAIT_MS = 1500;  // the force sensor gets this long for its first sample

  // Result of check i at elapsed time ms (Pending until it is due); detail = what the user reads.
  widgets::CheckState check(uint8_t i, uint32_t ms, const char** detail) const;

  Context& ctx_;
  uint32_t enteredMs_ = 0;
};
