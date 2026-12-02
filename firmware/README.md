# DIY Perfusor firmware

Firmware for the DIY syringe pump on a Raspberry Pi Pico 2 W (RP2350) with the **carrier board v2**
(`pcb/Plan_Carrier_v2.md`: battery with charger, on/off controller, port expander, INA226, FRAM,
external watchdog, power-fail alarm).

**Version 1.0.0.** Infusion pump user interface in German: the power badge at the top right of every
screen (battery with percent, plug, charging), an infusion wizard (Einlegen → Infusionswerte →
Überprüfen), infusion with bolus, pause and alarms (2-minute audio pause, guaranteed running/paused
state bar), PSI pressure unit, battery operation with warnings, charge display, switch-off with a
question during an infusion, restart recovery from the FRAM journal, user settings and a hidden
service menu. Compiles without warnings; on the PC every screen, the pump logic and the power path
run in a simulation. The binding description is [docs/DESIGN.md](docs/DESIGN.md) (UX & safety review
decisions: [docs/UX_REVIEW_v1.0.0.md](docs/UX_REVIEW_v1.0.0.md)). The v1 electronics (Adafruit
TMC2209, 12 V only) need firmware 0.3.1 (Git tag `fw-0.3.1`, copy in `legacy/firmware_0.3.1/`).

![UI preview](docs/ui_preview.png)

## Build

- Arduino IDE 2 with the board package **"Raspberry Pi Pico/RP2040/RP2350" by Earle Philhower**
  (board manager URL
  `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`),
  board **Raspberry Pi Pico 2W**.
- Libraries (Library Manager): **TMCStepper**, **Adafruit ST7735 and ST7789 Library**,
  **Adafruit GFX Library** (pulls in Adafruit BusIO). The HX711 reader is part of this firmware;
  Servo, Wire, EEPROM and SPI come with the core.
- Tools > Flash Size: **4MB (Sketch: 3MB, FS: 1MB)**. The last MB keeps the diagnostic log (it
  survives uploads); with another setting the firmware runs, the log stays off ("diag log: OFF").
- Open `diy_perfusor/diy_perfusor.ino`, then compile and upload.

Command line (same result):

```
arduino-cli compile --fqbn rp2040:rp2040:rpipico2w:flash=4194304_1048576 --warnings all firmware/diy_perfusor
```

### Uploading with the external watchdog

The STWD100 resets the Pico through RUN when the firmware stops feeding it for 1.12–2.24 s. The
upload from the IDE (1200-baud reset into the bootloader) has no hook to switch it off first, so with
**JP_WDT** fitted an upload can end in a reset loop. Ways around it:

- **Service > Firmware-Update > Starten** (0.3.1 on): the pump disarms the power-fail alarm,
  switches the watchdog off, saves everything and restarts as the USB drive `RP2350`. Copy the new
  `.uf2` onto it, or upload from the Arduino IDE.
- During development: leave **JP_WDT open**, or set `EXT_WATCHDOG_ENABLE = false` in `Config.h`.
- Fallback: hold BOOTSEL (`D12_Bootsel_Taste` behind the lid) while switching on.

### Jumpers on the carrier

| Jumper | Fitted | Open |
|---|---|---|
| JP_WDT | the STWD100 can reset the Pico (operation) | watchdog without effect (development, first tests) |
| JP_ALM | power-fail alarm active (operation) | no alarm tone on a power loss |
| JP_AUTOON | plugging the adapter switches the pump on (charge display for 10 s, then off; the pump starts only with the power key); set `AUTO_ON_FITTED = true` in `Config.h` (first board) | only the power key switches on, the pump starts at once; `AUTO_ON_FITTED = false` |

## First start on a new board

1. **Bring-up first**: `tools/board_bringup/board_bringup.ino` checks the board block by block
   without the firmware (serial monitor 115200 baud, menu): I²C devices, expander, key matrix,
   INA226, ADC, charge status, buzzer and LEDs, watchdog (reset time into the FRAM), power-fail
   alarm, power key and KILL, servos (also during a reset), TMC2209 UART, switches, HX711, FRAM;
   `a` prints a table. Note what it asks for (below). Battery: plug the XT30 first, then the balancer
   within about 1 s; the other way round the BMS stays off (`pcb/Plan_Carrier_v2.md` 3.2).
2. Firmware with **JP_WDT open**: power on (with JP_AUTOON and the adapter the charge display comes
   first, the power key starts the pump), check the splash ("Wird gestartet …" without a problem line), the homing, the
   power badge.
3. Then JP_WDT fitted; test Service > Tests > Watchdog (the pump must restart within 2 s) and
   Stromausfall-Alarm (armed, hold the power key until the pump goes off after 5.3 s, then release: the
   alarm must sound; held more than another second, the LTC2955 switches on again).
4. Water test before any real use: on mains and on the battery, adapter pulled during an infusion,
   switching off with the question, hard off (the alarm sounds), a watchdog reset during an infusion
   (the question "Neustart … fortsetzen?").

### To check and note (open points of the plan)

| What | How | Where to change |
|---|---|---|
| Key matrix direction | bring-up `3`: which scan direction sees the keys | `KEY_SCAN_ROWS` in `Config.h` |
| Step pulses from the PIO (2026-10-29) | homing and park at 5 mm/s, motor test 0.05-5 mm/s smooth, stop at both switches, S/S stops at once, a short infusion and bolus give the right volume; the diagnostic log shows no `load_cell_gap` with `motor=1` any more | `hw/StepGen`, DESIGN 10a |
| Sense resistors of the BTT TMC2209 v1.3 | marking (R110 = 0.11 Ω), bring-up `t` | `TMC_R_SENSE` |
| TMC2209 answers without motor supply? | bring-up `t` on USB only | (decides whether "Antrieb antwortet nicht" can come on USB) |
| Servos during a reset | bring-up `s` → `r`: do the arms move? | `RESUME_AFTER_RESET` (continue after a restart) |
| ADC gains | bring-up `5` or Service > Energie > Akku/Netzteil gemessen (multimeter) | stored in the settings |
| Battery capacity | Service > Energie > Nennkapazität; the pump learns the real capacity | stored |
| Battery thresholds (30 min / 20 % / 5 min / 10.3 V / 9.9 V / 9.6 V) | after the first discharge measurements | `app/PowerManager.cpp`, `app/PowerAlarms.h` |
| Flange switch | closes to GND with the syringe (NO contact); unplug it: Service > Tests > Tasten & Schalter must read "frei" | `FLANGE_ACTIVE_HIGH` |
| Motor direction | the head must move right at the first start; else "Störung (E22)" | Service > Motor & Antrieb > Richtung umkehren |
| Force sensor rate | Service > Kalibrierung > Messrate = RATE jumper of the HX711 (10 Hz default) | stored |
| Calibration | Service > Kalibrierung: Kraftsensor, Volumen pro cm (10/15/20 ml abgeben und wiegen; for the best accuracy 20 ml and a 0.01 g scale), Leerposition, Vol./cm aus Füllung (a weighed filling: syringe filled minus pushed out completely; needs the Leerposition first); Service > Servos: open/closed angle of the gripper arms (saved on every change) | stored |
| Display | stays dark: `DISPLAY_SPI_MODE`; upside down: `DISPLAY_ROTATION` | `Config.h` |
| Empty position pressed with 5 N (2026-11-28) | calibrate again (Service > Kalibrierung > Leerposition) with an empty syringe of the type in use: the result shows how far the press went past the touch ("+… mm"); after an infusion of the whole syringe "Spritze leer" leaves only the dead space of the tip | `Kraft Leerpos.`, DESIGN 3.2 |
| Plunger search false contact (2026-11-28) | load a syringe with the plunger far out: the search stays fast up to the plunger; serial "plunger search: false contact" or the log `approach` with `phase=taring` shows where the guide is stiff | `APPROACH_FALSE_CONTACT_MM`, DESIGN 4.3 |
| Load test (2026-11-28) | Service > Tests > Belastungstest (or Energie > Akku entladen), without a syringe: "Leise" must be silent, "Laut" closes and opens the arms at the right turn; "Schritte" after 10 cycles near 0,00 mm; to drain the battery pull the adapter and let it run until the pump switches off (full before: the capacity is learnt) | DESIGN 3.8 |
| Pressure alarm "Aus" (2026-11-28) | no occlusion alarm above "Hoch", gauge up to the force limit, "Alarm aus" on the main screen; the force limit still stops | DESIGN 3.7 |
| Bolus mode "Menge und Zeit" (2026-11-28) | water test: 0.5 ml in 30 s while running, weighed; ▶ "Ende" stops only the bolus; paused: the pump stays paused after the bolus | DESIGN 3.3a |
| Duo LED colours | Service > Tests > LED & Summer: "LED grün" must light green; if not, switch "Rot/Grün tauschen" there (stored, kept by both resets; since 2026-11-28) | default `LED_COLORS_SWAPPED` in `Config.h` (first panel 2026-10-28: legs swapped, `true`) |

The service menu has no menu item: in the main menu (no infusion) hold **▲ and ▼ together for 3 s**.
The serial port (115200 baud) logs the boot steps, state and alarm changes and a heartbeat.
The onboard LED of the Pico shows only the start: on, fast blinking while it waits for the serial monitor,
a short blink per boot step, dark after the last one (since 2026-10-30). Steady on = hung during the start.

## Operation (short)

Keys: ▲▼ select/change, ◀ back (hold = main screen), ▶ open (main screen: Bolus; with the bolus mode
"Menge und Zeit" amount → time → "Bolus prüfen", ▶ "Ende" stops a running one, DESIGN 3.3a), OK select (main
screen: Menü), **S/S** start/stop (hardware interrupt, stops every motion at once), **SYR**
load/remove the syringe, **⏻** switch off (a question during an infusion; held 5 s = hard off).
Power on → SYR → insert the syringe (the spring clamp holds it) → the head finds the plunger by
itself → OK → Rate/Volumen/Zeit, ▶ Weiter → "Überprüfen" → S/S. Priming the line: Menu > Leitung füllen.
After the infusion with an empty syringe ("Spritze leer"): **OK Aus** → "Ausschalten?" → the arms open, take
the syringe out, then the head drives to the park position (no homing) and the pump switches off (2026-10-31).
Top right: battery with percent on the battery, the plug on the adapter (with a charging battery
while it charges). Menu > Akku shows the charge and how long the battery lasts. Details: DESIGN.md
sections 1 and 3.

## Diagnostic log (DESIGN 10)

Measured values every 60 s (10 s for 5 min after the start, after plugging or pulling the adapter
and after a change of the charger status) and events (starts, adapter, charger, every battery
estimate with its inputs, faults, alarms, pump states, the FRAM event log) go into a ring of 1 MB in
the Pico flash, about 32 000 records (about 3 weeks of running). Read out over USB with
`tools/log_reader/log_lesen.py` (CSV files and a battery chart), or by hand in the serial monitor:
`log`, `log ab <nr>`, `log info`, `log loeschen`, `status`, `hilfe`. The force on the plunger live
(to set the pressure levels): `tools/log_reader/druck_live.py`, or `druck` / `druck aus` by hand.
The motor driver (current, StealthChop values, learned coil and back-EMF, a current recommendation; for a
quiet motor, DESIGN 10a): `tools/log_reader/motor_pruefen.py` (report) and `motor_pruefen.py --live 30`
(records a homing or park move and rates the StealthChop regulation), or `motor` / `motor live` / `motor aus`.
Service > Diagnose-Log shows
the state and clears it.

## Safety (active)

- The step timer checks the limit switches before every step (NC wiring: a broken wire reads as
  triggered), also the switch behind the head: a motor that turns the wrong way stops there.
- S/S stops by interrupt; the following key press never restarts anything. S/S during a bolus
  pauses the whole infusion. S/S keeps working when the port expander fails (notice E60).
- Force limit and occlusion alarm (with pressure relief) while the force sensor is calibrated.
- Grippers open before every retract, so a gripped plunger is never pulled back. A restart during
  an infusion never opens them: the FRAM journal keeps the syringe gripped; continuing only after a
  confirmation and only when the position is certain (else unload and reload).
- "Überprüfen" before every new start; the start warns when the battery will not last.
- Battery levels with alarms ("Akku schwach", "Akku fast leer", "Akku leer": paused, then switched
  off in order); pulling the adapter keeps the infusion running.
- Power-fail alarm armed during every infusion: a power loss without the orderly switch-off sounds.
- External watchdog (STWD100) and internal watchdog; three watchdog resets in a row → safe mode
  ("Nicht bereit (E50)").
- The TMC2209 status (reset, driver error) is read every 100 ms while dosing; after a failure the
  infusion can only continue after unloading and loading the syringe again.
- A stuck or open HX711 data line reads as "sensor offline"; prime needs the sensor too.

## Code structure

```
diy_perfusor/
  diy_perfusor.ino      setup()/loop() -> app::begin()/app::loop()
  src/
    Config.h  Pins.h    constants and pin map (carrier v2)
    fonts/              FreeSans with Latin-1 (umlauts), generated by tools/fontconvert
    hw/                 drivers: Buttons Switches Motor LoadCell Grippers Indicators PowerMonitor BootInfo
                        Display I2cBus PortExpander Ina226 Fram PowerControl
    ui/                 UI framework, no pump knowledge: Theme Painter Widgets Icons Format Screen
                        ScreenManager MenuScreen ValueEditScreen ChoiceScreen DialogScreen
    app/                App AppMenus AppKeys AppStatus (start, loop, menus, keys, status bar),
                        Context, Devices, Board, Settings, Program, Syringe, PlungerApproach,
                        Pump (state machine), Alarms, OcclusionDetector, ErrorCodes,
                        Battery, PowerManager, PowerAlarms, PowerFlow, NvStore, Journal, Storage,
                        Recovery
    screens/            user screens: Splash Main Program Review Bolus Prime InfusionInfo Syringe
                        Alarm About PowerScreens (charge display, notices, battery)
    screens/service/    service screens: ForceCal VolumeCal EmptyCal Gripper KeysTest MotorTest
                        Driver ForceLive SystemInfo BoardScreens (energy, devices, counters, log)
tools/
  simulator/            interactive PC simulator in the browser (python simulator.py)
  ui_preview/           PC simulation, tour, tests, widget gallery
  board_bringup/        standalone bring-up of the carrier v2 (serial menu)
  display_test/         standalone display test
  fontconvert/          Latin-1 font generator
```

Code and comments are English, every display text is German (UTF-8, numbers through `ui/Format`).
A new screen derives from `Screen` (DESIGN 5.2), takes `Context&`, draws only its body and returns
its softkeys; it is created and wired in `app/App.cpp` and added to the tour in
`tools/ui_preview/preview_*.cpp`. Its title must fit beside the widest power badge (the tour checks
it). A technical fault on a user screen gets a code from `app/ErrorCodes.h`.

## Simulator (`tools/simulator/`)

Until the board is there, every function can be tried on the PC: the real firmware against the
simulated carrier v2, in the browser with display, keys, LEDs and buzzer, and controls for adapter,
battery, syringe, faults, jumpers, resets and a time lapse. `python simulator.py` in that folder
(Windows, Visual Studio). Details: [tools/simulator/README.md](tools/simulator/README.md).

## PC tools (`tools/ui_preview/`)

```
cd firmware/tools/ui_preview
python build.py            # whole app with simulated hardware, scripted tour -> out/frames/*.png
python build.py --test     # 82 logic tests (pump, program math, settings, v2 drivers, power, FRAM, restart)
out\test.exe --slice 30    # the same tests with 30 ms loop passes (as while frames are drawn)
python build.py --gallery  # widget gallery -> out/gallery/*.png
python build.py --docs     # tour, then copy the overview to docs/ui_preview.png
python build.py --check src-file.cpp ...   # compile-only check
```

Needs g++, clang++, zig or MSVC (found automatically) and Pillow; options `--cxx`, `--gfx`.
