#pragma once
#include <functional>
#include "Screen.h"

// Content of a dialog. backLabel nullptr = no Back softkey (Left still closes and calls onBack).
struct Dialog {
  Icon icon = Icon::Info;
  uint16_t color = theme::INFO;  // icon colour (ALARM, WARN, INFO, RUN, ACCENT)
  const char* title = "";
  const char* message = "";      // word-wrapped, '\n' for a line break
  const char* okLabel = "OK";
  const char* backLabel = "Zurück";
  // True: the Back softkey is the primary (orange) one, OK stays neutral. For questions whose
  // safe answer is "no" (release the syringe while infusing, factory reset).
  bool backPrimary = false;
};

// Shared question / message card: icon, title, message; OK and Left close it and call the
// matching callback (after the dialog is gone, so callbacks may open new screens).
class DialogScreen : public Screen {
public:
  using Action = std::function<void()>;

  void open(ScreenManager& ui, const Dialog& d, Action onOk = nullptr, Action onBack = nullptr);

  // The status bar keeps the title of the screen below (the dialog shows its own title).
  const char* title() const override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  void close(bool ok);

  Dialog d_;
  Action onOk_;
  Action onBack_;
};
