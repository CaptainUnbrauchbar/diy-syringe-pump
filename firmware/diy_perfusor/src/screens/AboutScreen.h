#pragma once
#include "../ui/Screen.h"

struct Context;

// Geräteinfo (DESIGN 3.2): device, firmware version, syringe size, whether the pump is ready (or the
// service code of what is missing), the battery and the supply. Calibration details are in the service.
//
// Easter egg (wish of the user, 2026-10-30): OK lets the arms wave in turn to a tune, the duo LED green
// and red in their beat; OK again or leaving the screen ends it. Only without a syringe (state NoSyringe,
// flange switch free), with the head standing still and no alarm; it ends as soon as that changes. The
// motor never moves, the arms go back to open.
class AboutScreen : public Screen {
public:
  explicit AboutScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Geräteinfo"; }
  void onExit() override { stopShow(); }
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  bool showing() const { return show_; }

private:
  bool showAllowed() const;
  void startShow();
  void stopShow();

  Context& ctx_;
  bool show_ = false;
  uint32_t showStart_ = 0;
  int32_t beat_ = -1;
  uint16_t note_ = 0xFFFF;  // the frequency sent last (0 = rest)
};
