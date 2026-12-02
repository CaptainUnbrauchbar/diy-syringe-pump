#pragma once
#include "../../ui/Screen.h"

struct Context;

namespace service {

// Keys & switches (DESIGN 3.2): every key live with a press counter, laid out like the front
// panel (control cross, SYR and OK, LED and S/S), the last event, the S/S interrupt count and all
// switches with their pin level. The screen takes every key (S/S and SYR do nothing else here);
// hold Left = back.
class KeysTestScreen : public Screen {
public:
  explicit KeysTestScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Tastentest"; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 60; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  void keyBox(Painter& p, const Rect& r, Key k);

  Context& ctx_;
  uint16_t presses_[KEY_COUNT] = {};
  KeyEvent last_ = {Key::Count, KeyAction::Press};
  uint32_t isrStart_ = 0;  // interrupt edges when the screen opened
};

}  // namespace service
