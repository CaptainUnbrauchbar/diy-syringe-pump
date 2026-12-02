#pragma once
#include "../../app/PlungerApproach.h"
#include "../../ui/Screen.h"

struct Context;

namespace service {

// Empty-syringe position (DESIGN 3.2), only without a loaded syringe and with a ready driver:
// grippers open and the head goes home, an EMPTY syringe (plunger fully in) is inserted and
// clamped, OK starts an own PlungerApproach, then the plunger is pressed with "Kraft Leerpos." (emptyPressX10,
// 2026-11-28: the rubber stopper at the bottom as at the end of an infusion), the position is shown with the old value and
// what content the pump can measure with it, Save stores emptyPosMm / emptyPosValid. Afterwards
// the head returns home; the grippers stay open all the time. S/S, Left and SYR stop the search.
// Stops its motion in onExit().
class EmptyCalScreen : public Screen {
public:
  explicit EmptyCalScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Leerposition"; }
  void onEnter() override;
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 100; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;
  bool toastOnTop() const override { return true; }  // the instructions are at the bottom

private:
  enum class Step : uint8_t { Prepare, Insert, Search, Result, Failed, Returning };
  enum class Fail : uint8_t { NoPlunger, SyringeLeft, Sensor, NoPower, Home, NoBottom };

  const char* blockReason(const char** detail) const;  // nullptr = can run
  bool flange() const;
  void startPrepare();
  void startSearch();
  void fail(Fail f);
  void returnHome(bool saved);
  void trackProgress();
  void startPress();   // after the touch: press the plunger with the set force (pressing_)
  void stopSearch();   // S/S, Left, SYR during the search or the press

  void drawScene(Painter& p, const Rect& body, float head, bool arrow) const;
  void drawResult(Painter& p, const Rect& body);
  void drawFailed(Painter& p, const Rect& body);

  Context& ctx_;
  PlungerApproach approach_;
  bool approachReady_ = false;  // approach_.begin() done
  Step step_ = Step::Prepare;
  Fail fail_ = Fail::NoPlunger;
  uint32_t stepMs_ = 0;
  bool prepStarted_ = false;    // grippers opened for this attempt
  bool homeStarted_ = false;
  bool saved_ = false;
  float contactMm_ = 0.0f;     // the empty position found (after the press)
  bool pressing_ = false;      // Search: the touch is done, the plunger is pressed (2026-11-28)
  float touchMm_ = 0.0f;       // where the touch found the plunger
  float pressN_ = 0.0f;        // force of the press, 0 = no press (load cell not calibrated)
  float startMm_ = 0.0f;       // head position at the start of the search
  float slowStartMm_ = 0.0f;   // at the start of the gentle touch
  float progress_ = 0.0f;
  float returnFromMm_ = 0.0f;   // head position when the return started
};

}  // namespace service
