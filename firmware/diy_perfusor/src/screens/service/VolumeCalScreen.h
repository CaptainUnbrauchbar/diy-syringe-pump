#pragma once
#include "../../ui/Screen.h"
#include "../../Config.h"
#include "ServiceView.h"

struct Context;

namespace service {

// Volume per cm (DESIGN 3.2), two ways (the weight converted with WATER_G_PER_ML):
//   Dispense: a loaded syringe filled with water dispenses a chosen volume (10/15/20 ml, Up/Down before
//     the start; Pump::serviceDispense, Ready only) into a container on a scale; the weight gives the new
//     ml/cm from the real travel. S/S or Left stop the dispense; it can then continue or be weighed as it
//     is. Stops its motion in onExit().
//   Fill (2026-10-31, wish of the user): the weight of the water in a loaded syringe (weighed before the
//     loading: filled minus pushed out completely, the cone stays wet) over the plunger travel from the
//     contact to the calibrated empty position. Nothing moves; needs the empty position.
// Without a loaded syringe the screen only explains what is needed.
class VolumeCalScreen : public Screen {
public:
  enum class Mode : uint8_t { Dispense, Fill };
  explicit VolumeCalScreen(Context& ctx, Mode mode = Mode::Dispense) : ctx_(ctx), mode_(mode) {}

  const char* title() const override { return mode_ == Mode::Fill ? "Füllmenge" : "Volumen/cm"; }
  void onEnter() override;
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 150; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;
  bool toastOnTop() const override { return true; }  // the instructions are at the bottom

private:
  enum class Step : uint8_t { Prepare, Dispensing, Stopped, Weigh, Result };
  static constexpr float MIN_WEIGH_MM = 3.0f;      // shortest travel that can be weighed

  const char* blockReason(const char** detail) const;  // nullptr = can run
  bool fits(float ml) const;       // Dispense: this volume fits the content and the capacity
  void chooseVolume(int8_t dir);   // Dispense: the next volume that fits (Up/Down in Prepare)
  float fillMm() const;            // Fill: plunger travel from the contact to the empty position
  float targetMm() const;
  float movedMm() const;           // this calibration, all segments
  float newMlPerCm() const;
  bool startDispense();
  void setStep(Step s);
  void endSegment();
  void toWeigh();
  void openEditor();
  void save();

  Context& ctx_;
  Mode mode_;
  float dispenseMl_ = cfg::CALIBRATION_DISPENSE_ML;
  Step step_ = Step::Prepare;
  float doneMm_ = 0.0f;      // finished segments (Fill: the plunger travel, taken when weighing starts)
  float targetMm_ = 0.0f;    // whole dispense, fixed at the start (ml/cm may change by saving)
  float weightG_ = 0.0f;
  HoldStep hold_;
  mutable char detail_[96] = {};  // blockReason() text with a number
};

}  // namespace service
