# PCB Design Review: DIY Perfusor Carrier PCB (Rev. v2)
**Netzteil:** Mean Well GSM36E15-P1J (15 V / 2,4 A, Medical 2x MOPP)

---

## 1. Main Sheet (`pump_carrier_pcb.kicad_sch`)

### 🔴 Kritische Hardware-Punkte (Must-Fix)
- [ ] **Vorwiderstand rote LED (`R3`) korrigieren:** Aktuell `22k` an `LED_RED_OUT` (`U_EXP1` Pin 20 / `P17` mit 3,3 V) -> ergibt nur ~63 µA LED-Strom (unsichtbar)[cite: 1, 2]. Auf **220 Ω – 330 Ω** ändern[cite: 1, 2]. Auch `R4` (`1k` an `LED_GREEN`) prüfen und ggf. auf **330 Ω – 470 Ω** senken[cite: 1, 2].
- [ ] **HX711 Versorgung (`J10` / `J11`) prüfen:** `J11` Pin 4 (`VDD`) liegt auf `+3.3V`[cite: 1, 2]. Standard-HX711-Breakouts regeln `E+` (`AVDD`) intern auf ~4,3 V und gehen bei 3,3 V Speisung in den Dropout (volles Pico-WLAN-Rauschen auf der Wägezelle).
  - *Lösung:* Feedback-Teiler auf dem HX711-Modul auf < 3,0 V umbauen, Modul mit getrenntem `VCC` (5 V) / `VDD` (3,3 V) nutzen oder den HX711-IC direkt aufs PCB setzen[cite: 1, 2].
- [ ] **Pico `+3.3V`-Strombudget & Display-Backlight (`J2`):** Der 3,3-V-Regler des Pico W (`A1` Pin 36, max. ~300 mA) speist alle 3,3-V-Lasten inkl. TFT-Backlight (`J2` Pin 8 `BLK` fest an `+3.3V`)[cite: 1, 2].
  - *Lösung:* `J2` Pin 8 (`BLK`) über N-MOSFET (PWM-dimmbar) aus `+5V` (mit passendem Vorwiderstand) speisen und **100 nF MLCC** direkt an `J2` Pin 2 (`VCC`) setzen[cite: 1, 2].
- [ ] **ADC-Teiler (`VIN_SENSE` & `VBAT_SENSE`):**
  - *Backpowering:* RP2040-ADC-Pins (`GPIO26`–`GPIO29`) haben ESD-Dioden nach `+3.3V`. Im ausgeschalteten Zustand (`+3.3V` = 0 V) fließt über `R1` (`1M` an `VIN_ADP`) und `R_VB1` (`1M` an `BAT_POS`) ein kleiner Strom (~14 µA) in die `+3.3V`-Schiene[cite: 1, 2].
  - *Impedanz:* $1\text{ M}\Omega \parallel 220\text{ k}\Omega \approx 180\text{ k}\Omega$ erzeugt durch den ~1 µA ADC-Leckstrom des RP2040 ca. 180 mV Offset am Pin[cite: 1, 2]. Bei `VIN_SENSE` (`R1`/`R2`) auf **100 kΩ / 22 kΩ** verkleinern oder Offset in Software kalibrieren[cite: 1, 2].

### 🟡 Schaltungs-Details & Layout-Fallen
- [ ] **Hold-Up-Kondensator an `PICO_VSYS` (`A1` Pin 39):** Hinter der Schottky-Diode `D1` (`SS34`) fehlt ein Pufferkondensator[cite: 1, 2]. Einen **47 µF – 100 µF Elko/MLCC** von `PICO_VSYS` nach `GND` ergänzen, damit kurze `+5V`-Einbrüche beim Anlaufen der Servos (`F_SERVO1` = 1,5 A) den Pico nicht resetten[cite: 1, 2].
- [ ] **Servo-Serienwiderstände (`R_SV1`, `R_SV2`):** Von `1k` auf **220 Ω – 330 Ω** verringern, damit der 3,3-V-PWM-High-Pegel an 5-V-Servos (`J7`) nicht durch interne Servo-Pull-downs einbricht[cite: 1, 2].
- [ ] **TMC2209 Sockel (`J12` & `J13`):**
  - *Footprint-Falle:* Zwei getrennte `1x08`-Sockel haben beide Pin 1 oben (`EN` gegenüber `VMOT`)[cite: 1, 2] – im Layout nicht um 180° verdrehen, besser kombiniertes TMC2209-Footprint nutzen.
  - *Entkopplung:* Je **100 nF MLCC** direkt an `J13` Pin 1 (`VMOT`, parallel zu `C2` = `100uF 35V`) und Pin 7 (`VIO` / `+3.3V`) platzieren[cite: 1, 2].
- [ ] **Netzteil-Eingang (`J3`):** Schraubklemme `J3` gegen Verpolung bei der Montage sichern, da `VIN_ADP` vor der Hauptsicherung `F1` bereits `R1` und `JP_AUTOON1` speist[cite: 1, 2].

### 🟢 Portfolio- & Reliability-Upgrades (Main Sheet)
- [ ] **Redundante Blockadeerkennung (StallGuard4):** Den `DIAG`-Pin des TMC2209 (`J12`) auf einen freien Pin von `U_EXP1` (`P05`–`P07`) führen (zweite unabhängige Okklusionserkennung neben der Wägezelle `J1`)[cite: 1, 2].
- [ ] **ADC-Filterung:** Da `BUZZER` auf `GPIO28_ADC2` (`A1` Pin 34) direkt neben `ADC0`/`ADC1` liegt, Spannungsmessungen in der Firmware per Median-/Mittelwertfilter glätten[cite: 1, 2].
- [ ] **Schaltplan-Lesbarkeit:** Alle 8 Subsheet-Boxen auf dem Main Sheet wie bei `StepDown` mit `In:` / `Out:` oder Hierarchical Pins beschriften[cite: 1].

---

## 2. Input Management (`inputs.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- Topologie aus **10 kΩ Pull-up (`R_PU1..4`)** auf der Steckerseite, **1 kΩ Serienwiderstand (`R_S1..4`)** und **100 nF (`C_F1..4`)** am MCU-Pin ist optimal ($\tau_{\text{fall}} = 0,1\text{ ms}$, $\tau_{\text{rise}} = 1,1\text{ ms}$, $f_c \approx 1,59\text{ kHz}$, Kontaktschutz $I_{\text{peak}} = 3,3\text{ mA}$, sauberer 0,0-V-Low-Pegel)[cite: 3, 4].

### 🔴 Kritische Lücken & Verbesserungen
- [ ] **Ungefilterte Tastenmatrix im selben Kabelbaum (`J8` Pins 1–5):** `KEY_COL0..2` und `KEY_ROW0..1` laufen neben `START_STOP_IN` im selben Kabel, gehen aber ungefiltert in `U_EXP1` (`TCA9555`, nur 100 kΩ interne Pull-ups)[cite: 1, 2, 4].
  - *Lösung:* **330 Ω – 1 kΩ Serienwiderstände** in alle 5 Leitungen setzen; auf den Lese-Leitungen (`KEY_ROW0..1`) externe **10 kΩ Pull-ups nach `+3.3V`** und **1 nF – 10 nF** Filterkondensatoren gegen `GND` ergänzen[cite: 1, 2].
- [ ] **ESD-Schutz an Außensteckern (`J4`, `J5`, `J6`, `J8`):** Berührbare Taster/Schalter können ESD-Impulse über die 10-kΩ-Pull-ups in `+3.3V` koppeln[cite: 1, 3, 4]. Kleine **3,3-V-TVS-Dioden** (z. B. `PESD3V3L1BA`) direkt an den Steckern gegen `GND` platzieren[cite: 1, 4].
- [ ] **Fail-Safe Öffner (`NC`) für `SYR_FLANGE`:** Genau wie bei `LIMIT_LEFT_NC` / `LIMIT_RIGHT_NC` auch den Spritzenflansch-Schalter (`J6`) als Öffner auslegen (Drahtbruchsicherheit + niederohmige GND-Schirmung im geschlossenen Zustand)[cite: 1, 3, 4].
- [ ] **PCB-Platzierung:** `R_PU1..4` und `R_S1..4` nahe an die Stecker (`J4`–`J8`), die Filterkondensatoren `C_F1..4` unmittelbar an die Pins des Pico W setzen[cite: 1, 3, 4].

---

## 3. Monitoring Stuff (`monitoring.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **I²C-Bus:** Adressen konfliktfrei (`TCA9555` = `0x20`, `INA226` = `0x40`, `FM24CL64B` = `0x50`), Pull-ups `R_SDA1`/`R_SCL1` (`3.9k`, ~0,85 mA Sink-Strom) perfekt für 400 kHz[cite: 2, 5, 6].
- **Watchdog-Freigabe:** `R_WDEN1` (`4.7k` an `+3.3V`) hält `~{EN}` des `STWD100NYWY3F` (`U_WDT1`) beim Booten/Flashen sicher deaktiviert, bis `U_EXP1` (`P12` / `WDT_EN`) aktiv auf `LOW` zieht[cite: 5, 6].

### 🔴 Kritische Hardware- & Schaltungs-Fallen (Must-Fix)
- [ ] **Push-Pull-Kurzschlussgefahr an der Tastenmatrix (`U_EXP1` `P00`–`P02`):** Der `TCA9555` hat Push-Pull-Ausgänge[cite: 5, 6]. Werden zwei Spalten gleichzeitig gedrückt, während eine `LOW` und eine `HIGH` treibt, entsteht ein Kurzschluss zwischen `+3.3V` und `GND`[cite: 5, 6].
  - *Hardware-Fix:* **330 Ω – 1 kΩ Serienwiderstände** in `KEY_COL0..2`[cite: 5, 6].
  - *Firmware-Fix:* Open-Drain emulieren (Output-Register für `P00`–`P02` fest auf `0` lassen und Spalten nur über das Direction/Configuration-Register zwischen Input und Output umschalten)[cite: 5, 6].
- [ ] **Fehlende Pull-ups auf `INA_ALERT` (`P16`) und `ALM_STATE` (`P15`):** Während `CHG_STAT` (`R_STAT1` = 10k) und `PWR_INT` (`R_INT1` = 10k) externe Pull-ups besitzen, hängen die Open-Drain-Signale `INA_ALERT` (`U_INA1` Pin 3) und `ALM_STATE` (`Q_ST1` Drain) nur an den schwachen 100-kΩ-Pull-ups des `TCA9555`[cite: 2, 5, 6]. Je einen **10 kΩ Pull-up nach `+3.3V`** ergänzen[cite: 5, 6].
- [ ] **Störschutz für `WDT_RST` (`RUN`-Pin):** `~{WDO}` (`U_WDT1` Pin 1) ist Open-Drain und `SW_RST1` liegt parallel auf `WDT_RST`, bisher nur durch den internen ~50-kΩ-Pull-up des Pico gehalten[cite: 1, 5, 6]. Einen **10 kΩ Pull-up nach `+3.3V`** sowie **10 nF – 100 nF gegen `GND`** ergänzen, um Geister-Resets durch EMV/ESD zu verhindern[cite: 5, 6].
- [ ] **FRAM-Bauteilbezeichnung (`U_FRAM1`):** Das KiCad-Symbol heißt `FM24C64B` (5-V-Variante!), das Value-Feld `FM24CL64B` (3,3-V-Variante, passend zu LCSC `C9829`)[cite: 5, 6]. Symbol-Beschreibung bereinigen, damit bei der Bestückung kein 5-V-Chip auf dem 3,3-V-Bus landet[cite: 5, 6].

### 🟡 Wichtige System- & Firmware-Punkte
- [ ] **Power-On-Glitch an `ALM_SET` (`P13`) vermeiden:** Die Output-Register des `TCA9555` stehen nach Power-On auf `1` (`HIGH`). In der Firmware **zuerst** das Output-Register schreiben (`P13 = 0`, `P14 = 0`, `P12 = 1`) und **erst danach** das Configuration-Register auf Ausgang schalten – sonst blitzt `ALM_SET` beim Booten kurz auf `HIGH` und triggert den Alarm[cite: 5, 6]!
- [ ] **Watchdog-Reset & I²C-Bus-Recovery:** Bei einem Reset über `WDT_RST` laufen `U_EXP1` und `U_FRAM1` ohne Reset weiter (`WDT_EN` bleibt `LOW` = scharf!)[cite: 1, 5, 6]. Unterbricht der Watchdog einen laufenden FRAM-Lesezugriff, kann `I2C_SDA` auf `LOW` hängen bleiben[cite: 5, 6]. Beim Booten immer zuerst **9 Taktpulse auf `I2C_SCL` (`GPIO17`)** senden (Bus-Recovery) und `WDT_KICK` frühzeitig starten[cite: 1, 5, 6].
- [ ] **Optionales Upgrade – Aktiver FRAM-Schreibschutz (`WP`):** `U_FRAM1` Pin 7 (`WP`) statt fest auf `GND` über einen 10-kΩ-Pull-up nach `+3.3V` an den freien Pin `P07` von `U_EXP1` anschließen (automatischer Hardware-Schreibschutz während Boot & Brown-out)[cite: 5, 6].

---

## 4. Power Switch (`power_switch.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **Auswahl `LTC2955ITS8-2` (`U_PWR1`):** Die `-2`-Variante (Open-Drain `~{EN}` aktiv-LOW) passt perfekt zur Ansteuerung des High-Side P-Kanal-MOSFETs `Q_SW1` (`AO4407A`)[cite: 7, 8].
- **Auto-On Spannungsteiler (`R_ON1` = 100k, `R_ON2` = 18k):** Bei $V_{\text{IN\_ADP}} = 15\text{ V}$ liegen am `ON`-Pin $15\text{ V} \cdot \frac{18\text{ k}\Omega}{118\text{ k}\Omega} = 2,29\text{ V}$ an (Schaltschwelle 0,8 V wird ab ~6,3 V Eingangsspannung sicher überschritten; Maximalspannung am Pin < 6 V eingehalten)[cite: 7, 8].
- **Forced-Shutdown Timer (`C_TMR1` = 1 µF):** Ergibt $t_{\text{TMR}} \approx 5,3\text{ s}$ Haltezeit für einen Hardware-Not-Aus über den Taster, falls die Firmware eingefroren ist[cite: 7, 8].
- **Grundkonzept Inrush-Limiting:** Miller-Kondensator `C_GD2` zur `dV/dt`-Begrenzung + `C_GS2` gegen kapazitives Einschalten beim Akku-Anstecken ist schaltungstechnisch sehr stark gelöst[cite: 7, 8].

### 🔴 Kritische Hardware- & Timing-Punkte (Must-Fix)
- [ ] **Zu große Zeitkonstante durch `C_GS2` (`1uF`) mit `R_GS2` (`100k`) & `R_G1` (`47k`):**
  - *Problem beim Ausschalten:* Wenn `~{EN}` hochohmig wird, entlädt sich `C_GS2` (`1uF`) nur über `R_GS2` (`100k`)[cite: 7, 8]. Die Zeitkonstante beträgt $\tau_{\text{off}} = 100\text{ k}\Omega \times 1,047\,\mu\text{F} \approx 105\text{ ms}$ (nicht 25 ms wie im Textfeld)[cite: 7, 8]. `Q_SW1` braucht ~150 ms zum Sperren und durchläuft unter Last viel zu langsam den linearen Bereich (SOA-Stress).
  - *Problem beim Einschalten:* Bei fast leerem 3S-Akku (9,6 V) zwackt `R_GS2` (`100k`) bereits $25\,\mu\text{A}$ vom Gate-Strom ab, sodass das Umladen von `1uF` + `47nF` stark verzögert wird[cite: 7, 8].
  - *Lösung:* **`C_GS2` auf `100nF` – `220nF`** und **`C_GD2` auf `10nF` – `22nF`** (ggf. mit `R_GS2 = 47k`, `R_G1 = 22k`) reduzieren[cite: 7, 8]. Das Verhältnis $C_{GS} / C_{GD} \approx 10:1$ hält $V_{GS}$ beim Akku-Anstecken weiterhin sicher unter $-1,2\text{ V}$, beschleunigt das Ein-/Ausschalten außerhalb des Miller-Plateaus aber um den Faktor 5–10[cite: 7, 8].
- [ ] **`PWR_KILL` (`GPIO12`) Empfindlichkeit bei Glitches (> 70 µs):** Der `KILL`-Pin des `LTC2955` schaltet das gesamte Board sofort ab, sobald er nach den ersten 512 ms für mehr als **70 µs** auf `LOW` (< 0,6 V) fällt[cite: 7, 8].
  - *Lösung:* Einen kleinen **10 nF – 47 nF Kondensator von `PWR_KILL` nach `GND`** (oder nach `+3.3V`) ergänzen, damit kurze EMV-Störspitzen auf der Leiterbahn keinen ungewollten Komplett-Ausfall während einer laufenden Infusion auslösen (der Pico kann 10 nF zum echten Abschalten problemlos entladen)[cite: 7, 8].
- [ ] **Symbol-Falle bei `Q_SW1` (`IRF7404` vs. `AO4407A`):** Das KiCad-Symbol ist `IRF7404` (`-20V Vds`, nur $\pm 12\text{ V } V_{GS}$!), das Value-Feld `AO4407A` (LCSC `C2841482`, `-30V Vds`, $\pm 20\text{ V } V_{GS}$)[cite: 7, 8]. Symbol-Beschreibung korrigieren, da ein echter `IRF7404` bei 15 V auf `VSYS_PP` am Gate grenzwertig wäre[cite: 7, 8].

### 🟡 Zuverlässigkeit & Schutzbeschaltung
- [ ] **Verpolschutz für den `ON`-Pin (`JP_AUTOON1`):** `JP_AUTOON1` hängt aktuell an `VIN_ADP` (direkt an Schraubklemme `J3` **vor** Sicherung `F1` und Verpolschutz)[cite: 1, 2, 7, 8]. Bei Verpolung an `J3` (-15 V) sieht `U_PWR1` Pin 1 (`ON`) ca. -2,3 V (Absolut-Maximum: -0,3 V)[cite: 7, 8].
  - *Lösung:* `JP_AUTOON1` Pin 1 statt an `VIN_ADP` an **`VIN_F`** (hinter Sicherung `F1` und TVS-Diode `D_TVS1`) anschließen oder eine kleine Diode (`1N4148W`) in Serie vor `R_ON1` setzen[cite: 2, 7, 8].
- [ ] **ESD-Schutz am externen Power-Taster (`J_PWR1`):** Zwischen `J_PWR1` Pin 1 und `U_PWR1` Pin 5 (`PB`) einen **1 kΩ Serienwiderstand** und optional **10 nF / TVS-Diode gegen `GND`** am Stecker ergänzen, um direkte ESD-Entladungen beim Fingerdruck vom `LTC2955` fernzuhalten[cite: 7, 8].

---

## 5. Step-Down Converter (`stepdown.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **Ausgangsspannung ($V_{\text{OUT}} = 5,18\text{ V}$):** Mit `R6` = `100k` und `R7` = `13k` ($V_{\text{FB}} = 0,596\text{ V}$) regelt `U1` (`TPS54302`) auf **5,18 V**[cite: 9, 10, 11, 12]. Das kompensiert ideal den Durchlassspannungsabfall ($V_F \approx 0,35\text{ V}$) der Schottky-Diode `D1` (`SS34`) vor `PICO_VSYS` auf dem Main Sheet[cite: 1, 2].
- **Induktivität (`L1` = `10uH`, `FXL0630`):** Ergibt bei 15 V Eingang und 400 kHz Schaltfrequenz einen optimalen Rippelstrom von $\Delta I_L \approx 0,85\text{ A}$ (~28 % von 3 A)[cite: 9, 10, 11, 12].
- **Eingangs- & Bootstrap-Beschaltung:** 2× `10uF 50V` (`C_SDIN1`, `C3`) + `100nF` (`C4`) am Eingang sowie `100nF` (`C6`) am `BOOT`-Pin entsprechen exakt den TI-Designvorgaben[cite: 9, 10, 11, 12].

### 🔴 Wichtige Schaltungs- & Stabilitäts-Punkte
- [ ] **Regelkreis-Stabilität mit `470uF` Servo-Elko (`C1` auf Main Sheet):** Der `TPS54302` hat eine feste interne Kompensation (empfohlenes $C_{\text{OUT}}$ laut Datenblatt bei 5 V / 10 µH: **20 µF – 68 µF**). Über die niederohmige Polyfuse `F_SERVO1` (`1.5A`) hängt jedoch direkt `C1` (`470uF`) parallel zu `C5`/`C7` (`2x 22uF`), was die Gesamtkapazität auf > 500 µF erhöht[cite: 1, 2, 9, 10].
  - *Lösung 1:* Einen **Feed-Forward-Kondensator (`C_FF` = 22 pF – 47 pF, 0603)** parallel zum oberen Feedback-Widerstand `R6` (`100k`) vorsehen, um die Phasenreserve bei Lastsprüngen der Servos zu sichern[cite: 9, 12].
  - *Lösung 2:* Sicherstellen, dass `C5` und `C7` (`22uF` 1206, LCSC `C12891`) mindestens **16 V oder 25 V (X5R/X7R)** Spannungsfestigkeit haben, damit ihre effektive Kapazität durch DC-Bias bei 5,18 V nicht unter das 20-µF-Stabilitätsminimum fällt, falls `F_SERVO1` auslöst[cite: 1, 2, 9, 10].
- [ ] **Offener `EN`-Pin (Pin 5) belastet Soft-Start von `Q_SW1`:** Mit offenem `EN`-Pin startet `U1` bereits bei ~4,3 V (`VIN`-UVLO), während der Hauptschalter `Q_SW1` (auf `power_switch.kicad_sch`) sich noch mitten in seiner langsamen Miller-Einschaltrampe befindet[cite: 8, 9, 12].
  - *Lösung:* Einen zweistufigen Widerstandsteiler (z. B. **330 kΩ** nach `VSYS_SW` und **56 kΩ** nach `GND`) an `U1` Pin 5 (`EN`) legen[cite: 9, 12]. So startet der Step-Down-Wandler erst ab **~8,3 V** – `Q_SW1` kann fast lastfrei durchschalten und der 3S-Akku erhält einen zusätzlichen Tiefentladeschutz.

### 🟡 EMV, Layout & Dokumentation
- [ ] **100 nF HF-Kondensator am `+5V`-Ausgang ergänzen:** Parallel zu den beiden 1206-Kondensatoren `C5`/`C7` (`22uF`) noch einen kleinen **100 nF MLCC (0603)** direkt hinter `L1` platzieren, um hochfrequentes Schalt-Ringing (> 50 MHz) besser zu dämpfen[cite: 9, 10, 11, 12].
- [ ] **Feedback-Leiterbahn im Layout:** Den Knoten `FB` (Pin 4 zwischen `R6` und `R7`) im PCB-Layout möglichst kurz halten und weit weg von der Spule `L1` und dem Schaltknoten `SW` (Pin 2) sowie dem Bootstrap-Kondensator `C6` routen[cite: 9, 12]. Den Abgriff für `R6` (`+5V`) hinter den Ausgangskondensatoren `C5`/`C7` setzen

---

## 6. Laden und Power-Path (`charge_powerpath.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **Zellenkonfiguration (`CELL` = `VREF`):** Korrekt auf **3S Li-Ion/LiPo (12,6 V Ladeschlussspannung)** eingestellt[cite: 13, 14].
- **Ladestrom (`ISET` mit `100k` / `7.5k` an `R_SR1` = `20m`):** Ergibt **$I_{\text{CHG}} = 0,58\text{ A}$**[cite: 13, 14]. Für den **1100 mAh 3S LiPo** ist das eine sehr akkuschonende Laderate von **~0,52 C**.[cite: 14]
- **Eingangsstrom-Limit (`ACSET` mit `100k` / `33k` an `R_AC1` = `20m`):** Ergibt **$I_{\text{DPM}} = 2,05\text{ A}$**[cite: 13, 14]. Passt ideal zum **Mean Well GSM36E15-P1J (15 V / 2,4 A)** mit ~15 % Sicherheitsreserve.
- **Power-Path-Topologie (`Q_AC1`, `Q_RB1`, `Q_BAT1`):** Common-Source-Ansteuerung (`CMSRC`/`ACDRV`) der beiden Eingangs-N-MOSFETs sowie Orientierung der Body-Diode von `Q_BAT1` (Drain an `VBAT_CHG`, Source an `VSYS_PP`) und `AVCC`-Dioden-ORing (`D_AV1`/`D_AV2`) sind exakt nach TI-Referenzdesign umgesetzt[cite: 13, 14].
- **Safety-Timer (`C_TTC1` = `47nF`) & NTC-Teiler (`R_TS1` = `5.1k`, `R_TS2` = `30k`):** Ergibt ~4,4 h Sicherheits-Timeout und ein sauberes 0–50 °C Temperaturfenster für einen 10-kΩ-NTC (inkl. Fail-Safe-Abschaltung bei Kabelbruch an `J_NTC1`)[cite: 13, 14].

### 🔴 Kritische Hardware-Punkte (Must-Fix)
- [ ] **Induktivität `L_CHG1` (`10uH`) an 1,6 MHz Schaltfrequenz anpassen:** Der `BQ24133` arbeitet mit **1,6 MHz** fester Schaltfrequenz und interner Kompensation[cite: 13, 14]. Laut TI-Datenblatt sind nur **1,5 µH bis 3,3 µH (Empfehlung: 2,2 µH)** zulässig. Der aktuell verbaute `10uH`-Induktor (`FXL0630`)[cite: 13, 14] ist 4,5-mal zu groß und gefährdet die Regelkreisstabilität.
  - *Lösung:* `L_CHG1` auf **2,2 µH oder 3,3 µH** ($I_{\text{sat}} \ge 2,5\text{ A}$) ändern[cite: 13, 14].
- [ ] **Ausgangskapazität an `VBAT_CHG` (`C_OUT1`) verdoppeln:** Ein einzelner `10uF 50V` 1206-MLCC (`C_OUT1`)[cite: 13, 14] verliert bei 12,6 V durch DC-Bias über 50 % seiner Kapazität. TI schreibt für 3S-Betrieb **2× 10 µF MLCCs parallel** vor (wie bei `C_PV2`/`C_PV3` bereits umgesetzt)[cite: 13, 14].

### 🟡 Dokumentation, Layout & Inbetriebnahme-Hinweise
- [ ] **Textkommentar bei `OVPSET` (`R_OVP2`) angleichen:** Im Hinweistext steht `47k/5,1k` (16,3 V), bestückt ist für `R_OVP2` aber **`4.7k`**[cite: 13, 14]. Mit `47k`/`4.7k` schaltet `OVPSET` bei **17,6 V** ab (und UVLO unter **5,5 V**)[cite: 13, 14]. Den Bauteilwert **`4.7k` unbedingt beibehalten** (mehr Toleranzabstand zu den 15 V des Netzteils als bei 16,3 V, aber immer noch unterhalb der `SMBJ18A`-TVS-Diode `D_TVS1`) und nur den Text im Schaltplan anpassen[cite: 13, 14].
- [ ] **Zwei getrennte NTCs beachten (`J_NTC1` & `J_NTC_BMS1`):** Sowohl der Charger (`J_NTC1`) als auch das BMS (`J_NTC_BMS1`) benötigen je einen eigenen **10 kΩ NTC**[cite: 2, 13, 14] (nicht beide Eingänge an denselben NTC parallel anschließen!). *Tipp für den Tischtest ohne Akku-NTC:* 10-kΩ-Dummy-Widerstand in `J_NTC1` stecken, da der `BQ24133` bei offenem `J_NTC1` (85,5 % `VREF`) sonst wegen „Untertemperatur“ nicht lädt[cite: 13, 14].
- [ ] **KiCad-Symbol-Descriptions (`Q_AC1`, `Q_RB1`, `Q_BAT1`):** Wie auf dem Power-Switch-Blatt stimmen die Values (`AO4406A` / `AO4407A`) und LCSC-Nummern, aber die Symbol-Descriptions lauten noch auf `IRF8721PBF-1` bzw. `IRF7404` (`-20V Vds`)[cite: 13, 14].
- [ ] **Layout-Trennung `PGND` vs. `AGND` am `BQ24133`:** Im PCB-Layout die analogen Kleinsignal-Massen (`C_VREF1`, `C_TTC1`, `R_ISET2`, `R_ACSET2`, `R_TS2`, `R_OVP2`) sternförmig am Exposed Pad (`AGND`, Pin 25) zusammenführen und erst dort mit dem Leistungs-`PGND` (Pins 22/23, `C_PV1..3`, `C_OUT1..2`) verbinden[cite: 13, 14].

---

## 7. Akku BMS (`battery_bms.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **3S-Konfiguration (`BQ7791501PWR` / `U_BMS1`):** `CCFG` (Pin 20) auf `BAT_NEG` (`VSS`) und gebrückte Eingänge `VC5`–`VC4`–`VC3` (Pins 3, 4, 5) sind exakt für 3S LiPo (OV = 4,25 V, UV = 2,8 V) konfiguriert[cite: 15, 16].
- **Cell-Balancing (`R_IN1..4` = `330` Ω):** Ergibt ~6,2 mA Balancing-Strom ab 3,8 V Zellspannung – thermisch völlig unkritisch (~13 mW pro Widerstand)[cite: 15, 16].
- **Low-Side Schutz-FETs (`Q_DSG1`, `Q_CHG1`):** Back-to-Back N-MOSFETs (`AO4406A`) in Common-Drain-Schaltung mit korrekter Body-Dioden-Orientierung sowie 3 MΩ Gate-Pulldown (`R_GSC1` + `R_GSC2`) und 470 kΩ Load-Detect (`R_LD1`) entsprechen exakt den TI-Vorgaben[cite: 15, 16].
- **Coulomb-Counter (`U_INA1` = `INA226`) & `VBAT_SENSE`:** Shunt `R_INA1` (`20m`) liefert $\pm 4,096\text{ A}$ Messbereich bei 0,125 mA Auflösung[cite: 15, 16]. Die Sense-Pins des `INA226` sind bis 36 V spannungsfest, auch wenn `+3.3V` im ausgeschalteten Zustand auf 0 V liegt[cite: 15, 16].

### 🔴 Kritische Hardware-Punkte (Must-Fix)
- [ ] **Showstopper an `U_BMS1` Pin 22 (`PRES`) – `R_HIB1` (`10k`) an `VDD`:** Aktuell zieht `R_HIB1` (`10k`) den Pin `PRES` auf `VDD` (+12,6 V)[cite: 15, 16].
  - *Fehler 1 (Funktion):* Ein `HIGH`-Pegel an `PRES` versetzt den `BQ77915` in den **Hibernate-Modus** und schaltet beide MOSFETs (`CHG` und `DSG`) dauerhaft ab!
  - *Fehler 2 (Spannungsfestigkeit):* `PRES` gehört zur internen 3,1-V-Logikdomäne (`AVDD`, Absolut-Maximum: 7 V) und darf niemals an `VDD` (12,6 V) angeschlossen werden[cite: 15, 16].
  - *Lösung:* Pin 22 (`PRES`) für Normalbetrieb auf **`BAT_NEG` (`VSS`)** legen (falls ein Hibernate-Jumper gewünscht ist, nur gegen `AVDD` Pin 2 schalten!)[cite: 15, 16].
- [ ] **BMS-Shunt `R_SNS1` (`5m`) an 5-A-Sicherung `F_BAT1` anpassen:** Mit `R_SNS1` = `5m` und `R_OCD1` = `100k` löst `OCD1` (-60 mV) erst bei **12 A** und `SCD` (-120 mV) erst bei **24 A** aus[cite: 8, 15, 16]. Bei Überströmen von 6–10 A brennt die fest eingelötete 5-A-Schmelzsicherung `F_BAT1` durch, bevor das elektronische BMS auslöst[cite: 15, 16].
  - *Lösung:* `R_SNS1` auf **`10m` (10 mΩ) oder `15m` (15 mΩ)** erhöhen (bei 15 mΩ löst `OCD1` elektronisch bei ~4 A und `SCD` bei ~8 A aus und schützt die Schmelzsicherung)[cite: 15, 16].
- [ ] **Filterkondensator & Steckschutz an `VC0` (Pin 8 / `J15` Pin 1):**
  - *Kondensator fehlt:* Zwischen `VC0` (Pin 8) und `BAT_NEG` (`VSS`, Pin 9) den im Datenblatt geforderten **100 nF Kondensator** ergänzen[cite: 15, 16].
  - *Hot-Plug-Schutz (`J15` vor `J14`):* Wird der Balancer-Stecker `J15` versehentlich vor dem XT30-Stecker `J14` eingesteckt, hängen `VDD` und `VSS` in der Luft, während `VC0`–`VC5` Spannung führen (`VC0` verträgt max. $\pm 0,3\text{ V}$ gegen `VSS`)[cite: 15, 16]. Antiparallele Schottky-Dioden (`BAT54S`) zwischen `VC0`/`J15-1` und `BAT_NEG` setzen (die Open-Wire-Erkennung über `VC1`–`VC3` bleibt bei abgezogenem `J15` vollständig erhalten!)[cite: 15, 16].

### 🟡 Zuverlässigkeit, Wartbarkeit & Layout
- [ ] **Sicherungshalter statt Einlötsicherung für `F_BAT1`:** `F_BAT1` nutzt aktuell das Footprint `Fuse_Blade_Mini_directSolder`[cite: 15, 16]. Einen Print-Sicherungshalter vorsehen, damit die Sicherung im Fehlerfall ohne Lötkolben getauscht werden kann.
- [ ] **Symbol-Descriptions (`Q_DSG1`, `Q_CHG1`):** Auch hier die KiCad-Symbol-Description von `IRF8721PBF-1` auf `AO4406A` bereinigen[cite: 15, 16].
- [ ] **Kelvin-Routing für `R_SNS1` und `R_INA1`:** Sowohl die Sense-Leitungen `SRP`/`SRN` an `R_SNS1` (`5m`/`15m`) als auch `Vin+`/`Vin-` des `INA226` an `R_INA1` (`20m`) im PCB-Layout zwingend als echte 4-Leiter-Kelvin-Abgriffe direkt innen an den Shunt-Pads abgreifen[cite: 15, 16].

---

## 8. Buzzer (`lowpass.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **High-Side Treiberstufe (`Q1` = `AO3400A`, `Q_BZ1` = `AO3401A`):** Saubere Pegelumsetzung von 3,3 V (`BUZZER` / `GPIO28`) auf `+5V` (`BZ_5V`)[cite: 1, 17, 18]. `R9` (`100k`) und `R_BZG1` (`10k`) halten beide MOSFETs während des Bootens/Resets sicher gesperrt[cite: 17, 18].

### 🟡 Schaltungs-Optimierungen & UX-Upgrades
- [ ] **Parallelwiderstand / Freilaufpfad direkt an `BZ_ALM1` ergänzen:** Da `BZ_ALM1` über die Doppel-Schottky-Diode `D_BZ1` (`BAT54C`) gespeist wird, ist der Knoten `BZ_ALM1 (+)` beim Abschalten von `Q_BZ1` komplett hochohmig eingesperrt[cite: 17, 18, 19, 20]. Einen **1 kΩ – 4,7 kΩ Widerstand** (und optional eine Freilaufdiode `1N4148W`) direkt parallel zu `BZ_ALM1` (Pin 1 nach `GND`) setzen, damit sich die interne Piezo-/Pufferkapazität beim schnellen Piepen sauber entlädt[cite: 19, 20].
- [ ] **Vorwiderstand in `BZ_5V` für 3-V-Buzzer & Lautstärke-Abstufung:** `BZ_ALM1` (`GPD14075YB-3V`) ist ein 3-V-Summer, erhält über `+5V` (5,18 V) und `Q_BZ1`/`D_BZ1` aber ~4,88 V[cite: 9, 17, 18, 19, 20]. Einen **220 Ω – 470 Ω Widerstand** in `BZ_5V` (zwischen `Q_BZ1` Drain und `D_BZ1` Pin 1) einfügen: Schont den 3-V-Summer im Dauerbetrieb und sorgt dafür, dass normale Bedientöne (`BZ_5V`) angenehmer klingen als der ungedrosselte Notfall-Alarm (`ALM_BUS`)[cite: 18, 20].
- [ ] **Dateiname bereinigen (`lowpass.kicad_sch`):** Für das Portfolio-Repository die Datei passend zum Titel von `lowpass.kicad_sch` in `buzzer.kicad_sch` umbenennen[cite: 17, 18].

---

## 9. Power Fail Alarm (`power_fail_alarm.kicad_sch`)

### ✅ Plausibilitäts-Check (Bestanden)
- **Elko-Ladepfad (`R_CH1` = `100` Ω 1206, `D_CH1` = `1N4148W`, `C_SC1..3` = 3× `2200uF 10V`):** Gesamtkapazität $6,6\text{ mF}$, Ladezeitkonstante $\tau = 0,66\text{ s}$ (voll geladen nach ~3–4 s), Spitzenladestrom ~45 mA ($0,2\text{ W}$ kurzzeitig in `R_CH1`) – optimal dimensioniert[cite: 19, 20].
- **Extrem niedriger Eigenverbrauch der Halteschaltung:** Durch `R_SCG1` (`1M`), `R_HOLD1` (`100k`) und `R_HPD1` (`1M`) zieht das diskrete SR-Latch im Alarmfall nur ~8,6 µA, sodass fast die gesamte Elko-Ladung für den Summer zur Verfügung steht[cite: 19, 20].
- **Hardware-Readback (`ALM_STATE` über `Q_ST1`):** Erlaubt der Firmware zu prüfen, ob die Selbsthaltung auf `ALM_BUS` tatsächlich eingerastet ist[cite: 19, 20].

### 🔴 Kritische Hardware-Punkte (Must-Fix)
- [ ] **Vorzeitiger Alarm-Abbruch durch `2N7002` (`Q_HOLD1`, `Q_SET1`, `Q_CLR1`, `Q_ST1`):** Der `2N7002` hat eine hohe maximale Gate-Schwellspannung von $V_{GS(th,\text{max})} = 2,5\text{ V}$[cite: 19, 20]. Durch den Teiler `R_HOLD1`/`R_HPD1` ($0,91 \cdot V_{\text{SC}}$) fällt $V_{GS}$ an `Q_HOLD1` bereits bei $V_{\text{SC}} \approx 2,7\text{ V}$ unter 2,45 V: Die Selbsthaltung löst sich vorzeitig und verschenkt die halbe Elko-Energie (zwischen 2,7 V und 1,5 V)[cite: 19, 20]!
  - *Lösung:* Alle vier `2N7002` durch den **`AO3400A` (LCSC `C20917`)** ersetzen (identisches SOT-23-Pinout, bereits für `Q1` in der BOM, schaltet schon ab $V_{GS} \approx 0,9\text{ V}$ sicher durch, hält das Latch bis ~1,2 V aktiv und spart ein Bauteil auf der Stückliste)[cite: 17, 19, 20].
- [ ] **Fehlalarm-Gefahr an `Q_PF1` (`AO3401A`) bei Servo-Lastsprüngen auf `+5V`:** Source von `Q_PF1` (`ALM_BUS`) liegt im geladenen Zustand auf ~4,8 V (`VSC`), Gate direkt an `+5V` (5,18 V)[cite: 9, 19, 20]. Da der `AO3401A` bereits ab $V_{GS(th,\text{min})} = -0,5\text{ V}$ zu leiten beginnt, reicht ein kurzer Spannungseinbruch von > 0,9 V auf `+5V` (z. B. beim Anlaufen der Servos vor `F_SERVO1`), damit `Q_PF1` kurz aufsteuert und der Summer ungewollt quiekt[cite: 1, 19, 20].
  - *Lösung:* Entweder eine **zweite Diode `1N4148W` in Serie zu `D_CH1`** setzen (senkt `VSC` um ~0,6 V, sodass `+5V` erst unter ~3,5 V fallen muss, um den Alarm auszulösen) oder das Gate von `Q_PF1` (und `R_PFG1`) an das gepufferte Netz **`PICO_VSYS`** (hinter der Entkoppeldiode `D1`) hängen[cite: 1, 19, 20].

### 🟡 Dokumentation & Firmware-Ablauf
- [ ] **Alarmdauer-Kommentare vereinheitlichen:** Oben steht *„3-4s Alarm“*, in der Tabelle unten *„piept ≈ 10 s“*[cite: 20]. Mit $6,6\text{ mF}$ und dem Piezo-Indikator `GPD14075YB-3V` (~3 mA) sind es real **ca. 5–6 Sekunden**[cite: 19, 20].
- [ ] **Firmware-Check beim Motorstart:** Da `C_SC1..3` nach dem Einschalten ~3 s zum Laden brauchen, beim Scharfschalten über `ALM_SET` in der Firmware kurz `ALM_STATE == LOW` abfragen (und nhớ: externen 10-kΩ-Pull-up an `ALM_STATE` auf dem Monitoring-Blatt ergänzen!)[cite: 6, 19, 20].