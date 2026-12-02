# Bereinigte Einkaufsliste Handbestückung (5 PCBs) — TME & Reichelt

**Stand:** Oktober 2026 | **Platine:** `pump_carrier_pcb` (5 Platinen)  
**Bereits vorhanden (aus der Liste gestrichen):**
- Raspberry Pi Pico 2, HX711, TMC2209
- Alle 2,54-mm-Buchsenleisten & Stiftleisten (`A1`, `J10`–`J13`, `JP_*`)
- Alle JST-XH Platinenbuchsen (`B2B-XH-A` bis `B10B-XH-A`) sowie JST-XH Kabelstecker (`XHP-*`)

Damit bleiben **nur noch 15 Positionen** für die Platinen übrig!

---

## 🛠️ Korrigierte TME-Artikelnummern (geprüft auf Einzel-/Kleinmengen!)

| Altes Kürzel | Problem bei TME | **Korrigiertes TME-Symbol** | Details & Mindestmenge (MOQ) |
| :--- | :--- | :--- | :--- |
| `AO4406A` | Nicht gelistet | **`AO4468`** *(oder **`AO4430`**)* | Original Alpha & Omega SOIC-8 N-MOSFET 30 V, 1:1 pinkompatibel (`AO4468`: Logic-Level bis 2,5 V, 8,5–11,6 A, 14 mΩ; `AO4430`: 30 V, 15 A, 11 mΩ). **MOQ: 1 Stk.** |
| `BPT14X` | Bindestrich fehlte | **`BPT-14X`** | Bestar aktiver Piezo-Summer mit Generator, Ø 13,8 mm, RM 7,6 mm, 3–16 V DC. **MOQ: 1 Stk.** |
| `JC-15-B` | Nicht gelistet | **`65474-001LF`** | Amphenol Jumper-Brücke RM 2,54 mm (falls du die Jumper-Kappen noch brauchst). **MOQ: 1 Stk.** |
| `TLR2BWDTD20L0F75` | MOQ 5.000 Stk. (Rolle) | **`SMD1206-0R020`** | Royalohm `CS06S3F200MT5E` Strommesswiderstand 20 mΩ (0,02 Ω), 1206, ±1 %, 0,3 W. **MOQ: 10 Stk. / Vielfaches: 10 Stk.** (20 Stk. kosten nur wenige Cent!) |

---

## Teil 1: Verbleibende Bauteile auf dem PCB (für 5 PCBs)

### A1. Verbleibende THT-Bauteile (8 Positionen)

| Pos. | Referenzen (pro PCB) | Bauteil & exakte Spezifikation | Menge (5 PCBs) | Empf. Bestellmenge | **TME-Symbol** (`tme.eu`) | **Reichelt Bestell-Nr.** (`reichelt.de`) |
| :--- | :--- | :--- | :---: | :---: | :--- | :--- |
| **1** | `J14` (1×) | **AMASS XT30U-M** (od. `XT30PB-M`) Printstecker männlich, vertikal, RM 5,0 mm | **5 Stk.** | **5 Stk.** | **`XT30U-M`** | ❌ *Nicht im Sortiment (bei TME bestellen)* |
| **2** | `J3` (1×) | **Print-Schraubklemme 2-polig**, RM 5,08 mm, ≥ 10 A (`MKDS 1,5/2-5,08`) | **5 Stk.** | **5 Stk.** | **`MKDS1.5/2-5.08`** | `AKL 101-02` *(od. `MKDS 1,5/ 2-5,08`)* |
| **3** | `C2, C_IN1` (2×) | **Elko 100 µF / 35 V**, radial, **Ø 6,3 × 11 mm, RM 2,5 mm**, 105 °C ⚠️ *Kein Ø 8 mm Typ (`RAD FR 100/35`)!* | **10 Stk.** | **10 Stk.** | **`GRC00BA1011VTNL`** *(od. `UVR1V101MED`)* | `RAD 100/35` *(105°C, Ø 6,3×11 mm, RM 2,5)* |
| **4** | `C1` (1×) | **Elko 470 µF / 16 V**, radial, **Ø 8 × 11,5 mm, RM 3,5 mm**, 105 °C Low-ESR | **5 Stk.** | **5 Stk.** | **`EEUFR1C471`** | `RAD FR 470/16` *(od. `RAD FC 470/16`)* |
| **5** | `C_SC1, C_SC2, C_SC3` (3×) | **Elko 2200 µF / 10 V**, radial, **Ø 10 × 16 mm (max. 20 mm hoch!), RM 5,0 mm**, 105 °C ⚠️ *Nicht `RAD FR 2.200/10` (25 mm hoch)!* | **15 Stk.** | **15 Stk.** | **`EEUFM1A222`** *(od. `UVR1A222MPD`)* | `RAD 2.200/10` *(Standard 105°C, Ø 10×16 mm, RM 5,0)* |
| **6** | `F_BAT1` (1×) | **Kfz-Mini-Flachsicherung 5 A** (direkt in THT-Pads einlötbar) | **5 Stk.** | **10 Stk.** | **`0297005.WXNV`** | `KFZ-MINISICH 5A` |
| **7** | `BZ_ALM1` (1×) | **Aktiver Piezo-Summer (mit Generator!)**, Ø ~14 mm, **RM 7,6 mm**, 3–16 V DC | **5 Stk.** | **5 Stk.** | **`BPT-14X`** | ❌ *(Passendes RM 7,6 mm bei TME bestellen)* |
| **8** | `JP_ALM1, JP_AUTOON1, JP_WDT1` (3×) | **Jumper-Kappen RM 2,54 mm** *(nur falls noch nicht vorhanden; Stiftleisten hast du bereits)* | **15 Stk.** | **15 Stk.** | **`65474-001LF`** | `JUMPER 2,54SW` |

---

### A2. Verbleibende SMD-Bauteile zum Nachlöten (7 Positionen)

| Pos. | Referenzen (pro PCB) | Bauteil & exakte Spezifikation | Menge (5 PCBs) | Empf. Bestellmenge | **TME-Symbol** (`tme.eu`) | **Reichelt Bestell-Nr.** (`reichelt.de`) |
| :--- | :--- | :--- | :---: | :---: | :--- | :--- |
| **9** | `Q_AC1, Q_RB1, Q_CHG1, Q_DSG1` (4×) | **N-Kanal MOSFET SOIC-8**, 30 V, Logic-Level (`AO4468` / `AO4430`, 1:1 Ersatz für `AO4406A`, Pinout S=1-3, G=4, D=5-8) | **20 Stk.** | **25 Stk.** | **`AO4468`** *(oder **`AO4430`**)* | `IRF 7401` *(besser `AO4468` / `AO4430` bei TME)* |
| **10** | `Q_BAT1, Q_SW1` (2×) | **P-Kanal MOSFET `AO4407A`** (SOIC-8, -30 V, ≥ 10 A, $\le 15\,\text{m}\Omega$, Pinout S=1-3, G=4, D=5-8) | **10 Stk.** | **15 Stk.** | **`AO4407A`** | `IRF 7416` |
| **11** | `U_FRAM1` (1×) | **I²C FRAM 64-Kbit (8K × 8)**, 3,3 V, **SOIC-8** (`FM24CL64B-G`) | **5 Stk.** | **5 Stk.** | **`FM24CL64B-G`** | ❌ *Nicht im Sortiment (bei TME bestellen)* |
| **12** | `R_AC1, R_SR1, R_INA1` (3×) | **SMD-Shunt 20 mΩ (0,02 Ω)**, 1 %, **Bauform 1206** (MOQ 10 Stk.!) | **15 Stk.** | **20 Stk.** | **`SMD1206-0R020`** | ❌ *Nicht im Sortiment (bei TME bestellen)* |
| **13** | `R_SNS1` (1×) | **SMD-Shunt 5 mΩ (0,005 Ω)**, 1 %, 2 W, **Bauform 2512** | **5 Stk.** | **6 Stk.** | **`WSL25125L000FEA`** | ❌ *Nicht im Sortiment (bei TME bestellen)* |
| **14** | `F1` (1×) | **SMD-Polyfuse (PTC) 3,0 A**, $\ge 15\text{–}30\,\text{V}$, **Bauform 2920** | **5 Stk.** | **6 Stk.** | **`0ZCF0300BF2C`** | `FSMD 300 2920R` |
| **15** | `F_SERVO1` (1×) | **SMD-Polyfuse (PTC) 1,5 A**, $\ge 12\text{–}24\,\text{V}$, **Bauform 1812** | **5 Stk.** | **6 Stk.** | **`0ZCG0150BF2C`** | `FSMD 150 24-1812` |

---

## 📋 Bereinigte Copy-Paste Listen (ohne Steckerleisten & ohne JST-XH)

### 1. TME Quick-Buy Liste (Komplettbestellung aller 15 verbleibenden Platinen-Positionen)
Einfach unter `tme.eu` → *Warenkorb* → *Quick Buy / Schnellkauf* einfügen:

```text
XT30U-M 5
MKDS1.5/2-5.08 5
GRC00BA1011VTNL 10
EEUFR1C471 5
EEUFM1A222 15
0297005.WXNV 10
BPT-14X 5
65474-001LF 15
AO4468 25
AO4407A 15
FM24CL64B-G 5
SMD1206-0R020 20
WSL25125L000FEA 6
0ZCF0300BF2C 6
0ZCG0150BF2C 6
```

*(Falls du auch die 5× `XT30U-F` Akkukabel-Stecker, 10× NTC 10k und 5× DC-Hohlbuchsen brauchst:)*
```text
XT30U-F 5
NTCLE100E3103JB0 10
DC-022B 5
```

---

### 2. Falls du zwischen Reichelt und TME aufteilen möchtest:

**A. Reichelt CSV-Import (`reichelt.de` → *Warenkorb* → *CSV-Import*):**
```csv
AKL 101-02;5
RAD 100/35;10
RAD FR 470/16;5
RAD 2.200/10;15
KFZ-MINISICH 5A;10
JUMPER 2,54SW;15
FSMD 300 2920R;6
FSMD 150 24-1812;6
```

**B. Verbleibende 7 Spezial-Positionen bei TME (`tme.eu` → *Quick Buy*):**
```text
XT30U-M 5
BPT-14X 5
AO4468 25
AO4407A 15
FM24CL64B-G 5
SMD1206-0R020 20
WSL25125L000FEA 6
```
