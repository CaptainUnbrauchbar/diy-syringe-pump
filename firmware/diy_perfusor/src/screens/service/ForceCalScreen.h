#pragma once
#include "../../ui/Screen.h"
#include "ServiceView.h"

struct Context;

namespace service {

// Force sensor calibration with a known mass (DESIGN 3.2): zero without load, the mass in g
// (Up/Down, hold accelerates), measure, result in counts and counts/N, save to the settings and
// the LoadCell. The fork must be free: no gripped syringe, no syringe in the holder at the zero
// step. Too little signal ends as "Zu wenig Signal".
class ForceCalScreen : public Screen {
public:
  explicit ForceCalScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Kraftsensor"; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 150; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  enum class Step : uint8_t { Zero, Zeroing, Mass, Measuring, Result, Failed };
  enum class Fail : uint8_t { Signal, Offline };
  static constexpr float MIN_COUNTS = 500.0f;      // weaker signal: "Zu wenig Signal"
  static constexpr uint32_t MEASURE_TIMEOUT_MS = 3000;

  bool blocked() const;           // nothing can be done (sensor offline, syringe gripped)
  void measure(Step step);        // Zeroing or Measuring
  void setStep(Step s);
  void save();
  void drawSteps(Painter& p, const Rect& body);

  Context& ctx_;
  Step step_ = Step::Zero;
  Fail fail_ = Fail::Signal;
  float massG_ = 1000.0f;
  int32_t offset_ = 0;
  float counts_ = 0.0f;
  float countsPerN_ = 0.0f;
  uint32_t stepMs_ = 0;
  HoldStep hold_;
};

}  // namespace service
