# Carrier-PCB v2 – Schaltplanprüfung und Verbesserungen

Stand 13.10.2026. Geprüft: `pump_carrier_pcb.kicad_sch` mit allen 8 Unterblättern (StepDown, LowPassFilter,
Charge_PowerPath, Battery_BMS, Power_Switch, Monitoring, Power_Fail_Alarm, Input Management).
Nicht geprüft: Layout/Leiterplatte (noch nicht aktualisiert).

## 0. Umsetzungsstand (Nachprüfung 13.10.2026 spät: alles umgesetzt, ERC ohne Fehler)

| Punkt | Stand |
|---|---|
| F1 D2 verpolt | **behoben**, Netzliste geprüft |
| E1 LTC2955 | LTC2955 und BQ7791501 je 3 × bei JLC vorbestellt (5 Leiterplatten, 3 bestückt) |
| E2 OVP | **umgesetzt**: R_OVP2 4,7 kΩ (17,6 V) als sicherer Wert ohne Messung (`../alt/Anleitung_09_Feinschliff_vor_Layout.md`) |
| E3 VIN_SENSE | **umgesetzt** (1M/220k), LCSC-Felder per Skript korrigiert |
| E4 R_VB1 | **umgesetzt** (an BAT_POS) |
| Q1 INA_ALERT | **umgesetzt** (P16) |
| Q2–Q5 Testpunkte, Jumper, Reset | **umgesetzt** (TP1–TP17, JP_ALM/JP_AUTOON/JP_WDT, SW_RST1) |
| Q7 AO3400A | **umgesetzt** |
| Neu: rote LED an P17, Tiefpass weg | **umgesetzt** (R3 22 kΩ, ohne Dimmung) |
| Superkondensator, Sicherungshalter | ersetzt durch 2 × 6800 µF und eingelötete Sicherung (`../alt/Anleitung_08_Elkos_statt_Superkondensator.md`) |
| Q12, Q13 Kosmetik | Titel des Blatts „Buzzer“ geändert, übrige Notizen bleiben bewusst |
| Q6, Q8–Q11 | nicht umgesetzt (optional) |

## 1. Ergebnis

**Noch nicht einfrieren, aber knapp davor.** Es gibt **einen echten Schaltungsfehler** (D2, Abschnitt 2), der beim
ersten Piepen Bauteile zerstört. Nach dessen Korrektur ist der Schaltplan funktional und einfrierbar. Vorher sollten
noch die Punkte aus Abschnitt 3 entschieden werden, weil sie nach dem Layout teurer werden.

Alles andere passt: Pinbelegungen, Polaritäten, Teiler, Bestellnummern (Abschnitt 7).

## 2. Fehler (vor dem Einfrieren beheben)

| # | Blatt | Teil | Befund | Korrektur |
|---|---|---|---|---|
| F1 | LowPassFilter | **D2 (1N4148W)** | Freilaufdiode verkehrt herum: Anode an +5V, Kathode an BZ1−/Drain Q1. Schaltet Q1 ein, fließt Strom +5V → D2 → Q1 → GND, nur durch Q1 begrenzt. D2 (150 mA) oder Q1 (2N7002, 115 mA) brennt beim ersten Piepen durch, +5V bricht ein. Der Fehler steckt schon in v1 (dort D3). | D2 um 180° drehen: **Kathode an +5V**, Anode an BZ1−/Drain. |

## 3. Vor dem Einfrieren entscheiden

| # | Thema | Befund | Empfehlung |
|---|---|---|---|
| E1 | **Bestand LTC2955ITS8-2** | JLC-Bestand am 13.10. (Mittag) nur noch **21 Stück** (12.10.: 36, 13.10. früh: 31). Das Ausweichteil LTC2954 braucht eine Schaltplanänderung (Inverter, kein ON-Pin). | Ohne Schaltplanänderung: U_PWR1 bei Bedarf auf `LCSC_Hand` umstellen und bei LCSC/Mouser/DigiKey kaufen. TSOT-23-8 mit 0,65 mm Raster ist von Hand lötbar. Alternativ bald bestellen oder „Parts Pre-order“. |
| E2 | **OVP-Abstand** (R_OVP1/R_OVP2 47k/5,1k) | Schwelle 16,3 V. Im ungünstigsten Fall (Netzteil +3 % = 15,45 V, Widerstände ±1 %, V_ACOV min 1,55 V) bleiben nur **≈ 10 mV** Abstand. Das Deglitch ist nur 1 µs. Eine Spitze beim Einstecken oder ein hoch eingestelltes Netzteil schaltet dann den Netzteilpfad ab: „Akkubetrieb“-Meldungen ohne Grund. | Am Muster die Netzteilspannung messen (Leerlauf und unter Last). Liegt sie über ≈ 15,2 V: R_OVP2 auf **4,7 kΩ** (C23162, schon in der Stückliste) → Schwelle 17,0–18,2 V. Liegt sie darunter, bleibt 5,1 kΩ. |
| E3 | **VIN_SENSE-Teiler** (R1/R2 100k/18k) | Gerät aus, Netzteil gesteckt (Ladeanzeige verlassen): 2,29 V aus 15 kΩ Quellwiderstand an GP27 des stromlosen Pico. Über die Schutzdiode des Pins fließen **≈ 0,12 mA** in die tote 3,3-V-Schiene, tagelang. Das hebt die Schiene in einen undefinierten Bereich (TCA9555, FRAM, INA226). | R1 = **1 MΩ**, R2 = **220 kΩ** (beide schon in der Stückliste): 15 V → 2,70 V, Grenze 3,3 V bei 18,3 V, Rückstrom ≈ 12 µA. C_VS1 100 nF bleibt. Firmware-Faktor anpassen. |
| E4 | **VBAT_SENSE hinter der Sicherung** (R_VB1 an BAT_F) | Brennt F_BAT1 durch, messen ADC und INA226-VBUS beide die Spannung des Laders/Systems. Der „zweite unabhängige Kanal“ zeigt dann einen gesunden Akku. | R_VB1 an **BAT_POS** (Akkuseite der Sicherung) anschließen. Dann zeigt der Vergleich VBAT_SENSE ↔ INA226-VBUS eine defekte Sicherung. Kostet nichts. |

## 4. Verbesserungen Schaltplan (Quality of Life)

### 4.1 Nützlich, kostet fast nichts

| # | Vorschlag | Nutzen |
|---|---|---|
| Q1 | **INA226 ~ALERT an P16** des TCA9555 (interner Pull-up reicht). Im Plan schon als Option genannt. | Strom-/Spannungsgrenzen in Hardware überwachen, ohne Abfrage. |
| Q2 | **Testpunkte**: VIN_F, VSYS_PP, VSYS_SW, +5V, +3.3V, VBAT_CHG, **BAT_NEG**, GND, I2C_SDA/SCL, CHG_STAT, PWR_KILL, WDT_RST. | Inbetriebnahme, besonders BAT_NEG ≠ GND am BMS. Nur Footprints, keine Teile. |
| Q3 | **Lötbrücke (offen = aus) in Reihe mit BZ_ALM1** oder vor C_SC1. | Bei der Inbetriebnahme kann der Stromausfall-Alarm nicht 10 min lang schreien. |
| Q4 | **Lötbrücke in R_ON2-Zweig oder R_ON1** (Auto-Ein abschaltbar). | Bei Fehlersuche am Netzteilpfad startet das Gerät nicht von selbst. |
| Q5 | **Reset-Taster oder 2-Pin-Stiftleiste an RUN**. Der Pico 2 W hat keinen Reset-Taster. | Neustart ohne Aus/Ein, BOOTSEL + Reset ohne USB-Ziehen. |
| Q6 | **Zwei getrennte Servo-Stecker** 1×3 (S, +, −) statt J7 1×4. Im Plan seit v1 offen. | Servos direkt stecken, kein Y-Kabel. |
| Q7 | **Q1 (Summer) als AO3400A** statt 2N7002 (Basic, C20917, V_th 0,65–1,45 V). | Gate bekommt nur ≈ 3,0 V. Beim 2N7002 (V_th bis 2,5 V) schaltet er im ungünstigen Fall nur halb durch, der Summer wird leise. Der Tiefpass bleibt wirksam (0,16 V bei LED-PWM). |
| Q8 | **Display-BLK an P05** statt fest an +3.3V (BLK-Eingang des Moduls schaltet einen Transistor). | Hintergrundlicht im Ladebildschirm aus, spart Strom. |

### 4.2 Optional

| # | Vorschlag | Nutzen |
|---|---|---|
| Q9 | Pull-downs ≤ 8,2 kΩ an SERVO_FRONT/SERVO_REAR (Pico-Seite). | RP2350-Erratum E9: Ein Pin mit internem Pull-down kann nach dem Reset bei ≈ 2,2 V hängen bleiben; Servos könnten beim Start zucken. |
| Q10 | J14 als **XT30UPB-M** (Leiterplattenversion) statt XT30U-M (Kabelstecker mit Lötkelchen). Mechanik und Bestand prüfen. | Stabilerer Halt auf der Platine. Polarität im Footprint passt bei beiden (Pad 1 = −). |
| Q11 | Unterschiedliche Stecker bei den sieben JST-XH-2P (J4, J5, J6, J_PWR1, J_NTC1, J_NTC_BMS1, BZ1): Bestückungsdruck eindeutig beschriften, ggf. NTC-Stecker als 3P. | Verwechslung beim Zusammenbau. Geprüft: Keine Verwechslung zerstört etwas, aber einige legen Funktionen still (z. B. Taster an NTC_BMS → BMS sperrt). |
| Q12 | Schaltplan-Kosmetik: J3 `J_12V_IN` → `J_DC_IN` (15 V), J7 Wert `Conn_01x04_Pin` → `J_SERVO`, BZ1 Wert „Buzzer“ → „J_BUZZER“ (ist ein Stecker), Titelblock auf Hauptblatt, LowPassFilter und StepDown ergänzen, Datum „07.10.2026“ auf dem Hauptblatt aktualisieren. | Stückliste und Ausdruck verständlich. |
| Q13 | Notizen aufräumen: „Aua“ (Power_Switch), „Hier is oke“ und „Nur cap wie im Datenblatt“ (Battery_BMS); Text „BAT_GND“ an J15 → „B−“ (passt zur Regel BAT_NEG ≠ GND); Power_Switch „V_GS < −1,8 V Schaltschwelle“ → „|V_GS| = 0,6 V < 1,8 V“; Tippfehler „Kursschlussschutz“. | Der Schaltplan ist Teil des Portfolios. |

## 5. Hinweise für Firmware und Bedienung (keine Schaltplanänderung)

- **Nach Überstrom/Kurzschluss (OCD1/OCD2/SCD) erholt sich das BMS nicht von selbst.** Die Variante BQ7791501
  kehrt nur bei „Last entfernt“ zurück (LD < 1,3 V). Die Dauerlast der Platine (R_VB-Teiler, INA226-VBUS, BQ24133)
  zieht PACK− aber immer über die Schwelle (Abschätzung mit ≈ 30 µA Ruhelast: LD ≈ 2,4 V). Wiederanlauf: **Netzteil anstecken** (Lader zieht
  PACK− unter BAT_NEG) oder XT30 kurz ziehen. Gleiches gilt für Unterspannung: Rückkehr nur durch Laden. In
  Doku/FMEA aufnehmen, Fehlertext in der Firmware.
- **Tastenmatrix:** Nur die aktive Spalte als Ausgang low treiben, die anderen als Eingang (hochohmig). Sonst schließen
  zwei gedrückte Tasten derselben Zeile einen High- und einen Low-Ausgang des TCA9555 kurz.
- **KILL bei USB-Betrieb:** Bleibt der Pico nach dem Ausschalten über USB versorgt und hält GP12 weiter low, schaltet
  der LTC2955 jedes neue Einschalten nach 512 ms wieder ab. Nach dem Ausschalten KILL nach ≈ 1 s wieder freigeben.
- **ADC-Pins GP26/GP27:** Eingangspuffer abschalten (RP2350-Erratum E9).
- PWR_INT höchstens alle 10 ms abfragen (INT ist mindestens 32 ms low), ALM_CLR ≥ 10 ms halten, TCA9555-Ausgangsregister
  vor dem Konfigurationsregister schreiben (stehen schon im Plan).

## 6. Widersprüche in der Doku (Schaltplan ist jeweils richtig)

| Stelle | Steht dort | Richtig |
|---|---|---|
| `../alt/Anleitung_03_Battery_BMS.md` (Platzierung) | „J15 (XT30) Pin 1 (B+) oben, Pin 2 (B−) unten“ | Jetzt J14, **Pin 1 = BAT_NEG**, Pin 2 = BAT_POS (Footprint: Pad 1 „−“). Nicht nach der alten Anleitung „korrigieren“. |
| Plan 3.1 | Adapter „Deans-T (Buchse) → XT30 (Stecker)“, Board „XT30PW“ | Board hat XT30U-M (Stecker) → Kabel Deans-T (Stecker) → XT30 (**Buchse**), wie in der Einkaufsliste. |
| Plan 3.7 | Ausschalten ≈ 25 ms | τ = (100k ∥ 947k) · 1 µF ≈ 90 ms → Q_SW1 sperrt nach **≈ 0,1 s**. Unkritisch. |
| Plan 3.10 / 5 (FMEA) | Alarm „≈ 10 min“ bzw. „≈ 1 min“ | LCSC nennt für GPD14075YB-3V **12 mA** (vermutlich bei höherer Spannung). Bei 12 mA wären es ≈ 1,8 min. Strom am Muster bei 4 V messen. |
| Plan 5 (FMEA) | BQ77915 UV 3,0 V/Zelle | Variante 01: **2,8 V** |
| Plan 3.3 / 7 | TS-Grenzen mit 5,1k/30k offen | Nachgerechnet (103AT, B = 3435): Laden ab **1,5 °C**, Start bis **42 °C**, Abbruch bei **45,4 °C**. Punkt kann geschlossen werden. |
| Plan 3.12 | „PCA9555“ | TCA9555 |

## 7. Was geprüft wurde

- **ERC** (kicad-cli 10.0.6, alle Schweregrade): 0 Fehler, 1 Warnung (A1 GND/AGND, bewusst ausgeschlossen).
  Regel-Matrix im Projekt unverändert.
- **Netzliste Pin für Pin gegen die Datenblätter** in `datasheets/`: BQ24133, BQ77915, LTC2955, STWD100, TCA9555,
  INA226, TPS54302, FM24CL64B, AO4406A/AO4407A.
  - Eigene Symbole BQ7791501PWR, LTC2955ITS8-2 und STWD100NYWY3F: alle Pinnummern stimmen.
  - FET-Symbole (IRF8721/IRF7404 für AO4406A/AO4407A, 2N7002, AO3401A): Pinfolge stimmt. Polarität aller Elkos und
    Dioden außer D2 richtig.
- **Stromversorgung:**
  - Power-Path: ACFET/RBFET Rücken an Rücken mit RBFET-Drain an ACP, BATFET mit Drain am Akku, AVCC als Diode-ODER.
  - BMS: SRP an der Zellseite, CCFG/CTRC/CTRD/CBI an VSS = 3S mit Balancing, VC3–VC5 gebrückt, LPWR/CBO offen,
    PRES high. R_GSC 3 MΩ für UV-Rückkehr nach Datenblatt 10.1.1.4.
  - Ein/Aus: KILL-Pull-up (Pico im Reset: 2,75 V > 0,8 V), Auto-Ein auch bei leerem Akku (Datenblatt: ON beim
    Einschalten high → EN nach ≈ 1 s).
  - Watchdog: EN 2,88 V > 2,31 V. Alarm-Merkschaltung und Erkennung „+5 V weg“ nachgerechnet.
  - Einschaltströme: Akku stecken (BMS-FETs zunächst aus, danach < SCD-Zeit) und Q_SW1 (≈ 0,85 A) unkritisch.
- **Rechenwerte:** Ladestrom 0,576 A, Eingangsstrom 2,05 A, OVP 16,35 V/UV 5,1 V, Timer 4,4 h, +5V 5,18 V
  (5,05–5,31 V), VBAT_SENSE 2,27 V bei 12,6 V, ON-Schwelle 5,2 V, Hart-Aus 5,3 s, V_GS Q_SW1 −5,7 … −11,1 V.
- **Alle LCSC- und LCSC_Hand-Nummern** über die JLC-Teilesuche: Wert, Gehäuse und Typ passen bei jedem Teil.
  Bestand am 13.10.: BQ7791501PWR 321, LTC2955ITS8-2 **21**, Keystone 3568 bei LCSC 0.
- Pinbelegung GPIO gegen Plan 3.12 und TCA9555-Tabelle: stimmt vollständig. Unbenutzte Pins (U1 EN, CBO, LPWR,
  P05–P07, P16/P17, ~INT, ~ALERT, 3V3_EN, ADC_VREF, VBUS) sind nach Datenblatt zulässig offen.
