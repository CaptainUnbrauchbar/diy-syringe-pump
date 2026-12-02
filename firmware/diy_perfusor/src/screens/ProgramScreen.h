#pragma once
#include "../ui/Screen.h"

struct Context;

// Infusion program ("Hauptmenü"), step 2 of the infusion wizard: Rate / Volume / Time, the third is
// calculated (DESIGN 3.4). Up/Down select, OK opens the value editor; Right ("Weiter") and S/S mark the program
// as set, Right calls next (the App: the summary "Überprüfen"), S/S goes to the App.
class ProgramScreen : public Screen {
public:
  explicit ProgramScreen(Context& ctx) : ctx_(ctx) {}
  void setNext(void (*next)()) { next_ = next; }

  const char* title() const override { return "Infusionswerte"; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  // Never over the row the user just edited (V4).
  bool toastOnTop() const override;

private:
  enum Row : uint8_t { Rate, Volume, Time, ROWS, NONE = 0xFF };
  void edit(uint8_t row);

  Context& ctx_;
  void (*next_)() = nullptr;
  uint8_t sel_ = 0;
  uint8_t limited_ = NONE;   // row the last edit had to limit: tagged "begrenzt" until the next edit
  uint8_t adjusted_ = NONE;  // companion row adjusted by clamping: tagged "angepasst" (V4)
};
