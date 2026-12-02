# DIY-Perfusor

**An open-source, medical-device-inspired syringe pump developed end to end — parametric FreeCAD mechanics, custom 4-layer KiCad carrier PCB, RP2350 C++ firmware, and real-time PC simulation.**

[![CI](https://github.com/CaptainUnbrauchbar/diy-syringe-pump/actions/workflows/ci.yml/badge.svg)](https://github.com/CaptainUnbrauchbar/diy-syringe-pump/actions/workflows/ci.yml)
![Firmware](https://img.shields.io/badge/firmware-v1.0.0-1F5FBF)
![MCU](https://img.shields.io/badge/MCU-RP2350%20(Pico%202%20W)-1F5FBF)
![CAD](https://img.shields.io/badge/CAD-FreeCAD%201.1%20(Python)-1F5FBF)
![PCB](https://img.shields.io/badge/PCB-KiCad%2010%20(4--layer)-1F5FBF)
![License](https://img.shields.io/badge/license-MIT-green)

> [!CAUTION]
> **Not a medical device.** This project is a personal engineering and portfolio prototype built for laboratory/educational exploration only. It has no regulatory approval and **must never be used for clinical, diagnostic, or patient infusion purposes**.

![DIY-Perfusor prototype with 50 ml syringe clamped](docs/portfolio/images/hero.jpg)

---

## Overview & Key Figures

Modelled on the workflow and safety philosophy of the clinical B. Braun Perfusor Space, **DIY-Perfusor** is designed around 50 ml B. Braun Original Perfusor syringes. It combines automatic syringe detection and motorized plunger clamping, load-cell occlusion sensing, mains/3S-LiPo seamless power switching, external watchdog supervision, and FRAM-backed restart recovery.

| Domain | Current State |
|---|---|
| **Mechanics & CAD** | **4 design generations** converging on the compact 70 mm low-profile *"Flachpult"* enclosure (`174 mm` length, `Hub_Reserve = 5`). Built reproducibly from **42 chained FreeCAD Python macros** driven by **1,085 centralized parameters** (`Param`). **54 standard STLs** in [`STL/`](STL/README.md) + **6 documented variant sets** in [`STL/variants/`](STL/variants). |
| **Electronics (Carrier v2)** | Custom **4-layer KiCad 10** carrier board (200+ parts, JLCPCB PCBA production files included): 15 V medical-grade supply, TI BQ24133 3S LiPo charger, BQ77915 BMS, INA226 power monitor, LTC2955 on/off controller, STWD100 external watchdog, capacitor-backed power-fail alarm, SPI FRAM, TMC2209 stepper socket, HX711 load cell interface. |
| **Firmware (`v1.0.0`)** | ~**26,700 lines of C++17** targeting **Raspberry Pi Pico 2 W (RP2350)**: PIO step generator with S-curve ramps, StealthChop/SpreadCycle switching, PSI pressure alarms, dual bolus modes, FRAM journal recovery, night mode, 1 MB diagnostic flash log. Verified by **82 automated logic tests (3,108 checks)** and a **real-time browser simulator**. |
| **Portfolio PDF** | 3-page English technical summary: [`docs/portfolio/main.pdf`](docs/portfolio/main.pdf) |

---

## Design Evolution & Hardware Gallery

![Four design generations from open lab rig to Flachpult enclosure](docs/portfolio/images/design_evolution.png)

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/portfolio/images/assembly_open.jpg" alt="Open internal assembly"/>
      <br/><sub><b>Internal assembly (lid open):</b> NEMA 17 pancake stepper, belt drive, linear rail, load cell with flange fork, and carrier PCB.</sub>
    </td>
    <td width="50%" valign="top">
      <img src="docs/portfolio/images/drive_head.jpg" alt="Drive head with servo gripper arms"/>
      <br/><sub><b>Drive head &amp; magnetic slip clutch:</b> Dual MG90S servo grippers with ~0.07 Nm magnetic breakaway clutch and TPU plunger pad.</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/portfolio/images/pcb_v2_render.png" alt="Carrier board v2 3D render"/>
      <br/><sub><b>Carrier board v2 (KiCad 10):</b> 4-layer board with power path, BMS, watchdog, FRAM, expander, and plug-in Pico 2 W / TMC2209.</sub>
    </td>
    <td width="50%" valign="top">
      <img src="docs/portfolio/images/open_board.jpg" alt="Assembled carrier board in housing"/>
      <br/><sub><b>Assembled electronics:</b> Carrier board v2 mounted in the lower housing behind the angled front panel.</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/portfolio/images/prototype_side.jpg" alt="Assembled prototype front view"/>
      <br/><sub><b>Assembled prototype:</b> Angled front bezel with 1.69" ST7789 IPS display, 8 tactile keys, and status LED.</sub>
    </td>
    <td width="50%" valign="top">
      <img src="docs/portfolio/images/power_inlet.jpg" alt="Power inlet and barrel clamp"/>
      <br/><sub><b>Power inlet &amp; tubing clips:</b> Recessed multi-color DC bezel and magnetic dovetail tubing clips.</sub>
    </td>
  </tr>
</table>

### Clinical-Style Firmware UI (`v1.0.0`)

![Firmware UI screens](docs/portfolio/images/firmware_screens.png)

> Display texts are in **German** (matching the clinical Perfusor Space reference); all firmware code and comments are in **English**. See [`firmware/docs/ui_preview.png`](firmware/docs/ui_preview.png) for the full ~240-screen tour sheet and [`firmware/docs/UX_REVIEW_v1.0.0.md`](firmware/docs/UX_REVIEW_v1.0.0.md) for the UX & safety review decisions.

---

## System Architecture

### 1. Mechanics & Parametric CAD (`makros/`, `STL/`)
- **Drive train:** 23 mm NEMA 17 pancake stepper (`17HE08-1004S`) → 16:40 GT2 belt → Tr8×2 lead screw (`0.8 mm/rev`, `16,000 steps/mm` at 1/64 microstepping) on a 150 mm MGN linear rail.
- **Force & syringe sensing:** Load cell mounted between the chassis block (`D04`) and barrel flange fork (`D07`) measures plunger resistance for occlusion detection and hard force cutoffs. Barrel flange and end-stop switches use NC/failsafe logic.
- **Magnetic gripper clutch (`D28`):** Servo gripper arms couple magnetically via 6×2 mm magnets and V-ribs so pulling an arm manually slips cleanly (~0.07 Nm) instead of stripping MG90S gears.
- **CAD-as-Code:** Running [`makros/Aufbau_Alles.FCMacro`](makros/Aufbau_Alles.FCMacro) rebuilds all 665 objects in [`Spritzenpumpe_Testlauf.FCStd`](Spritzenpumpe_Testlauf.FCStd) from scratch, ending each macro with clearance and collision checks across 4 drive positions.

### 2. Electronics — Carrier Board v2 (`pcb/`)
- **Power path & 3S LiPo:** Medical-grade 15 V DC supply (`Mean Well GSM36E15-P1J`, 2×MOPP), TI `BQ24133` charger with seamless adapter/battery switchover, `BQ77915` 3S BMS protection/balancing, and TI `INA226` current/voltage sensing.
- **Supervision & fail-safe:** ADI `LTC2955` push-button controller (asks before powering off during an active infusion), ST `STWD100` external hardware watchdog, `3 × 2200 µF` capacitor-backed power-fail buzzer (~3–4 s audible alarm on total loss), and SPI FRAM journal.
- **Hardware bring-up note:** Prototype bench debugging resolved a Pico 2 W `RT6154` 3.3 V startup latch-up caused by `3V3_EN` rising ahead of the 5 V converter soft-start; the verified RC delay + `VSYS` bleeder + `PWR_KILL` pull-down fix is documented in [`pcb/todo.md`](pcb/todo.md).

### 3. Firmware (`firmware/`)
- **Clean 3-layer separation:** Hardware drivers (`src/hw/`), pump/power/safety state machines (`src/app/`), and hardware-independent UI framework + screens (`src/ui/`, `src/screens/`).
- **Safety & usability (`v1.0.0`):**
  - Guided workflow: `Einlegen → Infusionswerte → Überprüfen` before every start, hardware-interrupt `S/S` stop, guaranteed running/paused status bar on every alarm screen, 2-minute audio pause (`BellOff`).
  - Occlusion alarm levels in **PSI** (with automatic pressure relief and hard force limit), two-step recovery after high-priority alarms, and dual bolus modes (volume/rate & volume/time).
  - Real-time PIO step generator (`hw/stepgen.pio`) with S-curve acceleration ramps, StealthChop/SpreadCycle speed switching, 1 MB flash diagnostic ring logger, and an automated endurance stress test.

---

## AI-Assisted Engineering

This project deliberately leverages **AI-assisted workflows (Claude / Claude Code)** as a force multiplier for a solo engineer building across mechanical CAD, 4-layer PCB design, and embedded C++ — while keeping physical measurements, safety architecture, hardware debugging, and final engineering sign-off strictly in human hands:

- **Parametric CAD-as-Code:** Instead of brittle manual GUI edits, the entire 3D assembly is expressed as 42 reproducible Python macros with automated 4-position collision/clearance verification and a dedicated workspace skill ([`.claude/skills/spritzenpumpe-makros/`](.claude/skills/spritzenpumpe-makros/SKILL.md)).
- **Hardware-in-the-Loop PC Simulation & Test Suite:** AI accelerated building full register-level PC stubs (`fake_hw`, `fake_power`, `fake_i2c`), **82 automated logic tests**, a scripted 240-screen visual regression tour, an interactive browser simulator, and a systematic safety/UX audit ([`UX_REVIEW_v1.0.0.md`](firmware/docs/UX_REVIEW_v1.0.0.md)).
- **PCB Design Assurance:** AI supported FMEA matrix drafting, datasheet-constrained placement checklists, and point-by-point technical rebuttal/verification of external schematic reviews ([`pcb/berichte/`](pcb/berichte)).
- **Full Transparency:** Project conventions, engineering trade-offs, and iterative build logs are preserved openly in [`CLAUDE.md`](CLAUDE.md) and [`Spritzenpumpe_Projektdoku.md`](Spritzenpumpe_Projektdoku.md).

---

## Quick Start

### 1. Run Firmware Tests & Browser Simulator (No Hardware Required)

Requires a C++17 compiler (`g++`, `clang++`, `zig c++`, or MSVC on Windows), Python 3.10+, and `Adafruit_GFX_Library` (for UI rendering, also `pillow`):

```bash
# Run all 82 automated firmware logic tests (3,108 checks)
cd firmware/tools/ui_preview
python build.py --test
./out/test --slice 30

# Render the full ~240-screen UI overview sheet
python build.py
```

On Windows with Visual Studio (MSVC), launch the real firmware inside an interactive browser simulator (simulated mains, 3S battery, syringe, load cell, and fault injection):

```bash
cd firmware/tools/simulator
python simulator.py
```

See [`firmware/tools/simulator/README.md`](firmware/tools/simulator/README.md) for details.

### 2. Compile & Flash Firmware (Raspberry Pi Pico 2 W)

Uses the **Earle Philhower** `arduino-pico` core with 1 MB LittleFS reserved for the diagnostic ring log:

```bash
arduino-cli compile --fqbn rp2040:rp2040:rpipico2w:flash=4194304_1048576 --warnings all firmware/diy_perfusor
```

> [!IMPORTANT]
> For first-time board bring-up, flash [`firmware/tools/board_bringup/`](firmware/tools/board_bringup/board_bringup.ino) with `JP_WDT` open and review [`firmware/README.md`](firmware/README.md) for jumper settings and calibration steps.

### 3. CAD & 3D Printing

- **Inspect the full 3D assembly:** Open [`Spritzenpumpe_Testlauf.FCStd`](Spritzenpumpe_Testlauf.FCStd) in FreeCAD 1.1 (or rebuild everything from scratch using [`makros/Aufbau_Alles.FCMacro`](makros/Aufbau_Alles.FCMacro)).
- **Print parts:** Use the 54 standard meshes directly in [`STL/`](STL/README.md) or [`print/DIY_Perfusor.3mf`](print/DIY_Perfusor.3mf). Alternative hardware configurations (2.4" display, enclosed keypad module, one-piece lid, classic clamp, multi-material drip collar) are organized in [`STL/variants/`](STL/README.md#variants-stlvariants).

### 4. Carrier PCB v2

- **KiCad 10 project:** [`pcb/pump_carrier_pcb/`](pcb/pump_carrier_pcb/) (portable `${KIPRJMOD}` 3D model paths in [`pcb/models/`](pcb/models/)).
- **Manufacturing files:** Ready-to-order Gerbers, BOM, and pick-and-place files in [`pcb/pump_carrier_pcb/production/`](pcb/pump_carrier_pcb/production/). See [`pcb/README.md`](pcb/README.md).

---

## CI/CD Pipeline

Every push and pull request to `main` is validated automatically by [`.github/workflows/ci.yml`](.github/workflows/ci.yml):

1. **`firmware-tests`** — Compiles and executes all 82 firmware logic tests (normal + 30 ms UI slice simulation) and renders the full UI screen tour (`ui-preview-sheet` artifact).
2. **`firmware-build`** — Compiles `diy_perfusor`, `board_bringup`, and `display_test` for `rp2040:rp2040:rpipico2w` via `arduino-cli` and uploads the `.uf2` binary.
3. **`cad-and-pcb-checks`** — Syntax-checks all FreeCAD macros and Python tools, and verifies KiCad PCB path portability and production asset completeness.

Tagging a release (`v*`) triggers [`.github/workflows/release.yml`](.github/workflows/release.yml) to publish a GitHub Release with the compiled `.uf2`, PCB production package, and portfolio PDF.

---

## Repository Structure

| Path | Contents |
|---|---|
| [`firmware/`](firmware/README.md) | RP2350 C++17 firmware (`v1.0.0`), design spec ([`DESIGN.md`](firmware/docs/DESIGN.md)), UX/safety review, PC tests, browser simulator, diagnostic log tools |
| [`makros/`](makros/) | 42 chained FreeCAD 1.1 Python macros, helper library [`sp_helfer.py`](makros/sp_helfer.py), and vendor STEP models (`kaufteile/`) |
| [`STL/`](STL/README.md) | 54 standard-build printable STLs + 6 variant sets in `STL/variants/` |
| [`print/`](print/) | Pre-configured slicer `.3mf` projects |
| [`pcb/`](pcb/README.md) | Carrier Board v2 KiCad 10 project, JLCPCB production files, 3D models, BOMs, wiring guides, and design reviews |
| [`docs/`](docs/) | English engineering portfolio ([`portfolio/main.pdf`](docs/portfolio/main.pdf)), CAD check reports, and architecture proposals |
| [`Spritzenpumpe_Testlauf.FCStd`](Spritzenpumpe_Testlauf.FCStd) | Complete FreeCAD 1.1 assembly built from `makros/Aufbau_Alles.FCMacro` |
| [`Spritzenpumpe_Projektdoku.md`](Spritzenpumpe_Projektdoku.md) | Detailed engineering log & dimension reference *(German)* |
| [`CLAUDE.md`](CLAUDE.md), [`.claude/`](.claude/) | AI collaboration rules and FreeCAD macro skill *(German)* |
| [`.github/workflows/`](.github/workflows/) | GitHub Actions CI & Release pipelines |

> **Language note:** Code, top-level documentation, and the engineering portfolio are in **English**. Detailed historical engineering logs (`Spritzenpumpe_Projektdoku.md`, `pcb/Plan_Carrier_v2.md`, macro comments) and pump on-screen UI texts are in **German**.

---

## License

Released under the **MIT License** — see [`LICENSE`](LICENSE).
