# Perfusor simulator (PC)

Interactive simulator of the pump on the carrier board v2: the **real firmware** (`diy_perfusor/src`)
runs on the PC against a simulated board, and a browser page shows the display and the keys and
controls everything around the pump. Meant for testing every function until the board is there.

```
cd firmware/tools/simulator
python simulator.py              # builds if needed, opens http://127.0.0.1:8765
python simulator.py --fresh      # a new pump: FRAM and flash erased
python simulator.py --rebuild    # build everything again
```

Needs Windows with Visual Studio (C++ workload, MSVC) and the Adafruit GFX library (as for
`tools/ui_preview`); Python only with its standard library. Stop with Ctrl+C.

## What is simulated

Everything of `tools/ui_preview` (fake_hw, fake_power, fake_i2c, stubs), now running in real time:

- **Power:** adapter (voltage), USB cable, 3S battery (true charge, capacity, internal resistance,
  load), charger BQ24133 with STAT, BMS, fuse, on/off controller LTC2955 (power key, hard off after
  5.3 s, 1 s lockout, auto-on), 5 V rail, power-fail alarm with its storage capacitors.
- **Board:** port expander (keys, status lines, red LED), INA226, FRAM, external watchdog STWD100
  (JP_WDT), the internal watchdog, I²C faults.
- **Mechanics:** drive with limit switches, syringe with plunger and flange switch, occlusion,
  friction, load cell HX711 (10/80 Hz), gripper servos, a weight on the flange fork (force
  calibration), a scale (volume calibration).
- **The Pico:** a reset (watchdog, RUN, power cycle, `rp2040.reboot()`, the USB bootloader) unloads
  the firmware and loads it again, so every global object starts fresh while the world carries on,
  as on the board: the restart recovery from the FRAM journal, the safe mode after reset loops and
  the charge display after a cold start all run for real.

The pump memory (FRAM 8 KB, flash 4 KB: settings, calibration, battery, counters, event log) is
saved to `out/memory.bin` every 10 s and at the end, and loaded at the next start.

## Page

- **Display** at 2×, LEDs, buzzer (audible in the browser, 🔊 switches it off), the power-fail alarm.
- **Keys** with the mouse (hold) or the keyboard: arrows, Enter = OK, S = syringe key, space =
  Start/Stop, P = power key. While a key is held the time runs at 1×, so a short press stays short
  in a time lapse.
- **Time:** pause, 1× … 600×, Max (as fast as the PC can, about 2000×), +1 min / +10 min / +1 h.
- **Tabs:** Start (shortcuts: calibration, syringes, adapter, battery, occlusion), Strom (adapter,
  USB, battery, charger faults, readings), Spritze (insert with a content, flange, occlusion, extra
  force, friction, calibration weight, scale), Fehler (load cell, motor driver: warm, over-temperature,
  short, other error, UART, motor reversed, stalled; I²C, firmware hang, key matrix diodes), Platine (jumpers, watchdog time, RUN reset, cold start, bootloader, erase the
  memory), Log (serial output of the firmware). `#power`, `#syringe`, … in the address open a tab.
- **Pumpe (Sicht der Firmware):** state, screen, alarm, rate, delivered, time left, content, battery
  as the firmware sees it, calibration.

"Kalibrierung übernehmen" sets the force sensor and the empty position as after the service
calibration (the true values of the simulated load cell and syringe); the calibration can also be
done through the service wizards. A jump of the true battery charge is taken over by the firmware's
counter unless "Firmware übernimmt den neuen Ladezustand" is off (then it counts on with its old
value, as after a battery swap while running).

## How it is built

- `world.dll`: the stubs and device models of `tools/ui_preview` plus `world_api.cpp` (the C API for
  Python, the Pico around the firmware: boot, halt, resets) and `dll_loader.cpp`.
- `fw.dll`: all firmware sources, Adafruit GFX and `fw_api.cpp` (begin, loop, status, shortcuts).
  It imports the functions of the stubs from world.dll; their global objects (`Serial`, `Wire`,
  `rp2040`, `EEPROM`, `SPI`) are exported as data (`stub/sim_dll.h`). `simulator.py` compiles both with
  MSVC (`/MD`) and builds the export list of world.dll from the objects (`dumpbin /symbols`: what fw
  needs and world defines).
- `simulator.py`: the build (only when a source is newer than fw.dll), one thread that owns
  world.dll (steps the world in real time or faster, 2-5 ms loop passes), and the HTTP server for the
  page in `web/` (`/frame` RGB565 with the LEDs and buzzer in headers, `/state` JSON, `/log`, `/cmd`).

The scripted tour and the logic tests stay in `tools/ui_preview` (`python build.py`, `--test`).
