# DIY Perfusor firmware 1.0 – design

This document describes the firmware as implemented: the operating concept, the screens, the pump
state machine, the power management and the module interfaces. Code and comments are English,
**display texts are German** (section 1.5).

- **0.3** (2026-10-05/06): the rework of the user interface and the pump state machine for the first
  electronics (v1: Adafruit TMC2209, 12 V adapter, keys at the Pico, settings in the flash). 0.3.1 is
  kept as the Git tag `fw-0.3.1` and in `legacy/firmware_0.3.1/`.
- **0.4** (2026-10-22): the carrier board v2 (`pcb/Plan_Carrier_v2.md`): battery (3S LiPo) with
  charger and power path, on/off controller LTC2955, port expander TCA9555 (keys, status signals),
  INA226 (battery current), FRAM, external watchdog STWD100, power-fail alarm. Only v2 is supported.
  New on the screen: the power badge at the top right on every screen, the infusion wizard with the
  summary "Überprüfen" before every start, plain user texts with service codes, the hidden service
  menu, the charge display and the switch-off.
- **1.0.0 UX & Safety Review** (`UX_REVIEW_v1.0.0.md`): medical-device UX and visual overhaul:
  two-step resume after high alarms (S1), safer timed bolus ("Bolus Aus", S/S ignored on check,
  conservative 0.5 ml default, S2), resume blocked during occlusion relief (S4), safe `backPrimary`
  defaults and Paused/Running power-off wording (S5), confirmation dialogs on large live rate jumps
  and disabling pressure alarm while infusing (S6), guaranteed Running/Paused state bar + 2-min Audio
  Pause + multi-alarm counter + persistent warning banners (S7), consistent left=back / right=confirm
  softkey order (I1), "Infusionswerte" + "Standard" tags (I2), intuitive off-stop cancel (I3),
  consistent `OK Menü` on empty syringe (I4), PSI pressure unit across the entire UI with all 4
  levels visible without scrolling (I5), discreet 5 s green LED pulse + full key lock in dimmed night
  mode (I6), WCAG contrast & visual polish (V1–V5, P1–P4).

Goals (unchanged since 0.3):

1. The user interface looks and feels like an infusion pump (inspiration: B. Braun Perfusor Space),
   not like a debug tool. A person without a technical background can load a syringe, set up an
   infusion and react to an alarm without reading a manual.
2. Settings are easy to reach (from the main screen: OK -> Menu) and complete. User settings and
   technical service settings are clearly separated; technical causes are named only in the service.
3. The pump logic is a clean state machine without UI code, testable on the PC.
4. Safety behaviour is explicit and consistent (see section 6).

Pins and constants: `src/Pins.h`, `src/Config.h`; the hardware layer of the carrier v2 is in section 7.

---------------------------------------------------------------------------------------------------

## 1. Operating concept

### 1.1 Keys

Front panel: `▲ ▼ ◀ ▶ OK` (control cross), `SYR` (syringe key), `S/S` (Start/Stop, own pin with
interrupt). The same rules hold on every screen:

| Key | Meaning |
|---|---|
| ▲ ▼ | move the selection / change a value (hold = faster) |
| ◀ | back / cancel. **Hold ◀** (not consumed by the screen) = back to the main screen |
| ▶ | open (like OK in lists). On the main screen while infusing: **Bolus** (Running, and Paused unless the pump could not continue, see 3.3) |
| OK | select, confirm. On the main screen: **Menu** |
| S/S | **Start** and **Stop**. Stops every motion immediately (interrupt). When stopped: start/continue the infusion (see 1.3) |
| SYR | load or remove the syringe. During any motion: stop immediately, then ask "Release the syringe?" |
| ⏻ (power key, LTC2955) | switch off: at once, or after the question "Ausschalten?" while an infusion runs or is paused (3.9). Held 5.3 s the LTC2955 cuts the power itself (hard off) |
| ▲ + ▼ held 3 s | in the main menu (no infusion) or in the safe mode: the service warning, then the service menu (3.8). The menu has no service item |

Screens may consume a key for a special purpose (for example hold-to-jog in a service screen); they
then say so in their softkeys. Screens get every key event first; unconsumed events get the global
defaults above (handled in `AppKeys.cpp`). The key chord (`KeyAction::Chord`) goes to the App before
any screen. The six panel keys are read through the port expander; S/S stays on its own Pico pin with
the interrupt, so it works even when the expander fails (notice "Tasten gestört (E60)").

### 1.2 Typical use (happy path)

1. Power on. With JP_AUTOON fitted a cold start with the adapter shows the **charge display** first
   (the power key and the adapter cannot be told apart); the power key starts the pump. Without it the
   pump starts at once. Splash "Wird gestartet …" with a
   progress bar -> main screen "Bitte warten" (grippers open, the head moves to its start position).
2. Main screen "Spritze einlegen" -> press **SYR**.
3. The infusion wizard, three steps with dots at the top: **1 Einlegen**: insert the syringe (the
   flange switch detects it; the spring-loaded clamp holds the barrel by itself, there is nothing to
   close or confirm). "Spritze erkannt – Bitte loslassen", and after `LOAD_SETTLE_MS` the head moves
   to the plunger by itself, touches it gently and the grippers close. "Spritze eingespannt" with
   type and content -> OK. (Priming the line: Menu > Leitung füllen, decided by the user 2026-10-22:
   not part of the wizard.)
4. **2 Infusionswerte** (the program screen): Rate, Volume, Time (enter two, the third is calculated;
   unedited defaults carry a subtle "Standard" tag) -> ▶ "Weiter".
5. **3 Überprüfen**: syringe and content, highlighted rate, volume, time, pressure level with PSI
   threshold, supply ("Netzbetrieb" or "Akku reicht etwa 5 h") -> **S/S** starts. ◀ "Ändern" goes back
   to the values.
6. Main screen while infusing: big rate, pressure (state word and a wide gauge), time left,
   volume left. Green chevrons in the status bar move, the power badge at the top right.
7. End: alarm "Infusion beendet" (delivered, time, bolus share) -> OK "Fertig" -> main screen
   "Bereit" (syringe still loaded, confirmed once). SYR -> remove the syringe.

### 1.3 Start/Stop rules

- While anything moves (infusion, bolus, prime, plunger search, service motion): S/S stops at once
  (interrupt). The pump goes to the safe state of that activity (infusion -> Paused, loading ->
  "Suche angehalten", waiting for OK, prime -> stopped, bolus while Paused -> stopped). S/S in the
  second between "Spritze erkannt" and the automatic search start holds the loading the same way.
- **S/S during a bolus while the infusion runs pauses the whole infusion** (the bolus ends with it;
  decided 2026-10-05). The stop key always means "everything stands still"; continuing the
  infusion needs a second, deliberate S/S. Releasing ▶ (not S/S) is the way to end only the bolus.
  The bolus screen then returns to the main screen, which shows the paused state (it does so
  whenever a running infusion stops while it is open, e.g. after an alarm).
- The pressure relief after an occlusion is a motion too: S/S stops it (the pump stays Paused);
  `Pump::checkStart()` blocks `resume()` while relief is active (S4), and the next S/S once relief
  has finished continues the infusion.
- **Two-step resume after High alarms (S1)**: on `AlarmScreen`, High alarms cannot be resumed in a
  single S/S press — `OK` acknowledges back to `MainScreen` (Paused), and a deliberate second `S/S`
  resumes. Only the Medium `PausedTooLong` reminder offers direct `S/S Weiter`.
- **Night mode dimmed key lock (I6)**: while the display is dimmed in night mode, the first press on
  **any** key (including `S/S`, `SYR`, `⏻`) wakes the display and is functionally ignored so accidental
  touches in the dark cannot pause or disturb an infusion.
- When nothing moves and the pump is Paused: S/S continues the infusion.
- When the pump is Ready with a valid program: S/S opens the summary **"Überprüfen"** (decided by
  the user 2026-10-20: before every start of a new infusion); S/S there starts and the UI returns to
  the main screen. Without a program S/S opens the program screen. A start that would be refused is
  named at once (toast), the warnings that can be confirmed (pressure alarm off, battery too short,
  no battery) come with the start. Continuing after a pause stays one press. **Not from the service
  screens** (key test, force sensor, ...): there S/S only says "Bitte zuerst das Service-Menü
  verlassen." (decided 2026-10-05, safety review).
- Otherwise S/S shows a short hint why it cannot start (no syringe, no power, ...).

### 1.4 Syringe key rules (decided by the user, 2026-10-04)

- No syringe: start the loading wizard.
- Syringe loaded, nothing moving: dialog "Remove the syringe?" -> OK = unloading wizard.
- During any motion (infusing, bolus, prime, plunger search): **stop the motor immediately**, then
  dialog "Release the syringe?". OK = open the grippers and start the unloading wizard,
  ◀ = keep the syringe clamped (the infusion stays Paused).

### 1.5 Language and wording (decided by the user, 2026-10-04)

**Display texts are German, code and comments stay English.** The English texts in this document are
the meaning; the screens show the German wording. Strings are UTF-8 in the source; the fonts cover
Latin-1 (umlauts, ß, °, µ), see 2.3.

Short, friendly sentences in the polite form ("Spritze einlegen.", "Bitte warten."). No internal
terms on user screens (no "Schritte", "Counts", "Servo", "StealthChop", "Flanschschalter",
"Kraftsensor", "Motortreiber", "12 V"). A technical fault says what happened in one plain sentence
and "Bitte Service informieren (E10)."; the cause behind the code is named only in the service menu
(section 9).
Numbers with a **decimal comma**: `5,0 ml/h`, `12,4 ml`. Units: `ml`, `ml/h`, `min`, `h`, `s`,
`PSI` (pressure unit across all user and service screens, converted from internal Newtons via
`PSI = N / (10 · mlPerCm) · 14.5037738` while keeping `SettingsData` v8 in Newtons for binary
compatibility, I5); `mm`, `mA`, `°`, `g` only in service screens. Time: `2 h 05 min`, `45 min`,
`< 1 min`; the time left on the infusion screen and timed bolus to the second: `12 min 05 s`,
`45 s`, `2:05:30 h`.

Glossary (use these words consistently):

| Meaning | German | | Meaning | German |
|---|---|---|---|---|
| Menu | Menü | | Back / Cancel | Zurück / Abbrechen |
| Start / Stop | Start / Stopp | | Continue (resume) | Weiter |
| Pause / Paused | Pause / Pausiert | | Infusing | Infusion läuft |
| Ready | Bereit | | Preparing (title) | Bitte warten |
| Load syringe | Spritze einlegen (title: Einlegen) | | Remove syringe | Spritze entnehmen (title: Entnehmen) |
| Syringe loaded | Spritze eingespannt | | Release syringe | Spritze freigeben |
| Set up infusion | Infusion einstellen (title: Einstellen) | | Prime the line | Leitung füllen (title: Leitung) |
| Rate / Volume / Time | Rate / Volumen / Zeit | | Whole syringe | Ganze Spritze |
| calculated | berechnet | | Time left / Volume left | Restzeit / Restvolumen |
| Delivered | Abgegeben | | Pressure | Druck |
| Bolus | Bolus | | Change rate | Rate ändern |
| Infusion details | Infusionsdaten (title: Infusion) | | End infusion | Infusion beenden |
| Settings | Einstellungen | | Service & calibration | Service |
| About | Geräteinfo | | Pressure alarm | Druckalarm (Niedrig/Mittel/Hoch) |
| Pre-alarm on/off | Voralarm vor Ende | | Pre-alarm time | Voralarm Zeit (title: Voralarm) |
| Pre-alarm tone on/off | Voralarm mit Ton | | Audio pause (alarm) | Ton aus |
| Stop timed bolus | Bolus Aus | | Supply (info screen) | Versorgung |
| Bolus rate | Bolusrate | | Bolus limit (per bolus) | Max. je Bolus |
| Default rate / volume | Standardrate / Standardvolumen | | Sound | Töne |
| Key click / Info beeps | Tastenklick / Hinweistöne | | On / Off | Ein / Aus |
| Change (value) | Ändern | | Set / Save | Übernehmen / Speichern |
| Select | Auswahl | | Done | Fertig |
| Calibration | Kalibrierung | | Force sensor | Kraftsensor |
| Volume per cm | Volumen pro cm | | Empty position | Leerposition |
| Gripper arms | Greifarme | | Tests | Tests |
| Syringe size (nominal volume) | Spritzengröße | | Content unknown | Volumen unbekannt |
| No supply for the drive (alarm) | Keine Stromversorgung (bar: Kein Strom) | | Keep (the syringe clamped) | Behalten |
| Check before the start | Überprüfen | | Battery | Akku |
| On the battery / on mains | Akkubetrieb / Netzbetrieb | | Battery low / almost empty / empty | Akku schwach / Akku fast leer / Akku leer |
| Switch off? | Ausschalten? | | Switching off / Switched off | Wird ausgeschaltet … / Ausgeschaltet |
| Inform the service | Bitte Service informieren (E10) | | Pressure measurement (user word for the force sensor) | Druckmessung |
| Plunger search stopped | Suche angehalten | | Limited (program value) | begrenzt |
| Reset settings / Factory reset | Einstellungen zurücksetzen / Werkseinstellungen | | Yes / No | Ja / Nein |

| Acknowledge (alarm) | Quittieren | | Try again | Erneut (menu: Erneut versuchen) |
| Discard (a measurement) | Verwerfen | | Syringe key (in texts) | Spritzentaste |
| Hold OK/◀ to go back (service tests) | OK halten: Zurück | | Prime (softkey) | Füllen |

Status bar titles fit beside the widest power badge (2.1); the long names above have short titles.
Softkey labels stay short (one word, max. ~9 characters; "Quittieren" and "Einstellen" are the
exceptions): Menü, Zurück, Abbrechen, Start, Stopp, Weiter, Bolus, Füllen, Ändern, Einstellen,
Auswahl, Einlegen, Entnehmen, Freigeben, Behalten, Beenden, Erneut, Fertig, Speichern, Verwerfen,
Ja, Nein. The OK key of the value editor says what happens: **Speichern** for settings (saved at
once), **Fertig** for program values and measurements (nothing is stored yet), **Ändern** for the
rate of a running infusion; the other chip is ◀▶ **Stelle** (the digit), holding ◀ cancels (the
hint "◀ halten: Abbrechen" under the slider; the bolus settings: ◀ **Abbrechen**), and it shows no
▲▼ chip (the value box has the marks). A question whose safe answer is "no" (release the
syringe while infusing, the two resets) has the orange chip on ◀ (`Dialog::backPrimary`).
Texts name the keys by their print: "OK drücken", "Start drücken", "Spritzentaste"; a key in a
sentence on a user screen may be drawn as its chip ("Zum Einstellen [▶] drücken.").
Numbers of one kind keep their decimals on a screen (bolus, prime, infusion details: volumes with
one decimal, two only when the largest volume of the screen is below 1 ml; the bolus rate without
decimals, as in the settings).

---------------------------------------------------------------------------------------------------

## 2. Visual design

Display 280 x 240 (landscape), 1.69" panel with **round corners**: keep text and icons at least 16
px away from the left and right edge in the top and bottom 30 px (`theme::CORNER_SAFE`).

### 2.1 Frame

```
+--------------------------------------------------+  0
| <<<<  Infusing                         [mute][⏻] |  status bar, 30 px
+--------------------------------------------------+ 30
|                                                  |
|                 body, 180 px                     |
|                                                  |
+--------------------------------------------------+ 210
| [OK] Menu     [▶] Bolus      [▶||] Stop          |  softkey bar, 30 px
+--------------------------------------------------+ 240
```

- **Status bar**: left a state indicator, then the screen title (bold). Right: optional state icon
  (`Icon::BellOff` during 2-minute Audio Pause, else `Icon::SpeakerOff` if info beeps are off, else
  `Icon::Moon` when night mode is active during an infusion) and the **power badge** (decided by the
  user 2026-10-20), always at the top right, also on the full-screen screens (splash, notices; not on
  the charge display):
  - on the battery: battery 22 × 11 px with its fill and "73 %" (dim; amber at "Akku schwach", red at
    "Akku fast leer"/"Akku leer");
  - adapter, charging: plug + battery with a light-blue bolt + percent (at most 99 % until the charger
    reports full);
  - adapter, battery full: the plug only;
  - adapter, not charging (whatever the reason): plug + battery + percent; adapter without battery:
    plug + amber battery with a dash;
  - neither adapter nor battery (USB test bench): amber crossed plug.
  On an alarm bar everything takes the bar's text colour. The title never makes room for the badge:
  a title that would be shortened beside the widest badge (charging, muted) gets a shorter name; the
  ScreenManager checks every frame (`titleCuts()`) and the UI preview fails on such a title.
  State indicator: running = 4 green chevrons pointing left (flow towards the needle, they move),
  paused = amber pause bars, alarm = red bell, busy = three pulsing dots, failure = amber triangle,
  service = wrench (every screen below the service menu: menus, editors, dialogs and tools; a tool
  that moves something shows busy dots or chevrons instead), otherwise nothing. High alarm: the
  whole bar is red and flashes; medium alarm: amber bar with dark text. The title is bold; only
  when it does not fit beside the indicators it is drawn regular.
- **Softkey bar**: up to 3 softkeys, consistent order across screens (I1): `◀` Back/Cancel on the
  **LEFT**, primary/confirm (`OK`/`▶`/`S/S`) on the **RIGHT** (on `MainScreen`, `OK Menü` stays left
  and the primary action right). When `softkeys()` returns 0, a screen may supply a calm centered
  `footerHint()` in `TEXT_DIM` (e.g. `"Wartet auf Entnahme …"`, P4). The bar is split into equal
  cells, each cell centred: key chip + label. When the groups do not fit equal cells, the spare space
  goes between them (14 px, down to 8 px); then an ▲▼ chip loses its label, and only then a label is
  shortened. A chip is a small rounded rectangle with the key glyph (triangles for the arrows, "OK",
  a mini syringe for SYR, play/pause for S/S). The primary softkey (e.g. Start) has an orange chip.
- Screens with `fullScreen()` (splash, charge display, notices) draw the whole display themselves;
  the ScreenManager adds the power badge (`Screen::powerCorner()`).

### 2.2 Colours (`ui/Theme.h`)

Dark theme like the Perfusor Space display.

| Token | RGB | Use |
|---|---|---|
| `BG` | 16, 17, 19 | body background |
| `BAR_BG` | 32, 34, 38 | status and softkey bar |
| `SURFACE` | 40, 43, 48 | cards, rows |
| `SURFACE_HI` | 62, 66, 73 | selected row, chips |
| `LINE` | 74, 78, 86 | borders, separators |
| `TEXT` | 245, 246, 247 | main text |
| `TEXT_DIM` | 165, 170, 178 | captions, units |
| `TEXT_FAINT` | 112, 117, 125 | disabled, hints |
| `ACCENT` | 245, 140, 30 | orange: focus, primary action, bolus |
| `INFO` | 140, 205, 240 | light blue: syringe/program label, values in lists |
| `RUN` | 70, 200, 90 | green: running, OK, checks |
| `WARN` | 250, 190, 40 | amber: pre-alarm, paused |
| `ALARM` | 208, 36, 36 | red: alarm headers, stop banners (≥ 4.8:1 contrast with white `TEXT`, V1) |
| `ALARM_TEXT` | 255, 105, 97 | light coral-red: error text and values on dark `BG`/`SURFACE` backgrounds (V1) |

`widgets::onColor(bg)` uses luminance threshold `135` so `RUN` green gets dark `INK` text (8.65:1
instead of 1.98:1, V1). Derived dark tints for card backgrounds (`ALARM_BG`, `WARN_BG`, `RUN_BG`,
`INFO_BG`) are allowed.
Screens use only these names, never raw colours.

### 2.3 Fonts (FreeSans with Latin-1, `src/fonts/*8b.h`)

The fonts are the Adafruit GFX FreeSans fonts extended to Latin-1 (0x20-0xFF) by
`tools/fontconvert/fontconvert.py`: the ASCII glyphs are the unchanged Adafruit glyphs, the extra
glyphs (ä ö ü Ä Ö Ü ß ° µ ± …) are rendered from the same FreeFont source. Include them only from
`ui/Theme.cpp`.

| Token | Font | Use |
|---|---|---|
| `FONT_BODY` | FreeSans9pt8b | lists, instructions, captions |
| `FONT_LABEL` | FreeSansBold9pt8b | titles in bars, labels, small values |
| `FONT_TITLE` | FreeSansBold12pt8b | card titles, medium values |
| `FONT_VALUE` | FreeSansBold18pt8b | values in editors and info cells |
| `FONT_HERO` | FreeSansBold24pt8b | the rate on the main screen, big numbers |
| `FONT_TINY` | built-in 6x8 (CP437) | dense tables (currently only the widget gallery) |

All text functions of `Painter` (draw, width, wrap, truncate) take **UTF-8** and decode it to
Latin-1 glyphs (`GFXcanvas16::write(uint8_t)`). Typographic characters outside Latin-1 are mapped:
`–`/`—` -> `-`, curly quotes -> straight ones, `…` -> `...`; anything else is drawn as `?`.
`FONT_TINY` is the built-in Adafruit font in CP437 mode: ASCII plus ä ö ü Ä Ö Ü ß ° µ ±, mapped
from Latin-1 to their CP437 codes (`glyphFor()` in `ui/Painter.cpp`); other characters are `?`.
Arrows, check marks, bells etc. are vector icons (`ui/Icons`), not characters.

### 2.4 Metrics

`STATUS_H 30`, `SOFTKEY_H 30`, body 180 px, `MARGIN 10` (body side margin), `CORNER_SAFE 16`,
`RADIUS 8` (cards), `ROW_H 36` (menu rows, 5 visible), `GAP 6`.

### 2.5 Widgets (in `ui/Widgets` and `ui/Painter`)

- Text: aligned text in a rect, **word-wrapped text box** (returns used height), text width.
- Shapes: fill, rounded panel, frame, pill.
- `progressBar(rect, fraction, color)`, indeterminate `busyBar(rect, phase)` (moving block).
- `pressureGauge(rect, fraction, state)`: 8–10 segments, green/amber/red zones, with a limit mark;
  unlit segments are a muted tint of their zone (visible on the black body). On the main screen
  while infusing it is 22 px high and as wide as the right column, below "Druck".
- `syringe(rect, fill, color, …)`: horizontal syringe, needle cone on the **left** (as on the pump),
  barrel with liquid fill from the left up to the plunger, plunger rod and thumb plate on the right.
  `fill < 0` = unknown (barrel drawn hatched/empty with "?"). Used on the main screen, in the loading
  wizard and in the about screen.
- `statusBar(...)`, `softkeyBar(...)`, `keyChip(...)`.
- `infoCell(rect, caption, value, unit, color)`: small caption above a value.
- `banner(rect, icon, text, fg, bg)`: one-line coloured strip (e.g. "Paused").
- `listRow(rect, icon, label, detail, selected, kind)`: menu row with icon, label, right-aligned
  detail (value in `INFO`), chevron for submenus, a pill switch for toggles. Selected row:
  `SURFACE_HI` fill with an orange 3 px bar on the left.
- `toast(msg, color, icon, top)`: rounded pill above the softkey bar (two lines in a rounded box
  when long). A screen whose important text sits at the bottom returns `toastOnTop() = true`, then
  the toast appears at the top of the body: the wizards (syringe, empty position, volume per cm),
  the main screen while not infusing (S/S refusals, "Infusion beendet." stay off the program card
  and the instructions; while infusing the top banner matters more) and the program screen when
  the toast is about the Rate row (or the Rate row is selected), never over the row it talks about.
- `titledCard(rect, icon, title, accent)`: card with a header; the title is bold 12 pt, bold 9 pt
  or regular 9 pt, whichever fits first.

### 2.6 Icons (`ui/Icons.h`)

`enum class Icon` drawn with primitives, scalable (`size` = height in px, typical 14–40):
`None, Syringe, Drop, Clock, Gauge, Bell, BellOff, Speaker, SpeakerOff, Plug, PlugOff, Gear, Wrench,
Info, Check, Cross, Warning, Play, Pause, Stop, PlayPause, Home, Bolus, Prime, Lock, Sliders, Scale,
Gripper, Motor, Keypad, Chip, Chevron, Back, Rate, Volume, Power, Reset, List, ArrowDown, Hourglass,
Plus, Minus, Battery, BatteryCharging`. The battery of the badge and of the charge display is the
widget `battery(rect, fraction, color, bolt, boltColor)`.
`void drawIcon(Painter&, Icon, int16_t cx, int16_t cy, int16_t size, uint16_t color)`.

---------------------------------------------------------------------------------------------------

## 3. Screens

All screens live in `src/screens/` (service screens in `src/screens/service/`). Every screen takes
`Context&` in its constructor. The UI never moves the motor during an infusion itself; it calls
`Pump` commands. Service screens may drive the motor directly (only reachable while no syringe is
infusing).

### 3.1 Map

```
Charge display (JP_AUTOON: cold start with the adapter) ─power key─> Splash ─> Main (root)
           ├─ OK ─> Menu
           │    (not infusing)                     (infusing: Running/Paused)
           │    Infusion einstellen*     ─> Program  Rate ändern          ─> value editor
           │    Spritze einlegen/entn.   ─> Syringe  Bolus                ─> Bolus
           │    Leitung füllen*          ─> Prime    Pause / Weiter
           │    Einstellungen            ─> Settings Infusionsdaten       ─> Infusion info
           │    Geräteinfo               ─> About    Druckalarm           ─> choice
           │                                         Hinweis vor Ende     (toggle)
           │                                         Hinweis mit Ton      (toggle, when on)
           │                                         Voralarm vor Ende    ─> value editor (when on)
           │                                         Töne                 ─> Sound menu
           │                                         Infusion beenden     ─> confirm
           │    Akku (always, last item) ─> Battery
           │    ▲+▼ held 3 s (not infusing) ─> warning ─> Service
           │    (* only with a loaded syringe)
           ├─ ▶ (infusing) ─> Bolus;  ▶ (Ready) ─> Program
           ├─ S/S (Ready) ─> Überprüfen ─S/S─> start
           ├─ SYR ─> Syringe wizard (load / remove)
           ├─ ⏻ ─> (infusing: "Ausschalten?") ─> Wird ausgeschaltet …
           └─ alarms ─> Alarm screen (pushed automatically on top of anything)

Wizard: Syringe (1) ─OK─> Program "Hauptmenü" (2) ─▶─> Überprüfen (3) ─S/S─> Main
```

The menu is **one** `MenuScreen` whose items have visibility conditions, so it adapts to the pump
state. The service has no menu item (3.8).

### 3.2 Screens and classes

| Class | File | Purpose |
|---|---|---|
| `SplashScreen(Context&)` | screens/SplashScreen | full screen: name, version, progress bar "Wird gestartet …" while the self check runs (settings, display, motor driver, force sensor, drive supply; results in the serial log). A problem is one plain sentence with its code (E24, E10, E11, E12, no supply). Stays ≥ 1.8 s (4 s after a failure), then `finished()` = true and App sets the main screen as root |
| `ChargeScreen(Context&)` | screens/PowerScreens | charge display (3.9) |
| `NoticeScreen(icon, color, title, text, hint)` | screens/PowerScreens | full-screen notice without keys: "Wird ausgeschaltet …", "Ausgeschaltet" (USB), safe mode "Nicht bereit" |
| `BatteryScreen(Context&)` | screens/PowerScreens | Menu > Akku: big battery with percent, state ("Akku wird geladen", "Akku ist voll", "Akkubetrieb", "Akku schwach", "Akku fast leer", "Akku wird nicht geladen", "Kein Akku"), "Voll in etwa …" / "Reicht etwa …" / the service code |
| `MainScreen(Context&, Screen* menu, Screen* bolus, Screen* program)` | screens/MainScreen | dashboard, content by pump state (3.3) |
| `ProgramScreen(Context&)` | screens/ProgramScreen | wizard step 2, title "Infusionswerte": Rate / Volume / Time with subtle "Standard" tag on defaults and "angepasst" tag on clamped dependencies (3.4) |
| `ReviewScreen(Context&, Screen* program)` | screens/ReviewScreen | wizard step 3 "Überprüfen": syringe and content, highlighted rate (`FONT_TITLE` + `TEXT`), effective volume ("43,2 ml", numeric also for whole syringe to avoid overlap), time, pressure level with PSI value ("Mittel (8,2 PSI)", or "Aus" in amber without calibration), supply line. ◀ Ändern = program screen, S/S Start. Closes itself when the pump is no longer Ready |
| `BolusScreen(Context&)` | screens/BolusScreen | hold ▶ to give a bolus (bolus mode "Gedrückt halten") |
| `BolusCheckScreen(Context&)` | screens/BolusScreen | "Bolus prüfen", bolus mode "Menge und Zeit" (3.3a): amount, time, rate, "Danach" (infusion rate or "pausiert"); ◀ Zurück left, OK Starten (primary) right, S/S ignored (S2); saves `lastBolusMl` only on actual start; closes itself when the bolus is no longer possible |
| `PrimeScreen(Context&)` | screens/PrimeScreen | hold ▶ to prime the line; only from the menu ("Leitung füllen"), OK "Fertig" |
| `InfusionInfoScreen(Context&)` | screens/InfusionInfoScreen | 8-row details: delivered (with bolus share combined), running time, time left, rate, total volume (`targetVolumeMl()`, numeric also for whole syringe), syringe content, supply ("Versorgung": "Netzbetrieb" / "reicht etwa 3 h", amber when not until the end), pressure |
| `SyringeScreen(Context&, Screen* program)` | screens/SyringeScreen | loading (wizard step 1) and unloading wizard, follows `Pump::loadStep()/unloadStep()` (3.5) |
| `AlarmScreen(Context&)` | screens/AlarmScreen | current alarm (3.6) |
| `AboutScreen(Context&)` | screens/AboutScreen | device, firmware version, syringe size, "Zustand" ("Bereit" in green, or every current code in yellow, ascending: "E10, E13"; 2026-10-29: sensor E10/E11/E12, empty position E13, drive E2x; the power faults E30-E35 stay in the service), battery, supply. Easter egg (2026-10-30, no hint on the screen): OK lets the arms wave in turn (front, rear; half way from open towards closed, one move per beat of 450 ms) to the first line of "Ode an die Freude" (about 7 s), the duo LED green with the front arm and red with the rear one; OK again or leaving ends it. Only in NoSyringe with the flange switch free, the head standing still and no alarm; ends when that changes or an alarm takes the piezo; the arms go back to open, the pump sets the LED again. The notes switch the active piezo with PWM at the note frequency (`Indicators::melodyNote`), which gives a rough pitch |
| `service::ForceCalScreen(Context&)` | screens/service/ForceCalScreen | force sensor calibration with a known mass (zero, load, result, save) |
| `service::VolumeCalScreen(Context&, Mode)` | screens/service/VolumeCalScreen | volume per cm. `Dispense`: dispense 10 / 15 / 20 mL (▲▼ before the start, only what fits the content + 0,5 ml and the capacity) into a container on a scale, enter the weight, save. `Fill` (2026-10-31): enter the weight of the water in the loaded syringe (weighed before: filled minus pushed out completely, the cone stays wet); ml/cm = weight / 0,998 over the travel from the contact to the empty position (at least `CALIBRATION_FILL_MIN_MM` 20 mm, needs the empty position, nothing moves). Both convert the weight with `WATER_G_PER_ML` 0,998 (water at 20 °C; before 2026-10-31 1 g = 1 ml, 0,2 % too much) |
| `service::EmptyCalScreen(Context&)` | screens/service/EmptyCalScreen | empty-syringe position: insert an empty syringe, the head searches the plunger, then presses it with "Kraft Leerpos." (5 N, at the slow search speed, at most `EMPTY_PRESS_MAX_MM` 4 mm past the touch; 2026-11-28, wish of the user: the rubber stopper springs back 1–2 mm after a push by hand, the infusion then stopped about 1 ml before the end), the pressed position is saved. Result caption "5,0 N angedrückt, +1,62 mm"; no firm bottom within 4 mm: "Der Kolben gibt nach, kein fester Anschlag."; without a calibrated force sensor only the touch |
| `service::GripperScreen(Context&)` | screens/service/GripperScreen | "Servos": open/closed angle per arm with live movement, saved on every change, test open/close both |
| `service::KeysTestScreen(Context&)` | screens/service/KeysTestScreen | every key live with a press counter, all switches with pin level. Hold ◀ = back |
| `service::MotorTestScreen(Context&)` | screens/service/MotorTestScreen | hold ◀/▶ = jog, ▲▼ = speed, OK = driver on/off, SYR = home. Hold OK = back |
| `service::StressScreen(Context&)` | screens/service/StressScreen | Tests > Belastungstest = Energie > Akku entladen (2026-11-28): `app/StressTest`, OK = start/stop, ▲▼ = Leise/Laut (also while it runs), ◀ = back (stops). Rows: speed, run time and cycles, battery V/A, mAh and Wh taken, driver, step loss, arm cycles |
| `service::DriverScreen(Context&)` | screens/service/DriverScreen | TMC2209 UART status, current, mode, temperature, coil flags |
| `service::ForceLiveScreen(Context&, Screen* forceCal)` | screens/service/ForceLiveScreen | live force, raw, offset, scale, rate, tare |
| `service::SystemInfoScreen(Context&)` | screens/service/SystemInfoScreen | version, build date, uptime, loop rate, CPU, heap, chip temperature, settings source |
| `service::EnergyScreen(Context&)` | screens/service/BoardScreens | Energie > Messwerte: adapter and battery voltage (ADC), INA226 voltage and current, charge, capacity, cycles, charger, faults as codes |
| `service::DevicesScreen(Context&)` | screens/service/BoardScreens | Tests > Geräte: port expander, INA226, FRAM, I²C counters, motor driver, force sensor, watchdog, power-fail alarm |
| `service::CountersScreen(Context&)` | screens/service/BoardScreens | Zähler: starts (warm), watchdog resets, brownouts, orderly offs, infusions, recoveries, events; OK = "Zähler zurücksetzen?" (◀ Nein primary; 2026-10-31, `Storage::resetCounters()`, the boot number of the event ring and the diagnostic log starts at 1 again) |
| `service::LogScreen(Context&)` | screens/service/BoardScreens | Protokoll: the FRAM event ring, newest first, ▲▼ scroll |

Generic screens in `src/ui/`: `MenuScreen`, `ValueEditScreen`, `ChoiceScreen`, `DialogScreen`
(section 5.2). The LED & buzzer test and the energy menu are `MenuScreen`s built in the App.

### 3.3 Main screen by pump state

| Pump state | Body | Softkeys |
|---|---|---|
| Starting / Homing | title "Bitte warten", "Preparing the pump" + busy bar | – |
| Fault | title "Störung", red card: what failed ("Der Antrieb hat seine Startposition nicht erreicht."), what to do ("Bitte erneut versuchen, sonst Service informieren (E23).") | OK Menü, ▶ Erneut (primary) |
| NoSyringe | large syringe outline with an arrow down, "Spritze einlegen", "Bitte die Spritzentaste drücken." If the flange is already detected: check badge, "Spritze in der Halterung", "Zum Einspannen die Spritzentaste drücken." What the self check found and loading would refuse stays visible as an amber line: "Bitte das Netzteil anschließen." (no drive supply) or "Druckmessung gestört (E10)" | SYR Einlegen (primary), OK Menü |
| Loading | the syringe wizard is on top. Without it (it cannot be closed by keys: ◀ cancels the loading; only a full screen stack closes it): busy view while the head moves, else "Spritze wird eingelegt", "Zum Fortfahren die Spritzentaste drücken." | SYR Weiter (primary), OK Menü |
| Unloading | the wizard is on top; hold ◀ closes it: "Spritze entnehmen" / busy view; while homing afterwards "Wird vorbereitet …" | SYR Weiter (primary), OK Menü; homing: OK Menü |
| Ready (title "Bereit") | calm `INFO_BG` label bar with the syringe type (V3), syringe picture with fill and content ("Inhalt 38,2 ml" or "Volumen unbekannt" while the empty position is not calibrated), program summary card: Rate · Volumen · Zeit, or "Keine Infusion eingestellt – Zum Einstellen [▶] drücken." (▶ and S/S open the program screen, S/S without a warning). Empty syringe: title "Spritze leer", amber card "Die Spritze ist leer." | OK Menü, ▶ Ändern (program screen), S/S Start (primary; opens "Überprüfen"); no program: OK Menü, ▶ Einstellen (primary); empty: OK Menü, SYR Entnehmen (primary; I4: hardware power key switches off) |
| Running | top: calm `INFO_BG` label bar with the syringe type (or priority banner: red `ALARM` banner on `BatteryLevel::Critical` (V2) or keypad fault `E60` (P3), amber banner for near-end pre-alarm, short battery runtime, or ongoing warnings `Falsches Netzteil` / `Akku nicht erkannt` / `Antrieb wird warm` (S7)); left: caption "Rate", **rate in `FONT_HERO`**, unit `ml/h` (during timed bolus: basal rate shown beside `ml/h`, S2); right: "Druck" + active level label (`Niedrig`/`Mittel`/`Hoch`) on the line of "Rate", below it the wide pressure gauge (subtly dimmed unlit segments, V5); when uncalibrated or off: amber "Kein Alarm" / "Alarm aus"; bottom row: info cells "Restzeit" and "Restvolumen". Status bar: moving green chevrons, title "Infusion läuft" | OK Menü, ▶ Bolus (or "Bolus Aus" during timed bolus, S2), S/S Stopp (when `E60` port expander failed: only S/S Stopp, P3) |
| Paused | same layout, rate dimmed, amber banner "Pausiert – Start drücken"; during the pressure relief "Druck wird abgebaut …" (resume blocked until relief finishes, S4); when Continue would be refused a red banner with the next step ("Netzteil anschließen", "Spritze wieder einsetzen", "Druckmessung gestört (E10)", "Antrieb gestört (E24)", "Spritze neu einlegen" after a lost position) | OK Menü, ▶ Bolus, S/S Weiter (primary); relief: OK Menü only (no Bolus, no Weiter, S4); refused: OK Menü, SYR Entnehmen (primary after a lost position). No bolus while an occlusion alarm is not acknowledged |
| Ready after completion | check badge "Infusion beendet", "20,0 ml in 1 h 00 min", "davon Bolus …"; OK clears it back to the normal Ready view. Normally not seen: acknowledging the alarm "Infusion beendet" (which shows the same summary) clears it, so the end is confirmed once | OK Fertig (primary) |

### 3.3a Bolus mode "Menge und Zeit" (2026-11-28, wish of the user)

Setting "Bolusmodus" (choice "Gedrückt halten" (default) / "Menge und Zeit", row text "Halten" / "Menge") in the
settings above "Bolusrate" and in the menu while infusing (before "Töne"). With "Menge und Zeit", ▶ on the main
screen and "Bolus" in the menu (`App::openBolus`) open instead of the hold screen:

1. **Bolusmenge** (value editor, whole value): `BOLUS_TIMED_MIN_ML` (0.1) … what a bolus can give from here
   (`Pump::bolusAvailableMl`: "Max. je Bolus", less near the volume limit or the empty position); steps 0.05 mL
   below 1 mL, then 0.1 mL; starts at the conservative default `0.5 ml` (or the last actually started timed
   bolus since boot, never pre-filling the maximum cap; saved only on start, S2). OK "Weiter". Below
   `BOLUS_TIMED_MIN_ML` available: toast "Bolus ist gerade nicht möglich."
2. **Abgabezeit** (value editor, whole value, formatted unambiguously via `fmtDurationSec`: `"3 s"`,
   `"1 min 05 s"`, S2): starts at amount / "Bolusrate"; range from the mechanical limit (`maxBolusRateMlH`)
   to `BOLUS_RATE_MIN_ML_H`, while running at least the infusion rate; steps 1 s below 1 min, 5 s below
   10 min, then 15 s.
3. **Bolus prüfen** (`BolusCheckScreen`): the values once more; `◀ Zurück` left, `OK Starten` right;
   `S/S` is ignored on this screen (S2).

The bolus then runs on its own (`Pump::bolusStart(ml, rate)`, the same motor window as the hold bolus, at most
"Max. je Bolus"); the main screen shows it: orange banner "Bolus 0,22/0,50 ml · 4 s" (given / amount, time left)
with a progress line below, caption "Bolusrate", the bolus rate in the accent colour and the running basal rate
beside `ml/h` (S2); softkey ▶ **"Bolus Aus"** stops only the bolus (toast "Bolus gestoppt: 0,19 ml", the infusion
goes on), S/S stops everything as usual (pause). At the amount: toast "Bolus gegeben: 0,50 ml" and an info beep;
running → back to the infusion rate, paused → stays paused. Not resumed after a restart (as the hold bolus).
Alarms, occlusion and the force limit act as on every delivery (`superviseDelivery`).

### 3.4 Program screen

Three large rows (value cards), selected with ▲▼, OK opens the value editor:

| Row | Range | Notes |
|---|---|---|
| Volume | 0.1 … capacity mL, or **"Whole syringe"** | "Whole syringe" (value 0) only if the syringe content is known (empty position calibrated): the stop **above** the largest volume (▲ past the content). Clamped to the content |
| Time ("Zeit") | 1 min … 99 h 59 min | the editor shows hours and minutes ("0 h 08 min", "2 h 05 min"; the hours digit selected first), slider labels "1 min" … "99 h 59 min" |
| Rate | `RATE_MIN_ML_H` … max rate mL/h | max rate = min(`RATE_MAX_ML_H`, mechanical limit) |

Rules (pure functions in `app/Program`, see 5.4): the volume is always entered by the user; editing
the rate recalculates the time, editing the time recalculates the rate; editing the volume keeps the
one of rate/time that was edited last and recalculates the other. The calculated row shows a small
"calculated" tag. If a calculated rate leaves its range it is clamped and the time follows; the
limited row is tagged "begrenzt" (amber) until the next edit and a toast says so (never over that
row: at the bottom for the Rate row (the top one), else at the top). Rows from the top: Rate, Volume,
Time ("Zeit"; decided by the user 2026-10-22), Rate selected first. Softkeys: `▲▼ Auswahl`,
`OK Ändern`, `▶ Weiter` (primary: marks the program as set and opens "Überprüfen"; S/S does the
same); the editors say `OK Fertig`. ◀ = back (program is kept). Title "Hauptmenü", the wizard dots
(step 2) above the three rows. The main screen card ("Bereit") and "Überprüfen" use the same order
and words.
Durations are shown rounded to the nearest minute (`fmtDuration`); only the time left on the
infusion screen counts the seconds (`fmtDurationSec`).

The program defaults come from the settings (default rate, default volume) and the last program is
kept in RAM.

### 3.5 Syringe wizard (`SyringeScreen`)

Loading (`Pump::beginLoad()`):

| Step (`LoadStep`) | Screen | Keys |
|---|---|---|
| `Retracting` | "Preparing…" (grippers open, head moves to the start position) + busy bar | ◀/S/S cancel |
| `WaitFlange` | picture (loop): the spring clamp swings up, the syringe drops into the holder, the clamp springs back onto the barrel; "Spritze einlegen", "Nur 50-ml-Spritzen. Der Rand kommt in den Schlitz." (size from the settings) | ◀ cancel |
| `Detected` | green check "Spritze erkannt", "Bitte loslassen. Gleich wird der Kolben gesucht." Nothing to confirm: the spring clamp holds the syringe. After `LOAD_SETTLE_MS` (1 s) with a steady flange switch (a bounce restarts the wait) the search starts by itself; without drive supply, a driver or with a load cell slower than set it goes to `Failed` instead. Syringe taken out -> `WaitFlange` | ◀ cancel; S/S -> `Stopped` |
| `Stopped` | pause badge "Suche angehalten", "Zum Fortfahren OK drücken." (head where it stopped, the progress kept) | OK continue the search (`continueLoad()`), ◀ cancel; syringe taken out -> `WaitFlange` |
| `Approaching` | "Kolben wird gesucht" + progress bar (phases: fast, back off, gentle touch) | S/S or ◀ stop -> `Stopped` |
| `Gripping` | "Kolben wird gegriffen" ("Die Greifarme schließen sich.") | – |
| `Done` | "Spritze eingespannt", syringe picture with fill, "Spritzengröße", "Inhalt" (or "Volumen unbekannt") | OK "Weiter" -> the program screen (wizard step 2) |
| `Failed` | red: reason ("Kein Kolben gefunden. Ist der Kolben zu weit herausgezogen?" / "Die Spritze hat die Halterung verlassen." / "Die Pumpe kann den Druck nicht messen." (E10) / "Der Antrieb hat keinen Strom. Bitte das Netzteil anschließen." / "Der Antrieb antwortet nicht." (E24) / "Der Antrieb fährt in die falsche Richtung." (E22) / "Die Druckmessung ist falsch eingestellt." (E11: 80 Hz set, the HX711 runs at 10 Hz)) | OK try again (-> `Retracting`: homing again, then `WaitFlange`/`Detected`), ◀ cancel |

Loading is step 1 of the infusion wizard: the four wizard dots (`infusion_view::wizardDots`) at the
top, title "Einlegen"; the substeps show in the headline and the progress bar. Unloading (title
"Entnehmen") keeps its own three dots (release, move back, take out). The picture keeps its style in
every step: holder with the flange slot, the spring clamp (it rests on the barrel), drive head with
the gripper arms.

Unloading (`Pump::beginUnload()`): `Releasing` ("Spritze wird freigegeben", "Die Greifarme öffnen
sich. Bitte warten.", busy dots in the status bar) -> `Retracting` (head moves back a few mm) ->
`WaitRemoval` ("Klemme anheben und die Spritze herausnehmen.") -> when the flange switch is free
for 1 s: `Homing` in the background, the wizard closes, main screen "Load a syringe".
The servos and the motor driver need the drive supply (adapter or battery, `PowerManager::
driveSupply()`): without it `Releasing` waits (the wizard says "Bitte das Netzteil anschließen.";
on the carrier v2 only on a USB test bench); the head moves back only `SERVO_MOVE_MS` after the
supply is back and the driver is set up again (without a ready driver the move back is skipped, the
grippers are open). A supply loss during `Retracting` stops the head at once and goes back to
`Releasing`.

The wizard pops itself when loading/unloading has finished or was cancelled. ◀ cancels the
loading (hold ◀ therefore does not leave the loading wizard open in the background); while
unloading, hold ◀ goes to the main screen and SYR reopens the wizard.

### 3.6 Alarm screen

Pushed by `App` whenever `Alarms::pending()` is true and the alarm screen is not on top (also over
menus and wizards). Layout: coloured header card (red for high, amber for medium, blue/green for
info) with a big icon and the alarm title (44 px header when 2 lines, V4; status bar shows `"Alarm 1/N"`
when multiple alarms are queued, S7), then the message (word-wrapped) and action text.
- **Guaranteed Running/Paused state bar (S7)**: at the bottom of EVERY alarm while infusing, a high-contrast
  framed status strip shows unmistakably whether the infusion is still running (green `RUN_BG` / `RUN` border:
  `"Läuft weiter · X ml/h"`) or stopped/paused (amber `WARN_BG` / `WARN` border: `"Infusion pausiert (gestoppt)"`).
- **2-minute Audio Pause (S7, IEC 60601-1-8)**: for repeating alarms (`High` / `Medium`), softkey `▶ Ton aus`
  silences the buzzer for `Alarms::AUDIO_PAUSE_MS` (120 s) while keeping the alarm on screen; a countdown
  badge with `Icon::BellOff` appears in the alarm card and `Icon::BellOff` in the status bar. Any new alarm
  or acknowledgement cancels the audio pause immediately.
- **Two-step resume (S1)**: `OK` acknowledges (tone off, screen closes; softkey `"Quittieren"`, `"Fertig"`
  for `"Infusion beendet"`). High alarms NEVER resume directly on `S/S` (`S/S` is ignored on `AlarmScreen` so
  the user sees `MainScreen` Paused first and resumes deliberately). Only the Medium `PausedTooLong` reminder
  (when single alarm) offers `S/S Weiter`.
- Battery alarms use `Icon::Battery` (V2). The pump has already gone to its safe state. A title too long for
  one bold line wraps to two ("Spritze nicht in der Halterung"); in the status bar of other screens the alarm
  shows with its short title (`Alarms::barTitle`). "Infusion beendet" shows the whole summary (delivered;
  "Dauer …", "davon Bolus …") and acknowledging it also clears the summary card of the main screen
  (`Pump::clearCompleted()`).

| Alarm (`AlarmId`) | Level | Title (German) | Message (German) | Pump after the alarm |
|---|---|---|---|---|
| `Occlusion` | High | Druckalarm | "Die Leitung ist vermutlich verstopft. Schlauch prüfen, dann Start drücken." (the pressure relief is shown on the main screen: "Druck wird abgebaut …") | Paused |
| `SyringeEmpty` | High | Spritze leer | "Die Spritze ist leer. Bitte entnehmen und eine neue einlegen." | Ready (program ended) |
| `SyringeOut` | High | Spritze nicht in der Halterung | "Der Rand der Spritze sitzt nicht mehr im Schlitz. Wieder einsetzen, dann Start drücken." | Paused |
| `SensorFault` | High | Druckmessung gestört | "Die Pumpe kann den Druck nicht messen. Bitte Service informieren (E10)." | Paused (start blocked until online) |
| `DriveFault` | High | Antriebsfehler | "Der Antrieb hat unerwartet angehalten. Spritze prüfen, dann Start drücken." | Paused |
| `PositionLost` | High | Antrieb gestört | "Der Antrieb ist ausgefallen. Die abgegebene Menge ist unsicher. Leitung abklemmen, Spritze neu einlegen (E21)." | Paused, Continue blocked until the syringe was unloaded and the head homed (TMC2209 reset, drv_err or uv_cp during a dosing motion) |
| `WrongDirection` | High | Falsche Richtung | "Der Antrieb fuhr in die falsche Richtung. Spritze entnehmen und Service informieren (E22)." | Paused, Continue blocked like `PositionLost` |
| `PowerLost` | High | Keine Stromversorgung | "Der Antrieb hat keinen Strom. Bitte das Netzteil anschließen, dann Start drücken." (carrier v2: only without adapter and battery, e.g. on a USB test bench) | Paused |
| `Restarted` | High | Neustart | "Die Pumpe wurde unerwartet neu gestartet. Eine laufende Infusion wurde beendet. Spritze und Infusion prüfen." | fallback without FRAM (BootInfo marker); the pump starts normally |
| `NearEnd` | Medium | Infusion fast beendet | "Noch etwa %s." (volume limit or syringe content; only with "Hinweis vor Ende" on, 3.7; without a tone when "Hinweis mit Ton" is off) | keeps running |
| `PausedTooLong` | Medium | Pumpe pausiert | "Die Infusion ist seit 2 min pausiert. Zum Fortsetzen Start drücken." | Paused (repeats every 2 min) |
| `Complete` | Info | Infusion beendet | "20,0 ml abgegeben." | Ready |
| `BatteryLow` | Medium | Akku schwach | "Der Akku reicht noch etwa %s. Bitte das Netzteil anschließen." (on the battery during an infusion, ≤ 30 min or ≤ 20 %, once) | keeps running |
| `BatteryCritical` | High | Akku fast leer | "Die Infusion stoppt in wenigen Minuten. Jetzt das Netzteil anschließen." (≤ 5 min, ≤ 7 % or < 10.3 V for 5 s) | keeps running |
| `BatteryEmpty` | High | Akku leer | "Die Infusion ist angehalten. Netzteil anschließen, dann Start drücken." (< 9.9 V under load for 10 s) | Paused, journal saved; switched off in order after 15 min (at once below 9.6 V) with the power-fail alarm armed |
| `RestartResume` | High | Neustart | "Die Pumpe wurde während der Infusion neu gestartet. Bisher %s abgegeben. Mit Start fortsetzen oder die Infusion beenden." | Paused after a trusted restart (4.1); S/S continues |
| `RestartLost` | High | Neustart | "Neustart während der Infusion. Die abgegebene Menge ist unsicher. Leitung abklemmen, Spritze neu einlegen." | Paused, position lost (unload) |
| `PowerFailure` | High | Stromausfall | "Stromausfall während der Infusion. Bisher etwa %s abgegeben. Leitung abklemmen, Spritze neu einlegen." | after a cold start with the journal of an infusion: position lost (unload) |
| `WrongAdapter` | Medium | Falsches Netzteil (bar: Netzteil falsch) | "Die Spannung ist zu hoch. Die Pumpe läuft aus dem Akku. Bitte das mitgelieferte Netzteil anschließen (E36)." | keeps running from the battery; cleared with the right adapter |
| `ChargerFault` | – | (no longer raised since 2026-10-28: a battery that is not charged is a diagnosis, E33; the id stays for the numbering of logged alarms) | | |
| `NoBattery` | Medium | Kein Akku | "Fällt das Netzteil aus, stoppt die Infusion. Bitte Service informieren (E40)." | keeps running; not raised when the infusion was started without a battery (confirmed at the start) |
| `DriverWarm` | Medium | Antrieb wird warm (bar: Antrieb warm) | "Die Infusion läuft weiter. Pumpe nicht abdecken, für Luft sorgen (E25)." | keeps running; cleared when the driver cooled down (its shutdown is `PositionLost`) |

The battery alarms only come on the battery; the adapter clears them. Pulling the adapter during an
infusion is no alarm: the infusion goes on from the battery, a short beep and the notice
"Akkubetrieb". The problems of the supply that are certain and need someone to act (wrong adapter,
no battery; counted after 10 s, the wrong adapter after 1 s) are alarms only during an infusion;
without one they are silent notices ("Falsches Netzteil (E36). Läuft aus dem Akku.", "Kein Akku
angeschlossen (E40)."), again every 5 min while they last (decided by the user 2026-10-22). A battery
that is not charged is no alarm and no notice (decided by the user 2026-10-28): the charger and the
BMS cannot tell the firmware why (one STAT pin, no BMS signal; the BMS holds charging above 4.05 V per
cell after every reset, Plan 3.2), so the screens only say "Akku wird gerade nicht geladen" and the
reason is a diagnosis for the service (E33). What matters for the infusion are the battery alarms on
the battery. A fault of the motor driver without an infusion: a notice when it appears, then the main
screen ("Antrieb gestört (E25)": amber line without a syringe, red strip in Ready) and the start
refusal name it.

The rise warning (`riseWarningN`, OcclusionDetector state Rising) is deliberately no alarm: it only
colours the pressure gauge amber (no tone, no screen), so slow rises do not cause nuisance alarms;
the occlusion alarm follows when the level is reached (decided 2026-10-05).

Tones (`Indicators`, `Alarms::tone`): High = 3 beeps every 2 s until acknowledged; Medium = 2 beeps
every 6 s until acknowledged; Info = one 3-beep chord. Played once, so they do not stress (decided by
the user 2026-10-22): **one long tone** (1.2 s) for `WrongAdapter`, `NoBattery`,
`DriverWarm`; **three long tones** (0.9 s, 0.9 s apart) for `RestartResume`, `RestartLost`,
`PowerFailure`; the alarm stays on the screen (and the LED) until acknowledged, a next alarm of the
same kind plays its tone again. Alarm tones ignore the "info beeps" setting.
`Alarms::update(Indicators&)` drives the tone. LED (set by `Pump::update()`, which knows the state
and asks `Alarms`): high alarm red blink, medium amber blink, running green blink, paused amber,
ready/no syringe green, starting/homing/loading amber blink, fault red.

### 3.7 Settings (user) – `Menu > Settings`

| Item | Type | Range / options |
|---|---|---|
| Pressure alarm | choice | All 4 options visible without scrolling (`ChoiceScreen` compact 30 px rows, I5): Low / Medium / High (each with subtle right-side PSI threshold tag, e.g. `8,2 PSI`) / **Aus**. Below the options: "Aus: nur Notstopp an Druckgrenze". Selecting **Aus** while infusing asks for confirmation (`backPrimary = true`, S6). Aus (`PressureLevel::Off`, `pressureLevel` 3): no occlusion alarm and no rise warning; gauge spans 0 … force limit (`hardLimitN`), "Alarm aus" in amber, "Druckalarm Aus" in amber on "Überprüfen"; only the force limit stops |
| Pre-alarm on/off ("Voralarm vor Ende") | toggle | On (default) / Off. Off: no "Infusion fast beendet" alarm and no banner; switching it off clears a pending one (renamed for consistent terminology, P2) |
| Pre-alarm tone ("Voralarm mit Ton") | toggle | On (default) / Off, shown only while "Voralarm vor Ende" is on (also in the menu while infusing). Off: "Infusion fast beendet" is shown without its tone (`Alarms::setNearEndTone`); every other alarm keeps its tone. Stored in `nearEndSilent` |
| Pre-alarm time ("Voralarm Zeit") | value | 1 … 30 min, shown only while the toggle is on (title "Voralarm") |
| Bolus mode ("Bolusmodus") | choice | "Gedrückt halten" (default: hold ▶ on the bolus screen) / "Menge und Zeit" (3.3a) with dynamic 2-line explanation per option (`ChoiceScreen::optionNotes`, V4); also in the menu while infusing |
| Bolus rate | value | 50 … 1200 mL/h; with "Menge und Zeit" the default of the time editor |
| Bolus limit ("Max. je Bolus") | value | 0.5 … 10 mL per bolus (per press of ▶; there is no total limit) |
| Default rate | value | rate range |
| Default volume | value | 1 … capacity mL, or "Whole syringe" (the stop above the capacity, **default since 2026-11-28**); editor title "Volumen". Every loaded syringe starts from it (2026-11-28, wish of the user: a program set for the previous syringe was kept through unloading, e.g. 49,4 ml preselected on a syringe holding 49,7 ml); a value at or above the detected content counts as the whole syringe, so the preselected volume is the content and follows it (priming). Unknown content (no empty position): `PROGRAM_VOLUME_UNKNOWN_ML` (20 mL) |
| Sound > Key click | toggle | |
| Sound > Info beeps | toggle | alarms are always audible |
| Sound > Test sound | action | |
| Park position ("Parken beim Aus") | toggle | On (default) / Off. On: switched off by the power key without a syringe, the head first drives to the left end switch (3.9). Off: the pump switches off where the head stands (decided by the user 2026-10-29). Stored in a former reserved byte of v8 (`parkOff`, 0 = park) |
| Night mode ("Nachtmodus", I6) | toggle | Off (default) / On, in the settings (after "Töne") and in the menu while infusing (after "Töne"). On, during an infusion: `Icon::Moon` appears in the status bar, the green LED gives a discreet 80 ms flash every 5 s (`Led::GreenNight`) while running without an alarm (paused, faults and every alarm still show), and the display dims `NIGHT_DIM_AFTER_MS` (10 s) after the last key to `NIGHT_DIM_LEVEL` (48/256). Any alarm, a toast, another screen on top or the end of the infusion brightens it. **Full key lock while dimmed**: the first press on **any** key (including `S/S`, `SYR`, `⏻`) only wakes the display and is functionally ignored down to its release. Stored in `nightMode` |

Every change is saved at once (deferred until the motor stands still, see 6). Pressure alarm and
both pre-alarm items are also in the menu while infusing (3.1).

### 3.8 Service – ▲ + ▼ held in the menu

Entry (decided by the user 2026-10-20: hidden): in the main menu, without an infusion (NoSyringe,
Ready, Fault), hold ▲ and ▼ together for `SERVICE_CHORD_MS` (3 s); also in the safe mode. Then the
dialog "Service. Diese Einstellungen sind für Einrichtung und Wartung. Falsche Werte können die Pumpe
ungenau machen. Fortfahren?" (OK Weiter / ◀ Zurück). The status bar shows the wrench on every screen
below the service menu. Short titles (they fit beside the power badge): "Service", "Druck",
"Antrieb", "Tastentest", "Kraftsensor", "Volumen/cm", "LED/Summer", "Messrate", "Verzögerung",
"Druckanstieg".

| Submenu | Items |
|---|---|
| Kalibrierung | Force sensor (wizard), Volume per cm (wizard), Empty syringe position (wizard), **Messrate** (HX711 10 Hz / 80 Hz, toast "Jumper am HX711 passend setzen."), **Vol./cm aus Füllung** (wizard, title "Füllmenge", 2026-10-31; last, so the items above keep their places) |
| Spritze | Volume per cm (mL/cm), Spritzengröße (capacity, mL), Empty position (mm with 2 decimals, readout + edit), Anlagedruck (PSI), **Druck Leerpos.** (PSI, stored in `emptyPressX10` in N) |
| Druck & Sicherheit | Low / Medium / High level (PSI), Occlusion delay (s), Rise warning (PSI, Off), Druckgrenze (PSI) |
| Motor & Antrieb | Motor current (mA), Silent mode (StealthChop), "Leise bis" (only with the silent mode: StealthChop up to this speed, SpreadCycle above, 1–10 mm/s, default 4; TMC2209 `TPWMTHRS` = 12 MHz / (1/256-microsteps per second), 47 at 4 mm/s; decided by the user 2026-10-29; the motor test shows the active mode while moving, DRV_STATUS bit 30), Invert direction (only without a syringe and with the motor standing; the pump then homes again in the new direction), Search speed fast / slow (mm/s, settable up to 10 since 2026-10-29, still capped by the load cell rate, 4.3), Driver status |
| **Servos** (since 2026-10-28, wish of the user: the angles set in a test were lost) | the open and closed angle of both gripper arms in one screen (title "Servos"): rows Vorne offen / geschlossen, Hinten offen / geschlossen, Beide. ▲▼ select, ◀▶ change by 1° (held: 5°) and the arm follows at once; **every change is saved when ◀/▶ is released** (FRAM at once, flash when the motor stands still; footer "Gespeichert."). OK moves the arm to the angle of the row ("Anfahren"); on "Beide" ◀ closes and ▶ opens both, OK switches both servos off. A green dot marks the angle an arm stands at. Hold OK = back; the arms then go where the pump expects them (closed with a loaded syringe, else open). Replaces the item "Greifarme" in Kalibrierung and Tests |
| Tests | Keys & switches, Motor, **Belastungstest** (below), Force sensor (live), LED & buzzer (green, red, **Rot/Grün tauschen**, buzzer, info tone, alarm tone; the swap toggle, 2026-11-28, assigns the colours to the other lines when the legs of the duo LED are the other way round: the lit colour stays lit, stored in a former reserved byte of v8, `ledWiring`: 0 = `LED_COLORS_SWAPPED` of `Config.h`, 1 = as drawn, 2 = swapped; kept by both resets like the motor direction), Driver status, System info, **Geräte** (3.2), **Watchdog** (confirm "Watchdog testen?": the pump stops feeding the STWD100, it must restart the Pico within 1.12–2.24 s; after 3 s without a restart: "Kein Neustart: Watchdog und Jumper JP_WDT prüfen."), **Stromausfall-Alarm** (toggle: the alarm latch armed for a test until switched off or the service menu is left; a hard off must then sound) |
| Energie | Messwerte (3.2), **Akku entladen** (= Tests > Belastungstest), Nennkapazität (mAh: a new pack, the learnt capacity starts again), Akku gemessen / Netzteil gemessen (enter the voltage measured with a multimeter, the ADC gain follows within 0.9–1.1) |
| Protokoll | the FRAM event ring (3.2) |
| Zähler | counters (3.2) |
| Reset settings | dialog; keeps calibration (force sensor incl. its rate, volume per cm, empty position, gripper angles), the motor direction and the LED colours. With a syringe loaded the zero of the loading stays in use |
| Factory reset | dialog "Werkseinstellungen laden?" (◀ Nein is the primary key, as for "Einstellungen zurücksetzen?"); everything to defaults (load cell rate 10 Hz), except the motor direction and the LED colours (wiring) |
| Firmware update | dialog "Firmware-Update" (OK Starten / ◀ Zurück); stops the motor, disables the driver, detaches the servos, turns the LEDs off, saves pending settings, disarms the power-fail alarm, switches the external watchdog off, shows the toast "USB-Laufwerk RP2350 erscheint ..." and after 0.8 s calls `rp2040.rebootToBootloader()`. Last item of the menu |

**Belastungstest / Akku entladen** (2026-11-28, wish of the user: drain the battery fast, at the same time the
manual stress test of motor, driver, end switches and arms; `app/StressTest`, `Config.h` `STRESS_*`). Only
without a syringe (refused with a syringe or the flange switch pressed). The arms open, the head homes when it
is not homed, runs once to the left end switch (its place is the travel), then shuttles between turning points
3 mm before the switches (a guard window 1 mm before them stops an overrun). **Leise:** StealthChop at 80 % of
"Leise bis" (2.4 mm/s at 3 mm/s), the arms stay open. **Laut:** SpreadCycle at the speed cap (5 mm/s); at
every right turn the head stops and the arms close and open (never moving with closed arms). The motor
current is the one set. Every 10 cycles the head runs on to the right switch: its position there is the
step loss since the homing ("Schritte", stop above 0.5 mm). It stops with a fault (red card, serial line
`load test: failed`): syringe, no drive supply, driver silent, over-temperature or a short (DRV_STATUS every
second; the pre-warning only counts seconds "warm"), a switch inside the travel ("Endschalter zu früh": lost
steps), wrong direction, homing failed, no left switch within 200 mm, travel below 20 mm. S/S and leaving the
screen stop it; the StealthChop setting and the arms are restored. On the battery the test counts mAh and Wh
taken and the lowest voltage; at "empty" (the cut-off voltage, the "empty" anchor of the counter) it halts
and the pump switches itself off as always. A whole discharge after a "full" teaches the capacity (3.2). On the
adapter the charger feeds the pump ("Netzteil steckt"), it is then only the stress test.

Gripper angles: open and closed must differ by at least `SERVO_MIN_SPAN_DEG` (20°); the servo screen
does not save closer angles (amber, "Mindestens 20° Abstand nötig. Nicht gespeichert.", dropped on leaving with a
toast) and `Settings::validate()` replaces such an arm by the defaults. "Servo" stays a service-only word (1.5).

Closing from beyond (2026-10-30, `hw/Grippers::close`): every close (loading, restart with a gripped syringe,
servo screen: "Beide" ◀, OK on a closed row, release of ◀/▶ on a closed row, leaving with a loaded syringe)
first goes `SERVO_SETTLE_DEG` (2°) past the closed angle and back after `SERVO_SETTLE_HOLD_MS` (350 ms). Coming
straight from the open side, the MG90S stopped at the edge of its dead band with the gear play loaded and ground
now and then while holding; the last small move backwards leaves it quiet (tried by hand on the first board:
152°, then 150°). The pump sees the closed angle at once and waits `SERVO_MOVE_MS` (600 ms) as before. When the
drive supply returns, closed arms do it again (the unpowered servo stood still). Not past 0° or 180°.

Load cell rate (HX711 RATE jumper, setting `loadCellRate80`, default 10 Hz, decided 2026-10-05):
both rates are supported. Everything that depends on the sample period follows the setting
(`LoadCell`): offline after `max(LOAD_CELL_OFFLINE_MS, 8 periods)` (80 Hz 600 ms, 10 Hz 800 ms; doubled
by the user 2026-10-28 after a sporadic E10, a restart of the HX711 alone takes 4 periods),
smoothing time constant at least 2 periods, hard-limit confirmation at least 2 periods (10 Hz
200 ms), tare 16 / 5 samples, calibration mean 32 / 12 samples, and the plunger search speeds (4.3).
The measured rate is compared with the setting (split at `LOAD_CELL_RATE_SPLIT_HZ` = 20 Hz, a slow
loop reads an 80 Hz board at 25-50 Hz): the splash says "Die Druckmessung ist falsch eingestellt
(E11)", the force sensor screen "12 Hz (Soll 80)" in amber; a board slower than the setting refuses
the loading.

The wizards refuse to start with a notice card when they cannot run: volume per cm without a
loaded syringe, with less than `CALIBRATION_DISPENSE_ML` + 0,5 ml content, without drive supply or
without a ready driver; volume per cm from the filling without a loaded syringe, without the empty
position ("Leerposition fehlt") or with less than 20 mm travel; empty position with a loaded syringe, without drive supply or without a
ready driver; force sensor with a loaded syringe or an offline sensor. The empty-position wizard
gives up homing after `HOMING_TIMEOUT_MS` ("Antriebsfehler", OK = try again). Results outside the
valid range ("Wert ungültig") cannot be saved.

### 3.9 Power: charge display, power key, switch-off, safe mode (`app/PowerFlow`)

Modes (`AppMode`): `Normal`, `ChargeOnly`, `ShuttingDown`, `OffUsb`, `SafeMode`.

- **Charge display** (`ChargeScreen`, full screen, no status bar and no power corner): big battery
  with percent, "Akku wird geladen" / "Akku ist voll" / "Netzbetrieb – Akku wird gerade nicht
  geladen." / "Kein Akku" ("Bitte Service informieren (E40)."), "Voll in etwa 40 min" (no key hint,
  decided by the user 2026-10-23). It comes after
  switching off with the adapter plugged (below), and with JP_AUTOON fitted (`cfg::AUTO_ON_FITTED`)
  after a cold start with the adapter. Nothing moves, no alarm tones, the LED is off. It stays
  `CHARGE_SHOW_MS` (10 s), every other key shows it that long again. **Since 2026-10-31** (the user: the
  state stayed at 49 % after charging while off; with the system off nothing counts, there is no clock,
  and the voltage estimate at the next start reads 30-40 points too low for this pack): while the charger
  charges, the pump stays on with a dark picture (`PowerFlow::chargeDark()`, `Display::setDim(0)`, the
  backlight of v2 is fixed) and counts the charge (saved every minute and at the off); off for real
  (KILL) when the charger reports full (`OffReason::ChargeDone`, the "full" anchor sets 100 %), when it
  has not charged for `CHARGE_IDLE_OFF_MS` (20 s: fault, no battery, BMS hold) or after `CHARGE_MAX_MS`
  (10 h, both `ChargeTimeout`). Before (2026-10-28): off after the 10 s, the BQ24133 charged on without
  the system. The adapter pulled for `CHARGE_UNPLUG_MS` (1.5 s) switches off at once. **Only the
  power key** starts the pump (decided by the user 2026-10-23): after a cold start by
  `Pump::startUp()`, after a switch-off in the same run by `rp2040.reboot()` (journal closed, alarm
  disarmed: a start like from off).
- **Start**: a restart with a gripped syringe (journal, 4.1) -> Normal at once. A cold start with the
  adapter -> the charge display only with JP_AUTOON fitted: the LTC2955 cannot tell the firmware
  whether the key or the adapter switched it on (no PGD on the TSOT-8; a key still held at the turn-on
  raises no ~INT until it was released, datasheet p. 9), so the power key is needed once more. With
  JP_AUTOON open only the key can switch on: Normal at once. Else Normal.
  A key still held at the boot (~INT low) counts only after a release (`PortExpander::begin`): the
  press of the reboot out of the charge display would switch off again otherwise.
- **Sense pins at the boot**: the RP2350 holds every pad at its pull-down from reset until the core
  switches it to the ADC; that drains the 100 nF of VIN_SENSE / VBAT_SENSE (180 kOhm divider) to about
  a quarter. `PowerMonitor::prepare()` releases both pads first thing in `app::begin()`, `begin()`
  takes its first sample `SENSE_SETTLE_MS` (100 ms, 5 tau) later. Before (found on the first board
  2026-10-28) the first sample read 15 V as about 4 V: no charge display, a plug beep after the start.
- **Power key** in Normal: while an infusion runs or is paused the question "Ausschalten?" distinguishes
  state ("Die Infusion läuft. Gerät wirklich ausschalten?" vs "Die Infusion ist pausiert. Gerät wirklich
  ausschalten?", S5; ◀ Nein primary, after 30 s automatically Nein; the infusion goes on meanwhile); else
  at once.
- **Switching off in order** ("Wird ausgeschaltet …"): stop every motion, save the journal (marked
  "switched off in order"), settings, battery and the event; disarm the power-fail alarm and check it
  (`LATCH_WAIT_MS`); external watchdog off; KILL low for `KILL_HOLD_MS` (1 s). **Park position**
  (decided by the user 2026-10-29, to store the device compact): switched off by the power key from
  Normal, or by "OK Aus" on the empty-syringe screen once the syringe is out (3.3, `OffReason::AfterUnload`
  = 6, event "Aus: Nach Entnahme"; it skips the homing of the unloading, 2026-10-31), "Parken beim Aus" on (3.7), no syringe (`NoSyringe`, the fork empty), homed and with the drive
  supply: after the saving the head drives at `PARK_SPEED_MM_S` (3.5 mm/s) to the left end switch
  (`Pump::park()`, at most `PARK_TIMEOUT_MS`); at the switch it backs off at 1 mm/s until the switch is
  free plus `PARK_CLEAR_MM` (0.5 mm, at most 5 mm; the release check of the switch behind is relaxed for
  this move only, `Motor::jogOffSwitch`: the lever of the first board needed more than 1 mm to free and the
  next homing stopped with E22, 2026-10-29), then the arms close (`SERVO_MOVE_MS`, compact;
  the next start opens them before it homes), the screen says "Der Antrieb fährt in die Parkposition. –
  Ein/Aus: sofort ausschalten"; the power key again or Start/Stopp stops it where it is. Then the off as
  below. The next start homes from there (the whole travel, about 25 s). Still alive afterwards
  (USB): KILL released, "Ausgeschaltet – Die Pumpe ist aus und nur noch über das USB-Kabel versorgt.";
  a key restarts the Pico. **By the power key (or "OK Aus") with the adapter plugged** the charge display comes
  first (above, no reboot), then KILL; the LTC2955 stays off while the adapter stays (it switches on
  again only on a new rising edge at ON or the key). With JP_AUTOON, the adapter plugged in on USB
  after the off reboots into the charge display (marker in watchdog scratch register 1,
  `bootinfo::requestChargeDisplay`), as the real pump would switch on.
- **Hard off** (key held 5.3 s, the LTC2955 cuts the power): from `HARD_OFF_NOTE_MS` (1.5 s) on the
  journal is saved; during an infusion the armed power-fail alarm sounds on purpose.
- **Safe mode**: `RESET_LOOP_COUNT` (3) watchdog resets in a row, each within `RESET_LOOP_UPTIME_MS`
  (60 s) of the start: watchdog off, motor off, servos off, "Nicht bereit – Mehrmals neu gestartet.
  Bitte Service informieren (E50)."; the service chord works.
- **Power-fail alarm** (latch with its own capacitors): armed from the start of an infusion to its end
  (Running/Paused), disarmed when switching off in order and before the firmware update; the service
  test arms it too.

---------------------------------------------------------------------------------------------------

## 4. Pump state machine (`app/Pump`)

No UI code in `Pump`: no toasts, no screens. It reports state and raises alarms; commands return
`bool` or a `StartCheck` so the UI can explain refusals.

### 4.1 States

```
Starting ──(grippers open, SERVO_MOVE_MS)──> Homing ──ok──> NoSyringe <──────────────┐
                                               │fail                                  │
                                               v                                      │
                                             Fault ──retry──> Starting                │
NoSyringe ──beginLoad──> Loading ──Done──> Ready ──start──> Running <──resume── Paused│
                            │cancel/fail      │  <──end/complete/empty──┘   │pause/alarm│
                            v                 └──beginUnload──> Unloading ─┴───────────┘
                         NoSyringe / stays in Loading(Failed)
```

- `Starting` (`Pump::startUp()`, not before the charge display was left): open both grippers, wait
  `SERVO_MOVE_MS`, then home. **Never retract the head before the grippers are open** (a closed
  gripper would pull the plunger and aspirate). The servos need the drive supply (adapter or
  battery), so `SERVO_MOVE_MS` counts from the later of the command and the return of the supply;
  without it for `SERVO_MOVE_MS`: `Fault` (NoPower), which retries by itself 1 s after the supply is
  back.
- `Homing`: `Motor::home()`, timeout `HOMING_TIMEOUT_MS` -> `Fault`. A missing driver (no UART
  reply) is not a fault by itself (STEP/DIR still work) but is reported in the splash. A supply loss
  stops the homing at once (`Fault` NoPower). A motor that turns the wrong way stops at the switch
  behind the head (`StopReason::WrongDirection`) -> `Fault` WrongDirection ("Der Antrieb fährt in
  die falsche Richtung.", fix: Service > Motor & Antrieb > Richtung umkehren).
- `Loading`: `LoadStep` as in 3.5. The flange switch starts the plunger search by itself
  (`Detected`, after `LOAD_SETTLE_MS` = 1 s with a steady switch; the spring clamp needs no
  confirmation). S/S before that, or S/S / ◀ / SYR during the search, go to `Stopped`;
  `continueLoad()` (OK) searches on. Before the plunger search the load cell is tared and the search
  only starts when the tare is done. The search uses `PlungerApproach` (4.3). Limit of the search:
  the calibrated empty position (minus a margin) or `TRAVEL_MAX_MM`. After contact: close the
  grippers, wait `SERVO_MOVE_MS`, `Done`. If the flange switch opens during the search -> `Failed`
  ("The syringe left the holder").
- `Ready`: syringe gripped. `contentMl()` = (position − empty position) converted with mL/cm, or
  unknown if the empty position is not calibrated.
- `Running`: the motor jogs at the program rate. Delivered volume is counted from the step position
  (net, so a pressure relief counts back). The motor window (`Motor::setWindow`) ends the motion on
  the exact step at the earlier of: volume limit reached, empty position + `EMPTY_MARGIN_MM`.
  Checks every loop: flange present (`FLANGE_LOST_CONFIRM_MS`), occlusion detector, load cell online,
  drive supply (at once), near end, unexpected stop reasons. The driver's GSTAT (reset, drv_err,
  uv_cp) is read every `DRIVER_CHECK_DOSING_MS` (100 ms) while a pump motion moves the head, else
  every `DRIVER_CHECK_MS`: a flag during a dosing motion stops it, raises `PositionLost` and blocks
  Continue, bolus and prime until the syringe was unloaded and the head homed again
  (`Pump::positionLost()`, `StartCheck::PositionLost`). A wrong-direction stop with a loaded syringe
  does the same with the alarm `WrongDirection`.
- `Paused`: motor stopped, syringe gripped. Reminder alarm every `PAUSE_REMINDER_MS`.
- `Unloading`: `UnloadStep` as in 3.5; grippers open **first**, wait, then retract
  `UNLOAD_RETRACT_MM`.

Sub-activities (flags, not states): bolus (Running or Paused), prime (Ready only), pressure relief
(after an occlusion), service dispense (Ready only, for the volume calibration). Prime and the
service dispense need an online force sensor and stop when it goes offline.

Restart during an infusion (`app/Recovery`, decided by the user 2026-10-20: continue after a
confirmation when it is safe, else stop safely). The journal in the FRAM (5.5) says whether a syringe
was gripped. Then the pump does **not open the grippers and does not home**: right after loading the
settings it closes the grippers (`recovery::holdEarly`) and restores its state (`Pump::restore`). The
infusion may be continued only if all hold: warm start (watchdog, RUN, software), the TMC2209 answers
without a reset flag (`Pump::driverResetAtBoot`, GSTAT read before it is cleared), the step math
settings are unchanged (fingerprint), the uncertainty is at most `RESUME_MAX_ML` (0.1 ml): the step
timer may run on for up to 2.24 s while the loop hangs, so the position is taken at the worst end
(`RESUME_WINDOW_S` = 2.5 s at the recorded speed: the most delivered, the pump gives a little less,
never more). Then Paused with the alarm `RestartResume` (S/S continues). Otherwise the position is
lost (`RestartLost`, after a cold start `PowerFailure`): unload and reload. A syringe no longer in the
holder, or a clean switch-off, starts normally. `cfg::RESUME_AFTER_RESET` = false disables the
continuing. Without FRAM the BootInfo marker in watchdog scratch 0 raises `Restarted` as in 0.3.

### 4.2 API (sketch, details may vary)

```cpp
enum class PumpState : uint8_t { Starting, Homing, Fault, NoSyringe, Loading, Ready, Running, Paused, Unloading };
enum class LoadStep : uint8_t { Retracting, WaitFlange, Detected, Stopped, Approaching, Gripping, Done, Failed };
enum class UnloadStep : uint8_t { Releasing, Retracting, WaitRemoval, Homing };
enum class StartCheck : uint8_t { Ok, NoSyringe, NotReady, NoProgram, NoPower, SyringeOut,
                                  SensorOffline, SensorUncalibrated /* warning, start(true) allowed */,
                                  VolumeTooLarge, DriveFault, PositionLost, BatteryEmpty };

struct Devices { Switches& switches; Motor& motor; LoadCell& loadCell; Grippers& grippers;
                 Indicators& indicators; PowerManager& power; };

class Pump {
public:
  void begin(Devices& dev, Settings& settings, Alarms& alarms);  // wiring only
  void startUp();                                  // grippers open, homing (after the charge display)
  void update();                                   // every loop
  // Journal (5.5) and restart recovery (4.1)
  JournalState journalState() const;  JournalProgress journalProgress() const;
  void restore(const recovery::Plan& plan, const JournalState& j, const JournalProgress& p);

  PumpState state() const;  LoadStep loadStep() const;  UnloadStep unloadStep() const;
  const char* faultText() const;  const char* loadFailText() const;
  void retry();                                    // Fault -> Starting

  // Syringe
  bool beginLoad();  bool continueLoad();  void holdLoad();  void cancelLoad();  void finishLoad();
  bool nearEndEnabled() const;                     // "Hinweis vor Ende" on (settings)
  bool beginUnload();
  bool syringeLoaded() const;                      // Ready, Running, Paused
  bool contentKnown() const;  float contentMl() const;  float capacityMl() const;
  float fillFraction() const;                      // 0..1, < 0 = unknown

  // Program and infusion
  Program& program();
  StartCheck checkStart() const;
  bool start(bool ignoreWarnings = false);
  void pause();  bool resume();  void endInfusion();  bool changeRate(float mlH);
  bool justCompleted() const;  void clearCompleted();  // for the "Infusion complete" card

  // Hold-to-run activities
  bool bolusStart();  void bolusStop();  bool bolusActive() const;
  float bolusGivenMl() const;  float bolusTotalMl() const;
  bool primeStart();  void primeStop();  bool primeActive() const;  float primedMl() const;

  // Readouts
  float deliveredMl() const;  float volumeLeftMl() const;  bool hasVolumeLimit() const;
  uint32_t secondsLeft() const;  uint32_t runningSeconds() const;  float rateMlH() const;
  float forceN() const;  float pressureFraction() const;  OcclusionState pressureState() const;
  float pressureLimitN() const;

  // Motion control
  bool motionActive() const;                       // anything the pump itself moves
  void stopMotion();                               // SYR path: stop now, go to the safe state

  // Service
  bool serviceDispense(float mm, float speedMmS);  // Ready only
  bool serviceBusy() const;  float serviceMovedMm() const;
};
```

The interrupt of S/S calls `Motor::emergencyStop(StopReason::StopKey)` (new reason). `Pump::update`
treats a `StopKey` stop like `pause()` (Running), `stopMotion()` (loading search, bolus, prime).

### 4.3 `PlungerApproach` (`app/PlungerApproach`)

Reusable contact search (used by loading and by the empty-position calibration):
tare -> fast approach (negative direction) until `forceFast >= contactForceN` (tared once more while
moving, `APPROACH_RETARE_MM` = 2 mm after the start) -> back off `CLAMP_BACKOFF_MM` (by motor window,
exact) -> tare standing (after `SETTLE_MS`) -> slow touch at `approachSlowMmS` until contact ->
result `Contact` with the position, or `NotFound` (window/limit reached), `Aborted` (stopped),
`SensorError` (load cell offline or slower than its rate setting, tare timeout, or a calibrated force
of `-APPROACH_WRONG_SIGN_N` = -3 N or less while the head pushes: a wrong calibration sign).
**False contact** (2026-11-28, the user: the search crawled at the fine speed from far before the plunger):
the drag of the linear guide changes along the way; read against the zero of the moving tare taken at a stiff
spot, the drop after it reads as a push and can reach `contactForceN` in the fast phase. The slow touch then
finds nothing: after `APPROACH_FALSE_CONTACT_MM` (2 mm) without contact the search stops, tares standing and
goes on fast (`falseContacts()`, serial "plunger search: false contact …"). Every phase change goes into the
diagnostic log (`approach`: phase, head, fast force, travel of the ended phase, result, false contacts).
**Drag** (first board 2026-10-31, the user: "E10 beim Einspannen"): the force path reads about -0.6 N
while the head moves left and +0.6 N while it moves right, built up over 1-3 mm and held at a stop
(friction in the drive, not the cables); with the fast force noise down to -1.35 N. The wrong-sign
limit was `-contactForceN` (set to 1.0 / 1.2 N) and ended the search a few mm after its start.
Since then: a fixed limit, the moving tare takes the drag out of the fast contact, the standing tare
after the back-off keeps the turned-around drag from reading as a push in the slow phase. A moving
tare is not taken when it shifts the zero by more than `APPROACH_RETARE_MAX_N` (2 N) down or half the
contact force up (a contact during the tare); a contact during the tare drops it (the LoadCell sets the
offset only at its end, until then the contact check uses the zero from before). Serial:
`plunger search: moving tare at -2.40 mm: zero -0.60 N`. Test: drag 0.8 N, noise +-0.3 N, contact
force 1 N (`loading: contact, ...`). The cause (`sensorFault()`, with force and head
position) is printed on Serial (`plunger search: sensor error (...)`) and shown by the empty-position
calibration. Uncalibrated load cell: fall back to raw count thresholds as in 0.2.0 and report it.

The contact is seen about 2.5 sample periods (conversion, median of 3) plus one slow loop pass
(`LOAD_CELL_LOOP_ALLOWANCE_S`, 40 ms) after it happened. Both speeds are capped so the head travels at
most `APPROACH_OVERSHOOT_FAST_MM` (0.3 mm) / `APPROACH_OVERSHOOT_SLOW_MM` (0.06 mm) past the contact:
80 Hz: up to 4.2 / 0.85 mm/s (the defaults 4.0 / 0.3 mm/s apply), 10 Hz: 1.0 / 0.2 mm/s (a 70 mm
search takes about 70 s). Expected push of the plunger during the search: overshoot minus the
plunger's slip, at most about 0.2 mm (0.12 ml with the 50 ml syringe) at both rates; simulated:
80 Hz 0.004 mm with a 2 ms loop, about 0.2 mm with a 40 ms loop.

### 4.4 `Alarms` (`app/Alarms`)

```cpp
enum class AlarmId : uint8_t { None, Occlusion, SyringeEmpty, SyringeOut, SensorFault, DriveFault,
                               PositionLost, WrongDirection, PowerLost, Restarted, NearEnd, PausedTooLong,
                               Complete, BatteryLow, BatteryCritical, BatteryEmpty, RestartResume, RestartLost,
                               PowerFailure, Count };
enum class AlarmLevel : uint8_t { Info, Medium, High };
struct AlarmText { const char* title; const char* message; const char* action; };
class Alarms {
public:
  void raise(AlarmId id);         // active + unacknowledged
  void clear(AlarmId id);         // condition gone (e.g. NearEnd after resume)
  void acknowledge();             // the current one: tone off, removed
  void clearAll();
  bool pending() const;           // something unacknowledged -> show the alarm screen
  AlarmId current() const;        // highest level, then oldest
  static AlarmLevel level(AlarmId id);
  static AlarmText text(AlarmId id);   // message may contain one %s placeholder (time, volume)
  static const char* barTitle(AlarmId id);  // short title for the status bar
  void update(Indicators& ind);   // tone and LED pattern
};
```

### 4.5 `Program` (`app/Program`)

Pure math, no hardware: `volumeMl` (0 = whole syringe), `timeS`, `rateMlH`, which of rate/time was
edited last, `setVolume(v, contentMl)`, `setTime(s, contentMl)`, `setRate(r, contentMl)`,
`effectiveVolume(contentMl)`, `valid(contentMl)`, limits. Unit-tested on the PC.

### 4.6 Conversions (`app/Syringe`)

From the settings: `mmPerMl = 10 / mlPerCm`, `stepsPerMl`, `mlFromSteps`, `speedMmS(rateMlH)`,
`rateFromSpeed`, max rate from `INFUSION_MAX_SPEED_MM_S`. Note: `mlPerCm` is the plunger area in
cm², so `force N = pressure bar · 10 · mlPerCm`.

---------------------------------------------------------------------------------------------------

## 5. Modules

### 5.1 Folder layout

```
src/Config.h  src/Pins.h
src/fonts/    FreeSans*8b.h (Latin-1, generated by tools/fontconvert/fontconvert.py)
src/hw/       Buttons Switches Motor LoadCell Grippers Indicators PowerMonitor BootInfo Display  (drivers)
              I2cBus PortExpander Ina226 Fram PowerControl (PowerSwitch, ExtWatchdog, AlarmLatch,
              ChargeStatus)                                                          (carrier v2)
src/ui/       Theme Painter Widgets Icons Format Screen ScreenManager
              MenuScreen ValueEditScreen ChoiceScreen DialogScreen               (no pump knowledge)
src/app/      App AppMenus AppKeys AppStatus AppInternal Context Devices Board ErrorCodes
              Settings Program Syringe PlungerApproach Pump Alarms OcclusionDetector
              Battery PowerManager PowerAlarms PowerFlow NvStore Journal Storage Recovery
src/screens/  Splash Main Program Review Bolus Prime InfusionInfo Syringe Alarm About PowerScreens
src/screens/service/  ForceCal VolumeCal EmptyCal Gripper KeysTest MotorTest Driver ForceLive SystemInfo
                      BoardScreens (Energy, Devices, Counters, Log)
```

`App.cpp` holds the start and the loop, `AppMenus.cpp` the menu tree, `AppKeys.cpp` the keys, the
start and the dialogs, `AppStatus.cpp` the status bar data; `AppInternal.h` the shared objects. The
0.2.0 and 0.3.1 sources are kept in `legacy/` (repository root).

### 5.2 UI framework

- `Screen`: `title()`, `onEnter()`, `onExit()`, `onKey()` (true = consumed), `update()`, `draw(p,
  body)`, `refreshMs()`, `softkeys(Softkey* out, uint8_t max)`, `fullScreen()`, `statusOverride()`
  (optional: screen-specific state indicator, e.g. service wrench). `Softkey { Key key; const char*
  label; bool primary; Key key2; }`.
- `ScreenManager`: stack (depth 10), `setRoot/push/pop/popToRoot/replace`, `current()`, `contains(s)`,
  `handleKey(e)`: the top screen gets the event first; if it does not consume it, the manager applies
  the default navigation (◀ Press = `pop()` if not at the root, ◀ Long = `popToRoot()`). It returns
  true if the screen or the default navigation used the event; false = App applies the global
  defaults for SYR and S/S. A screen that uses ◀ Press itself must also consume ◀ Long/Repeat
  unless it wants "hold = home".
  status bar via a `StatusProvider` callback that fills a `StatusInfo` (mode, title override,
  muted, power state, alarm level, animation phase), softkey bar, toast overlay, frame-rate cap.
  Full frames: when dirty, every `refreshMs()` of the screen and every `STATUS_REFRESH_MS`, counted
  from the last full frame; the status-bar animation in between redraws only the bar and does not
  delay them (before 2026-10-22 it did, so a running infusion showed old values until a key).
- `MenuScreen` (declarative): `submenu(icon, label, screen)`, `action(icon, label, fn, detail)`,
  `toggle(icon, label, get, set)`, `value(icon, label, specFn, apply)` (opens the shared value
  editor, detail shows the formatted value), `choice(icon, label, options, n, get, set)` (opens the
  shared choice screen), `.when(pred)` (visibility of the last item), `.confirm(title, message, …,
  backPrimary)` (ask before running the last action), `.note(text)` (choice: explanation below the
  options). Max 18 items. Keeps the selection on visible items; wraps on a single press, not on
  repeat.
- `ValueEditScreen::open(ui, Spec, onDone)`: big value, unit, range, slider bar. `Spec { title,
  value, min, max, step, decimals, unit, offLabel (shown when value == offValue), offValue, format
  (optional callback, e.g. a duration), stepFn (optional adaptive step), digits, clock }`. An off
  stop below `min` ("Aus") or above `max` ("Ganze Spritze", "Nicht gesetzt") is reached by a single
  ▲▼ press at the end of the range. OK sets.
  **Digit by digit** (`digits`, the default; decided by the user 2026-10-23): ◀▶ select a digit
  (orange field, the ▲▼ marks above and below it; the ones digit first), ▲▼ change it by one with
  carry (32,1 with the 2 selected: … 39,1 -> 40,1; hold repeats), never past the range (clamped to
  its end); above the leading digit a 0 is shown while it is selected ("032,1"). The digits follow
  the step: the display grid of Format with `stepFn` (hundredths below 1, so 0,99 -> 1,0 drops the
  hundredths), else the step (a step of 0.5 changes the tenths by 0.5, a step of 0.1 shown with two
  decimals has no hundredths digit). `clock`: the value in minutes as "1 h 05 min", digits ten hours,
  hours, ten minutes, minutes. Holding ◀ cancels (`KEY_LONG_MS`). Softkeys ◀▶ Stelle, OK + label,
  and the hint "◀ halten: Abbrechen".
  **Whole value** (`digits = false`, only the bolus settings "Bolusrate" and "Max. je Bolus"): ▲▼
  change, hold accelerates (×1, then ×10 after 1.5 s, ×100 after 3 s, never past the range), ◀
  cancels. Softkeys: OK + label, ◀ Abbrechen.
  Range labels in `TEXT_DIM`, trailing zeros beyond one decimal dropped ("0,1").
- `ChoiceScreen::open(ui, title, options, n, selected, onDone, note)`: radio list, optional note
  below it.
- `DialogScreen::open(ui, Dialog{icon, color, title, message, okLabel, backLabel, backPrimary},
  onOk, onBack)`: card with icon, title, wrapped message; softkeys OK / ◀ (backPrimary: the orange
  chip on ◀).
- `Format`: `fmtVolume`, `fmtRate`, `fmtDuration`, `fmtForce`, number-only variants, all with the
  decimal comma (`5,0 ml/h`). Volumes and rates use one grid (2 decimals below 1, 1 below 1000,
  none above). `fmtDuration` rounds to the nearest minute, "< 1 min" below 60 s, "> 99 h" from
  100 h on. `fmtDurationSec` (the time left on the infusion screen, decided by the user
  2026-10-28): "12 min 05 s", "45 s", from one hour on "2:05:30 h" (h min s does not fit the
  cell; from 10 h on the numbers one size smaller if needed). Every number shown on a user screen
  goes through `Format`.
- `Screen::toastOnTop()` (see 2.5) and `Screen::statusOverride()` (see 2.1).

### 5.3 Settings (`app/Settings`, version 8)

```cpp
struct SettingsData {               // v6 = v5 + loadCellRate80, v7 = v6 + nearEndOn (both in former padding)
  uint32_t magic; uint16_t version; uint16_t size;
  // Syringe
  float mlPerCm; float capacityMl; float emptyPosMm; uint8_t emptyPosValid; float contactForceN;
  // Program defaults
  float defaultRateMlH; float defaultVolumeMl;      // 0 = whole syringe
  // Bolus
  float bolusRateMlH; float bolusMaxMl;
  // Alarms
  uint8_t pressureLevel;            // 0 Low, 1 Medium, 2 High
  float pressureLevelN[3]; float occlusionConfirmS; float riseWarningN; float hardLimitN;
  uint8_t nearEndMin;               // pre-alarm time 1 ... 30 min (up to v6: 0 = off)
  // Motor
  uint16_t motorCurrentMa; uint8_t stealthChop; uint8_t invertDir;
  float approachFastMmS; float approachSlowMmS;
  // Load cell
  int32_t loadCellOffset; float loadCellCountsPerN;
  // Grippers
  uint8_t servoClosed[2]; uint8_t servoOpen[2];
  // Sound
  uint8_t keyClick; uint8_t infoBeeps;
  // Load cell amplifier (v6)
  uint8_t loadCellRate80;           // 1 = HX711 at 80 Hz, 0 = 10 Hz (default)
  // Pre-alarm (v7)
  uint8_t nearEndOn;                // 1 = "Infusion fast beendet" (default), 0 = off
  // Carrier v2 (v8)
  float vbatAdcGain; float vinAdcGain;   // service corrections of VBAT_SENSE / VIN_SENSE (0.9 ... 1.1)
  float shuntTrim;                  // INA226 current
  uint16_t batteryNominalMah;       // 1100 by default; the usable start capacity is 91 % of it
  uint8_t nearEndSilent;            // 1 = "Infusion fast beendet" without a tone (2026-10-28, was reserved)
  uint8_t reserved8[13];
  uint32_t checksum;
};
```

- **Version 8** (0.4): v7 + the fields above. With a FRAM the settings live there (two slots with CRC,
  5.5) and are saved at once, also while the motor runs; without a FRAM in the flash as before.
  Loading: FRAM v8 -> flash v7 (0.3) or v4 (0.2.0), migrated and saved -> defaults.

- **Migration from version 7** (0.3): `SettingsDataV7` is kept verbatim; every field is copied, the
  v8 fields get their defaults. (The migrations from v5/v6 were dropped in 0.4: 0.3.x never ran on
  the hardware.)

- **Migration from version 4** (0.2.0): the v4 struct is kept verbatim as `SettingsDataV4`. If the
  flash holds a valid v4 block (magic, version 4, size, checksum), copy mlPerCm, capacity,
  contact force, occlusion limit (-> Medium level, level = Medium), confirm time, rise warning, hard
  limit, motor current, StealthChop, direction, approach speeds, load cell offset and scale, servo
  angles, key click, `soundMuted` (-> `infoBeeps = !soundMuted`), default volume, default rate =
  default volume / default duration. Then save as v8. The user keeps the calibration.
- `resetKeepCalibration()` (keeps calibration, load cell rate, motor direction) and `factoryReset()`
  (keeps only the motor direction).
- `validate()` clamps every field into its range after loading (protects against odd values).
- Saving the flash copy pauses the interrupts: only when the motor stands still. `Context::
  saveSettings()` writes the FRAM at once and the flash at once or as soon as the motor stops.

### 5.4 Context

```cpp
struct Context {
  Buttons& buttons; Switches& switches; Motor& motor; LoadCell& loadCell; Grippers& grippers;
  Indicators& indicators; PowerManager& power; Settings& settings;
  ScreenManager& ui; ValueEditScreen& valueEdit; ChoiceScreen& choice; DialogScreen& dialog;
  LoopStats& stats; Devices& devices; Pump& pump; Alarms& alarms;
  Board& board;      // I2C bus, port expander, INA226, FRAM, power switch, watchdog, alarm latch,
                     // charge status, voltage sensing (service pages)
  Storage& storage;  // battery state, counters, journal, event ring in the FRAM
  bool saveSettings();   // FRAM now; the flash now or as soon as the motor stands still
};
```

UI types are only forward-declared in `Context.h`; screens include the UI headers they use.

### 5.5 FRAM (`app/NvStore`, `app/Storage`, `app/Journal`)

FM24CL64B, 8 KB. Every record is `{magic, type, version, sequence, content, CRC32}` in two slots; the
newest slot with a good CRC counts, so a write torn by a power loss leaves the other slot whole.

| Address | Record | Slots |
|---|---|---|
| 0x0010 | settings v8 | 2 × 256 B |
| 0x0210 | battery (capacity, state, learnt infusion current, cycles, "full" anchor) | 2 × 64 B |
| 0x0290 | counters (`Counters`: starts, warm starts, watchdog resets, brownouts, orderly offs, infusions, recoveries, resets in a row) | 2 × 64 B |
| 0x0310 | journal state (state, grippers closed, program, start/end/empty position, settings fingerprint, start number) | 2 × 128 B |
| 0x0410 | journal progress (steps, delivered, bolus, running time, moving, rate) | 2 × 64 B |
| 0x0500 | event ring (`Event`: start, alarm raised/acknowledged, mains lost/back, power off, recovered, recovery refused, infusion start/end, power fault, I²C fault, safe mode) | 431 × 16 B |
| 0x1FF0 | free (the bring-up tool uses it for its watchdog test) | 16 B |

The journal state is written when it changes, the progress every 250 ms while it changes with a
gripped syringe, and at once when the power key is pressed. After a switch-off in order the journal
is marked and frozen. Battery: every minute and with every percent.

### 5.6 Power management (`app/Battery`, `app/PowerManager`, `app/PowerAlarms`)

- `Battery` (no hardware): start value from the open-circuit voltage (per cell 4.20 … 3.27 V,
  corrected by I·R) at every start (the charger also charges while the pump is off), but it **only
  raises the saved state** (decided by the user 2026-10-28; `PowerManager::count`): off, the pump
  cannot discharge its battery, so a lower value is a measurement error (with the charge FET of the
  BMS held off the pump draws through its body diode and the pack reads about 0.5 V low: 67 % instead
  of about 88 % on the first board). A battery found again after "no battery" is estimated both ways.
  An emptier pack swapped while off is over-estimated until the next "full". Charge counting
  with the INA226 current, 100 % at "full", capacity learnt between "full" and a rest point below
  50 % (60–110 %, smoothed), cycles, the infusion current learnt on the battery (start 0.25 A),
  runtime. **Since 2026-11-15** (log of the first board: the adapter plugged without the battery, the
  charger held BAT_POS at 12.52 V at 0 A and the boot estimate at 2 s made 97 % of the saved 60 %; the
  pump later ran empty at a shown 70 %, and the capacity learnt at that "empty" came out as 951 mAh
  while the next whole charge took 1184 mAh):
  - **The boot estimate on the adapter** takes the voltage only when it is the pack's: a charging
    current of at least 50 mA (the pack takes it), or STAT steady high (the charger rests; searching
    a battery it blinks). STAT blinking or not known yet: no estimate, it waits (log
    `estimate_not_trusted`); an unknown state stays unknown ("-- %"). On the battery as before.
  - **Limit of the charging voltage:** charging at the full current (≥ 0.4 A for 20 s, the
    constant-current phase) the pack voltage bounds the state from above (`CC_LIMIT` in
    `PowerManager.cpp`: 10.6 V 30 %, 11.0 V 55 %, 11.2 V 68 %, 11.5 V 82 %, 11.8 V 91 %, 12.1 V 97 %,
    from 12.3 V none; the charge curve of the first pack plus 7–25 points, a common LiPo lies well
    below). A counter above it is lowered to it (log `charge_limit` from 3 points on, the display
    follows at once although it never falls while charging otherwise).
  - **Capacity from a whole charge:** from "empty" to "full" the charge put in × 0.97 is the usable
    capacity (weight 0.5; only within 60–110 % of the nominal one). The counter since "empty" is kept
    in the former padding of the battery record (`emptySeen` = 0xA5, `sinceEmptyMah`; the record keeps
    its 24 bytes) and dropped when a boot estimate raises the state by more than 5 points (charged
    while off) or the battery was found again. The discharge since "full" is net now (a charge in
    between is taken off).
- `PowerManager`: `mains()` (VIN_SENSE 12 … 16.5 V, debounced: an adapter above `VIN_MAX_V` is the
  wrong one, the BQ24133 cuts it off at 16.7–18.5 V and the pump runs from the battery, so it counts
  as no mains: `adapterWrong()`, `adapterPlugged()`), `driveSupply()` (adapter or battery ≥ 9 V),
  `charge()`, only what is certain (decided by the user 2026-10-28): none (battery) / charging while
  STAT is low / full ("full" kept while ≥ 95 %) / no battery recognized (VBAT_SENSE below 5 V, or STAT
  blinking with the INA226 at 12.45 V or more for 30 s: without a pack the charger keeps BAT_POS at
  about 12.5 V while it looks for one, first board 2026-10-28; a BMS hold stays at or below 12.3 V;
  a battery plugged again is estimated from its own voltage) / idle = anything
  else on mains, whatever the reason (charger fault, BMS hold, timer). `percent()` (whole
  percent, never rising on the battery, never falling while charging, at most 99 % until full),
  `level()` (Ok / Low ≤ 30 min or 20 % / Critical ≤ 5 min, 7 % or < 10.3 V / Empty < 9.9 V for 10 s;
  only rising on the battery, the adapter resets it), `runtimeS()`, `runtimeInfusionS()`,
  `lastsFor(s)`, `secondsToFull()`, plausibility faults (E30–E36, E40; section 9): `rawFaults()` what
  is detected now, `faults()` what lasted `REPORT_MS` (60 s), kept until the restart (service menu,
  event log; nothing flickers).
- `PowerAlarms`: the battery alarms (3.6), the notice "Akkubetrieb", the problems of the supply
  (alarm during an infusion, notice otherwise), the switch-off when empty. A wrong adapter at a cold
  start (auto-on) shows the charge display with "Falsches Netzteil – Spannung zu hoch (E36)".
- Start warnings (new start only): on the battery when it does not last the program time + 20 %:
  "Akku reicht nicht – Der Akku reicht nur für etwa 4 h 00 min. Netzteil anschließen oder trotzdem
  starten?"; on the adapter without battery: "Kein Akku – … Fällt das Netzteil aus, stoppt die
  Infusion." (◀ Zurück primary). An empty battery refuses the start (`StartCheck::BatteryEmpty`).

---------------------------------------------------------------------------------------------------

## 6. Safety rules

1. S/S interrupt: on a clean falling edge (the pin was high for ≥ `STOP_KEY_GUARD_MS`, so release
   bounce never counts) and if the motor moves: `emergencyStop(StopReason::StopKey)`. The following
   debounced Press event of S/S is swallowed so that it does not restart anything.
2. The global force limit (`hardLimitN`) stops every motion while the load cell is calibrated
   (`App::safety`, as in 0.2.0).
3. Grippers open before every retract (homing at boot, unloading, after release).
4. Hold-to-run (bolus, prime, jog): starts only on a **Press** event that happened on this screen
   (a key held while the screen opened does not count), stops on Release, when `isDown()` reads
   false in `update()` (lost events), and in `onExit()`. Bolus and prime have a volume cap per
   press (`bolusMaxMl`, `PRIME_MAX_ML`) enforced by the motor window. The bolus mode "Menge und Zeit" (3.3a) is
   not hold-to-run: it needs two editors and a confirmation ("Bolus prüfen", OK), runs at most `bolusMaxMl` in
   the same motor window, and ▶ "Ende" or S/S stop it.
5. Start is refused without drive supply, with an empty battery, without the flange, with an
   offline force sensor, without a ready driver and after a lost position. Without a calibrated force sensor the start needs a
   confirmation ("Occlusion alarm is off"). Prime and the service dispense need an online sensor.
6. The motor window ends every infusion and bolus exactly at the volume limit and never past the
   empty position.
7. The flash copy of the settings is written only while the motor stands still (the FRAM at once).
8. Watchdogs: the internal one (`WATCHDOG_MS`, 4 s) and the external STWD100 (`EXT_WATCHDOG_ENABLE`,
   1.12–2.24 s, resets through RUN; the expander keeps WDT_EN over the reset). Both fed every loop,
   the external one also between the bands of a frame and during the boot steps; switched off before
   the bootloader, in the USB-off state and in the safe mode.
9. Service is hidden while infusing; service screens stop their motion in `onExit()`; S/S never starts
   an infusion from a service screen.
10. Grippers move only with the drive supply: no retract before the servos had `SERVO_MOVE_MS` with
    power; homing and the unload retract stop at once without it.
11. Wrong motor direction: the step IRQ also watches the limit switch behind the head. It stops
    (`StopReason::WrongDirection`) when that switch becomes active, or when a switch the head starts
    on does not free within `WRONG_DIR_RELEASE_MM`; a freed switch counts as free only after
    `WRONG_DIR_FREE_MM` (contact bounce). "Invert direction" only without a syringe, then re-homing.
    **Proven direction** (2026-10-31, the user: "falsche Richtung" while loading, a false positive): a
    motion that leaves the switch an earlier motion reached by moving (stopped by it after at least one
    step, the head not moved since; e.g. the plunger search after the homing) may take
    `WRONG_DIR_RELEASE_PROVEN_MM` (5 mm, as the park back-off) to free it: the lever and the belt slack on
    the reversal need more than 1 mm on the first board. A homing that starts on the pressed switch makes
    no step and proves nothing (then the 1 mm applies; an earlier proof from the same place stays); a
    change of "invert direction" or a restored position clears the proof. **Grace travel** (2026-10-31,
    E22 got worse: the switch had freed, then read pressed again): a motion that starts on a switch, at
    the proven place or at the homed zero (even when the switch reads free there: the homing stopped at
    the switching point of the lever) ignores the switch behind for its limit (1 mm, proven 5 mm); at the
    end of it the switch must be free, afterwards any activation trips. The presses after it freed are
    counted (`bounces`). Every motion that starts on a switch reports how far it took to free (`Motor::lastRelease()`, Serial `motor: right switch freed after
    1.42 mm (limit 5.00 mm, direction proven)`, diagnostic log `switch_release`, `motor` report).
12. Driver faults (GSTAT reset / drv_err / uv_cp) during dosing: stop within `DRIVER_CHECK_DOSING_MS`,
    position lost (Continue blocked until unloaded and homed). The driver stays "not ready" while
    drv_err/uv_cp persist after a re-init.
13. Force sensor wiring: DOUT with pull-up (open wire = offline); a stuck-low line (raw 0, DOUT low
    after the 25th clock, or 16 identical values) is dropped, so it reads as offline too. Each clock
    high runs with interrupts blocked (about 1 us): SCK high for more than 60 us powers the HX711
    down, it restarts and needs 4 periods for a sample again (a sporadic E10 on the first board,
    2026-10-28, most likely the USB service of the core, an IRQ every 1 ms).
14. A restart during an infusion never opens the grippers and never homes: the journal keeps the
    syringe gripped; continuing only after a confirmation and only when it is safe (4.1). Three
    watchdog resets in a row: safe mode (3.9).
15. Slow main loop (a frame drawn per pass, 20-40 ms): every function above is tested at 20-40 ms
    loop passes (`sim_tests --slice`, `testSlowLoop`, `testRate10Hz`).
16. Power-fail alarm armed during every infusion (Running/Paused): a power loss without an orderly
    switch-off sounds; the arming is checked through ALM_STATE (fault in the service).
17. Battery: levels Low / Critical / Empty with alarms; empty pauses the infusion and saves the
    journal, then the pump switches itself off in order (with the power-fail alarm armed as the last
    tone). Pulling the adapter keeps the infusion running from the battery.
18. I²C: every access bounded (`I2C_TIMEOUT_MS`), a device offline after `I2C_FAILS_OFFLINE` failures.
    Without the expander only S/S works (notice E60); without the INA226 the battery is measured by
    the ADC (E30); without the FRAM the settings stay in the flash and there is no journal (fallback:
    BootInfo marker).
19. The ADC pins GP26/GP27 are never set with `pinMode` (RP2350 erratum E9).

## 7. Hardware layer (carrier v2)

Pins: `src/Pins.h` (all 26 header GPIOs, the expander bits in `pins::xp`). Start order of
`app::begin()`: feed the external watchdog, ADC pins, KILL high, I²C and the expander (warm start?
output register before the configuration), FRAM, settings, indicators with the self-test tone
(100 ms, also with the info beeps off), the restart check (grippers closed early), the other drivers,
the display, the external watchdog on. The internal watchdog stays as the fallback.

| Driver | Core |
|---|---|
| `I2cBus` | only user of `Wire` (GP16/17, 400 kHz, never `Wire1`): register and FRAM access, timeout and bus recovery, counters |
| `PortExpander` | TCA9555: reads the configuration first (≠ 0xFF = Pico restart: WDT_EN and alarm bits taken over), output register before configuration (OUT1 0x04, CFG1 0x63), polled every 8 ms (2 bytes), key matrix: idle all three columns low; a row low -> columns one by one (the others high impedance); more than 2 keys are dropped (no diodes). `KEY_SCAN_ROWS` drives the rows instead (diodes in v1 direction, check at bring-up) |
| `Ina226` | ID check, CONFIG 0x4927 (averaging 128), CAL 2048 (125 µA), CAL read back every second (a restart of the chip clears it); + = discharge |
| `Fram` | FM24CL64B read/write, `present()` |
| `PowerMonitor` | VBAT_SENSE / VIN_SENSE (×1220/220), 16 samples, smoothed by elapsed time, gains from the settings |
| `PowerSwitch` | KILL high in operation, `off()` = KILL low `KILL_HOLD_MS`, then released (`stillAlive()` on USB); the power key (~INT on P11, 2 polls low) |
| `ExtWatchdog` | GP20 edge per kick, `enable()`/`disable()` through WDT_EN |
| `AlarmLatch` | `setWanted()`: ALM_SET / ALM_CLR pulses (20 ms), checked through ALM_STATE (`fault()`) |
| `ChargeStatus` | CHG_STAT: ≥ 2.5 s low = charging, ≥ 2.5 s high = not charging, blinking 0.5 Hz = fault |
| `Buttons` | the matrix through a callback (`MatrixSource`), S/S on its pin with the interrupt; `KeyAction::Chord` (two keys held, the rest of their events swallowed) |
| `Indicators` | red LED through a callback (P17), buzzer alone on GP28, `selfTestBeep()` |
| `Display` | `push()/pushTop()` in bands of 30 rows; between the bands the expander is polled and the watchdog fed (`setBandHook`) |
| `BootInfo` | reset reason, warm/cold start, the infusion marker in watchdog scratch 0 (fallback without FRAM) |

Open points to check on the board (`tools/board_bringup`): `TMC_R_SENSE` (marking R110), whether the
TMC2209 answers without motor supply, VBUS through WL_GPIO2, the servos during a reset, the key
matrix direction, the LTC2955 turn-on delay with the adapter, the BQ24133 recharge threshold, the
battery thresholds after the first measurements.

## 8. PC tools (`tools/ui_preview/`)

- `python build.py` – compiles all real firmware sources (`hw/Motor.cpp` and `hw/LoadCell.cpp`
  included: the step IRQ runs on the simulated repeating timer, the HX711 is read bit by bit) plus
  `preview_main.cpp`, runs the whole
  app (`app::begin()`/`app::loop()`) with simulated hardware and scripted key presses and writes a
  PNG of every screen and state to `out/frames/`, plus `out/frames/overview.png`. `--docs` copies the
  overview to `docs/ui_preview.png`. The tour (`preview_main.cpp`, helpers `preview_sim.h`,
  parts `preview_infusion.cpp`, `preview_syringe.cpp`, `preview_safety.cpp`, `preview_service.cpp`,
  `preview_power.cpp`) walks the whole user flow (charge display, power on, the wizard with "Bitte
  prüfen", start, bolus, pause, continue, every alarm, completion, end, removal), the loading
  failures, every setting and service screen including their refusals and failures, both resets,
  and the power part (charge display states, safe mode, restart alarms, the battery screen, adapter
  pulled and plugged, battery levels, start warnings, key fault, the question before switching off,
  switching off on USB). Every step is checked (screen, pump state, saved settings) and every title
  (it must fit beside the widest power badge); a failed check or a timeout makes the run exit with
  code 1, nothing can hang.
- `python build.py --gallery` – widget gallery (`gallery_main.cpp`, `ui/` only) in `out/gallery/`.
- `python build.py --test` – builds `sim_tests.cpp` with the logic modules (no `App*.cpp`, no
  screens) and runs the 58 logic tests (Program math, settings migration, step timer, pump state
  machine with the simulated devices, the v2 drivers, battery and power management, FRAM records,
  journal and restart recovery, charge display, switch-off, safe mode; the `Rig` mirrors the App). Exit code ≠ 0 on failure. `out/test.exe --slice 30` runs the whole
  suite with 30 ms loop passes (as on the hardware while frames are drawn); a test-name filter can
  be added.
- `python build.py --check FILE...` – compile-only syntax check of single files.
- Compilers: g++, clang++, zig or MSVC (found automatically via `vcvars64.bat`).
- `fake_hw.cpp`: the devices behind the pins of the real drivers: head and syringe (plunger contact,
  friction, an injectable occlusion force, motor wiring reversed), TMC2209 (UART registers, supply,
  1/8 microstepping after a reset, GSTAT reset / drv_err), HX711 (10 or 80 Hz, offline, stuck low,
  saturated), servos (finite speed, only with drive supply). `fake_i2c.cpp`: TCA9555 (power-on
  state, the key matrix wired, short-circuit and ALM_SET-spike counters), INA226, FRAM 8 KB.
  `fake_power.cpp`: battery (open-circuit curve, internal resistance, capacity), charger (CC/CV,
  STAT with fault blinking), BMS, fuse, system load, LTC2955 (debounce, INT, 5.3 s hard off, KILL
  blanking, auto-on), STWD100, power-fail latch and buzzer. `stub/` simulates 64-bit time with
  repeating timers, pins with hooks, `Wire` with fault injection (device absent, bus stuck), the ADC
  input buffers (E9), watchdog scratch registers and the reset reason. Test hooks (`sim::`,
  `simpower::`) press keys, set pins, the adapter, USB and the battery, and advance time.
- The reference firmware build stays `arduino-cli compile --fqbn rp2040:rp2040:rpipico2w
  firmware/diy_perfusor` (no warnings in own code).
- **Interactive simulator** (`tools/simulator/`, `python simulator.py`): the same firmware and device
  models in real time, operated in the browser (display, keys, LEDs, buzzer; adapter, battery,
  syringe, faults, jumpers, time lapse). Two DLLs: `world.dll` (stubs, models) stays for the session,
  `fw.dll` (firmware) is unloaded and loaded again at every reset of the simulated Pico, so a restart
  starts the firmware from scratch while FRAM, flash, expander and mechanics carry on. The stub
  objects are exported as data (`stub/sim_dll.h`, empty in the other builds). See its README.

## 9. Service codes (`app/ErrorCodes.h`)

User screens name a technical fault only by its code ("Bitte Service informieren (E10)."); the
service pages (Geräte, Energie, Protokoll) show the cause.

| Code | Cause | Where the user sees it |
|---|---|---|
| E10 | force sensor (HX711) does not answer | splash, alarm "Druckmessung gestört", main screen, loading, start |
| E11 | HX711 slower than set (rate jumper) | splash, loading |
| E12 | force sensor not calibrated (no occlusion alarm) | splash, start confirmation, Geräteinfo |
| E13 | empty position not calibrated | Geräteinfo |
| E20 | the motion ended unexpectedly | (service log) |
| E21 | motor driver failed during an infusion (position lost), or another driver error (drv_err, charge pump) | alarm "Antrieb gestört", main screen, start |
| E22 | wrong motor direction | alarm, fault card, loading |
| E23 | start position not reached (homing timeout) | fault card |
| E24 | motor driver does not answer (UART) | splash, loading, start, Geräteinfo |
| E25 | motor driver over-temperature: pre-warning (DRV_STATUS otpw, about 120 °C) or shutdown (ot, 150 °C) | alarm "Antrieb wird warm", main screen, start, Geräteinfo |
| E26 | short at a coil output of the motor driver (s2g, s2vs) | main screen, start, Geräteinfo |
| E30–E35 | the plausibility faults are reported after 60 s and kept until the restart (`PowerManager::faults()`); none of them on the user screens (decided by the user 2026-10-28) | |
| E30 | no INA226 values (ADC only) | service |
| E31 | INA226 and ADC disagree | service |
| E32 | battery fuse blown | service |
| E33 | battery not charged: STAT blinks (a charger fault, or the BMS holds charging above 4.05 V per cell after a reset, Plan 3.2) or the charger stays off below 12.2 V | service (the screens say "Akku wird gerade nicht geladen") |
| E34 | "charging", but the voltage falls | service |
| E35 | adapter plugged, but the battery discharges | service |
| E36 | wrong adapter: voltage above 16.5 V, cut off by the charger, the pump runs from the battery | notice, alarm "Falsches Netzteil", charge display, battery screen, Geräteinfo |
| E40 | adapter plugged, no battery recognized (see `charge()`; "Akku nicht erkannt") | notice, alarm during an infusion, start warning, charge display, battery screen, Geräteinfo |
| E50 | restarted again and again: safe mode | safe mode notice |
| E60 | port expander does not answer: only S/S works | notice "Tasten gestört (E60). Start/Stopp geht weiter." |

---------------------------------------------------------------------------------------------------

## 10. Diagnostic log (`app/DiagLog`, `DiagRecorder`, `AppDiag`)

Decided by the user 2026-10-28, to find out why the battery estimate jumps (99 % unplugged, 70 % at
the next start). Separate from the FRAM event ring (Protokoll), which stays.

- **Storage:** the FS region of the board option "Flash Size: 4MB (Sketch: 3MB, FS: 1MB)" (linker
  symbols `_FS_start`/`_FS_end`, `hw/LogFlash`), used raw: a ring of 32-byte records (seq, type,
  code, boot number, time since the boot in 0.1 s, 18 bytes data, CRC-16/CCITT), 32768 records. It
  survives firmware uploads. Without the option the log is off and says so (serial, service).
- **Finding it again:** at the start the highest valid seq; the next slot is the head. A record half
  written at a power loss fails its CRC and is skipped. When the ring is full the oldest sector (128
  records) is erased.
- **Flash writes stop the chip** (page about 1 ms, sector erase 30-400 ms, interrupts off). Records
  wait in a RAM queue (64); a page is written while the motor stands or moves at most
  `DIAG_FLASH_MAX_MM_S` (0.5 mm/s, an infusion), an erase only while it stands. `ERASE_AHEAD` (8)
  sectors are kept erased while it stands, so an infusion of up to about 17 h needs no erase; only when
  none is left an erase runs during slow motion. A full queue drops records and logs `dropped`. While
  switching off in order and before the firmware update everything queued is written.
- **Samples** (`DiagRecorder`): every 60 s; every 10 s for 5 min after the start, after the adapter
  was plugged or pulled and after the charger status (STAT) changed, with one sample at once.
  VIN_SENSE, VBAT_SENSE, INA226 voltage and current, the estimated (0.1 %) and the shown percent,
  remaining and usable capacity, STAT, the display state, adapter/battery/infusion flags, the raw
  power faults, the chip temperature.
- **Events:** boot (reset reason, warm, mode, firmware version, devices), mode, adapter, charger
  status, display state, newly reported power faults, **every battery estimate** (boot estimate from
  the voltage, `boot_estimate_low` = an estimate below the saved state that was not taken (soc_after =
  that estimate), `estimate_not_trusted` = on the adapter the voltage may be the charger's, `charge_limit`
  = lowered to the limit of the charging voltage, rough estimate without the INA226, full, empty: SoC before and after, pack voltage,
  current, capacity before and after), pump state, alarms (raised, no longer current), the FRAM
  event log mirrored, ADC gains (at the start and after a calibration), `dropped`, `cleared`.
- **Load cell** (`app/DiagLoadCell`, 2026-10-28): `load_cell` when E10 appears: the cause
  (`no_sample`, `saturated`, `dout_low`, `same_value`), ms since the last sample, the last value read,
  the measured and the nominal rate, the force. `load_cell_gap`: a sample after more than
  `max(LOAD_CELL_GAP_MS, 3 periods)` (80 Hz 100 ms, 10 Hz 300 ms) without one, also without an alarm;
  the first at once, further ones summed up at most every 10 s (`count`, `longest_ms`, `motor` = the
  motor moved at one of them).
- **Limit switch release** (2026-10-31): `switch_release` for every motion that starts on a limit switch:
  `switch` (right/left), `travel_mm` until it freed, `limit_mm`, `freed` (0 = stopped with "falsche
  Richtung"), `proven` (the 5 mm limit applied), `bounces` (pressed again after it had freed). Section 9, point 11.
- **Plunger search** (2026-11-28): `approach` for every phase change of the search (loading and the empty
  position): `phase` (fast, back off, touch, taring = after a false contact, done), `pos_mm`, `force_n` (fast
  force), `travel_mm` of the phase that ended, `result` (at done), `false_contacts` (4.3).
- **Time:** no clock: boot number and time since that boot. The reader puts the boots in a row.
- **USB serial commands** (115200, the existing port, `AppDiag.cpp`): `log` (all), `log ab <nr>`,
  `log info`, `log loeschen`, `zaehler loeschen` (the counters back to 0), `summer` (the steady tone for 1 s and the
  piezo line GP28 read back: function, direction, latch, pad level; 2026-11-15), `status`, `druck [n]` / `druck aus`, `motor`,
  `motor live [n]` / `motor aus`, `hilfe`. The reader matches events to their start by the record number, so a boot
  number that comes again after a counter reset is no problem.
  A command ends with CR or LF, or after
  `LINE_IDLE_MS` (500 ms) without a new character (the Arduino serial monitor set to "Kein Zeilenende").
- **Force live** (`druck`, decided by the user 2026-10-29, to set the pressure levels): n lines per
  second (1–50, default 10) until `druck aus` or the port closes: first `#druck an=n niedrig= mittel=
  hoch= gewaehlt= hart= anstieg= kalibriert= rate_hz=`, the header `#D,...`, then `D,t_s,kraft_n
  (smoothed: the occlusion alarm),kraft_schnell_n (median: the hard limit),grundlinie_n (rise warning
  baseline, only while delivering),grenze_n,hart_n,anstieg_ab_n,zustand,pumpe,rate_ml_h (from the motor
  speed, + = delivering),pos_mm,roh`. A line only when the USB buffer takes it (dropped otherwise, the
  pump never waits); paused during a dump; the heartbeat is quiet meanwhile. Works during an infusion.
  `tools/log_reader/druck_live.py` draws it live with the levels and writes `logs/druck_*.csv`.
- **Motor driver** (`motor`, 2026-10-29, calibration of a quiet motor, see 10a): `#motor` lines with the
  supply, set and real current (CS, VSENSE), the registers, PWM start and AUTO values, the learned coil
  resistance and back-EMF, and from them the torque estimate and a current recommendation. `motor live [n]`
  (1–20 lines per second): `M,t_s,pos_mm,v_mm_s,stealth,stillstand,cs_actual,scale_sum,scale_auto,ofs_auto,
  grad_auto,tstep,vm_v,pumpe` (four UART reads per line) until `motor aus`. `tools/log_reader/motor_pruefen.py`
  prints the report, records a homing or parking move and rates it (`logs/motor_*.csv` / `.png`). The dump: `#info ...`, the headers `#S,...` and
  `#E,...`, then `S,...` (values) and `E,...` (event with `key=value` details) lines in order, `#end
  count=n`. A few lines per loop pass as far as the USB buffer takes them (the pump keeps running, the
  heartbeat is quiet meanwhile); nothing is written to the ring during a dump; a PC that stops reading
  ends it after 5 s.
- **Reader:** `tools/log_reader/log_lesen.py` (pyserial, matplotlib): finds the Pico, appends the new
  records to `logs/messwerte.csv` and `logs/ereignisse.csv`, draws `logs/akku.png` (voltages, current,
  estimated and shown percent with the estimates from the voltage marked, STAT and adapter over the
  running time).
- **Service > Diagnose-Log:** Übersicht (size, records, numbers, queue, lost, state), Log löschen
  (question; erased sector by sector while the motor stands).
- **Tests:** `testDiagLog` (ring, restart, power loss in a record, full ring, writes only when
  allowed, queue, hold, clear), `testDiagRecorder` (60 s / 10 s, events); the tour reads the log
  over the simulated serial port.

## 10a. Quiet motor (2026-10-29, wish of the user: whining, hissing and a light rattle at the homing and the park move)

- **Driver set-up** (`Motor::reinitDriver`, `Config.h` TMC_*): until then TMCStepper wrote its PWMCONF shadow
  0xC10D0024 with every StealthChop call: PWM_REG 1 (slowest regulation, 0.5 per half wave), PWM_GRAD 0,
  PWM_OFS 36, and IHOLD_IRUN with IHOLDDELAY 1. Now PWM_REG 8, PWM_LIM 12, PWM_FREQ 1 (35 kHz), autoscale and
  autograd on (the values Klipper and Marlin use for the TMC2209), interpolation to 1/256 explicitly on,
  IHOLDDELAY 8 (the standstill current falls in steps of 8 × 21.8 ms instead of at once), TPOWERDOWN 20,
  hold current 0.5 × run current (unchanged, battery).
- **Settle after switching on** (`TMC_SETTLE_MS` 300): after `setEnabled(true)` from off and after every
  `reinitDriver()` the first step waits until StealthChop measured the coil at standstill with the run
  current (AT#1: 2^20 clocks standstill detection, then up to 130 ms). The motion counts as running meanwhile;
  stop, `stopNow()` and the emergency stop work as before.
- **Learned values** (`Motor::updateTune`, settings `tuneCoilX100`, `tuneBemfX10000`, former reserved bytes of
  v8): after at least `TUNE_MIN_TRAVEL_MM` (20) in StealthChop at 0.8 mm/s (60 rpm) or more, `TUNE_READ_MS`
  (300) after the stop and only while CS still equals IRUN, the pump reads PWM_OFS_AUTO and PWM_GRAD_AUTO and
  converts them (datasheet, StealthChop initial values) to the coil resistance R = OFS · VM / (374 · I_rms) and
  the back-EMF constant C = GRAD · VM · 51200 / (2π · 12 MHz · 1.46). The App saves them when they differ by
  more than 8 % from the stored ones. Every set-up of the driver writes PWM_OFS / PWM_GRAD from them for the
  actual current and supply (automatic tuning off while writing, so the AUTO registers take them, then on):
  the first homing after power-on starts tuned. Plausible range 0.3–60 Ω, 0.005–0.6 V s/rad, else both 0
  (defaults 36 / 14). "Einstellungen zurücksetzen" keeps them, the factory reset clears them.
- **Ramps** (`Motor::rampStep`): towards `MOTOR_SOFT_FROM_MM_S` (1 mm/s) or faster an S-curve with
  `MOTOR_SOFT_ACCEL_MM_S2` 10 and `MOTOR_SOFT_JERK_MM_S3` 100 (to 3.5 mm/s in 0.45 s over 0.8 mm, no jolt at
  the start); towards slower goals the linear ramp of 20 mm/s² as before (volumes of bolus and prime, the
  plunger search). Stops at a switch, at the window, `stopNow()` and the emergency stop stay immediate.
- **Current recommendation** (`motor`): holding torque ≈ 2 · C · I_rms; the hard force limit through the
  lead screw (efficiency 0.3) and the belt 16:40 gives the torque, × 2 reserve, 70 % of the holding torque
  usable; at least 1.1 × the lower current limit of StealthChop t_BLANK · f_PWM · VM / R at 15 V. Estimates:
  the measurement on the pump decides (`tools/log_reader/motor_pruefen.py --live 30`).
- **Motor** (since 2026-10-29): STEPPERONLINE pancake NEMA17 23 mm, 1.0 A, 17 Ncm (most likely 17HE08-1004S,
  3.6 Ω per phase by a dealer listing). Default current 600 mA (0.58 A real, CS 18): 80 N hard limit with a
  reserve of 2; StealthChop regulates from about 0.29 A at 15 V. 400 mA (the former default) left a reserve of 1.4.
- **Measured 2026-10-29** (pancake motor, `motor live`, `logs/motor_20261029_143621.csv`): PWM_SCALE_SUM at
  11.1 V and 620 mA: 1 mm/s about 117, 2 mm/s about 172, 3 mm/s 231-243, 4 mm/s 255 (out of voltage). Heard:
  1 and 2 mm/s very clean, 3 mm/s a light rattle, 4 mm/s strong rattle (StealthChop out of voltage), 5-6 mm/s
  in SpreadCycle a whine without rattle, 7 mm/s restart by the external watchdog (112 000 step interrupts per
  second starve the main loop). Hence: the fast search 2 mm/s, "Leise bis" 3 mm/s, speed cap 5 mm/s, current
  620 mA; homing and park 5 mm/s (see below). The datasheet formulas for PWM_OFS / PWM_GRAD give twice the real coil resistance
  (multimeter 3.7 Ω) and back-EMF (datasheet 0.085 V s/rad): `TMC_PWM_FACTOR` 0.51. A move with PWM_SCALE_SUM
  ≥ 250 teaches nothing (PWM_GRAD rose to 38-41 at 4 mm/s). `motor neu` clears the learned values (new motor).
  With the adapter plugged and charging, VSYS fell to about 12.2 V during the moves (adapter at its limit?).
- **Step pulses from the PIO** (2026-10-29, `hw/StepGen`, programs in `hw/stepgen.pio`, `stepgen.pio.h` from
  pioasm): before, a timer interrupt per step (80 000 per second at 5 mm/s) starved the main loop. Now the
  state machine `stepgen` (10 MHz) puts out segments of n steps with one period (FIFO: two segments queued,
  each step y + 13 ticks, a segment 4 more; the step at the end of its time) and checks the limit switch of
  the travel direction before each step (JMP_PIN, high = pressed: no step, IRQ, stop). `stepcount` (system
  clock) counts every rising edge of STEP: the position is exact at any time, also after an emergency stop.
  The motor plans segments of `STEP_SEGMENT_MS` (1 ms; one step per segment below 1000 steps/s) along the
  ramp, never past the window, the tick fraction carried (exact mean rate); the IRQ at each segment end plans
  the next ones and checks the wrong direction (with the steps moved since the last check). About 1000
  interrupts per second instead of up to 80 000, and pulses without jitter. `emergencyStop()` stops the
  state machine at once (register writes). In the PC simulation the same timing runs on the simulated
  timer (`StepGen.cpp`, `#else`). Homing and park since then at 5 mm/s (the user, 2026-10-29: acceptably
  quiet in SpreadCycle; the adapter with a 700 mA limit sagged while moving and charging, about 800 mA).
  **Default since 2026-10-31: `STEPGEN_PIO 1`** (decided by the user, it runs on the first board; a build
  with the timer variant rattled the motor during the plunger search). The timer variant stays as the
  fallback (`STEPGEN_PIO 0` in `hw/StepGen.h`).
- **Tests:** `testMotorSoft` (S-curve and its limits, linear ramp below 1 mm/s, the settle wait, the tuning
  read after a long move only, start values for current and supply, settings range and resets).

