// Widget gallery: renders the UI building blocks and mock-ups of the main screens through the real
// ScreenManager, without the pump. Run: python build.py --gallery (PNGs in out/gallery).
// Links only ui/ + hw/Buttons.cpp + the stubs. Display texts are German (DESIGN.md 1.5).
#include <Arduino.h>
#include <functional>
#include <string.h>
#include "sim.h"
#include "ui/ChoiceScreen.h"
#include "ui/DialogScreen.h"
#include "ui/Display.h"
#include "ui/Format.h"
#include "ui/Icons.h"
#include "ui/MenuScreen.h"
#include "ui/Painter.h"
#include "ui/ScreenManager.h"
#include "ui/Theme.h"
#include "ui/ValueEditScreen.h"
#include "ui/Widgets.h"

using namespace theme;
using widgets::GaugeState;

namespace {

Display g_display;
ScreenManager g_ui;
StatusInfo g_status;  // what the "App" reports

// A screen whose body is a lambda: used for widget sheets and main-screen mock-ups.
class MockScreen : public Screen {
public:
  using DrawFn = std::function<void(Painter&, const Rect&)>;
  MockScreen(const char* title, DrawFn fn, std::initializer_list<Softkey> keys = {}, bool full = false)
      : title_(title), fn_(fn), full_(full) {
    for (const Softkey& k : keys)
      if (n_ < 4) keys_[n_++] = k;
  }
  const char* title() const override { return title_; }
  void draw(Painter& p, const Rect& body) override { fn_(p, body); }
  uint8_t softkeys(Softkey* out, uint8_t max) const override {
    uint8_t n = 0;
    for (; n < n_ && n < max; n++) out[n] = keys_[n];
    return n;
  }
  bool fullScreen() const override { return full_; }

private:
  const char* title_;
  DrawFn fn_;
  Softkey keys_[4];
  uint8_t n_ = 0;
  bool full_;
};

void shot(const char* name) {
  g_ui.redraw();
  sim::saveFrame(name);
}

void key(Key k, KeyAction a = KeyAction::Press) { g_ui.handleKey({k, a}); }

StatusPowerInfo pwr(PowerBadge badge = PowerBadge::Mains, int8_t percent = -1, PowerTone tone = PowerTone::Normal) {
  StatusPowerInfo pw;
  pw.badge = badge;
  pw.percent = percent;
  pw.tone = tone;
  return pw;
}

void setStatus(StatusMode mode, StatusAlarm alarm = StatusAlarm::None, StatusPowerInfo power = pwr(),
               bool muted = false) {
  g_status = StatusInfo();
  g_status.mode = mode;
  g_status.alarm = alarm;
  g_status.power = power;
  g_status.muted = muted;
}

// Set the simulated clock to a given animation step (time only moves forward).
void atStep(uint32_t periodMs, uint32_t step) {
  const uint32_t now = sim::now();
  uint32_t target = (now / (periodMs * 8) + 1) * periodMs * 8 + step * periodMs;
  sim::advance(target - now);
}

uint16_t* canvasBuf() { return g_display.canvas().getBuffer(); }

// --- Sheets drawn without bars -------------------------------------------------------------

void iconSheet(const char* name, int first, int count) {
  MockScreen s("", [first, count](Painter& p, const Rect&) {
    const int cols = 4, cw = 70, ch = 40;
    for (int k = 0; k < count && first + k < static_cast<int>(Icon::Count); k++) {
      const Icon ic = static_cast<Icon>(first + k);
      const int x = (k % cols) * cw, y = (k / cols) * ch;
      drawIcon(p, ic, static_cast<int16_t>(x + cw / 2), static_cast<int16_t>(y + 15), 24, TEXT);
      p.text(Rect(x, y + 29, cw, 9), iconName(ic), FONT_TINY, TEXT_DIM, Align::Center);
    }
  }, {}, true);
  g_ui.setRoot(&s);
  shot(name);
  g_ui.setRoot(nullptr);
}

void iconSizes() {
  MockScreen s("", [](Painter& p, const Rect&) {
    const int sizes[] = {14, 18, 24, 32, 40};
    const Icon icons[] = {Icon::Syringe, Icon::Bell, Icon::Plug, Icon::Gear, Icon::Warning, Icon::Drop};
    int y = 6;
    for (int si = 0; si < 5; si++) {
      const int sz = sizes[si];
      char lbl[8];
      snprintf(lbl, sizeof(lbl), "%d", sz);
      p.text(Rect(4, y, 20, sz), lbl, FONT_TINY, TEXT_FAINT);
      for (int i = 0; i < 6; i++)
        drawIcon(p, icons[i], static_cast<int16_t>(46 + i * 40), static_cast<int16_t>(y + sz / 2),
                 static_cast<int16_t>(sz), i % 2 ? INFO : TEXT);
      y += sz + 6;
    }
    // Icons on coloured badges and cards
    widgets::iconBadge(p, 40, 206, 40, Icon::Warning, ALARM, ALARM_BG);
    widgets::iconBadge(p, 90, 206, 40, Icon::Check, RUN, RUN_BG);
    widgets::iconBadge(p, 140, 206, 40, Icon::Bell, WARN, WARN_BG);
    widgets::iconBadge(p, 190, 206, 40, Icon::Info, INFO, INFO_BG);
    widgets::iconBadge(p, 240, 206, 40, Icon::Bolus, INK, ACCENT);
  }, {}, true);
  g_ui.setRoot(&s);
  shot("03_icon_sizes");
  g_ui.setRoot(nullptr);
}

// Service icons at list size next to their meaning: are they recognisable?
void serviceIcons() {
  MockScreen s("Symbole im Menü", [](Painter& p, const Rect& body) {
    const Icon icons[10] = {Icon::Syringe, Icon::Scale, Icon::Gripper, Icon::Volume, Icon::Prime,
                            Icon::Motor, Icon::Keypad, Icon::Chip, Icon::Gauge, Icon::Rate};
    const char* names[10] = {"Spritze", "Kraftsensor", "Greifarme", "Volumen/cm", "Füllen",
                             "Motor", "Tasten", "Systeminfo", "Druck", "Rate"};
    for (int i = 0; i < 10; i++) {
      const int col = i % 2, row = i / 2;
      const int x = body.x + 14 + col * 132, y = body.y + 4 + row * 35;
      drawIcon(p, icons[i], static_cast<int16_t>(x + 10), static_cast<int16_t>(y + 17), 20, INFO);
      p.text(Rect(x + 28, y, 100, 34), names[i], FONT_BODY, TEXT);
    }
  });
  setStatus(StatusMode::Service);
  g_ui.setRoot(&s);
  shot("38_service_icons");
  setStatus(StatusMode::None);
  g_ui.setRoot(nullptr);
}

// Every font with umlauts, sharp s, degree, micro, the decimal comma and an ellipsis.
void fontSheet() {
  MockScreen s("Schriften äöü ÄÖÜ ß", [](Painter& p, const Rect& body) {
    const int x = body.x + MARGIN;
    int y = body.y + 2;
    const GFXfont* fonts[5] = {FONT_BODY, FONT_LABEL, FONT_TITLE, FONT_VALUE, FONT_HERO};
    const char* texts[5] = {"Übernehmen, 37 °C, 5 µl ± 1",
                            "Zurücksetzen … „Ja“",
                            "Läuft – Änderung",
                            "12,5 ml/h Öl",
                            "999,9 Äß"};
    const int16_t right = static_cast<int16_t>(body.right() - MARGIN);
    for (int i = 0; i < 5; i++) {
      // Room above the cap height for the dots of Ä Ö Ü.
      const int16_t accent = static_cast<int16_t>(p.capHeight(fonts[i]) / 5 + 1);
      const int16_t base = static_cast<int16_t>(y + accent + p.capHeight(fonts[i]));
      p.textAt(static_cast<int16_t>(x), base, texts[i], fonts[i], TEXT);
      // Shortened with "..." without splitting an umlaut, next to the bold 9 pt row.
      if (i == 1) p.text(Rect(right - 76, y + 2, 76, base - y), "Einstellungen zurücksetzen", FONT_BODY, INFO, Align::Right);
      if (i == 4) {  // FONT_TINY maps the German letters to CP437
        p.textAt(right, static_cast<int16_t>(base - 12), "Tiny:", FONT_TINY, TEXT_DIM, Align::Right);
        p.textAt(right, base, "äöü ß 37°", FONT_TINY, TEXT_DIM, Align::Right);
      }
      y = base + p.descent(fonts[i]) + 2;
    }
  });
  g_ui.setRoot(&s);
  shot("39_fonts");
  g_ui.setRoot(nullptr);
}

// All umlauts and the sharp s in every font, the built-in CP437 font last.
void umlautSheet() {
  MockScreen s("Umlaute: Größe, Übermaß", [](Painter& p, const Rect& body) {
    const int x = body.x + MARGIN;
    int y = body.y + 4;
    const GFXfont* fonts[5] = {FONT_BODY, FONT_LABEL, FONT_TITLE, FONT_VALUE, FONT_HERO};
    const char* texts[5] = {"äöü ÄÖÜ ß  Schließen, Größe", "äöü ÄÖÜ ß  Übernehmen", "äöü ÄÖÜ ß  Töne",
                            "äöü ÄÖÜ ß", "äöüß ÄÖÜ"};
    for (int i = 0; i < 5; i++) {
      // Room above the cap height for the dots of Ä Ö Ü.
      const int16_t accent = static_cast<int16_t>(p.capHeight(fonts[i]) / 5 + 1);
      const int16_t base = static_cast<int16_t>(y + accent + p.capHeight(fonts[i]));
      p.textAt(static_cast<int16_t>(x), base, texts[i], fonts[i], i == 4 ? INFO : TEXT);
      if (i == 3) {  // the built-in font next to the 18 pt row
        const int16_t r = static_cast<int16_t>(body.right() - MARGIN);
        p.textAt(r, static_cast<int16_t>(base - 12), "Tiny:", FONT_TINY, TEXT_DIM, Align::Right);
        p.textAt(r, base, "äöü ÄÖÜ ß", FONT_TINY, TEXT_DIM, Align::Right);
      }
      y = base + p.descent(fonts[i]) + 3;
    }
  });
  g_ui.setRoot(&s);
  shot("40_umlauts");
  g_ui.setRoot(nullptr);
}

// Status bars, stacked into one frame (rows 0..29 of each rendered frame): every mode, then every
// power badge.
struct StatusVariant {
  StatusMode mode;
  StatusAlarm alarm;
  StatusPowerInfo power;
  bool muted;
  const char* title;
};

void statusSheet(const StatusVariant* v, const char* name) {
  static uint16_t sheet[280 * 240];
  for (int i = 0; i < 8; i++) {
    MockScreen s(v[i].title, [](Painter&, const Rect&) {});
    setStatus(v[i].mode, v[i].alarm, v[i].power, v[i].muted);
    g_ui.setRoot(&s);
    atStep(RUN_ANIM_MS, static_cast<uint32_t>(i));
    if (v[i].alarm == StatusAlarm::High) atStep(ALARM_FLASH_MS, 0);
    g_ui.redraw();
    memcpy(&sheet[i * 30 * 280], canvasBuf(), 30 * 280 * 2);
    g_ui.setRoot(nullptr);
  }
  memcpy(canvasBuf(), sheet, sizeof(sheet));
  g_display.push();
  sim::saveFrame(name);
  setStatus(StatusMode::None);
}

void statusSheets() {
  const StatusVariant modes[8] = {
      {StatusMode::None, StatusAlarm::None, pwr(), false, "Spritze einlegen"},
      {StatusMode::Busy, StatusAlarm::None, pwr(PowerBadge::Battery, 73), false, "Bitte warten"},
      {StatusMode::Running, StatusAlarm::None, pwr(PowerBadge::Charging, 99), true, "Infusion läuft"},
      {StatusMode::Paused, StatusAlarm::None, pwr(PowerBadge::Battery, 18, PowerTone::Low), false, "Pausiert"},
      {StatusMode::Service, StatusAlarm::None, pwr(PowerBadge::UsbOnly), false, "Service"},
      {StatusMode::Warning, StatusAlarm::Info, pwr(PowerBadge::Charging, 45), false, "Infusion beendet"},
      {StatusMode::Alarm, StatusAlarm::Medium, pwr(PowerBadge::Battery, 15, PowerTone::Low), true, "Akku schwach"},
      {StatusMode::Alarm, StatusAlarm::High, pwr(PowerBadge::Battery, 4, PowerTone::Critical), false, "Akku leer"},
  };
  statusSheet(modes, "04_status_bars");
  const StatusVariant badges[8] = {
      {StatusMode::None, StatusAlarm::None, pwr(), false, "Netz, Akku voll"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::Charging, 45), false, "Lädt"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::Battery, 100), false, "Akku"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::Battery, 73), false, "Akku"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::Battery, 18, PowerTone::Low), false, "Akku schwach"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::Battery, 6, PowerTone::Critical), false, "Fast leer"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::ChargeFault, 60), false, "Ladefehler"},
      {StatusMode::None, StatusAlarm::None, pwr(PowerBadge::NoBattery), false, "Kein Akku"},
  };
  statusSheet(badges, "04b_power_badges");
}

// Softkey bars with 1 to 3 keys and primary keys, stacked (rows 210..239 of each frame).
void softkeySheet() {
  struct Variant {
    Softkey k[3];
    uint8_t n;
  };
  const Variant v[8] = {
      {{{Key::Ok, "Fertig", true}}, 1},
      {{{Key::Syringe, "Einlegen", true}, {Key::Ok, "Menü"}}, 2},
      {{{Key::Ok, "Menü"}, {Key::StartStop, "Start", true}}, 2},
      {{{Key::Ok, "Menü"}, {Key::Right, "Bolus"}, {Key::StartStop, "Stopp"}}, 3},
      {{{Key::Ok, "Menü"}, {Key::StartStop, "Weiter", true}}, 2},
      {{{Key::Up, "Auswahl", false, Key::Down}, {Key::Ok, "Ändern"}, {Key::StartStop, "Start", true}}, 3},
      {{{Key::Up, "", false, Key::Down}, {Key::Ok, "Speichern", true}, {Key::Left, "Zurück"}}, 3},
      {{{Key::Left, "Fahren", false, Key::Right}, {Key::Up, "Tempo", false, Key::Down}, {Key::Syringe, "Startpos."}}, 3},
  };
  static uint16_t sheet[280 * 240];
  for (int i = 0; i < 8; i++) {
    // A screen with these softkeys
    struct Keys : public Screen {
      const Variant* v;
      const char* title() const override { return ""; }
      void draw(Painter&, const Rect&) override {}
      uint8_t softkeys(Softkey* out, uint8_t max) const override {
        uint8_t n = 0;
        for (; n < v->n && n < max; n++) out[n] = v->k[n];
        return n;
      }
    } ks;
    ks.v = &v[i];
    g_ui.setRoot(&ks);
    g_ui.redraw();
    memcpy(&sheet[i * 30 * 280], canvasBuf() + 210 * 280, 30 * 280 * 2);
    g_ui.setRoot(nullptr);
  }
  memcpy(canvasBuf(), sheet, sizeof(sheet));
  g_display.push();
  sim::saveFrame("05_softkey_bars");
}

// --- Generic screens -----------------------------------------------------------------------

ValueEditScreen g_edit;
ChoiceScreen g_choice;
DialogScreen g_dialog;

bool g_keyClick = true;
bool g_infoBeeps = false;
float g_bolusRate = 600;
float g_nearEnd = 3;
uint8_t g_level = 1;
bool g_infusing = false;
const char* const LEVELS[] = {"Niedrig", "Mittel", "Hoch"};
char g_rateText[16];

void fmtHmmValue(char* buf, size_t n, float v) { fmtHmm(buf, n, static_cast<uint32_t>(v + 0.5f)); }

void menus() {
  MenuScreen::setShared(&g_edit, &g_choice, &g_dialog);
  static MenuScreen sound("Töne");
  sound.toggle(Icon::Keypad, "Tastenklick", [] { return g_keyClick; }, [](bool on) { g_keyClick = on; })
      .toggle(Icon::Bell, "Hinweistöne", [] { return g_infoBeeps; }, [](bool on) { g_infoBeeps = on; })
      .action(Icon::Speaker, "Ton testen", [] { g_ui.toast("Piep", INFO, 0, Icon::Speaker); });
  static MenuScreen service("Service");
  static MenuScreen menu("Menü");
  menu.submenu(Icon::Syringe, "Spritze entnehmen", &sound)
      .action(Icon::Rate, "Rate ändern", [] {}, [] { return fmtRate(g_rateText, sizeof(g_rateText), 12.5f); })
      .when([] { return g_infusing; })
      .action(Icon::Bolus, "Bolus", [] {})
      .when([] { return g_infusing; })
      .action(Icon::Prime, "Leitung füllen", [] {})
      .when([] { return !g_infusing; })
      .choice(Icon::Gauge, "Druckalarm", LEVELS, 3, [] { return g_level; }, [](uint8_t i) { g_level = i; })
      .value(Icon::Bolus, "Bolusrate",
             [] {
               ValueEditScreen::Spec s;
               s.title = "Bolusrate";
               s.value = g_bolusRate;
               s.min = 50;
               s.max = 1200;
               s.step = 10;
               s.unit = "ml/h";
               return s;
             },
             [](float v) { g_bolusRate = v; })
      .value(Icon::Clock, "Voralarm vor Ende",
             [] {
               ValueEditScreen::Spec s;
               s.title = "Voralarm";
               s.value = g_nearEnd;
               s.min = 1;
               s.max = 30;
               s.unit = "min";
               s.offLabel = "Aus";
               s.offValue = 0;
               return s;
             },
             [](float v) { g_nearEnd = v; })
      .submenu(Icon::Speaker, "Töne", &sound)
      .detail([] { return g_infoBeeps ? "Alle" : "Nur Alarme"; })
      .toggle(Icon::Keypad, "Tastenklick", [] { return g_keyClick; }, [](bool on) { g_keyClick = on; })
      .submenu(Icon::Wrench, "Service & Kalibrierung", &service)
      .when([] { return !g_infusing; })
      .confirm("Service & Kalibrierung",
               "Diese Einstellungen sind für Einrichtung und Wartung. Falsche Werte können die "
               "Pumpe ungenau machen. Fortfahren?")
      .action(Icon::Info, "Geräteinfo", [] {});

  setStatus(StatusMode::None);
  g_ui.setRoot(&menu);
  shot("06_menu");
  for (int i = 0; i < 5; i++) key(Key::Down);
  shot("07_menu_scrolled");
  for (int i = 0; i < 3; i++) key(Key::Down);
  shot("08_menu_end");
  // Infusing: other items, service hidden
  g_infusing = true;
  setStatus(StatusMode::Running);
  menu.resetSelection();
  key(Key::Down);
  atStep(RUN_ANIM_MS, 1);
  shot("09_menu_infusing");
  g_infusing = false;
  setStatus(StatusMode::None);

  // Value editors
  ValueEditScreen::Spec rate;
  rate.title = "Rate";
  rate.value = 12.5f;
  rate.min = 0.1f;
  rate.max = 999.9f;
  rate.stepFn = ValueEditScreen::rateStep;
  rate.decimals = ValueEditScreen::AUTO_DECIMALS;
  rate.unit = "ml/h";
  g_edit.open(g_ui, rate, [](float) {});
  shot("10_value_rate");
  // Hold Up for 3.5 s: x1, x10, x100
  key(Key::Up);
  for (int i = 0; i < 30; i++) {
    sim::advance(120);
    key(Key::Up, KeyAction::Repeat);
  }
  shot("11_value_rate_held");
  key(Key::Left);

  ValueEditScreen::Spec time;
  time.title = "Zeit";
  time.value = 65;
  time.min = 1;
  time.max = 99 * 60 + 59;
  time.stepFn = ValueEditScreen::minuteStep;
  time.format = fmtHmmValue;
  time.clock = true;
  time.unit = "";
  time.okLabel = "Fertig";
  g_edit.open(g_ui, time, [](float) {});
  shot("12_value_time");
  key(Key::Left);

  // "Ganze Spritze" is one stop past the maximum: the knob sits at the right (full) end.
  ValueEditScreen::Spec vol;
  vol.title = "Volumen";
  vol.value = 38.2f;
  vol.min = 0.1f;
  vol.max = 38.2f;
  vol.stepFn = ValueEditScreen::volumeStep;
  vol.decimals = ValueEditScreen::AUTO_DECIMALS;
  vol.unit = "ml";
  vol.offLabel = "Ganze Spritze";
  vol.offValue = 1000;
  vol.okLabel = "Fertig";
  g_edit.open(g_ui, vol, [](float) {});
  key(Key::Up);  // past the maximum: the off stop
  shot("13_value_whole_syringe");
  key(Key::Left);

  // Choice
  g_ui.setRoot(&menu);
  menu.resetSelection();
  key(Key::Down);
  key(Key::Down);
  key(Key::Ok);
  key(Key::Down);
  shot("14_choice");
  key(Key::Left);

  // Dialogs
  Dialog d1;
  d1.icon = Icon::Syringe;
  d1.color = INFO;
  d1.title = "Spritze entnehmen?";
  d1.message = "Die Greifarme öffnen sich, dann kann die Spritze entnommen werden.";
  d1.okLabel = "Entnehmen";
  g_dialog.open(g_ui, d1);
  shot("15_dialog");
  key(Key::Left);
  // Service entry through the menu item (confirm)
  menu.resetSelection();
  for (int i = 0; i < 7; i++) key(Key::Down);
  key(Key::Ok);
  shot("16_dialog_long");
  key(Key::Left);
  Dialog d3;
  d3.icon = Icon::Warning;
  d3.color = ALARM;
  d3.title = "Spritze freigeben?";
  d3.message = "Der Motor wurde gestoppt. Wenn Sie die Spritze behalten, bleibt die Infusion pausiert.";
  d3.okLabel = "Freigeben";
  d3.backLabel = "Behalten";
  g_dialog.open(g_ui, d3);
  shot("17_dialog_alarm");
  key(Key::Left);

  // Toast over the menu
  menu.resetSelection();
  key(Key::Down);
  key(Key::Down);
  g_ui.toast("Einstellungen gespeichert", RUN, 0, Icon::Check);
  shot("18_toast");
  g_ui.clearToast();
  g_ui.toast("Start nicht möglich: keine Spritze", WARN, 0, Icon::Warning);
  shot("19_toast_warn");
  g_ui.clearToast();
}

// --- Widget sheets -------------------------------------------------------------------------

void syringeSheet() {
  MockScreen s("Spritze (Widget)", [](Painter& p, const Rect& body) {
    const float fills[] = {0, 0.3f, 0.75f, 1.0f, -1, 0.6f};
    const char* names[] = {"leer", "0,3", "0,75", "voll", "unbekannt", "pausiert"};
    for (int i = 0; i < 6; i++) {
      const int col = i % 2, row = i / 2;
      const Rect r(body.x + 8 + col * 134, body.y + 6 + row * 58, 126, 40);
      widgets::syringe(p, r, fills[i], i == 5 ? INFO : (i == 3 ? RUN : INFO), i == 5);
      p.text(Rect(r.x, r.bottom() + 1, r.w, 14), names[i], FONT_TINY, TEXT_DIM, Align::Center);
    }
  });
  g_ui.setRoot(&s);
  shot("20_syringes");

  MockScreen big("Spritze groß", [](Painter& p, const Rect& body) {
    widgets::syringe(p, Rect(body.x + 12, body.y + 14, 256, 70), 0.62f, INFO);
    widgets::syringe(p, Rect(body.x + 12, body.y + 100, 256, 70), -1, INFO);
  });
  g_ui.setRoot(&big);
  shot("21_syringe_large");
  g_ui.setRoot(nullptr);
}

void gaugeSheet() {
  MockScreen s("Anzeigen und Felder", [](Painter& p, const Rect& body) {
    const int x = body.x + MARGIN;
    p.text(Rect(x, body.y + 2, 80, 16), "Druck", FONT_BODY, TEXT_DIM);
    widgets::pressureGauge(p, Rect(x + 84, body.y + 6, 166, 10), 0.32f, GaugeState::Normal);
    widgets::pressureGauge(p, Rect(x + 84, body.y + 24, 166, 10), 0.72f, GaugeState::Warning);
    widgets::pressureGauge(p, Rect(x + 84, body.y + 42, 166, 10), 1.1f, GaugeState::Alarm);
    p.text(Rect(x, body.y + 20, 80, 16), "Warnung", FONT_TINY, TEXT_FAINT);
    p.text(Rect(x, body.y + 38, 80, 16), "Alarm", FONT_TINY, TEXT_FAINT);
    char b1[16], b2[16];
    widgets::infoCell(p, Rect(x, body.y + 60, 125, 54), "Restzeit", fmtDuration(b1, sizeof(b1), 5100), "");
    widgets::infoCell(p, Rect(x + 135, body.y + 60, 125, 54), "Restvolumen", fmtVolumeNum(b2, sizeof(b2), 17.8f), "ml");
    widgets::banner(p, Rect(x, body.y + 120, 260, 26), Icon::Pause, "Pausiert", INK, WARN);
    widgets::labelBar(p, Rect(x, body.y + 152, 146, 22), "Spritze 50 ml", Icon::Syringe);
    widgets::progressBar(p, Rect(x + 156, body.y + 152, 104, 8), 0.42f, RUN);
    widgets::busyBar(p, Rect(x + 156, body.y + 166, 104, 8), 0.35f);
  });
  g_ui.setRoot(&s);
  shot("22_gauges_cells");

  MockScreen rows("Listenzeilen", [](Painter& p, const Rect& body) {
    const int w = body.w - 16;
    widgets::listRow(p, Rect(8, body.y, w, ROW_H), Icon::Gauge, "Druckalarm", "Mittel", false, widgets::RowKind::Value);
    widgets::listRow(p, Rect(8, body.y + 36, w, ROW_H), Icon::Speaker, "Töne", "Nur Alarme", true, widgets::RowKind::Submenu);
    widgets::listRow(p, Rect(8, body.y + 72, w, ROW_H), Icon::Keypad, "Tastenklick", nullptr, false, widgets::RowKind::Toggle, true);
    widgets::listRow(p, Rect(8, body.y + 108, w, ROW_H), Icon::Prime, "Leitung füllen (nur mit Spritze)", nullptr, false,
                     widgets::RowKind::Plain, false, false);
    widgets::listRow(p, Rect(8, body.y + 144, w, ROW_H), Icon::Clock, "Eine sehr lange Beschriftung, die gekürzt wird",
                     "Langer Wert", false, widgets::RowKind::Value, false, true, nullptr, false);
  });
  g_ui.setRoot(&rows);
  shot("23_list_rows");
  g_ui.setRoot(nullptr);
}

// --- Main screen mock-ups ------------------------------------------------------------------

void mainRunning(Painter& p, const Rect& body, bool paused) {
  char b1[16], b2[16], b3[16];
  const int x = body.x + MARGIN;
  if (paused) widgets::banner(p, Rect(x, body.y + 6, 260, 26), Icon::Pause, "Pausiert – Start drücken", INK, WARN);
  else widgets::labelBar(p, Rect(x, body.y + 6, 260, 26), "Spritze 50 ml", Icon::Syringe);
  // Rate block
  p.text(Rect(x + 4, body.y + 38, 120, 18), "Rate", FONT_BODY, TEXT_DIM);
  const uint16_t rc = paused ? TEXT_FAINT : TEXT;
  const int16_t base = static_cast<int16_t>(body.y + 92);
  p.textAt(static_cast<int16_t>(x + 2), base, fmtRateNum(b1, sizeof(b1), 12.5f), FONT_HERO, rc);
  p.textAt(static_cast<int16_t>(x + 4), static_cast<int16_t>(base + 20), "ml/h", FONT_LABEL, TEXT_DIM);
  // Syringe with content and pressure on the right
  const Rect syr(x + 150, body.y + 42, 110, 34);
  widgets::syringe(p, syr, 0.62f, paused ? INFO : RUN, paused);
  p.text(Rect(syr.x, syr.bottom() + 4, syr.w, 16), fmtVolume(b2, sizeof(b2), 31.0f), FONT_LABEL, TEXT, Align::Center);
  drawIcon(p, Icon::Gauge, static_cast<int16_t>(syr.x + 7), static_cast<int16_t>(body.y + 112), 14, TEXT_DIM);
  widgets::pressureGauge(p, Rect(syr.x + 20, body.y + 108, syr.w - 20, 8), 0.28f, GaugeState::Normal);
  // Info cells
  widgets::infoCell(p, Rect(x, body.y + 124, 127, 52), "Restzeit", fmtDuration(b3, sizeof(b3), 5100), "", TEXT, FONT_TITLE);
  widgets::infoCell(p, Rect(x + 133, body.y + 124, 127, 52), "Restvolumen", fmtVolumeNum(b1, sizeof(b1), 17.8f), "ml", TEXT,
                    FONT_TITLE);
}

void mockups() {
  setStatus(StatusMode::Running);
  MockScreen running("Infusion läuft", [](Painter& p, const Rect& b) { mainRunning(p, b, false); },
                     {{Key::Ok, "Menü"}, {Key::Right, "Bolus"}, {Key::StartStop, "Stopp"}});
  g_ui.setRoot(&running);
  atStep(RUN_ANIM_MS, 2);
  shot("24_main_running");
  // The next chevron step through update(): only the status bar is redrawn and pushed.
  const uint32_t full = g_ui.frames(), part = g_ui.statusFrames();
  sim::advance(RUN_ANIM_MS);
  g_ui.update();
  sim::saveFrame("24b_main_running_anim");
  printf("anim step: %u full, %u status-only frames\n", static_cast<unsigned>(g_ui.frames() - full),
         static_cast<unsigned>(g_ui.statusFrames() - part));

  setStatus(StatusMode::Paused);
  MockScreen paused("Pausiert", [](Painter& p, const Rect& b) { mainRunning(p, b, true); },
                    {{Key::Ok, "Menü"}, {Key::StartStop, "Weiter", true}});
  g_ui.setRoot(&paused);
  shot("25_main_paused");

  setStatus(StatusMode::None);
  MockScreen ready("Bereit", [](Painter& p, const Rect& body) {
    char b1[16], b2[16], b3[16], b4[16];
    const int x = body.x + MARGIN;
    widgets::labelBar(p, Rect(x, body.y + 6, 260, 26), "Spritze 50 ml", Icon::Syringe);
    widgets::syringe(p, Rect(x + 4, body.y + 42, 170, 46), 0.76f, INFO);
    p.text(Rect(x + 184, body.y + 40, 76, 18), "Inhalt", FONT_BODY, TEXT_DIM);
    widgets::valueWithUnit(p, static_cast<int16_t>(x + 184), static_cast<int16_t>(body.y + 82),
                           fmtVolumeNum(b4, sizeof(b4), 38.2f), FONT_TITLE, TEXT, "ml", FONT_BODY, TEXT_DIM);
    const Rect card(x, body.y + 98, 260, 76);
    widgets::card(p, card);
    const char* caps[3] = {"Volumen", "Dauer", "Rate"};
    const char* vals[3] = {fmtVolume(b1, sizeof(b1), 20), fmtDuration(b2, sizeof(b2), 3600), fmtRate(b3, sizeof(b3), 20)};
    const Rect rows = card.inset(12, 4);
    for (int i = 0; i < 3; i++) {
      const Rect rr = rows.row(i, 3);
      p.text(rr, caps[i], FONT_BODY, TEXT_DIM);
      p.text(rr, vals[i], FONT_LABEL, INFO, Align::Right);
    }
  }, {{Key::Ok, "Menü"}, {Key::StartStop, "Start", true}});
  g_ui.setRoot(&ready);
  shot("26_main_ready");

  MockScreen empty("Keine Spritze", [](Painter& p, const Rect& body) {
    drawIcon(p, Icon::ArrowDown, body.cx(), static_cast<int16_t>(body.y + 26), 28, ACCENT);
    widgets::syringe(p, Rect(body.x + 50, body.y + 46, 180, 40), 0, INFO, true);
    p.text(Rect(body.x, body.y + 98, body.w, 26), "Spritze einlegen", FONT_TITLE, TEXT, Align::Center);
    p.textBox(Rect(body.x + 20, body.y + 132, body.w - 40, 44), "Bitte die Spritzentaste drücken.", FONT_BODY,
              TEXT_DIM, Align::Center);
  }, {{Key::Syringe, "Einlegen", true}, {Key::Ok, "Menü"}});
  g_ui.setRoot(&empty);
  shot("27_main_no_syringe");

  setStatus(StatusMode::Alarm, StatusAlarm::High);
  MockScreen alarm("Alarm", [](Painter& p, const Rect& body) {
    const Rect c = widgets::titledCard(p, Rect(body.x + MARGIN, body.y + 8, 260, 164), Icon::Warning, "Druckalarm", ALARM, true);
    const int16_t h = p.textBox(c, "Die Leitung ist vermutlich verstopft.", FONT_BODY, TEXT);
    p.textBox(Rect(c.x, c.y + h + 10, c.w, c.h - h - 10), "Schlauch, Klemmen und Nadel prüfen, dann Start drücken.",
              FONT_BODY, TEXT_DIM);
  }, {{Key::Ok, "Quittieren", true}});
  g_ui.setRoot(&alarm);
  atStep(ALARM_FLASH_MS, 0);
  shot("28_alarm_high");
  atStep(ALARM_FLASH_MS, 1);
  shot("29_alarm_high_flash");

  setStatus(StatusMode::Alarm, StatusAlarm::Medium);
  MockScreen medium("Alarm", [](Painter& p, const Rect& body) {
    const Rect c =
        widgets::titledCard(p, Rect(body.x + MARGIN, body.y + 8, 260, 164), Icon::Clock, "Infusion fast beendet", WARN, true);
    p.textBox(c, "Noch etwa 3 min.", FONT_BODY, TEXT);
  }, {{Key::Ok, "Quittieren", true}});
  g_ui.setRoot(&medium);
  shot("30_alarm_medium");

  setStatus(StatusMode::None);
  MockScreen done("Bereit", [](Painter& p, const Rect& body) {
    widgets::iconBadge(p, body.cx(), static_cast<int16_t>(body.y + 46), 56, Icon::Check, RUN, RUN_BG);
    p.text(Rect(body.x, body.y + 84, body.w, 28), "Infusion beendet", FONT_TITLE, TEXT, Align::Center);
    p.text(Rect(body.x, body.y + 116, body.w, 22), "20,0 ml in 1 h 00 min", FONT_BODY, TEXT_DIM, Align::Center);
  }, {{Key::Ok, "Fertig", true}});
  g_ui.setRoot(&done);
  shot("31_complete");

  // Loading wizard
  setStatus(StatusMode::None);
  MockScreen insert("Einlegen", [](Painter& p, const Rect& body) {
    widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 12), 3, 0);
    drawIcon(p, Icon::ArrowDown, body.cx(), static_cast<int16_t>(body.y + 36), 22, ACCENT);
    widgets::syringe(p, Rect(body.x + 60, body.y + 52, 160, 36), 0.7f, INFO);
    p.text(Rect(body.x, body.y + 98, body.w, 26), "In die Halterung legen", FONT_TITLE, TEXT, Align::Center);
    p.textBox(Rect(body.x + 24, body.y + 130, body.w - 48, 46), "Der Rand der Spritze kommt in den Schlitz.", FONT_BODY,
              TEXT_DIM, Align::Center);
  }, {{Key::Left, "Abbrechen"}});
  g_ui.setRoot(&insert);
  shot("32_wizard_insert");

  MockScreen detected("Einlegen", [](Painter& p, const Rect& body) {
    widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 12), 3, 0);
    widgets::iconBadge(p, body.cx(), static_cast<int16_t>(body.y + 54), 52, Icon::Check, RUN, RUN_BG);
    p.text(Rect(body.x, body.y + 90, body.w, 26), "Spritze erkannt", FONT_TITLE, TEXT, Align::Center);
    p.textBox(Rect(body.x + 24, body.y + 122, body.w - 48, 50), "Bitte loslassen. Gleich wird der Kolben gesucht.",
              FONT_BODY, TEXT_DIM, Align::Center);
  }, {{Key::Left, "Abbrechen"}});
  g_ui.setRoot(&detected);
  shot("33_wizard_detected");

  setStatus(StatusMode::Busy);
  MockScreen busy("Einlegen", [](Painter& p, const Rect& body) {
    widgets::stepDots(p, body.cx(), static_cast<int16_t>(body.y + 12), 3, 2);
    widgets::syringe(p, Rect(body.x + 60, body.y + 38, 160, 36), 0.7f, INFO);
    p.text(Rect(body.x, body.y + 88, body.w, 26), "Kolben wird gesucht", FONT_TITLE, TEXT, Align::Center);
    widgets::busyBar(p, Rect(body.x + 60, body.y + 126, 160, 8), 0.4f);
    p.text(Rect(body.x, body.y + 144, body.w, 20), "Bitte warten.", FONT_BODY, TEXT_DIM, Align::Center);
  }, {{Key::StartStop, "Stopp"}});
  g_ui.setRoot(&busy);
  atStep(BUSY_ANIM_MS, 1);
  shot("34_wizard_busy");

  // Program screen
  setStatus(StatusMode::None);
  MockScreen program("Einstellen", [](Painter& p, const Rect& body) {
    char b1[16], b2[16], b3[16];
    const Rect area(body.x + MARGIN, body.y + 6, 260, body.h - 12);
    widgets::valueCard(p, area.row(0, 3, 6), Icon::Volume, "Volumen", fmtVolumeNum(b1, sizeof(b1), 20), "ml", false);
    widgets::valueCard(p, area.row(1, 3, 6), Icon::Clock, "Dauer", fmtDuration(b2, sizeof(b2), 3600), "", true);
    widgets::valueCard(p, area.row(2, 3, 6), Icon::Rate, "Rate", fmtRateNum(b3, sizeof(b3), 20), "ml/h", false, "berechnet",
                       INFO);
  }, {{Key::Up, "Auswahl", false, Key::Down}, {Key::Ok, "Ändern"}, {Key::StartStop, "Start", true}});
  g_ui.setRoot(&program);
  shot("35_program");

  // Splash (full screen): progress, power badge in the corner (drawn by the ScreenManager)
  MockScreen splash("", [](Painter& p, const Rect&) {
    drawIcon(p, Icon::Syringe, 140, 50, 48, INFO);
    p.text(Rect(0, 78, 280, 28), "DIY Perfusor", FONT_TITLE, TEXT, Align::Center);
    p.text(Rect(0, 106, 280, 18), "Version 0.4.0", FONT_BODY, TEXT_DIM, Align::Center);
    widgets::progressBar(p, Rect(60, 140, 160, 6), 0.4f, INFO);
    p.text(Rect(0, 156, 280, 20), "Wird gestartet …", FONT_BODY, TEXT_DIM, Align::Center);
  }, {}, true);
  g_ui.setRoot(&splash);
  shot("36_splash");

  // Fault card
  MockScreen fault("Störung", [](Painter& p, const Rect& body) {
    const Rect c = widgets::titledCard(p, Rect(body.x + MARGIN, body.y + 8, 260, 164), Icon::Motor, "Antriebsfehler", ALARM);
    const int16_t h = p.textBox(c, "Der Antrieb hat die Startposition nicht erreicht.", FONT_BODY, TEXT);
    p.textBox(Rect(c.x, c.y + h + 8, c.w, c.h - h - 8), "Bitte erneut versuchen, sonst Service informieren (E23).",
              FONT_BODY, TEXT_DIM);
  }, {{Key::Ok, "Menü"}, {Key::Right, "Erneut", true}});
  setStatus(StatusMode::Alarm);
  g_ui.setRoot(&fault);
  shot("37_fault");
  g_ui.setRoot(nullptr);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc > 1) sim::setOutDir(argv[1]);
  g_display.begin();
  g_ui.begin(g_display);
  g_ui.setStatusProvider([](StatusInfo& s) { s = g_status; });

  iconSheet("01_icons_a", 1, 24);
  iconSheet("02_icons_b", 25, 24);
  iconSizes();
  statusSheets();
  softkeySheet();
  menus();
  syringeSheet();
  gaugeSheet();
  mockups();
  serviceIcons();
  fontSheet();
  umlautSheet();
  printf("gallery: %u frames rendered, %u nested shapes\n", static_cast<unsigned>(g_ui.frames()),
         static_cast<unsigned>(Shape::nestingErrors()));
  return Shape::nestingErrors() ? 1 : 0;
}
