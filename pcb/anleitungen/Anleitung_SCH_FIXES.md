# KiCad 10 Umbau-Anleitung: DIY Perfusor Carrier PCB (Rev. v2 -> v3)

Diese Anleitung führt dich Schritt für Schritt durch alle Schaltplan-Änderungen in **KiCad (`Eeschema 10.0.6`)**[cite: 2]. Sie ist so sortiert, dass du gleiche Arbeitsschritte gebündelt und ohne Sucherei abarbeiten kannst.

---

## 1. Spickzettel: KiCad-Bedienung für ASIC-Designer

Falls du Tools wie *Cadence Virtuoso* gewohnt bist, findest du hier die direkte Übersetzung der Shortcuts für den KiCad-Schaltplaneditor (`Eeschema`)[cite: 2]:

| ASIC-Begriff (Virtuoso) | KiCad-Äquivalent (`Eeschema`) | Shortcut | Wichtiger Hinweis |
| :--- | :--- | :--- | :--- |
| **Instance Properties (CDF)** | **Symbol-Eigenschaften** (`Value`, `Footprint`, `LCSC`)[cite: 2] | **`E`** | Maus über Bauteil halten + `E` drücken |
| **Copy Instance** | **Bauteil klonen** (inkl. Footprint & LCSC-Nummer!) | **`C`** | **Wichtigster Shortcut!** Spart das neue Heraussuchen von Footprints/LCSC-Nummern |
| **Move** | **Verschieben** (löst Bauteil von Drähten) | **`M`** | Für freie Neuplatzierung |
| **Stretch** | **Ziehen** (Drähte bleiben am Pin kleben) | **`G`** | Ideal, um Platz für ein zusätzliches Bauteil zu schaffen |
| **Add Wire** | **Draht zeichnen** | **`W`** | Klick auf Startpunkt, Klick auf Endpunkt |
| **Delete** | **Löschen** | **`Entf`** | Löscht das Objekt unter dem Mauszeiger |
| **Rotate / Mirror** | **Drehen / Spiegeln** | **`R`** / **`X`** / **`Y`** | Dreht um 90° bzw. spiegelt horizontal (`X`) / vertikal (`Y`) |
| **Net Name (Local)** | **Lokales Netz-Label** (nur aktuelles Blatt) | **`L`** | Beispiel: `SW_G` auf `power_switch.kicad_sch`[cite: 7, 8] |
| **Global Net / Pin** | **Globales Netz-Label** (fünfeckiger Kasten, alle Blätter) | **`Strg + L`** | Beispiel: `VSYS_PP`, `VIN_ADP`, `I2C_SDA`[cite: 1, 2] |
| **No-Connect (`nc`)** | **Nicht-verbunden-Kreuz** (blaues `X`) | **`Q`** | Verhindert ERC-Warnungen an absichtlich offenen Pins[cite: 1, 9] |
| **Check & Save / Lint** | **Electrical Rules Check (ERC)** | **Käfer-Icon** (oben) | Prüft Kurzschlüsse, offene Pins und Tippfehler in Labels |

> **⚠️ WICHTIG FÜR DEINE STÜCKLISTE (BOM / JLCPCB):**
> Deine Bauteile nutzen das Feld **`LCSC`** (für SMD-Bestückung) bzw. **`LCSC_Hand`** (für Handlöt-/THT-Teile)[cite: 2]. Wenn du mit **`E`** den **`Value`** eines Bauteils änderst, **ändere immer auch die `LCSC`-Nummer mit**!

---

## 2. Phase 1: Reine Bauteilwerte & LCSC-Nummern anpassen (Taste `E`)

Hier änderst du keine einzige Leitung, sondern passt nur bestehende Werte an. Fast alle neuen Bauteile hast du bereits auf anderen Blättern im Einsatz – du kannst also deine eigenen, geprüften LCSC-Nummern wiederverwenden[cite: 2]:

1. Öffne das jeweilige Blatt per Doppelklick auf die Subsheet-Box im Main Sheet[cite: 1].
2. Zeige mit der Maus auf das Bauteil und drücke **`E`**.
3. Trage den neuen **`Value`** und die neue **`LCSC`**-Nummer ein:

| Schaltplan-Blatt | Bauteil (`Ref`) | Alter Wert (`LCSC`) | Neuer Wert | Neue LCSC-Nummer & Quelle im eigenen Projekt |
| :--- | :--- | :--- | :--- | :--- |
| **1. Main Sheet** (`pump_carrier_pcb`)[cite: 1, 2] | **`R3`** (`LED_RED_OUT`) | `22k` (`C31850`)[cite: 1, 2] | **`330`** | **`C23138`** (0603, nutzt du bereits für `R_IN1..4` im BMS!)[cite: 2, 15] |
| **1. Main Sheet** (`pump_carrier_pcb`)[cite: 1, 2] | **`R4`** (`LED_GREEN_OUT`) | `1k` (`C21190`)[cite: 1, 2] | **`330`** (oder `470`) | **`C23138`** (0603, 330 Ω)[cite: 2, 15] |
| **1. Main Sheet** (`pump_carrier_pcb`)[cite: 1, 2] | **`R_SV1`**, **`R_SV2`** (Servos) | `1k` (`C21190`)[cite: 1, 2] | **`330`** | **`C23138`** (0603, 330 Ω – erhält vollen 3,3-V-PWM-Pegel)[cite: 1, 2, 15, 22] |
| **4. Power Switch** (`power_switch`)[cite: 7, 8] | **`C_GS2`** (Gate-Source) | `1uF` (`C15849`)[cite: 7, 8] | **`100nF`** | **`C14663`** (0603, nutzt du bereits für `C_VIN1` daneben!)[cite: 7, 22] |
| **4. Power Switch** (`power_switch`)[cite: 7, 8] | **`C_GD2`** (Miller-Cap) | `47nF` (`C1622`)[cite: 7, 8] | **`4.7nF`** (oder `10nF`) | **`C53987`** (0603, 4,7 nF aus `C_GD1` im Charger!) oder `C57112` (10 nF)[cite: 2, 13, 22] |
| **4. Power Switch** (`power_switch`)[cite: 7, 8] | **`R_GS2`** / **`R_G1`** | `100k` / `47k`[cite: 7, 8] | **`47k`** / **`22k`** | **`C25819`** (47k aus `R_G1`) / **`C31850`** (22k aus altem `R3`!)[cite: 2, 7, 22] |
| **6. Charge/PowerPath** (`charge_powerpath`)[cite: 13, 14] | **`L_CHG1`** (1,6 MHz Buck) | `10uH` (`C167223`)[cite: 13, 14] | **`2.2uH`** (oder `3.3uH`) | z. B. **`C408335`** (`FXL0630-2R2-M`, gleiches Footprint `FXL0630`!)[cite: 13, 22] |
| **7. Akku BMS** (`battery_bms`)[cite: 15, 16] | **`R_SNS1`** (BMS-Shunt) | `5m` (`C185817`)[cite: 15, 16] | **`15m`** (oder `10m`) | 2512 Shunt 15 mΩ (z. B. `C2512` Serie, passend zu `F_BAT1` = 5 A)[cite: 15, 22] |

---

## 3. Phase 2: MOSFET-Typen & Symbol-Descriptions bereinigen (Taste `E`)

### A) Auf `power_fail_alarm.kicad_sch`: Viermal `2N7002` durch `AO3400A` ersetzen
Da der `2N7002` erst bei bis zu 2,5 V Gate-Spannung schaltet, bricht er den Alarm vorzeitig ab[cite: 19, 20, 22]. Der `AO3400A` (den du auf dem Buzzer-Blatt als `Q1` schon verwendest[cite: 17, 18]) hat im SOT-23-Gehäuse **exakt dieselbe Pinbelegung (1 = G, 2 = S, 3 = D)**[cite: 17, 19]:
1. Öffne `power_fail_alarm.kicad_sch`[cite: 19, 20].
2. Klicke nacheinander **`Q_HOLD1`**, **`Q_SET1`**, **`Q_CLR1`** und **`Q_ST1`** an und drücke jeweils **`E`**[cite: 19, 20].
3. Ändere **`Value`** von `2N7002` auf **`AO3400A`**[cite: 17, 19, 22].
4. Ändere **`LCSC`** von `C8545` auf **`C20917`**[cite: 17, 19, 22].
5. Lösche im selben Fenster den alten Text im Feld **`Description`** (oder trage `N-Channel MOSFET AO3400A` ein)[cite: 19].

### B) Irreführende Symbol-Descriptions bereinigen (optional, verhindert BOM-Verwechslungen)
Drücke bei diesen Bauteilen kurz **`E`** und passe das Textfeld **`Description`** an das echte Bauteil an (`Value` und `LCSC` stimmen dort bereits!)[cite: 2, 22]:
- **Blatt `monitoring.kicad_sch` -> `U_FRAM1`:** Description von `5V FRAM` auf `3.3V FRAM FM24CL64B` ändern[cite: 5, 6, 22].
- **Blatt `power_switch.kicad_sch` -> `Q_SW1`:** Description von `-20V Vds... IRF7404` auf `-30V Vds P-MOSFET AO4407A` ändern[cite: 7, 8, 22].
- **Blatt `charge_powerpath.kicad_sch` -> `Q_BAT1`, `Q_AC1`, `Q_RB1`:** Descriptions auf `AO4407A` bzw. `AO4406A` anpassen[cite: 13, 14, 22].
- **Blatt `battery_bms.kicad_sch` -> `Q_DSG1`, `Q_CHG1`:** Descriptions auf `AO4406A` anpassen[cite: 15, 16, 22].

---

## 4. Phase 3: Die zwei Verdrahtungs-Korrekturen (Must-Fix)

### 1. BMS-Showstopper an Pin 22 (`PRES`) beheben (`battery_bms.kicad_sch`)
Aktuell zieht `R_HIB1` (`10k`) den Pin 22 (`PRES`) von `U_BMS1` auf `VDD` (+12,6 V), was den Chip dauerhaft in den Hibernate-Modus zwingt (beide MOSFETs bleiben aus)[cite: 15, 16, 22]. So legst du ihn auf `BAT_NEG`:
1. Öffne `battery_bms.kicad_sch` und zoome auf `U_BMS1` (oben rechts am IC bei Pin 22 `PRES` und `R_HIB1`)[cite: 16].
2. Klicke auf die vertikale/horizontale Verbindungsleitung, die von der rechten Seite von `R_HIB1` nach links zur `VDD`-Leitung (Pin 1) führt, und lösche sie mit **`Entf`**[cite: 16].
3. Zeige mit der Maus auf das **`BAT_NEG`-Massesymbol** direkt darunter (bei Pin 16 `CBI` oder `R_OCD1`) und drücke **`C`** (Klonen)[cite: 16].
4. Setze das geklonte `BAT_NEG`-Symbol rechts neben `R_HIB1` ab und verbinde es per **`W`** (*Wire*) mit dem rechten Pin von `R_HIB1`[cite: 16].
   - *Ergebnis:* `PRES` (Pin 22) ist über `R_HIB1` (`10k`) sauber mit `BAT_NEG` (`VSS`) verbunden[cite: 15, 16, 22].

### 2. Auto-On-Jumper auf das geschützte Netz `VIN_F` legen (`power_switch.kicad_sch`)
Damit bei einer Verpolung an der Schraubklemme `J3` keine negative Spannung am `ON`-Pin von `U_PWR1` anliegt[cite: 1, 7, 8, 22]:
1. Öffne `charge_powerpath.kicad_sch` und schau oben links hinter die Sicherung `F1`: Dort liegt das lokale Netz-Label **`VIN_F`**[cite: 13, 14].
2. Lösche den kleinen Text `VIN_F` (oder ersetze ihn) und füge mit **`Strg + L`** ein **Globales Label** mit dem Namen **`VIN_F`** an genau dieser Leitung ein[cite: 13, 14].
3. Wechsle auf `power_switch.kicad_sch`, klicke links am Jumper `JP_AUTOON1` (Pin 1) auf das globale Label `VIN_ADP`, drücke **`E`** und ändere den Namen von `VIN_ADP` in **`VIN_F`**[cite: 7, 8, 22].

---

## 5. Phase 4: Fehlende Kondensatoren, Pull-ups & Dioden per „Klon-Trick“ (`C`) ergänzen

> **Der Klon-Trick:** Suche neue Widerstände oder Kondensatoren **nicht** über das Symbol-Menü (`A`), sondern zeige auf ein vorhandenes Bauteil mit dem gewünschten Wert (z. B. irgendeinen `10k`-Widerstand oder `100nF`-Kondensator), drücke **`C`**, platziere die Kopie und verdrahte sie mit **`W`**. So stimmen Footprint (`0603`/`1206`) und `LCSC`-Nummer sofort automatisch!

### Blatt 1: `pump_carrier_pcb.kicad_sch` (Main Sheet)
- [ ] **Hold-Up-Elko an `PICO_VSYS`:** Klone `C2` (`100uF 35V`, `C165537`) mit **`C`** und hänge ihn zwischen das Netz **`PICO_VSYS`** (Kathode von `D1` / Pin 39 am Pico) und **`GND`**[cite: 1, 2, 22].
- [ ] **100 nF MLCCs an Display & TMC2209:** Klone `C_VS1` (`100nF`, `C14663`) dreimal mit **`C`** und platziere je einen zwischen:
  1. `J2` Pin 2 (`+3.3V` am Display-Stecker) und `GND`[cite: 1, 2, 22].
  2. `J13` Pin 1 (`VSYS_SW` / `VMOT` am TMC2209) und `GND` (parallel zu `C2`)[cite: 1, 2, 22].
  3. `J13` Pin 7 (`+3.3V` / `VIO` am TMC2209) und `GND`[cite: 1, 2, 22].

### Blatt 2 & 3: `inputs.kicad_sch` & `monitoring.kicad_sch`
- [ ] **Externe `10k`-Pull-ups für `INA_ALERT`, `ALM_STATE` und `WDT_RST` (`monitoring.kicad_sch`):**
  - Klone einen `10k`-Widerstand (z. B. von `inputs.kicad_sch` `R_PU1`, `C25804`) dreimal auf `monitoring.kicad_sch`[cite: 3, 5, 6].
  - Verbinde je einen `10k`-Widerstand zwischen **`+3.3V`** und den Netzen **`INA_ALERT`** (`U_EXP1` Pin 19), **`ALM_STATE`** (`U_EXP1` Pin 18) sowie **`WDT_RST`** (bei `SW_RST1`)[cite: 5, 6, 22].
- [ ] **Entstörkondensator an `WDT_RST` (`monitoring.kicad_sch`):**
  - Klone `C_WDT1` (`100nF`, `C14663`) mit **`C`** und schalte ihn parallel zum Reset-Taster **`SW_RST1`** (zwischen `WDT_RST` und `GND`)[cite: 5, 6, 22].
- [ ] **Schutz für die Tastenmatrix (`KEY_COL0..2`, `KEY_ROW0..1`):**
  - Füge in die Leitungen `KEY_COL0`, `KEY_COL1` und `KEY_COL2` vor dem Stecker `J8` je einen **`330` Ω** (oder `1k`) Serienwiderstand ein (verhindert Push-Pull-Kurzschlüsse bei gleichzeitig gedrückten Tasten)[cite: 1, 5, 6, 22].
  - Ergänze an den beiden Lese-Zeilen `KEY_ROW0` und `KEY_ROW1` je einen **`10k` Pull-up nach `+3.3V`**[cite: 1, 5, 6, 22].

### Blatt 4: `power_switch.kicad_sch`
- [ ] **Glitch-Filter an `PWR_KILL`:** Klone einen Kondensator (`10nF` oder `47nF`, z. B. `C1622`) und hänge ihn zwischen die Leitung **`PWR_KILL`** (Pin 2 von `U_PWR1`) und **`GND`** (verhindert ungewolltes Abschalten bei kurzen EMV-Spitzen > 70 µs)[cite: 7, 8, 22].
- [ ] **Serienwiderstand für Power-Taster (`J_PWR1`):** Klone `R_VIN1` (`1k`, `C21190`) und setze ihn in Reihe zwischen `J_PWR1` Pin 1 und `U_PWR1` Pin 5 (`PB`)[cite: 7, 8, 22].

### Blatt 5: `stepdown.kicad_sch`
- [ ] **Feed-Forward-Kondensator (`C_FF`) parallel zu `R6`:** Klone einen 0603-Kondensator, drücke **`E`**, stelle `Value` auf **`33pF`** (oder `22pF`–`47pF`, 0603, z. B. LCSC `C1664`) und schalte ihn direkt parallel zum oberen Feedback-Widerstand **`R6` (`100k`)** (zwischen `+5V` und `FB` Pin 4)[cite: 9, 10, 22].
- [ ] **100 nF HF-Bypass am Ausgang:** Klone `C4` (`100nF`, `C14663`) und schalte ihn parallel zu `C5`/`C7` zwischen **`+5V`** und **`GND`**[cite: 9, 10, 22].
- [ ] **Optional – UVLO-Teiler am `EN`-Pin (Pin 5):** Lösche das blaue `X` an Pin 5 (`EN`) von `U1` mit **`Entf`**[cite: 9, 12] und beschalte `EN` mit einem Spannungsteiler (z. B. `330k` nach `VSYS_SW` und `56k` nach `GND`), damit der Regler erst ab ~8,3 V anläuft[cite: 9, 22].
- [ ] **Schriftfeld ausfüllen:** Doppelklick unten rechts auf den leeren *Title Block* -> `Title: 5V Step-Down (TPS54302)`, `Date: 2026-10-13`, `Rev: v2` eintragen[cite: 9, 12].

### Blatt 6: `charge_powerpath.kicad_sch`
- [ ] **Zweiter 10 µF Ausgangskondensator an `VBAT_CHG`:** Klone `C_OUT1` (`10uF 50V`, `C13585`) mit **`C`** und schalte die Kopie direkt parallel zu `C_OUT1` zwischen **`VBAT_CHG`** und **`GND`**[cite: 13, 14, 22].
- [ ] **Textnotiz unter `OVPSET` korrigieren:** Doppelklicke auf den blauen Erklärungstext unter `R_OVP2` und ändere den Text von *„Mit 47k/5,1k schaltet U_CHG bei 16,3 V ab“* auf *„Mit 47k/4,7k schaltet U_CHG bei 17,6 V ab“*[cite: 14, 22].

### Blatt 7: `battery_bms.kicad_sch`
- [ ] **100 nF Filterkondensator an `VC0` (Pin 8):** Klone `C_SNS1` (`100nF`, `C14663`) mit **`C`** und verbinde ihn zwischen **`U_BMS1` Pin 8 (`VC0`)** und **`BAT_NEG`**[cite: 15, 16, 22].

### Blatt 8 & 9: `lowpass.kicad_sch` (Buzzer) & `power_fail_alarm.kicad_sch`
- [ ] **Vorwiderstand in `BZ_5V` (`lowpass.kicad_sch`):** Füge zwischen Drain (Pin 3) von `Q_BZ1` und dem Global Label `BZ_5V` einen **`330` Ω** Widerstand (`C23138`) ein (schont den 3-V-Summer im 5-V-Normalbetrieb)[cite: 17, 18, 22].
- [ ] **Entladewiderstand parallel zu `BZ_ALM1` (`power_fail_alarm.kicad_sch`):** Schalte einen **`4.7k`** (oder `1k`) Widerstand direkt parallel zum Summer **`BZ_ALM1`** (zwischen Pin 1 `+` und `GND`)[cite: 19, 20, 22].
- [ ] **Zweite Diode in Reihe zu `D_CH1` (`power_fail_alarm.kicad_sch`):** Lösche das kurze Drahtstück zwischen `D_CH1` (`1N4148W`) und `VSC`, klone `D_CH1` (`C81598`) mit **`C`** und setze die zweite Diode in Flussrichtung in Reihe zu `D_CH1` (verhindert kurzes Aufpiepen des Alarms, wenn `+5V` beim Anlaufen der Servos kurz um ~0,8 V einbricht)[cite: 19, 20, 22].
- [ ] **Datei `lowpass.kicad_sch` in `buzzer.kicad_sch` umbenennen:**
  1. Im Datei-Explorer eine Kopie von `lowpass.kicad_sch` unter dem Namen **`buzzer.kicad_sch`** anlegen.
  2. Auf dem Main Sheet (`pump_carrier_pcb.kicad_sch`) die Box `Buzzer` anklicken -> **`E`** drücken -> Dateiname von `lowpass.kicad_sch` auf **`buzzer.kicad_sch`** ändern[cite: 1, 2, 17, 22].

---

## 6. Phase 5: Abschluss-Check vor dem PCB-Layout (Annotate & ERC)

Bevor du oben in der Leiste auf „PCB-Editor öffnen“ klickst, führe immer diese 3 Schritte aus:

1. **Bauteile durchnummerieren (`Annotate`):**
   - Menü: **Werkzeuge -> Schaltplan annotieren…** (*Tools -> Annotate Schematic*) -> **Annotieren**. Dadurch bekommen alle mit `C` geklonten Bauteile ihre endgültige Nummer.
2. **Stücklisten- & LCSC-Check (`Symbol Fields Table`):**
   - Menü: **Werkzeuge -> Symbolfelder bearbeiten…** (*Tools -> Edit Symbol Fields...*).
   - Hier siehst du alle Bauteile aller 9 Blätter in einer großen Tabelle[cite: 2]. Sortiere nach `Value` und prüfe mit einem Blick, ob gleiche Bauteilwerte überall dasselbe `Footprint` und dieselbe `LCSC`-Nummer haben.
3. **Electrical Rules Check (`ERC`):**
   - Klicke in der oberen Toolbar auf das **Käfer-Symbol mit Häkchen (ERC)** -> **ERC ausführen**.
   - Alle Fehler (*Errors*) müssen auf **0** stehen, bevor du die Änderungen mit **`F8`** (*Update PCB from Schematic*) in das Layout überträgst.