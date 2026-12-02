#pragma once
#include <functional>
#include "ChoiceScreen.h"
#include "DialogScreen.h"
#include "Screen.h"
#include "ValueEditScreen.h"

// Declarative list menu (DESIGN.md 5.2). Items are added once at init:
//
//   menu.submenu(Icon::Gear, "Einstellungen", &settings)
//       .value(Icon::Rate, "Bolusrate", [&] { return bolusSpec(); }, [&](float v) { ... })
//       .toggle(Icon::Speaker, "Tastenklick", [&] { return s.keyClick; }, [&](bool on) { ... })
//       .action(Icon::Reset, "Einstellungen zurücksetzen", [&] { ... }).confirm("Zurücksetzen?", "...")
//       .when([&] { return !infusing(); });   // visibility of the last item
//
// Up/Down move over the visible items (wrap on a single press, not on repeat), OK or Right
// activates, Left goes back. Values and choices open the shared editors (setShared()). The
// softkeys are the same on every row (OK "Auswahl", Left "Zurück"), so they never jump.
class MenuScreen : public Screen {
public:
  using Action = std::function<void()>;
  using Pred = std::function<bool()>;
  using DetailFn = std::function<const char*()>;
  using BoolGet = std::function<bool()>;
  using BoolSet = std::function<void(bool)>;
  using SpecFn = std::function<ValueEditScreen::Spec()>;
  using Apply = std::function<void(float)>;
  using IndexGet = std::function<uint8_t()>;
  using IndexSet = std::function<void(uint8_t)>;
  static constexpr uint8_t MAX_ITEMS = 24;  // the main menu has 21 (2026-11-28, "Bolusmodus")

  explicit MenuScreen(const char* title) : title_(title) {}

  // The shared editors used by value(), choice() and confirm(). Call once at init.
  static void setShared(ValueEditScreen* edit, ChoiceScreen* choice, DialogScreen* dialog);

  MenuScreen& submenu(Icon icon, const char* label, Screen* target);
  // With a detail the row looks like a value row (e.g. "Rate ändern  12,5 ml/h").
  MenuScreen& action(Icon icon, const char* label, Action fn, DetailFn detail = nullptr);
  MenuScreen& toggle(Icon icon, const char* label, BoolGet get, BoolSet set);
  // Detail shows the formatted current value (spec().value); OK opens the value editor.
  MenuScreen& value(Icon icon, const char* label, SpecFn spec, Apply apply);
  MenuScreen& choice(Icon icon, const char* label, const char* const* options, uint8_t n, IndexGet get,
                     IndexSet set);

  // Modifiers of the last added item.
  MenuScreen& when(Pred visible);
  // Ask first (shared DialogScreen); the item runs on OK. backLabel nullptr = no Back softkey.
  // backPrimary: Back is the primary (orange) softkey, for questions whose safe answer is "no".
  MenuScreen& confirm(const char* title, const char* message, Icon icon = Icon::Warning,
                      uint16_t color = theme::WARN, const char* okLabel = "Weiter",
                      const char* backLabel = "Zurück", bool backPrimary = false);
  MenuScreen& note(const char* text);  // choice: explanation below the options
  MenuScreen& optionNotes(const char* const* notes);      // choice: per-option explanation (V4)
  MenuScreen& optionDetails(ChoiceScreen::DetailFn fn);   // choice: right-side subtle tag per row (I5)
  MenuScreen& detail(DetailFn fn);  // text on the right (replaces the automatic one; dim on submenus)

  void setTitle(const char* title) { title_ = title; }
  void resetSelection() { sel_ = 0; top_ = 0; }
  uint8_t itemCount() const { return count_; }

  const char* title() const override { return title_; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 500; }  // live details and visibility
  uint8_t softkeys(Softkey* out, uint8_t max) const override;

private:
  enum class Kind : uint8_t { Submenu, Action, Toggle, Value, Choice };
  struct Item {
    Kind kind = Kind::Action;
    Icon icon = Icon::None;
    const char* label = "";
    Screen* target = nullptr;
    Action action;
    Pred visible;
    DetailFn detail;
    std::function<float()> get;     // toggle (0/1), choice (index)
    std::function<void(float)> set; // toggle, choice, value
    SpecFn spec;
    const char* const* options = nullptr;
    uint8_t nOptions = 0;
    const char* confirmTitle = nullptr;
    const char* confirmMessage = nullptr;
    const char* confirmOk = nullptr;
    const char* confirmBack = nullptr;
    Icon confirmIcon = Icon::Warning;
    uint16_t confirmColor = theme::WARN;
    bool confirmBackPrimary = false;
    const char* note = nullptr;
    const char* const* optionNotes = nullptr;
    ChoiceScreen::DetailFn optionDetails;
  };

  Item* add(Kind kind, Icon icon, const char* label);
  bool isVisible(uint8_t i) const;
  uint8_t visibleItems(uint8_t* out) const;   // indices of the visible items
  void fixSelection(const uint8_t* vis, uint8_t nv);
  void activate(uint8_t i);
  void run(uint8_t i);                        // after a confirmation
  const char* detailText(const Item& it, char* buf, size_t n) const;
  static widgets::RowKind rowKind(const Item& it, const char* detail);

  static ValueEditScreen* edit_;
  static ChoiceScreen* choice_;
  static DialogScreen* dialog_;

  const char* title_;
  Item items_[MAX_ITEMS];
  uint8_t count_ = 0;
  uint8_t sel_ = 0;   // item index
  uint8_t top_ = 0;   // first visible row (index into the visible list)
  bool lastOk_ = false;  // the last add() succeeded (modifiers apply to it)
};
