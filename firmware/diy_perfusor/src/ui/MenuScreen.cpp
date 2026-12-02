#include "MenuScreen.h"
#include "ScreenManager.h"

using namespace theme;

ValueEditScreen* MenuScreen::edit_ = nullptr;
ChoiceScreen* MenuScreen::choice_ = nullptr;
DialogScreen* MenuScreen::dialog_ = nullptr;

void MenuScreen::setShared(ValueEditScreen* edit, ChoiceScreen* choice, DialogScreen* dialog) {
  edit_ = edit;
  choice_ = choice;
  dialog_ = dialog;
}

// --- Building --------------------------------------------------------------------------------

MenuScreen::Item* MenuScreen::add(Kind kind, Icon icon, const char* label) {
  if (count_ >= MAX_ITEMS) {
    lastOk_ = false;  // modifiers of a dropped item must not change the previous one
    Serial.printf("menu \"%s\": more than %u items, \"%s\" dropped (MAX_ITEMS)\n", title_,
                  static_cast<unsigned>(MAX_ITEMS), label);
    return nullptr;
  }
  Item& it = items_[count_++];
  it = Item();
  it.kind = kind;
  it.icon = icon;
  it.label = label ? label : "";
  lastOk_ = true;
  return &it;
}

MenuScreen& MenuScreen::submenu(Icon icon, const char* label, Screen* target) {
  if (Item* it = add(Kind::Submenu, icon, label)) it->target = target;
  return *this;
}

MenuScreen& MenuScreen::action(Icon icon, const char* label, Action fn, DetailFn detail) {
  if (Item* it = add(Kind::Action, icon, label)) {
    it->action = fn;
    it->detail = detail;
  }
  return *this;
}

MenuScreen& MenuScreen::toggle(Icon icon, const char* label, BoolGet get, BoolSet set) {
  if (Item* it = add(Kind::Toggle, icon, label)) {
    if (get) it->get = [get]() { return get() ? 1.0f : 0.0f; };
    if (set) it->set = [set](float v) { set(v > 0.5f); };
  }
  return *this;
}

MenuScreen& MenuScreen::value(Icon icon, const char* label, SpecFn spec, Apply apply) {
  if (Item* it = add(Kind::Value, icon, label)) {
    it->spec = spec;
    it->set = apply;
  }
  return *this;
}

MenuScreen& MenuScreen::choice(Icon icon, const char* label, const char* const* options, uint8_t n,
                               IndexGet get, IndexSet set) {
  if (Item* it = add(Kind::Choice, icon, label)) {
    it->options = options;
    it->nOptions = options ? n : 0;
    if (get) it->get = [get]() { return static_cast<float>(get()); };
    if (set) it->set = [set](float v) { set(static_cast<uint8_t>(v + 0.5f)); };
  }
  return *this;
}

MenuScreen& MenuScreen::when(Pred visible) {
  if (lastOk_ && count_) items_[count_ - 1].visible = visible;
  return *this;
}

MenuScreen& MenuScreen::confirm(const char* title, const char* message, Icon icon, uint16_t color,
                                const char* okLabel, const char* backLabel, bool backPrimary) {
  if (lastOk_ && count_) {
    Item& it = items_[count_ - 1];
    it.confirmTitle = title ? title : "";
    it.confirmMessage = message ? message : "";
    it.confirmOk = okLabel ? okLabel : "OK";
    it.confirmBack = backLabel;
    it.confirmIcon = icon;
    it.confirmColor = color;
    it.confirmBackPrimary = backPrimary;
  }
  return *this;
}

MenuScreen& MenuScreen::note(const char* text) {
  if (lastOk_ && count_) items_[count_ - 1].note = text;
  return *this;
}

MenuScreen& MenuScreen::optionNotes(const char* const* notes) {
  if (lastOk_ && count_) items_[count_ - 1].optionNotes = notes;
  return *this;
}

MenuScreen& MenuScreen::optionDetails(ChoiceScreen::DetailFn fn) {
  if (lastOk_ && count_) items_[count_ - 1].optionDetails = std::move(fn);
  return *this;
}

MenuScreen& MenuScreen::detail(DetailFn fn) {
  if (lastOk_ && count_) items_[count_ - 1].detail = fn;
  return *this;
}

// --- Selection -------------------------------------------------------------------------------

bool MenuScreen::isVisible(uint8_t i) const { return !items_[i].visible || items_[i].visible(); }

uint8_t MenuScreen::visibleItems(uint8_t* out) const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < count_; i++)
    if (isVisible(i)) out[n++] = i;
  return n;
}

void MenuScreen::fixSelection(const uint8_t* vis, uint8_t nv) {
  if (nv == 0) return;
  for (uint8_t k = 0; k < nv; k++)
    if (vis[k] == sel_) return;
  // The selected item was hidden: take the next visible one, else the last.
  for (uint8_t k = 0; k < nv; k++) {
    if (vis[k] > sel_) {
      sel_ = vis[k];
      return;
    }
  }
  sel_ = vis[nv - 1];
}

void MenuScreen::onEnter() {
  if (enteredFresh()) resetSelection();
}

bool MenuScreen::onKey(const KeyEvent& e) {
  uint8_t vis[MAX_ITEMS];
  const uint8_t nv = visibleItems(vis);
  if (nv == 0) return false;
  fixSelection(vis, nv);
  uint8_t pos = 0;
  while (pos < nv && vis[pos] != sel_) pos++;

  if (e.key == Key::Up || e.key == Key::Down) {
    const bool press = e.action == KeyAction::Press;
    if (press || e.action == KeyAction::Repeat) {
      if (e.key == Key::Up) {
        if (pos > 0) pos--;
        else if (press) pos = static_cast<uint8_t>(nv - 1);  // wrap only on a single press
      } else {
        if (pos + 1 < nv) pos++;
        else if (press) pos = 0;
      }
      sel_ = vis[pos];
      invalidate();
    }
    return true;
  }
  if (e.key == Key::Ok || e.key == Key::Right) {
    if (e.action == KeyAction::Press) {
      activate(sel_);
      invalidate();
    }
    return true;
  }
  return false;
}

// --- Actions ---------------------------------------------------------------------------------

void MenuScreen::activate(uint8_t i) {
  const Item& it = items_[i];
  if (it.confirmTitle && dialog_ && manager()) {
    Dialog d;
    d.icon = it.confirmIcon;
    d.color = it.confirmColor;
    d.title = it.confirmTitle;
    d.message = it.confirmMessage;
    d.okLabel = it.confirmOk;
    d.backLabel = it.confirmBack;
    d.backPrimary = it.confirmBackPrimary;
    dialog_->open(*manager(), d, [this, i]() { run(i); });
    return;
  }
  run(i);
}

void MenuScreen::run(uint8_t i) {
  Item& it = items_[i];
  ScreenManager* ui = manager();
  switch (it.kind) {
    case Kind::Submenu:
      if (it.target && ui) ui->push(it.target);
      break;
    case Kind::Action:
      if (it.action) it.action();
      break;
    case Kind::Toggle:
      if (it.get && it.set) it.set(it.get() > 0.5f ? 0.0f : 1.0f);
      break;
    case Kind::Value:
      if (it.spec && edit_ && ui) {
        const ValueEditScreen::Spec s = it.spec();
        edit_->open(*ui, s, [this, i](float v) {
          if (items_[i].set) items_[i].set(v);
        });
      }
      break;
    case Kind::Choice:
      if (choice_ && ui && it.nOptions) {
        const uint8_t cur = it.get ? static_cast<uint8_t>(it.get() + 0.5f) : 0;
        choice_->open(
            *ui, it.label, it.options, it.nOptions, cur,
            [this, i](uint8_t k) {
              if (items_[i].set) items_[i].set(static_cast<float>(k));
            },
            it.note, it.optionDetails, it.optionNotes);
      }
      break;
  }
  invalidate();
}

// --- Drawing ---------------------------------------------------------------------------------

const char* MenuScreen::detailText(const Item& it, char* buf, size_t n) const {
  if (it.detail) return it.detail();
  switch (it.kind) {
    case Kind::Value:
      if (it.spec) {
        const ValueEditScreen::Spec s = it.spec();
        return ValueEditScreen::formatValue(buf, n, s, s.value, true);
      }
      return nullptr;
    case Kind::Choice: {
      const uint8_t k = it.get ? static_cast<uint8_t>(it.get() + 0.5f) : 0;
      return k < it.nOptions ? it.options[k] : nullptr;
    }
    default:
      return nullptr;
  }
}

widgets::RowKind MenuScreen::rowKind(const Item& it, const char* detail) {
  switch (it.kind) {
    case Kind::Submenu: return widgets::RowKind::Submenu;
    case Kind::Toggle: return widgets::RowKind::Toggle;
    case Kind::Value:
    case Kind::Choice: return widgets::RowKind::Value;
    case Kind::Action: break;
  }
  // An action with a detail shows a live value (e.g. the current rate), not a hint.
  return detail && *detail ? widgets::RowKind::Value : widgets::RowKind::Plain;
}

void MenuScreen::draw(Painter& p, const Rect& body) {
  uint8_t vis[MAX_ITEMS];
  const uint8_t nv = visibleItems(vis);
  if (nv == 0) {
    p.text(body, "Keine Einträge", FONT_BODY, TEXT_FAINT, Align::Center);
    return;
  }
  fixSelection(vis, nv);
  uint8_t pos = 0;
  while (pos < nv && vis[pos] != sel_) pos++;
  constexpr uint8_t MAX_ROWS = 8;
  uint8_t rows = static_cast<uint8_t>(body.h / ROW_H);
  if (rows > MAX_ROWS) rows = MAX_ROWS;
  if (pos < top_) top_ = pos;
  if (pos >= top_ + rows) top_ = static_cast<uint8_t>(pos - rows + 1);
  if (top_ + rows > nv) top_ = static_cast<uint8_t>(nv > rows ? nv - rows : 0);
  const bool scroll = nv > rows;
  const int16_t y0 = static_cast<int16_t>(body.y + (body.h - rows * ROW_H) / 2);
  const int16_t w = static_cast<int16_t>(body.w - 16 - (scroll ? 8 : 0));
  const uint8_t shown = static_cast<uint8_t>(min<int>(rows, nv - top_));

  // All value rows of the menu use the same font (bold unless one of them does not fit), so the
  // font does not change while scrolling.
  char buf[32];
  bool bold = true;
  for (uint8_t k = 0; k < nv && bold; k++) {
    const Item& it = items_[vis[k]];
    const char* d = detailText(it, buf, sizeof(buf));
    const widgets::RowKind kind = rowKind(it, d);
    if (kind == widgets::RowKind::Value &&
        !widgets::listRowFitsBold(p, Rect(body.x + 8, y0, w, ROW_H), it.icon, it.label, d, kind))
      bold = false;
  }
  char bufs[MAX_ROWS][32];
  const char* details[MAX_ROWS];
  widgets::RowKind kinds[MAX_ROWS];
  for (uint8_t r = 0; r < shown; r++) {
    const Item& it = items_[vis[top_ + r]];
    details[r] = detailText(it, bufs[r], sizeof(bufs[r]));
    kinds[r] = rowKind(it, details[r]);
  }
  for (uint8_t r = 0; r < shown; r++) {
    const uint8_t i = vis[top_ + r];
    const Item& it = items_[i];
    const bool on = it.kind == Kind::Toggle && it.get && it.get() > 0.5f;
    const Rect row(body.x + 8, y0 + r * ROW_H, w, ROW_H);
    const GFXfont* df = kinds[r] == widgets::RowKind::Value && bold ? FONT_LABEL : FONT_BODY;
    widgets::listRow(p, row, it.icon, it.label, details[r], i == sel_, kinds[r], on, true, df,
                     row.bottom() < body.bottom());
  }
  if (scroll) widgets::scrollBar(p, Rect(body.right() - 7, body.y + 4, 3, body.h - 8), top_, rows, nv);
}

uint8_t MenuScreen::softkeys(Softkey* out, uint8_t max) const {
  // Consistent across menus, choices and dialogs (I1): Left = Back, center = Up/Down, Right = OK.
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Up, "", false, Key::Down}, {Key::Ok, "Auswahl"}});
}
