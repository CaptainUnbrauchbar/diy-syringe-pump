# Carrier Board v2 (`pcb/`)

Custom 4-layer KiCad 10 carrier PCB for the **Raspberry Pi Pico 2 W** (RP2350), replacing the wired v1 perfboard prototype with integrated power management, battery charging, and safety hardware.

## Key Features

- **Power input & 3S LiPo management:** 15 V DC medical adapter input (`GSM36E15-P1J`), BQ24133 3S LiPo charger with power-path, 3S BMS protection, and 3× 2200 µF holdup capacitors.
- **On/Off & Safety Supervision:** LTC2955 push-button power controller, STWD100 external hardware watchdog (resets Pico via `RUN`), and independent power-fail alarm buzzer.
- **Sensors & I/O:** TCA9555 I²C port expander (keypad & limit switches), INA226 voltage/current monitor, SPI FRAM journal memory, HX711 load cell interface, BTT TMC2209 v1.3 stepper driver socket, dual MG90S servo headers, and 1.69″/2.4″ SPI display header.

## Directory Structure

| Path | Contents |
|---|---|
| `pump_carrier_pcb/` | KiCad 10 schematic hierarchy (9 sheets), 4-layer PCB layout (`pump_carrier_pcb.kicad_pcb`), custom symbols, and `netlist/` exports |
| `pump_carrier_pcb/production/` | Ready-to-order manufacturing package (`pump_carrier_v2.zip` Gerbers/drills, JLCPCB BOM, pick-and-place positions, designators, IPC netlist) |
| `models/` | Board STEP export (`platine_v2.step`), mounting-hole coordinates (`platine_v2_loecher.json`), and portable LCSC 3D models (`lcsc.3dshapes/`, linked via `${KIPRJMOD}`) |
| `anleitungen/` | Step-by-step layout & wiring guides (including `Anleitung_14_Tastenmatrix.md` for the front panel keypad & `Tastenmodul`) |
| `berichte/` | Schematic reviews, placement/routing inspections, 3D renders, and pre-order final check (`Finalcheck_2026-10-17.md`) |
| `tools/` | Helper scripts for LCSC part lookup, JLCPCB BOM checks, and wiring diagram generation |

## Key Documents (German)

- [`Plan_Carrier_v2.md`](Plan_Carrier_v2.md) — Complete electrical specification, calculations, FMEA, BOM, and checklist
- [`DESIGN_DECISIONS.md`](DESIGN_DECISIONS.md) — Summary of v2 design decisions
- [`Einkaufsliste_Handbestueckung.md`](Einkaufsliste_Handbestueckung.md) & [`LCSC_Bestellung_Handbestueckung.csv`](LCSC_Bestellung_Handbestueckung.csv) — Hand-soldering & LCSC parts list
- [`todo.md`](todo.md) — Open PCB items and **prototype v2 hardware bring-up fixes** (including the verified Pico 2 W `RT6154` `3V3_EN` RC delay + `VSYS` bleeder + `PWR_KILL` pull-down fix for cold USB / rapid power-cycle latch-up)
- [`Platine_v2_Umriss.dxf`](Platine_v2_Umriss.dxf) & [`Platine_v2_Zonen.dxf`](Platine_v2_Zonen.dxf) — Board outline and component height-zone DXFs exported from FreeCAD

