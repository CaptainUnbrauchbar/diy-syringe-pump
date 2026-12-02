#include "DialogScreen.h"
#include <utility>
#include "ScreenManager.h"

using namespace theme;

void DialogScreen::open(ScreenManager& ui, const Dialog& d, Action onOk, Action onBack) {
  d_ = d;
  if (!d_.title) d_.title = "";
  if (!d_.message) d_.message = "";
  if (!d_.okLabel) d_.okLabel = "OK";
  onOk_ = std::move(onOk);
  onBack_ = std::move(onBack);
  if (ui.contains(this)) {
    ui.popTo(this);
    invalidate();
  } else {
    ui.push(this);
  }
}

const char* DialogScreen::title() const {
  const Screen* below = manager() ? manager()->below(this) : nullptr;
  return below ? below->title() : d_.title;
}

void DialogScreen::close(bool ok) {
  Action a = std::move(ok ? onOk_ : onBack_);
  onOk_ = nullptr;
  onBack_ = nullptr;
  manager()->pop();
  if (a) a();
}

bool DialogScreen::onKey(const KeyEvent& e) {
  if (e.action != KeyAction::Press) return e.key == Key::Ok;
  if (e.key == Key::Ok) {
    close(true);
    return true;
  }
  if (e.key == Key::Left) {
    close(false);
    return true;
  }
  return false;
}

void DialogScreen::draw(Painter& p, const Rect& body) {
  const Rect card(body.x + MARGIN, body.y + 8, body.w - 2 * MARGIN, body.h - 16);
  p.panel(card, SURFACE, RADIUS);
  const Rect text = card.inset(14, 0);
  const uint16_t tint = mix(SURFACE, d_.color, 55);  // badge background
  const bool hasTitle = *d_.title != '\0';
  const int16_t msgH = p.measureBox(text.w, d_.message, FONT_BODY);

  // Centred: badge, title (bold 12 pt, else bold 9 pt, else wrapped), message.
  const int16_t badge = 40, gap = 10;
  const GFXfont* tf = FONT_TITLE;
  int16_t titleH = 0;
  if (hasTitle) {
    if (p.textWidth(d_.title, FONT_TITLE) <= text.w) {
      titleH = p.capHeight(FONT_TITLE);
    } else if (p.textWidth(d_.title, FONT_LABEL) <= text.w) {
      tf = FONT_LABEL;
      titleH = p.capHeight(FONT_LABEL);
    } else {
      titleH = p.measureBox(text.w, d_.title, FONT_TITLE);
    }
  }
  const int16_t centred = static_cast<int16_t>(badge + gap + titleH + (hasTitle ? 12 : 0) + msgH);
  if (centred <= card.h - 12) {
    int16_t y = static_cast<int16_t>(card.y + (card.h - centred) / 2);
    widgets::iconBadge(p, card.cx(), static_cast<int16_t>(y + badge / 2), badge, d_.icon, d_.color, tint);
    y = static_cast<int16_t>(y + badge + gap);
    if (hasTitle) {
      p.textBox(Rect(text.x, y, text.w, titleH + 8), d_.title, tf, TEXT, Align::Center);
      y = static_cast<int16_t>(y + titleH + 12);
    }
    p.textBox(Rect(text.x, y, text.w, card.bottom() - 4 - y), d_.message, FONT_BODY, TEXT_DIM, Align::Center);
    return;
  }
  // A long message: compact header row (badge + title), message below, centred as a block.
  const int16_t hb = 34;
  const int16_t block = static_cast<int16_t>(hb + 10 + min<int16_t>(msgH, static_cast<int16_t>(card.h - hb - 34)));
  const int16_t top = static_cast<int16_t>(card.y + max(12, (card.h - block) / 2));
  widgets::iconBadge(p, static_cast<int16_t>(card.x + 14 + hb / 2), static_cast<int16_t>(top + hb / 2), hb,
                     d_.icon, d_.color, tint);
  const Rect head(card.x + 14 + hb + 10, top, card.w - hb - 38, hb);
  if (p.textWidth(d_.title, FONT_TITLE) <= head.w) {
    p.text(head, d_.title, FONT_TITLE, TEXT);
  } else if (p.textWidth(d_.title, FONT_LABEL) <= head.w) {
    p.text(head, d_.title, FONT_LABEL, TEXT);
  } else {
    const int16_t lh = 18;
    const int16_t h = p.measureBox(head.w, d_.title, FONT_LABEL, lh);
    p.textBox(Rect(head.x, head.y + (head.h - h) / 2, head.w, h), d_.title, FONT_LABEL, TEXT, Align::Left, lh);
  }
  const int16_t y = static_cast<int16_t>(top + hb + 10);
  p.textBox(Rect(text.x, y, text.w, card.bottom() - 8 - y), d_.message, FONT_BODY, TEXT_DIM);
}

uint8_t DialogScreen::softkeys(Softkey* out, uint8_t max) const {
  if (d_.backLabel && *d_.backLabel)
    return setSoftkeys(out, max, {{Key::Left, d_.backLabel, d_.backPrimary}, {Key::Ok, d_.okLabel, !d_.backPrimary}});
  return setSoftkeys(out, max, {{Key::Ok, d_.okLabel, true}});
}
