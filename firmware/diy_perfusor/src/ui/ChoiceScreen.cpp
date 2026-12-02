#include "ChoiceScreen.h"
#include <utility>
#include "ScreenManager.h"

using namespace theme;

void ChoiceScreen::open(ScreenManager& ui, const char* title, const char* const* options, uint8_t n,
                        uint8_t selected, Done onDone, const char* note, DetailFn details,
                        const char* const* optionNotes) {
  title_ = title ? title : "";
  note_ = note && *note ? note : nullptr;
  options_ = options;
  optionNotes_ = optionNotes;
  details_ = std::move(details);
  n_ = options ? min<uint8_t>(n, MAX_OPTIONS) : 0;
  chosen_ = selected < n_ ? selected : 0;
  sel_ = chosen_;
  top_ = 0;
  done_ = std::move(onDone);
  if (ui.contains(this)) {
    ui.popTo(this);
    invalidate();
  } else {
    ui.push(this);
  }
}

bool ChoiceScreen::onKey(const KeyEvent& e) {
  if (n_ == 0) return false;
  const bool step = e.action == KeyAction::Press || e.action == KeyAction::Repeat;
  if (e.key == Key::Up || e.key == Key::Down) {
    if (step) {
      if (e.key == Key::Up) {
        if (sel_ > 0) sel_--;
        else if (e.action == KeyAction::Press) sel_ = static_cast<uint8_t>(n_ - 1);  // wrap on a single press
      } else {
        if (sel_ + 1 < n_) sel_++;
        else if (e.action == KeyAction::Press) sel_ = 0;
      }
      invalidate();
    }
    return true;
  }
  if (e.key == Key::Ok || e.key == Key::Right) {
    if (e.action == KeyAction::Press) {
      Done done = std::move(done_);
      const uint8_t i = sel_;
      manager()->pop();
      if (done) done(i);
    }
    return true;
  }
  return false;
}

void ChoiceScreen::draw(Painter& p, const Rect& r) {
  // The note (per-option or static) takes the bottom of the body, the list fits cleanly above it.
  Rect body = r;
  const char* activeNote = (optionNotes_ && sel_ < n_ && optionNotes_[sel_] && *optionNotes_[sel_])
                               ? optionNotes_[sel_]
                               : note_;
  if (activeNote) {
    const int16_t w = static_cast<int16_t>(r.w - 2 * MARGIN - 8);
    // Reserve max height across optionNotes so rows never jump while moving Up/Down.
    int16_t h = p.measureBox(w, activeNote, FONT_BODY, 17);
    if (optionNotes_) {
      for (uint8_t i = 0; i < n_; i++) {
        if (optionNotes_[i]) {
          const int16_t hi = p.measureBox(w, optionNotes_[i], FONT_BODY, 17);
          if (hi > h) h = hi;
        }
      }
    }
    const Rect nr(r.x + MARGIN + 4, r.bottom() - h - 5, w, h);
    p.textBox(nr, activeNote, FONT_BODY, TEXT_DIM, Align::Center, 17);
    body = Rect(r.x, r.y, r.w, static_cast<int16_t>(nr.y - 3 - r.y));
  }
  // Slightly tighten rows (down to 30 px) when all options fit without scrolling (I5: 4 pressure levels + note).
  int16_t rowH = ROW_H;
  if (n_ > 0 && n_ * ROW_H > body.h && body.h / n_ >= 30) rowH = static_cast<int16_t>(body.h / n_);
  const uint8_t visible = static_cast<uint8_t>(max<int16_t>(1, body.h / rowH));
  if (sel_ < top_) top_ = sel_;
  if (sel_ >= top_ + visible) top_ = static_cast<uint8_t>(sel_ - visible + 1);
  const bool scroll = n_ > visible;
  // Few options: centre the list vertically.
  const int16_t used = static_cast<int16_t>(min<uint8_t>(n_, visible) * rowH);
  const int16_t y0 = static_cast<int16_t>(body.y + (body.h - used) / 2);
  const int16_t w = static_cast<int16_t>(body.w - 16 - (scroll ? 8 : 0));
  char dbuf[24];
  for (uint8_t i = top_; i < n_ && i < top_ + visible; i++) {
    const Rect row(body.x + 8, y0 + (i - top_) * rowH, w, rowH);
    const char* det = details_ ? details_(i, dbuf, sizeof dbuf) : nullptr;
    widgets::listRow(p, row, Icon::None, options_[i], det, i == sel_, widgets::RowKind::Radio, i == chosen_, true,
                     FONT_BODY, i + 1 < min<uint8_t>(n_, top_ + visible));
  }
  if (scroll) widgets::scrollBar(p, Rect(body.right() - 7, body.y + 4, 3, body.h - 8), top_, visible, n_);
}

uint8_t ChoiceScreen::softkeys(Softkey* out, uint8_t max) const {
  return setSoftkeys(out, max, {{Key::Left, "Zurück"}, {Key::Up, "", false, Key::Down}, {Key::Ok, "Auswahl", true}});
}
