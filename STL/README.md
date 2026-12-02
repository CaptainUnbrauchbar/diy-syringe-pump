# 3D-Printable Parts (`STL/`)

Ready-to-print STL meshes exported in their recommended print orientation (`../makros/STL_Export_2.FCMacro`, 0.01 mm / 3° fine tessellation).

> **Standard build vs. variants:** The 54 files directly inside `STL/` form the **current standard build** ("Flachpult" 174 mm enclosure with `Hub_Reserve = 5`, 1.69″ IPS ST7789 display, 4-piece split housing, compact magnetic gripper coupling, enclosed "Haube" syringe clamp, and magnetic tubing clips). Optional or alternative part sets live in `STL/variants/` so it is always clear which files belong together.

See also the PrusaSlicer / Bambu Studio project in [`../print/DIY_Perfusor.3mf`](../print/DIY_Perfusor.3mf).

---

## Standard Build (`STL/`)

All 54 core STL files directly in this folder:

### Mechanics & Linear Drive
| File | Description | Qty | Material | Notes |
|---|---|---:|---|---|
| `D01_Grundplatte.stl` | Base plate / chassis spine | 1 | PETG / PLA | Houses PCB v2 bosses and linear rail |
| `D02_Festlagerbock.stl` | Fixed bearing block (leadscrew + rod, rear lid screw boss) | 1 | PETG | Press-fit 608ZZ / flange bearings |
| `D03_Motorhalter.stl` | NEMA 17 motor mount | 1 | PETG | For 23 mm pancake stepper |
| `D04_Zell_Lagerbock.stl` | Load cell & idle bearing block | 1 | PETG | Supports load cell fixed end & lid screw |
| `D05_Mitnehmer.stl` | Leadscrew nut carrier / belt pulley carriage | 1 | PETG | Prism rod clamp |
| `D05_Klemmdeckel.stl` | Rod clamp cap for `D05_Mitnehmer` | 1 | PETG | 3× M3×10, leave ~1 mm clamp gap |
| `D05_Polster_ho.stl`, `_hu.stl`, `_vo.stl`, `_vu.stl` | TPU grip pads for `D05` rod clamp | 4 | TPU 95A | Printed flat |
| `D07_Flanschgabel.stl` | Syringe barrel flange fork (mounts to load cell) | 1 | PETG | Houses flange detection switch |
| `D19_Stopper_links.stl`, `D19_Stopper_rechts.stl` | Linear rail end stops (left / right) | 1+1 | PETG / PLA | Left stop with M3 screw into base |
| `D20_Klemmplatte.stl` | Clamping plate for left limit switch | 1 | PETG / PLA | Small flat plate |

### Drive Head & Magnetic Gripper Coupling (`KU_Kompakt = 1`)
| File | Description | Qty | Material | Notes |
|---|---|---:|---|---|
| `D08_Antriebskopf.stl` | Plunger drive head | 1 | PETG | Print on plunger contact face |
| `D08_Klappe.stl` | Drive head rear cover (servo pocket) | 1 | PETG / PLA | Print outside down |
| `D08_Klemmdeckel.stl` | Rod clamp cap for `D08_Antriebskopf` | 1 | PETG | 3× M3×10, leave ~1 mm clamp gap |
| `D08_Polster_ho.stl`, `_hu.stl`, `_vo.stl`, `_vu.stl` | TPU grip pads for `D08` rod clamp | 4 | TPU 95A | Printed flat |
| `D22_Druckpolster.stl` | Plunger force transfer pad (nubs) | 1 | TPU 95A | Front face down, nubs up |
| `D09_Arm_vorn_kompakt.stl`, `D09_Arm_hinten_kompakt.stl` | Plunger gripper arms (compact hubs) | 1+1 | PETG / PLA | 6×2 mm magnets + radial notch |
| `D28_Huelse_vorn.stl`, `D28_Huelse_hinten.stl` | MG90S servo spline-to-hex sleeves | 1+1 | PETG | Press-fit onto servo spline |
| `D28_Mitnehmer_vorn_kompakt.stl`, `D28_Mitnehmer_hinten_kompakt.stl` | Magnetic coupling drive discs (compact hubs) | 1+1 | PETG | 6×2 mm magnets + V-rib, M2.5×10 screw |

### Syringe Barrel Clamp ("Haube" – default)
| File | Description | Qty | Material | Notes |
|---|---|---:|---|---|
| `D10H_Buegel.stl` | Enclosed hinged clamp hood (split claw) | 1 | PETG / PLA | Print upside down on flat top |
| `D10H_Turm.stl` | Clamp tower with individual spring slots | 1 | PETG / PLA | 2× M3 threaded inserts from bottom |
| `D10H_Fuss.stl` | Clamp pivot base / pin cradle | 1 | PETG / PLA | Retains Ø4 mm hinge pins |

### Enclosure ("Flachpult", 4-part split `GH_Teile = 4`) & Internals
| File | Description | Qty | Material | Notes |
|---|---|---:|---|---|
| `D11_Unterteil_A.stl`, `D11_Unterteil_B.stl` | Lower housing shell (left / right halves) | 1+1 | PLA / PETG | Split for 256 mm beds; 6×3 mm magnets |
| `D12_Deckel_A.stl`, `D12_Deckel_B.stl` | Upper lid (left / right halves) | 1+1 | PLA / PETG | Joined with 2× M2×10 seam screws + magnets |
| `D27_Bodenschale.stl` | Bottom cover tray under `D01` | 1 | PLA / PETG | Flush with `D11` |
| `D18_Akkuwanne.stl` | 3S LiPo battery tray (61×26.6×21.5 mm, snap latch) | 1 | PETG | Print upright on legs (supports under floor) |
| `D24_Leitungsclip.stl`, `D25_Leitungsclip.stl` | Dovetail tubing clips (with 6×2 mm magnet pocket) | 1+1 | PETG / PLA | Reversible (working / stowed position) |
| `D26_DC_Blende.stl` | Left-side DC barrel jack bezel (multi-color icons) | 1 | PLA / PETG | Face down for recessed icons |
| `D29_Kabelkanal.stl` | Internal cable duct on `D03` | 1 | PLA / PETG | Print on side wall |

### Front Panel (`GH_Pult_Variante = 1`, 1.69″ IPS ST7789)
| File | Description | Qty | Material | Notes |
|---|---|---:|---|---|
| `D14_Pult.stl` | Front control bezel for 1.69″ display + 8 keys | 1 | PLA / PETG | Front face down |
| `D14_Displayhalter.stl` | Screw-on U-frame retaining the 1.69″ module | 1 | PLA / PETG | 4× M2×6 |
| `D14_Tastentraeger.stl` | One-piece tactile switch carrier (`GH_TT_Variante = 1`) | 1 | PLA / PETG | Pocket side down |
| `D30_Frontleiste.stl` | Front trim strip below `D14_Pult` | 1 | PLA / PETG | Anchors to `D01` bosses |
| `D16_Kappe_1_links.stl` … `D16_Kappe_8_start.stl` | 8 labeled keycaps (`◀ ▲ ▼ ▶`, Syringe, `OK`, `⏻`, `S/S`) | 8 | PLA / PETG | Flange down, icons up |

### Optional Drip Collar
| File | Description | Qty | Material | Notes |
|---|---|---:|---|---|
| `D31_Tropfkragen.stl` | Single-file dual-material drip collar under `D07` slot | 1 | PETG + TPU 95A | Filament swap PETG → TPU at **14.7 mm** Z height |

---

## Variants (`STL/variants/`)

Each folder contains a self-contained alternative set of STLs and notes which standard files it replaces and which FreeCAD `Param` / firmware option controls it:

| Folder | Purpose | Replaces in `STL/` | Parameters / Config |
|---|---|---|---|
| `variants/display_2.4in/` (11 files) | Front panel for larger 2.4″ ST7789 (240×320) display with tighter key grid | `D14_Pult`, `D14_Tastentraeger`, `D30_Frontleiste`, all 8× `D16_Kappe_*` (and omit `D14_Displayhalter`) | FreeCAD `GH_Pult_Variante = 2`; Firmware `DISPLAY_PANEL 2` |
| `variants/keypad_module/` (2 files) | Enclosed 2-piece pre-wired keypad box (`D14_Tastenrahmen` + `D14_Tastenschale`) so switches can be soldered on the bench | `D14_Tastentraeger.stl` (1.69″ panel only) | FreeCAD `GH_TT_Variante = 2` (see `../pcb/anleitungen/Anleitung_14_Tastenmatrix.md`) |
| `variants/lid_one_piece/` (1 file) | Single-piece lid `D12_Deckel_Full.stl` (no seam, magnets, or seam screws needed; print standing on right end wall, 174 mm tall) | `D12_Deckel_A.stl` + `D12_Deckel_B.stl` | FreeCAD `D12_Deckel` from `02_Druckteile_Ganz` |
| `variants/coupling_standard_hubs/` (4 files) | Earlier larger-hub gripper arms & drive discs (tighter flange clearance) | `D09_Arm_*_kompakt.stl` + `D28_Mitnehmer_*_kompakt.stl` | FreeCAD `KU_Kompakt = 0` |
| `variants/clamp_classic_d10/` (2 files) | Classic open syringe clamp (`D10_Buegel` + `D10_Lagerbock`) instead of the enclosed "Haube" clamp | `D10H_Buegel.stl`, `D10H_Turm.stl`, `D10H_Fuss.stl` | Built automatically in `02_Druckteile` |
| `variants/drip_collar_multimaterial/` (2 files) | Split `D31_Tropfkragen_PETG.stl` + `D31_Tropfkragen_TPU.stl` bodies for multi-extruder / AMS printers | `D31_Tropfkragen.stl` | Alternative to manual filament swap |

