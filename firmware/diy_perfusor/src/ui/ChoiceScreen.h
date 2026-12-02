#pragma once
#include <functional>
#include "Screen.h"

// Shared radio list: pick one of up to MAX_OPTIONS options. Up/Down move, OK chooses (and
// closes), Left cancels. One instance serves all screens.
class ChoiceScreen : public Screen {
public:
  using Done = std::function<void(uint8_t)>;
  // Optional subtle right-side tag per option (e.g. pressure level in PSI, I5).
  using DetailFn = std::function<const char*(uint8_t i, char* buf, size_t n)>;
  static constexpr uint8_t MAX_OPTIONS = 16;

  // note: static explanation below the list. optionNotes: per-option explanation shown for the
  // currently highlighted row (V4). details: subtle right-aligned value tag per row (I5).
  void open(ScreenManager& ui, const char* title, const char* const* options, uint8_t n, uint8_t selected,
            Done onDone, const char* note = nullptr, DetailFn details = nullptr,
            const char* const* optionNotes = nullptr);

  const char* title() const override { return title_; }
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  const char* title_ = "";
  const char* note_ = nullptr;
  const char* const* options_ = nullptr;
  const char* const* optionNotes_ = nullptr;
  DetailFn details_;
  uint8_t n_ = 0;
  uint8_t chosen_ = 0;  // current value (radio mark)
  uint8_t sel_ = 0;     // highlighted row
  uint8_t top_ = 0;
  Done done_;
};
