#pragma once
#include "../ui/Screen.h"

struct Context;

// The current alarm (DESIGN 3.6). Pushed by the App whenever Alarms::pending() and it is not on
// top. Card in the level colour (red high, amber medium, green info) with icon and title, the
// message and what to do; below it what the pump does now, if there is room. OK = acknowledge;
// it pops itself when nothing is pending any more. S/S acknowledges too and leaves the
// start/continue to the App ("... dann Start drücken").
class AlarmScreen : public Screen {
public:
  explicit AlarmScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override;
  bool onKey(const KeyEvent& e) override;
  void update() override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 500; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  bool canContinue() const;    // PausedTooLong only: S/S acknowledges and resumes (S1)
  bool canPauseAudio() const;  // repeating alarm tone that is not paused yet (S7)
  void acknowledge();          // the current alarm; "Infusion beendet" also clears the summary card

  Context& ctx_;
  mutable char titleBuf_[20] = {};
};
