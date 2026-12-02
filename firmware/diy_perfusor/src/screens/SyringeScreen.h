#pragma once
#include "../ui/Screen.h"

struct Context;

// Loading and unloading wizard (DESIGN 3.5). It follows Pump::loadStep()/unloadStep(); the App
// starts loading/unloading and pushes it. It pops itself when loading or unloading has finished
// or was cancelled. Loading is step 1 of the infusion wizard; after "Syringe loaded" OK opens the
// program screen (step 2). Priming the line is only in the menu.
//
// Every step has a small picture of the pump front: holder with the flange slot, clamp, drive
// head with the gripper arms, and the syringe widget (dropping in, lifted out, gripped).
class SyringeScreen : public Screen {
public:
  SyringeScreen(Context& ctx, Screen* program) : ctx_(ctx), program_(program) {}

  const char* title() const override;
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override;
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  const char* footerHint() const override;
  void statusOverride(StatusInfo& s) const override;
  bool toastOnTop() const override { return true; }  // the instructions are at the bottom

private:
  bool active() const;  // something to show: loading, the Done step, unloading before the homing
  void finishLoading();
  uint8_t stepKey() const;  // state, step and search phase in one number (change detection)
  void track();             // step timer, search progress, syringe fill while unloading
  uint32_t stepMs() const;  // time in the current step

  void drawLoad(Painter& p, const Rect& body);
  void drawUnload(Painter& p, const Rect& body);
  void drawFailed(Painter& p, const Rect& body);

  Context& ctx_;
  Screen* program_;

  uint8_t key_ = 0xFF;
  uint32_t keyMs_ = 0;
  float progress_ = 0.0f;      // plunger search 0..1 (only grows while searching)
  float searchStartMm_ = 0.0f; // head position at the start of the search
  float slowStartMm_ = 0.0f;   // head position at the start of the gentle touch
  float unloadFill_ = -1.0f;   // syringe fill while unloading, < 0 = unknown
};
