#pragma once
#include "../../ui/Screen.h"

struct Context;

namespace service {

// Servos (DESIGN 3.8, service menu item "Servos"): open and closed angle of both gripper arms.
// Up/Down select a row, Left/Right change the angle and the arm follows at once (hold = 5° steps).
// Every change is saved when Left/Right is released (FRAM at once, flash as soon as the motor stands
// still), so the angles survive a restart without an extra "save" step. OK moves the arm to the angle
// of the row; on the last row Left/Right close/open both arms and OK switches both servos off.
// Hold OK = back. Open and closed of an arm must stay SERVO_MIN_SPAN_DEG apart: closer angles are
// shown in amber, not saved and dropped when the screen closes. On leaving, the arms go where the
// pump expects them (closed with a loaded syringe, else open). Never closes an arm while infusing.
class GripperScreen : public Screen {
public:
  explicit GripperScreen(Context& ctx) : ctx_(ctx) {}

  const char* title() const override { return "Servos"; }
  void onEnter() override;
  void onExit() override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 300; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  enum Row : uint8_t { FrontOpen, FrontClosed, RearOpen, RearClosed, Both, RowCount };
  static uint8_t armOf(uint8_t row) { return row < RearOpen ? 0 : 1; }
  static bool openRow(uint8_t row) { return row == FrontOpen || row == RearOpen; }

  int16_t value(uint8_t row) const;    // edited angle shown in the row
  uint8_t stored(uint8_t row) const;   // angle in the settings
  bool spanOk(uint8_t arm) const;      // edited open and closed far enough apart to be saved
  bool closeBlocked();                 // closing is refused while infusing (toast)
  void adjust(int8_t dir, int16_t step);
  void commit();                       // save the edited angles of the selected arm, if valid
  void act();                          // OK released without a long press
  void moveBoth(bool open);
  void drawRow(Painter& p, const Rect& r, uint8_t row);

  Context& ctx_;
  uint8_t row_ = FrontOpen;
  int16_t open_[2] = {0, 0};    // edited angles (saved on release of Left/Right)
  int16_t closed_[2] = {0, 0};
  bool okLong_ = false;
  uint32_t adjustAt_ = 0;       // press of Left/Right (hold acceleration)
  uint32_t savedAt_ = 0;        // last save, for the short "Gespeichert." note
};

}  // namespace service
