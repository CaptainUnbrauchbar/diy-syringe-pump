#pragma once
#include <functional>
#include "Screen.h"

// Shared value editor: big value with unit, slider, range. OK sets. One instance serves all screens:
// open() it with a Spec and a callback. Numbers are shown with the decimal comma through Format
// (fmtNumber).
// Digit by digit (Spec::digits, the default; decided by the user 2026-10-23): Left/Right select a
// digit (highlighted), Up/Down change it by one with carry (32,1 with the 2 selected: ... 39,1 -> 40,1),
// never past the range; holding Left cancels. Above the leading digit a 0 is shown while selected.
// Whole value (digits = false, the bolus settings): Up/Down change the value (hold accelerates: x1,
// x10 after 1.5 s, x100 after 3 s), Left cancels.
class ValueEditScreen : public Screen {
public:
  using FormatFn = void (*)(char* buf, size_t n, float value);  // e.g. minutes -> "1:05"
  using StepFn = float (*)(float value, int8_t dir);             // base step when moving from value
  using Done = std::function<void(float)>;
  static constexpr uint8_t AUTO_DECIMALS = 255;  // decimals follow the step (see StepFn)

  struct Spec {
    const char* title = "";        // status bar title
    float value = 0;
    float min = 0;
    float max = 100;
    float step = 1;                // used when stepFn is null
    uint8_t decimals = 0;          // or AUTO_DECIMALS
    const char* unit = "";
    const char* offLabel = nullptr;  // shown instead of the number when value == offValue
    float offValue = 0;              // below min (or above max) = one extra stop past the range
    FormatFn format = nullptr;       // replaces the number (unit still shown unless empty)
    StepFn stepFn = nullptr;         // adaptive step, e.g. rateStep
    const char* caption = nullptr;   // optional line above the value
    const char* okLabel = "Speichern";  // softkey label of OK (e.g. "Fertig" in the program screen)
    bool digits = true;              // digit by digit; false = Up/Down over the whole value
    bool clock = false;              // value in minutes, edited as hours and minutes ("1 h 05 min")
    Done onChange = nullptr;         // optional live callback on every slider/value change
  };

  void open(ScreenManager& ui, const Spec& spec, Done onDone);

  // Text of v as the editor shows it: offLabel, format() or the number. withUnit appends the unit
  // (not to offLabel). Used by MenuScreen for the row detail.
  static const char* formatValue(char* buf, size_t n, const Spec& spec, float v, bool withUnit = false);

  // Ready-made step functions. Rates and volumes follow the display grid of Format (valueGrid():
  // 0.01 below 1, 0.1 below 1000, 1 above), so the editor and every other screen show the same
  // decimals; use them with decimals = AUTO_DECIMALS.
  static float rateStep(float mlH, int8_t dir);
  static float volumeStep(float ml, int8_t dir);
  static float minuteStep(float min, int8_t dir); // 1 below 60, 5 below 600, 15 above

  const char* title() const override { return spec_.title; }
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  static float stepOf(const Spec& s, float v, int8_t dir);
  static uint8_t decimalsOf(const Spec& s, float v);
  static float sliderPos(const Spec& s, float v);  // 0..1
  bool isOff(float v) const;
  void change(int8_t dir, float mult, bool press);
  // Digit by digit. Positions are powers of ten (0 = ones, -1 = tenths); with clock 0 = minutes,
  // 1 = ten minutes, 2 = hours, 3 = ten hours.
  bool digitKey(const KeyEvent& e);
  void changeDigit(int8_t dir, bool press);
  int8_t lowestPos(float v) const;
  int8_t highestPos() const;
  float posStep(int8_t pos) const;
  // The value as edited (leading zeros up to the selected digit); sel = index of the selected digit.
  void digitText(char* buf, size_t n, int16_t& sel) const;
  void drawDigits(Painter& p, const Rect& box);

  Spec spec_;
  Done done_;
  uint32_t pressedAt_ = 0;
  int8_t pos_ = 0;
};
