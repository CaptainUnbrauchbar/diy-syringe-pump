# Anleitung 12: Korrekturen aus dem Review vom 14.10.2026

Stand 14.10.2026. Ersetzt `Anleitung_SCH_FIXES.md` (**die nicht abarbeiten**, mehrere ihrer Schritte beschädigen die
Schaltung). Gleicher Aufbau wie die Anleitungen 1–11: **Worum es geht**, **Ausführen**, **Kontrolle**. Begründungen,
Rechnungen und die verworfenen Punkte: `../berichte/review-14-10-26/review_pcb_explanations.md`.

| Teil | Was | Blatt | Priorität |
|---|---|---|---|
| A | Auto-Ein hinter die Sicherung (Schutz bei verpoltem Netzteil) | Charge_PowerPath, Power_Switch | **Pflicht** |
| B | Reset-Leitung RUN entstören | Monitoring | empfohlen |
| C | Tastenmatrix schützen | Hauptblatt | empfohlen |
| D | 5-V-Wandler: Feed-Forward-Kondensator, 100 nF am Ausgang | StepDown | empfohlen |
| E | 100 nF an TMC2209 und Display | Hauptblatt | empfohlen |
| F | Unterspannungsschwelle am EN des 5-V-Wandlers | StepDown | optional |
| G | Alarm-FETs AO3400A, 0-Ω-Brücke im Summerzweig, zwei Pull-ups | Power_Fail_Alarm, Buzzer, Monitoring | optional |
| H | Texte und Beschreibungen | mehrere | empfohlen (kostet nichts) |
| I | Abschluss: Annotieren, LCSC, ERC, Netzliste | alle | Pflicht |

**Bewusst nicht enthalten** (aus `Anleitung_SCH_FIXES.md`): PRES an BAT_NEG, kleinere C_GS2/C_GD2/R_GS2/R_G1,
L_CHG1 2,2 µH, zweiter C_OUT, R_SNS1 15 mΩ, BAT54S an VC0, R3/R4/R_SV kleiner, zweite Diode zu D_CH1, Widerstand
parallel zu BZ_ALM1, Flanschschalter als Öffner, Umbenennen von `lowpass.kicad_sch`. Begründung jeweils im Bericht.

**Neue Bauteile:** Teile A–E und H: 12 Stück 0603 (3 × 1 kΩ, 3 × 10 kΩ, 5 × 100 nF, 1 × 75 pF), zusammen ≈ 1 % der
Platinenfläche. Teile F und G: bis zu 5 weitere. Platz ist knapp (87 %, `../berichte/Platzbedarf_Platine_v2_2026-10-14.md`);
die optionalen Teile deshalb nur nehmen, wenn sie gewollt sind.

**LCSC-Nummern nicht von Hand eintragen.** Kopierte Bauteile behalten ihre Felder. Bei neuen Werten (75 pF, 330 k, 68 k,
0 Ω) das Feld `LCSC` leer lassen; Claude trägt in Teil I mit `../tools/lcsc_eintragen.py` ein (Projektregel).

Kopieren immer mit **Strg+C / Strg+V** (geht auch von Blatt zu Blatt, Footprint und Felder bleiben). Die Referenzen in
dieser Anleitung (R_RUN1 usw.) beim Einsetzen mit **U** eintragen, dann muss in Teil I nichts neu nummeriert werden.

---

## Schritt 0 – Vorbereitung

1. In KiCad Schaltplan und Leiterplatte speichern, dann
   `git add pcb && git commit -m "PCB v2: Stand vor Anleitung 12"`.
2. Schaltplan-Editor öffnen.

---

## Teil A – Auto-Ein hinter die Sicherung (Pflicht)

**Worum es geht:**
- JP_AUTOON1 und der Teiler R_ON1/R_ON2 hängen an `VIN_ADP`, also direkt an J3, vor F1 und der TVS-Diode.
- Wird das Netzteil verpolt angeschlossen (−15 V), liegen am ON-Pin des LTC2955 ≈ −2,3 V. Zulässig sind −0,3 V.
- Hinter F1 (Netz `VIN_F`) klemmt die TVS-Diode bei Verpolung in Durchlassrichtung, bis die Polyfuse auslöst. Am ON-Pin
  bleiben dann nur einige −0,1 V über 100 kΩ. Im Normalbetrieb ändert sich nichts.
- `VIN_F` ist bisher ein lokales Netz auf Charge_PowerPath (**drei** lokale Labels). Es muss global werden.

**Ausführen:**
1. **Blatt Charge_PowerPath:** Die drei lokalen Labels `VIN_F` nacheinander anklicken → Rechtsklick →
   **Ändern zu → Globales Label** (Change To → Global Label). Name genau `VIN_F` lassen, Form „Passiv“.
2. **Blatt Power_Switch:** Das globale Label `VIN_ADP` an **JP_AUTOON1 Pin 1** → **E** → Name **`VIN_F`**.
3. Text „VIN_ADP Spannungsteiler“ ändern in „VIN_F Spannungsteiler (hinter F1)“.
4. Optional, kostet nichts: J3 im Bestückungsdruck mit „+“ und „−“ beschriften (macht Claude beim Layout, wenn
   gewünscht).

**Kontrolle:** Auf Power_Switch gibt es kein `VIN_ADP` mehr. Claude prüft in Teil I: JP_AUTOON1 Pin 1 liegt im Netz mit
F1 Pin 2, D_TVS1, C_IN1 und TP1; im Netz `VIN_ADP` sind nur noch J3 Pin 1, F1 Pin 1 und R1.

*Gleichwertige Alternative, falls Teil A Probleme macht:* Label `VIN_ADP` lassen und eine 1N4148W (D_CH1 kopieren) in
Reihe zwischen JP_AUTOON1 Pin 2 und R_ON1 setzen, Anode zum Jumper. ON bekommt dann 2,2 V statt 2,3 V.

---

## Teil B – Reset-Leitung RUN entstören (Blatt Monitoring)

**Worum es geht:**
- `WDT_RST` führt vom Watchdog (über JP_WDT1) und vom Reset-Taster SW_RST1 an RUN des Pico. Bisher hält sie nur der
  interne Pull-up des Pico. Eine Störung auf der Leitung kann einen ungewollten Neustart auslösen.
- 10 kΩ nach +3,3 V und 100 nF nach GND machen sie unempfindlich. τ = 1 ms, der Reset-Puls des STWD100 dauert 140–280 ms.

**Ausführen:**
1. Einen 10-kΩ-Widerstand kopieren (z. B. R_INT1 vom Blatt Power_Switch), Referenz **R_RUN1**, zwischen **+3.3V** und
   die Leitung **WDT_RST** an SW_RST1 Pin 2.
2. C_WDT1 (100 nF) kopieren, Referenz **C_RUN1**, zwischen **WDT_RST** und **GND**, also parallel zu SW_RST1.

**Kontrolle:** Im Netz WDT_RST: A1 Pin 30 (RUN), JP_WDT1 Pin 2, SW_RST1 Pin 2, R_RUN1, C_RUN1.

---

## Teil C – Tastenmatrix schützen (Hauptblatt, an J8)

**Worum es geht:**
- KEY_COL0–2 und KEY_ROW0/1 gehen ungefiltert vom Bedienfeld-Stecker J8 an den TCA9555.
- **Spalten:** Drücken zwei Tasten derselben Zeile, während eine Spalte high und die andere low treibt, schließen
  zwei Push-Pull-Ausgänge kurz. Die Firmware vermeidet das (inaktive Spalten als Eingang), 1 kΩ je Spalte begrenzt den
  Strom zusätzlich auf 1,65 mA und dämpft Störungen auf dem Kabel.
- **Zeilen:** 10 kΩ nach +3,3 V ziehen stärker als die internen 100 kΩ. Low-Pegel bei gedrückter Taste
  3,3 V · 1 k / 11 k = 0,3 V (Schwelle ≈ 1,0 V).

**Ausführen:**
1. Für **KEY_COL0, KEY_COL1, KEY_COL2** je:
   1. Die Leitung zwischen J8 (Pin 1, 2 bzw. 3) und dem globalen Label löschen, Label mit **G** etwas zur Seite ziehen.
   2. Einen 1-kΩ-Widerstand kopieren (z. B. R_SV1), Referenzen **R_KC1**, **R_KC2**, **R_KC3**, dazwischen setzen:
      J8-Pin → Widerstand → globales Label `KEY_COLx`.
   3. Optional: Netz zwischen J8 und Widerstand lokal `KEY_COL0_J` (… `_J`) nennen, wie `SERVO_FRONT_J`.
2. Für **KEY_ROW0, KEY_ROW1** je einen 10-kΩ-Widerstand kopieren (z. B. R_TMCEN1), Referenzen **R_KR1**, **R_KR2**,
   zwischen die Leitung `KEY_ROWx` und **+3.3V**. Keine Serienwiderstände in den Zeilen.

**Kontrolle:** J8 Pin 1–3 gehen jeweils über 1 kΩ an KEY_COL0–2; KEY_ROW0/1 haben je 10 kΩ nach +3,3 V; J8 Pin 4/5
weiter direkt an KEY_ROW0/1. Im Layout die neuen Widerstände nah an J8 setzen.

---

## Teil D – 5-V-Wandler (Blatt StepDown)

**Worum es geht:**
- Das Datenblatt des TPS54302 empfiehlt bei keramischen Ausgangskondensatoren einen Feed-Forward-Kondensator parallel
  zum oberen Teilerwiderstand. Tabelle 7-2 für 5 V / 10 µH / 44 µF / 100 k: **75 pF** (nicht 33 pF wie in der alten
  Anleitung).
- Ein 100-nF-Kondensator am Ausgang dämpft hochfrequente Spitzen.

**Ausführen:**
1. C4 (100 nF) kopieren, Referenz **C_FF1**, **E** → Wert **`75pF`**, Feld `LCSC` leeren. Parallel zu **R6**:
   zwischen **+5V** und **FB** (U1 Pin 4).
2. C4 noch einmal kopieren, Referenz **C_5V1** (Wert 100 nF bleibt), zwischen **+5V** und **GND**, neben C5/C7.

**Kontrolle:** C_FF1 liegt zwischen +5V und dem Netz an U1 Pin 4 (mit R6, R7). C_5V1 zwischen +5V und GND.
Gibt es 75 pF nicht als Basic-Teil, nimmt Claude in Teil I 68 pF oder 82 pF (C0G) und sagt Bescheid.

---

## Teil E – 100 nF an TMC2209 und Display (Hauptblatt)

**Worum es geht:** Keramische 100 nF direkt an den Versorgungspins der Module: TMC2209 VM (parallel zu C2), TMC2209 VIO
und Display VCC. C_VS1 (C14663) ist 50 V und passt auch an VSYS_SW.

**Ausführen:** C_VS1 dreimal kopieren:
1. **C_VM1** zwischen **J13 Pin 1** (VSYS_SW) und **J13 Pin 2** (GND).
2. **C_VIO1** zwischen **J13 Pin 7** (+3.3V) und **J13 Pin 8** (GND).
3. **C_DISP1** zwischen **J2 Pin 2** (+3.3V) und **J2 Pin 1** (GND).

**Kontrolle:** Drei 100-nF-Kondensatoren an den genannten Pins. Im Layout direkt an die Sockel bzw. den Stecker.

---

## Teil F – Unterspannungsschwelle am EN des 5-V-Wandlers (optional, Blatt StepDown)

**Worum es geht:**
- U1 Pin 5 (EN) ist offen, der Wandler läuft ab ≈ 4 V Eingangsspannung.
- Beim Ausschalten sperrt Q_SW1 langsam (≈ 0,1 s). Sinkt VSYS_SW, zieht der Wandler mehr Strom, während Q_SW1 im
  linearen Bereich ist. Mit einem Teiler am EN schaltet er schon bei ≈ 6 V ab.
- Teiler **330 kΩ / 68 kΩ**: Start ≈ 7,0 V, Stopp ≈ 6,0 V. Das liegt sicher unter allen Betriebsspannungen
  (Akku ab 8,4 V, Netzteil 15 V). Der Vorschlag 330 k / 56 k aus dem Review hätte mit Toleranzen bis ≈ 8,6 V gestartet.
- Kein Tiefentladeschutz: Das bleiben BMS und Firmware.

**Ausführen:**
1. Das blaue **X** an U1 Pin 5 löschen.
2. Einen 0603-Widerstand kopieren (z. B. R6), Referenz **R_EN1**, Wert **`330k`**, Feld `LCSC` leeren: zwischen
   **VSYS_SW** und **U1 Pin 5**.
3. Noch einen kopieren, Referenz **R_EN2**, Wert **`68k`**, Feld `LCSC` leeren: zwischen **U1 Pin 5** und **GND**.

**Kontrolle:** U1 Pin 5 hat 330 kΩ nach VSYS_SW und 68 kΩ nach GND, kein X mehr.

---

## Teil G – Alarm und Summer (optional)

### G1 – 2N7002 → AO3400A (Blatt Power_Fail_Alarm)

**Worum es geht:** Eine Bauteilsorte weniger (AO3400A ist schon Q1), und Q_SET1/Q_CLR1 schalten mit den 3,3 V des
Expanders sicherer durch. Gleiche Pinfolge im SOT-23. Der Gewinn bei der Alarmdauer ist klein (Bericht 3.4).

**Ausführen:** Q_HOLD1, Q_SET1, Q_CLR1, Q_ST1 je → **E** → Wert **`AO3400A`**, Feld Description „N-MOSFET AO3400A,
30 V, SOT-23“. Feld `LCSC` nicht anfassen (das Skript ersetzt die Nummer).

### G2 – 0-Ω-Brücke im Summerzweig (Blatt Buzzer)

**Worum es geht:** Normale Töne über +5 V könnten über einen Vorwiderstand leiser werden als der Alarm. Der passende
Wert hängt vom Summerstrom ab (2 mA laut Plan, 12 mA laut LCSC), der erst am Muster gemessen wird. Deshalb jetzt nur
ein Platz für den Widerstand.

**Ausführen:** Die Leitung zwischen **Q_BZ1 Drain (Pin 3)** und dem Label **BZ_5V** löschen, einen 0603-Widerstand
kopieren, Referenz **R_BZ1**, Wert **`0`**, Feld `LCSC` leeren, dazwischen setzen.

### G3 – Pull-ups an INA_ALERT und ALM_STATE (Blatt Monitoring)

**Worum es geht:** Beide sind Open-Drain-Signale und hängen nur an den internen 100 kΩ des Expanders. Das reicht für die
Abfrage alle 10 ms; 10 kΩ machen sie störfester.

**Ausführen:** Zwei 10-kΩ-Widerstände kopieren, Referenzen **R_ALERT1** (zwischen **+3.3V** und **INA_ALERT**, U_EXP1
Pin 19) und **R_ALMST1** (zwischen **+3.3V** und **ALM_STATE**, U_EXP1 Pin 18).

**Kontrolle G:** Netzliste prüft Claude in Teil I.

---

## Teil H – Texte und Beschreibungen (empfohlen)

1. **Charge_PowerPath**, Textfeld OVPSET: „Mit 47k/5.1k schaltet U_CHG bei 16,3 V ab.“ → „Mit 47k/4.7k schaltet U_CHG
   bei 17,6 V ab (mit Toleranzen 16,7–18,5 V).“
2. **Power_Switch**, Textfeld zu C_GS:
   - „V_GS < −1,8 V Schaltschwelle, FET bleibt aus“ → „|V_GS| = 0,6 V, Schwelle AO4407A mindestens 1,7 V, FET bleibt aus“
   - „Ausschalten ≈ 25 ms“ → „Ausschalten ≈ 0,1 s (τ = 100k ∥ 947k · 1 µF)“
3. **Power_Switch**, Textfeld Einschaltstrom: „Kursschlussschutz“ → „Kurzschlussschutz“.
4. **Power_Fail_Alarm**, Tabelle: „piept ≈ 10 s“ → „piept ≈ 3–4 s“ (wie Plan 3.10).
5. **Monitoring**, Textfeld Stromausfall-Alarm: „aus dem Superkondensator“ → „aus den Speicher-Elkos“.
6. Descriptions (je **E**, Feld Description):
   - Q_SW1 (Power_Switch), Q_BAT1 (Charge_PowerPath): „P-MOSFET AO4407A, −30 V, ±25 V V_GS, SO-8“
   - Q_AC1, Q_RB1 (Charge_PowerPath), Q_DSG1, Q_CHG1 (Battery_BMS): „N-MOSFET AO4406A, 30 V, ±20 V V_GS, SO-8“

---

## Teil I – Abschluss (Pflicht)

1. **Annotieren** (Werkzeuge → Schaltplan annotieren): nur nötig, wenn noch Referenzen mit „?“ übrig sind. Bestehende
   Referenzen **nicht** neu nummerieren lassen („Bestehende Annotation beibehalten“).
2. **ERC** ausführen: 0 Fehler. Bekannte Warnung: A1 GND/AGND.
3. Speichern und den **Schaltplan-Editor schließen**, dann Claude Bescheid geben. Claude:
   - trägt die LCSC-Nummern der neuen Werte ins Skript ein (vorher bei JLC geprüft) und führt
     `lcsc_eintragen.py` je Blatt aus (Probelauf, dann `--write`),
   - prüft Netzliste und ERC mit `kicad-cli`,
   - trägt die neuen Teile in `Plan_Carrier_v2.md` (Abschnitte 3.7, 3.10, 8) und `DESIGN_DECISIONS.md` ein.
4. Danach in der Leiterplatte **F8** (Leiterplatte aus Schaltplan aktualisieren), zusammen mit dem offenen F8 aus
   Anleitung 11.

**Hinweise, die keine Schaltplanänderung brauchen:**
- **Flanschschalter:** WK1-04A an **C und NO** anschließen (schließt nach GND, wenn die Spritze sitzt) und in der
  Firmware `FLANGE_ACTIVE_HIGH = false`. Nur so bedeutet ein Kabelbruch „Spritze fehlt“.
- Firmware-Liste ergänzt (Bericht Abschnitt 5): I²C-Bus-Recovery beim Start, ALM_STATE beim Scharfschalten prüfen.
