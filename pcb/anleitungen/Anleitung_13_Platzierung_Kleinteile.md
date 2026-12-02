# Anleitung 13: Kleinteile und ICs platzieren

Stand 15.10.2026. Fortsetzung von Anleitung 10. Ersetzt deren **Teil 6** (Funktionsblöcke), der noch die alten Zonen
A/B/C vor dem Flachpult nennt. Die großen Teile (Stecker, Elkos, Module, Pico, Summer) sind platziert. Offen sind
**187 Kleinteile**: alle Widerstände, Kondensatoren, Dioden, FETs, ICs, Jumper und Testpunkte.

Grundlagen:
- Leiterplatte, gespeichert am 15.10.2026 um 03:03, mit den großen Teilen.
- Höhenzonen aus `../Platine_v2_Zonen.dxf` (Lage „Höhenzonen“) bzw. `../../skizzen/Platine_v2_Hoehenzonen.png`.
- Layout-Abschnitte der Datenblätter in `../datasheets/`: BQ24133 Kap. 12, BQ77915 Kap. 12, TPS54302 Kap. 7.4, INA226 Kap. 8.4.

Alle Koordinaten in dieser Anleitung sind **CAD-Maße**: X von der linken Gehäuseaußenseite, Y von der Front, wie im
Zonenbild. Teil 0 prüft, ob dein Editor dieselben Zahlen zeigt.

![Blockplan](bilder/Anleitung_13_Blockplan.png)

---

## Überblick: 16 Blöcke

Die Leistungsteile folgen dem Strom: links kommen Netzteil (J3) und Akku (J14) herein. In der **Ecke bei X ≈ 57–75,
Y ≈ −16…5** treffen sich Lader (Spule, IC) und Akkupfad (VBAT_CHG). Von dort läuft VSYS_PP nach rechts zum Ein/Aus-
Schalter [E2]. Ab dort gehen VSYS_SW und +5V über die Versorgungslage In2 zu den Verbrauchern.

| Block | Inhalt | Wo (CAD, mm) | max. Höhe | Teile | Belegung |
|---|---|---|---|---|---|
| [A] | Netzteileingang: Sicherung, TVS | vorn links unter J3: X 13–31, Y −15…−9 (+ R1/TP1 hinter J3) | 6–16 | 4 | 69 % |
| [B] | BMS-Steuerung (BQ77915 + Filter) | Spalte zwischen J3, J15 und J_NTC_BMS1: X 23–33, Y −8…5; Streifen unter J15; vorn X 31–40 | 6–25 | 22 | 63 % |
| [C] | BMS-Leistung: Shunt, 2 FETs | Shunt unter J14, FETs vorn X 40–57 | 6–25 | 8 | 72 % |
| [K] | Akkuknoten: INA226, BATFET, Ladeausgang | X 49–67, Y −8…5 (frei nach Teil 1.3/1.4) | 25+ | 10 | 50 % |
| [D] | Ladespule L_CHG1 | hinter U_CHG1: X 51,5–58,6, Y −8,5…0,4 (geändert 16.10.) | 6–12 | 1 | 87 % |
| [E1] | Lader BQ24133 + Eingangs-FETs | vorn X 30–80, Y −16…−8,5 (geändert 16.10.; FETs links vom IC, flache Kleinteile rechts bis unter den Tastenträger) | 2,5–20 | 34 | 73 % |
| [E2] | Ein/Aus (LTC2955 + P-FET) | unter dem Tastenträger X 103–124 | 2,5–20 | 16 | 51 % |
| [E3] | Bedienfeld-Widerstände | Reihe direkt vor J2/J8: X 83–118, Y −4,5…−2 | 16–20 | 10 | 44 % |
| [E4] | Stromausfall-Alarm, Reset | unter dem Tastenträger X 124–152, vor C_SC1–3 | 2,5–20 | 20 | 56 % |
| [F] | 5-V-Wandler TPS54302, Testpunkte +5V/+3,3V | über J2/J8: X 70–112, Y 5–11 | 25+ / 12 | 16 | 63 % |
| [G] | Pico-Umgebung, TCA9555, FRAM, Watchdog | unter dem Pico X 124–161, Y 15,5–30,5; vor dem Pico X 113–119, Y 6–11 | 9 | 28 | 39 % |
| [H] | Eingänge Endschalter/Start | Streifen Y 33,5–36 vor J1/J4–J6 | 12 | 9 | 35 % |
| [I] | Summer-Treiber | hinten X 124–135, Y 43–57 | 9 | 4 | 23 % |
| [J] | Servo-Polyfuse | hinter J7: X 62–70, Y 43–48 | 9 | 1 | 56 % |
| [L] | TMC2209-Entkopplung | rechts neben J13: X 84,5–87 | 12 | 2 | 15 % |
| [M] | Pico-VSYS-Diode, GND-Testpunkt | vorn rechts: X 157–164 | 12–20 | 2 | 47 % |

„Belegung“ ist die Courtyard-Fläche der Teile geteilt durch die freie Fläche des Bereichs. Auf 4 Lagen gelten bis etwa
70 % als gut platzierbar. Bei [A] und [D] passen die Teile geometrisch, dort ist jeweils nur Platz für genau sie.

**Was wohin darf (Bauhöhe):**

| Höhe | Bauteile |
|---|---|
| ≤ 1,8 mm, auch im 2,5-mm-Band unter dem Tastenträger | 0603, 1206, SOT-23, SOD-123, TSOT-23-8, TSSOP, VQFN, SO-8 (1,75), Test-Pads, Reset-Taster TS-1187A |
| ≈ 2,4 mm (passt rechnerisch ins 2,5-mm-Band, lieber in ≥ 4 mm) | SMA (SS34), SMB (SMBJ18A) |
| 3,0 mm, nur in ≥ 4-mm-Zonen | Spulen FXL0630 (L_CHG1, L1) |
| 8,5 mm + Kappe, nur in ≥ 12-mm-Zonen und von oben erreichbar | Jumper JP_ALM1, JP_AUTOON1, JP_WDT1 |

Die Zahlen der Zonen enthalten schon 0,5 mm Luft, ein 2,5-mm-Teil passt also in „max 2,5“.

---

## Teil 0 – Koordinaten prüfen

1. Maus auf **J3 Pin 1** (VIN_ADP, das hintere Pad der Schraubklemme).
2. Die Statusleiste soll **X 17,6 / Y 0,7** zeigen.
3. In der gespeicherten Datei liegt der Rasterursprung um (16,4 | 36,6) daneben. Dann steht dort **X 34,0 / Y 37,3**.
   Zwei Wege:
   - **Umrechnen:** von jeder Anzeige 16,4 bzw. 36,6 abziehen.
   - **Ursprung neu setzen** (empfohlen, einmalig):
     1. Auf User.2 eine kurze Linie zeichnen.
     2. Doppelklick, Startpunkt **X 16,37 / Y 36,63** eintragen. Das ist der CAD-Nullpunkt in der jetzigen Anzeige.
     3. Werkzeug **Rasterursprung festlegen**, auf den Startpunkt der Linie klicken (fängt am Linienende).
     4. Linie löschen, J3 Pin 1 erneut prüfen: 17,6 / 0,7.
4. **Raster:** 0,25 mm zum Platzieren, Alternativraster 0,05 mm (Ansicht → Rastereinstellungen).

---

## Teil 1 – Fünf Dinge vorher klären (große Teile und Pico-Courtyard)

### 1.1 Bauhöhe der Module in der 12-mm-Zone (Pico, TMC2209, HX711)

**Worum es geht:**
- Pico (A1), TMC2209 (J12/J13) und HX711 (J10/J11) stehen unter der Akkuwanne. Dort sind höchstens 12 mm frei.
- Die Einkaufsliste nennt **8,5 mm hohe Buchsenleisten**. Mit 2,5 mm Stiftleisten-Kragen, 1,6 mm Modulplatine und den
  Bauteilen obendrauf ergibt das:

| Modul | Höhe mit 8,5-mm-Buchsen | Höhe mit ≈ 5-mm-Buchsen |
|---|---|---|
| TMC2209, ohne Kühlkörper | ≈ 13,6 mm | ≈ 10 mm |
| TMC2209, mit Kühlkörper | ≈ 20 mm | ≈ 16 mm |
| HX711 | ≈ 14 mm | ≈ 11 mm |
| Pico 2 W (USB-Buchse oben) | ≈ 14,6 mm | ≈ 11 mm |

- Die Höhenzonen rechneten bis 15.10. mit flachen Leisten: „Pico, darunter max 6“.

**Entschieden (Nutzer, 15.10.2026): hohe Buchsenleisten für alle drei Module, gemessen 8,4 mm** (das KiCad-Modell
zeigt 8,58; der Unterschied spielt fürs Layout keine Rolle). Die Module bleiben, wo sie sind. Im CAD umgesetzt:
- `Pico_Buchse_H` 8,4 (`Messwerte`). Die Pico-Unterseite liegt jetzt 10,9 mm über der Platine. Die Zone **unter dem Pico
  ist max 9 mm** (vorher 6), neu in `../Platine_v2_Zonen.dxf`.
- Die USB-Fassung im Gehäuse wandert per Formel mit (3,4 mm höher), die Mulde außen ist 8 statt 9 mm hoch.
- Die USB-Buchse stieße 0,4 mm in den Boden der Akkuwanne. D18 hat dort jetzt ein Fenster, mit 1,0 mm Luft rundum und
  1,7 mm bis zum Akku.

**Noch prüfen: TMC2209 und HX711 unter der Wanne.** Zwischen Platine und Wannenboden sind 14,1 mm frei. Buchse 8,4 +
Stiftleisten-Kragen 2,5 + Modulplatine 1,6 = 12,5 mm, für die Bauteile oben auf dem Modul bleiben also nur **1,1 mm**
(mit 0,5 Luft). Bitte an beiden Modulen messen: von der Unterkante des Kunststoffkragens der Stiftleiste bis zum
höchsten Bauteil oben. **Höchstens 5,2 mm** passen. Ist es mehr, bekommt die Wanne über dem Modul ebenfalls ein
Fenster (bis 6,8 mm). Das Layout ändert sich dadurch nicht. Ein Kühlkörper auf dem TMC2209 passt nicht: ohne betreiben
(laut `../berichte/Platzbedarf_Platine_v2_2026-10-14.md`, Option 9, bei 400 mA unkritisch) und `MOTOR_CURRENT_MAX_MA` in
der Firmware von 1200 auf ≈ 800 mA senken.

### 1.2 Befestigungsloch H4 fehlt

**Erledigt (16.10.2026):** Der Nutzer hat fünf Löcher H1–H5 an freie Stellen gesetzt; die Dome im CAD sind
nachgezogen (`D01_Korrektur_3`, Lagen in Anleitung 10, 3.4). Der Rest dieses Abschnitts ist überholt.

**Entschieden (Nutzer, 15.10.2026):** H4 bleibt vorerst weg. Am Ende des Layouts sucht der Nutzer eine freie Stelle;
dann versetze ich den Dom im CAD dorthin (Weg (a) mit der neuen Lage). Bis dahin trägt die Platine auf H1–H3.

**Worum es geht:**
- Im CAD steht der Dom H4 bei **(57,9 | 7,6)**. Auf der Leiterplatte gibt es nur H1–H3, und F_BAT1 sitzt genau auf H4.
- Die Schraube käme unter den Sicherungskörper und wäre nicht erreichbar.

**Zwei Wege:**
- **(a) Dom H4 im CAD versetzen** (empfohlen), z. B. nach **(58 | 15)**. Dort ist auf der Platine nichts geplant.
  - F_BAT1 bleibt, der Akkupfad J14 → F_BAT1 → R_INA1 bleibt kurz.
  - Das CAD übernehme ich: Dom verschieben, Überschneidungen prüfen, `Platine_v2_DXF` neu schreiben.
  - Danach in KiCad: Footprint H4 setzen, sperren, Sperrfläche Ø 7 wie in Anleitung 10, 3.4.
- **(b) F_BAT1 versetzen**, nach rechts, Pins bei X ≈ 65 und 73. Nachteile:
  - BAT_POS muss auf B.Cu unter H4 herumlaufen.
  - Der Akkuknoten [K] rückt über J2, also in den Platz des 5-V-Wandlers.

### 1.3 C2 an den Motortreiber

**Worum es geht:**
- C2 (100 µF) ist der Pufferkondensator für VM des TMC2209. Er gehört an **J13 Pin 1/2** (82,7 | 32,1).
- Jetzt steht er bei (61 | −4), über 40 mm entfernt.

**Ausführen:** C2 in die Gasse zwischen J9 und J1 setzen, Mitte ≈ **(87,5 | 38,5)**. Die Zone dort ist 25+, der Abstand
zu J13 Pin 1 ≈ 8 mm. Dadurch wird der Platz für den Akkuknoten [K] frei.

### 1.4 J_PWR1 nach vorn rechts (empfohlen)

**Worum es geht:**
- Der Ein/Aus-Taster sitzt rechts im Pult, J_PWR1 aber links bei X 50–58.
- Genau dort laufen der BMS-Strompfad (SNS_N) und der Akkuknoten.

**Ausführen:** J_PWR1 um 90° drehen und nach **X ≈ 153–160, Y ≈ −8…0** setzen. Die Zone dort ist 25+, frei, und der Weg
zum Taster ist kurz.

**Ohne diesen Schritt:**
- SNS_N muss mit 4–6 Vias auf B.Cu, weil der Strom bis 3 A erreicht.
- Q_BAT1 wandert nach [E1].

### 1.5 Courtyard des Pico für Teile darunter freigeben

**Worum es geht:**
- Der Courtyard von A1 (`RaspberryPi_Pico_Common_THT`) bedeckt das ganze Modul, Y 11,5–34,6.
- Ohne Änderung meldet der DRC jedes Teil unter dem Pico ([G]) und im Streifen davor und dahinter ([H], [G], [M]) als
  Überlappung.
- Platz ist dort trotzdem: Auf den hohen Buchsenleisten (1.1) liegt die Pico-Unterseite 10,9 mm über der Platine.

**Ausführen:**
1. Platineneinstellungen → **Benutzerdefinierte Regeln** (Custom Rules) und diese Regel eintragen:
   ```
   (version 1)
   (rule "Teile unter dem Pico erlaubt"
       (constraint courtyard_clearance)
       (condition "A.Reference == 'A1' || B.Reference == 'A1'")
       (severity ignore))
   ```
2. **Regeln prüfen** klicken. Meldet KiCad hier einen Syntaxfehler, stattdessen die Courtyard-Meldungen mit A1 im DRC
   einzeln ausschließen.
3. Nicht vergessen: Unter dem Pico nur Teile bis 2 mm, und an den Buchsenleisten selbst (Y 12,8–15,4 und 30,6–33,2)
   nichts.

### 1.6 Danach

1. Alle großen Teile **sperren**: markieren, Rechtsklick → Sperren.
2. Sperrfläche **Pico-Antenne** zeichnen, falls noch nicht da: X 113–124, Y 12,5–33,5, alle Lagen, keine Leiterbahnen,
   Vias und Flächen (Anleitung 10, 3.5).
3. Speichern, `git commit -am "PCB v2: große Teile final"`.

---

## Teil 2 – Grundregeln für jeden Block

1. **Reihenfolge im Block:**
   1. Das IC setzen und richtig drehen.
   2. Seine Entkoppelkondensatoren direkt an die Pins.
   3. Bei Schaltreglern die Hochstromschleife.
   4. Sense- und Feedback-Teile.
   5. Den Rest.
   6. Testpunkte zuletzt.
2. **Kondensator an den Pin:** Der Weg Pin → Kondensator → GND-Via ist so kurz wie möglich. Das GND-Via kommt direkt ans
   GND-Pad des Kondensators, In1 ist durchgehend GND.
3. **Leistungsfluss als Linie:** Kein Hin und Her. Wo ein Block zwei Bereiche hat (z. B. [C]), folgen die Teile dem Strom.
4. **Kelvin:** Shunts (R_SNS1, R_INA1, R_AC1, R_SR1) bekommen zwei dünne Messleitungen direkt von den Pads, parallel, auf
   derselben Lage, nicht durch den Hochstrompfad (BQ24133 Regel 3, BQ77915 Regel 1, INA226 8.4.1).
5. **Handlötteile** (`LCSC_Hand`: alle SO-8-FETs, FRAM, die vier Shunts, F1, F_SERVO1) mit **≥ 1,5 mm** Abstand
   ringsum, damit die Lötspitze hinkommt.
6. **JLC-Teile** dürfen Courtyard an Courtyard stehen. 0603 in Reihen, gleiche Drehung, Kondensatoren mit GND auf
   derselben Seite. Das routet sich leichter und wird sauberer bestückt.
7. **Nur 0° / 90° / 180° / 270°.** Beschriftung erst nach dem Routing.
8. **Luftlinien lesen:** Nach jedem Teil auf die Luftlinien schauen. Kreuzen sie, das Teil drehen oder tauschen.

**Teile aus dem Haufen holen:**
- **Kreuzauswahl:** Im Schaltplan die Teile eines Blocks mit einem Rahmen markieren. Im Leiterplatten-Editor sind sie
  dann markiert, mit **P** („Footprints packen und verschieben“) hängen sie als Paket am Mauszeiger. In den Bereich
  setzen, dann einzeln mit **M** verschieben und mit **R** drehen.
- **Einzelne Teile:** **Strg+F**, Referenz eingeben, Suchen. Das Teil wird markiert, dann **M**.
- Die Blöcke passen nicht immer zu den Schaltplanblättern. Die Teilelisten unten sind maßgeblich.

---

## Teil 3 – Reihenfolge

Zuerst die Blöcke mit den strengsten Regeln und dem meisten Strom, dann die Logik.

1. [K] Akkuknoten und [C] BMS-Leistung
2. [D] Ladespule und [E1] Lader
3. [A] Netzteileingang
4. [B] BMS-Steuerung
5. [E2] Ein/Aus
6. [F] 5-V-Wandler, [L] TMC2209, [M] Pico-VSYS
7. [G] Pico-Umgebung
8. [H] Eingänge, [E3] Bedienfeld
9. [E4] Alarm, [I] Summer, [J] Servo

---

## Teil 4 – Die Blöcke im Einzelnen

### [K] Akkuknoten (X 49–67, Y −8…5)

**Teile (10):** R_INA1, U_INA1, C_INA1, Q_BAT1, R_BATDRV1, R_SR1, C_OUT1, C_OUT2, R_VB1, TP3

**Worum es geht:**
- **Entladen:** J14 → F_BAT1 → BAT_F → **R_INA1** → VBAT_CHG → **Q_BAT1** → VSYS_PP, bis 3 A.
- **Laden:** L_CHG1 → **R_SR1** → VBAT_CHG.
- Alle drei treffen sich hier: auf F.Cu, kurz und breit.

**Ausführen:**
1. **R_INA1** (20 mΩ, 1206, Hand) senkrecht direkt unter **F_BAT1 Pin 2** (62,7 | 7,3), etwa X 62–64, Y 1–5:
   BAT_F-Pad oben, VBAT_CHG-Pad unten.
2. **U_INA1** (INA226) direkt links daneben:
   - Pin 10 (IN+, BAT_F) und Pin 9 (IN−) als Kelvin-Paar an die beiden Pads von R_INA1.
   - Pin 8 (VBUS) an VBAT_CHG.
   - **C_INA1** an Pin 6 (+3,3 V), GND-Via direkt daneben.
   - Die I²C-Pins 4/5 und ALERT (Pin 3) zeigen weg vom Shunt.
3. **Q_BAT1** (AO4407A, Hand) unter R_INA1, etwa X 59–67, Y −2…−7:
   - Drain-Seite (Pins 5–8, VBAT_CHG) nach oben zum Shunt.
   - Source-Seite (Pins 1–3, VSYS_PP) nach unten bzw. rechts zur Ecke X 67, dort geht VSYS_PP nach [E1] und [E2].
   - **R_BATDRV1** direkt am Gate (Pin 4).
4. **R_SR1** (20 mΩ, 1206, Hand) unten in [K] bei X ≈ 56–60, **direkt am Ausgangspad (Pin 2) von L_CHG1** ([D]
   darunter). Das ist BQ24133 Regel 3.
5. **C_OUT1** (10 µF) und **C_OUT2** (100 nF) direkt an die VBAT_CHG-Seite von R_SR1, GND-Vias daneben (Regel 4).
   VBAT_CHG zu Q_BAT1 und R_INA1 kurz und breit.
6. **R_VB1** (1 MΩ) direkt an **J14 Pin 2** (48,4 | 8,1), Bereich X 49–53, Y 1–4. BAT_POS ist ungesichert: Der
   Widerstand kommt an den Anfang, dann läuft die lange Leitung zum Pico (Pin 31) nur noch hinter 1 MΩ.
7. Unten links in [K] bei **X ≈ 50–56 eine Gasse für SNS_N** freilassen, von R_SNS1 nach vorn zur Source von Q_DSG1
   (siehe [C]).
8. **TP3** (VBAT_CHG) an den Rand, von oben erreichbar.

**Kontrolle:**
- BAT_F, VBAT_CHG und VSYS_PP: kurze Luftlinien, keine Kreuzung.
- Zwischen R_SR1 und dem Spulenpad liegen höchstens 2 mm.

### [C] BMS-Leistung (Shunt unter J14, FETs vorn X 40–57)

**Teile (8):** R_SNS1, Q_DSG1, Q_CHG1, R_GSD1, R_GSC1, R_GSC2, TP8, TP9

**Worum es geht:**
- Strompfad: J14 Pin 1 (BAT_NEG) → **R_SNS1** → SNS_N → **Q_DSG1** → gemeinsame Drains → **Q_CHG1** → GND.
- Bis 3 A, im Kurzschluss kurz mehr, bis das BMS abschaltet.

**Ausführen:**
1. **R_SNS1** (5 mΩ, 2512, Hand) waagrecht unter J14, X ≈ 41–49, Y ≈ 0–4:
   - BAT_NEG-Pad **links, direkt unter J14 Pin 1** (43,4 | 8,1).
   - SNS_N-Pad rechts.
2. **SNS_N** läuft durch die Gasse unten links in [K] (X ≈ 50–56; dafür muss J_PWR1 versetzt sein, 1.4) nach vorn.
3. **Q_DSG1** und **Q_CHG1** (AO4406A, Hand) im vorderen Band nebeneinander, jeweils so gedreht, dass die Pinreihen
   links und rechts liegen (7,4 × 5,4 mm, passt in das 7,3 mm hohe Band):
   - **Q_DSG1** rechts (X ≈ 49–56): Source (1–3) rechts, dort kommt SNS_N an; Drain (5–8) links.
   - **Q_CHG1** links (X ≈ 40–47): Drain (5–8) rechts zu Q_DSG1, Source (1–3) links, dort ≥ 4 Vias 0,4 mm nach GND.
   - Dazwischen eine gemeinsame Drainfläche.
4. **R_GSD1** (Gate–Source Q_DSG1) und **R_GSC1/R_GSC2** (Gate Q_CHG1 nach GND) **direkt an den FETs** (BQ77915
   Regel 5).
5. **TP8** (Gate Q_DSG1) und **TP9** (Gate Q_CHG1) daneben, erreichbar.

**Kontrolle:** BAT_NEG-Pfad unter 6 mm, SNS_N-Weg mindestens 1,5 mm breit möglich, GND-Vias an Q_CHG1.

### [D] Ladespule (hinter U_CHG1, X 51,5–58,6, Y −8,5…0,4)

**Teil:** L_CHG1 (FXL0630, 3 mm hoch; die Zone dort ist 6–16 mm)

**Korrektur 16.10.2026:** Spule **hinter** U_CHG1, nicht links davon (Begründung bei [E1], Schritt 1–2). Lage ≈ X 51,5–58,6,
Y −8,5…0,4, rechts neben J_NTC1; damit außerhalb des 2,5-mm-Bandes unter dem Tastenträger (ab X 67).

**Ausführen:**
1. Die Spule auf **90°** drehen: **Pin 1 (SW) nach vorn** zu den SW-Pins von U_CHG1.
2. **Pin 2 (SRP) nach hinten** zu R_SR1, das direkt daneben sitzt (X ≈ 60–63, Y ≈ −1).
3. Unter der Spule und am SW-Knoten keine anderen Leitungen und keine Flächen außer GND. Das ist BQ24133 Regel 2: kleine
   SW-Fläche, keine parallelen Lagen.

### [E1] Lader BQ24133 und Eingangs-FETs (vorn X 30–80, Y −16…−8,5)

**Teile (34):** U_CHG1, C_PV1, C_PV2, C_PV3, C_BTST1, C_REGN1, C_AVCC1, R_AVCC1, D_AV1, D_AV2, C_SRP1, C_SRN1, C_SRPN1, R_ISET1,
R_ISET2, R_ACSET1, R_ACSET2, R_OVP1, R_OVP2, C_TTC1, C_VREF1, R_TS1, R_TS2, C_ACP1, C_ACPN1, R_ACDRV1, R_CMSRC1, R_AC1,
Q_AC1, Q_RB1, C_GD1, C_GS1, R_GS1, TP2

**Höhe:**
- Im mittleren Band (Y −8…−12) nur 2,5 mm. Alles hier ist flach genug: VQFN 1 mm, SO-8 1,75 mm, 1206 1,6 mm.
- Vorn (Y −12…−16, X 67–88) sind 9–20 mm frei: Platz für die beiden SMA-Dioden.

**Ausführen** (in der Reihenfolge der TI-Prioritätenliste, Datenblatt 12.1):
**Korrektur 16.10.2026:** Die SW-Pins 1/24 liegen an der Stirnseite **zwischen** PVCC (2/3) und PGND (22/23). Mit der
Spule an SW kann kein Eingangskondensator beide auf F.Cu erreichen; die bisherige Vorgabe „ohne Vias“ war so nicht
umsetzbar. Bei 90° zeigte außerdem die ganze Eingangsseite zur Vorderkante (2 mm Platz). Neu: IC auf 0°, Spule
dahinter, die GND-Seite der Kondensatorschleife über In1 (0,2 mm unter F.Cu, die Schleife bleibt flach).

1. **U_CHG1** bei X ≈ 55, Y ≈ −12, **Drehung 0°**. Dann liegen:
   - SW (Pins 1/24) hinten, zur Spule ([D]).
   - PVCC (2/3) links hinten, PGND (22/23) rechts hinten.
   - Eingangsseite links: AVCC 4, ACN 5, ACP 6, CMSRC 7, ACDRV 8, STAT 9, TS 10, TTC 11.
   - Ladeseite rechts: VREF 14, SRN 15, SRP 16, ACSET 17, OVPSET 18, BATDRV 19, REGN 20, BTST 21.
   - VREF/ISET (12/13) vorn an der Kante (ruhig, wenig Teile).
2. **Eingangskondensatoren links hinten an PVCC:** C_PV1 (100 nF) am nächsten, dann C_PV2, C_PV3 (10 µF), waagerecht,
   VSYS_PP-Pad zum IC. VSYS_PP auf F.Cu kurz und breit an Pins 2/3 (Regel 1). An jedes GND-Pad **2 Vias** nach In1 direkt
   am Pad; **PGND (22/23)** bekommt rechts hinten eine kleine F.Cu-Fläche mit **3–4 Vias** nach In1 (Regel 5: In1 ist die
   gemeinsame Leistungsmasse).
3. **C_BTST1** zwischen BTST (21) und SW, **C_REGN1** an REGN (20) mit GND an der PGND-Fläche, beide rechts hinten am IC.
4. **R_AC1** (20 mΩ, Hand) links am IC bei ACP/ACN (Pins 5/6): Kelvin-Leitungen zu den Pins. Die VSYS_PP-Seite von R_AC1
   führt zu den PVCC-Kondensatoren und weiter zur Ecke [K]/[E2]. **C_ACP1** und **C_ACPN1** direkt an Pin 5/6.
5. **Q_AC1** und **Q_RB1** (AO4406A, Hand) links davon, X ≈ 30–50, Y ≈ −15,5…−9 (der frühere Platz der Spule):
   - VIN_F kommt auf B.Cu von [A] und geht mit 3–4 Vias an die Drains von Q_AC1 (Pins 5–8).
   - Die Sources (1–3, AC_S) beider FETs zueinander, die Drains von Q_RB1 (ACP) zu R_AC1.
   - **C_GD1**, **C_GS1**, **R_GS1** direkt an den Gates (Pin 4, AC_G).
   - **R_ACDRV1** und **R_CMSRC1** zwischen IC (Pins 8/7) und FETs.
6. **Ruhige Seite**, weg von SW und Spule:
   - **R_ISET1/2** und **C_VREF1** rechts vorn neben dem IC (X ≈ 57–62, Y ≈ −15…−12) an VREF/ISET (12–14); vor dem
     IC bleiben nur 0,85 mm bis zur Kante.
   - **R_ACSET1/2**, **R_OVP1/2** rechts an ACSET/OVPSET (17/18). R_OVP1 bekommt VIN_F über eine dünne Leitung.
   - **C_TTC1** links vorn an TTC (11).
   - **R_TS1/R_TS2** an TS. Die TS-Leitung läuft dünn zu J_NTC1 Pin 1 (46,3 | −5,5).
7. **C_SRP1, C_SRN1, C_SRPN1** direkt an SRP/SRN (Pins 16/15, rechts vorn). Die beiden Messleitungen von R_SR1 (hinter
   der Spule, [D]) kommen als Paar rechts am IC herunter, ≈ 1 mm neben der PGND-Fläche und C_BTST1 (Regel 3).
8. **R_AVCC1** und **C_AVCC1** an AVCC (Pin 4, links hinten neben den PVCC-Kondensatoren). Links vorn im Streifen
   Y −12…−16 **D_AV1** (Anode VIN_F von den
   VIN_F-Vias) und **D_AV2** (Anode VBAT_CHG, dünne Leitung aus [K]). Die Kathoden (AVCC_IN) zusammen an R_AVCC1.
9. Thermal-Pad: Die Vias sind im Footprint. Darunter auf In1 nur GND, sie sind der Sternpunkt (Regeln 6/7).
10. **TP2** (VSYS_PP) neben R_AC1.

**Kontrolle:**
- Schleife C_PV1 → PVCC → PGND → Vias → In1 → GND-Vias von C_PV1 unter 6 mm.
- SW → L_CHG1 unter 5 mm.
- Kein ruhiges Teil näher als 3 mm an SW oder Spule.

### [A] Netzteileingang (vorn links X 13–31, Y −15…−9; R1/TP1 hinter J3)

**Teile (4):** F1, D_TVS1, R1, TP1

**Ausführen:**
1. **F1** (Polyfuse 2920, Hand) waagrecht direkt unter J3, X ≈ 13–22, über der Kerbe (Y > −14,7):
   - Pad VIN_ADP links, Pad VIN_F rechts.
   - VIN_ADP kommt von J3 Pin 1 (17,6 | 0,7) auf F.Cu links an Pin 2 (GND) vorbei (X ≈ 14,5) nach vorn, ≈ 12 mm,
     1,2 mm breit.
2. **D_TVS1** (SMB) rechts daneben, X ≈ 23–30:
   - Kathode (VIN_F) direkt am VIN_F-Pad von F1.
   - Anode mit 3 Vias nach GND.
   - Über der Kerbe (X 14,5–25,5 unter Y −14,7) bleiben.
3. **VIN_F** geht hier auf B.Cu (3–4 Vias an der TVS-Kathode) zu Q_AC1 in [E1] und zurück zu C_IN1 (15 | 7,7).
4. **R1** (1 MΩ, VIN_SENSE) direkt hinter **J3 Pin 1** im Spalt X 20–23, Y 4–11 (VIN_ADP ist ungesichert, siehe R_VB1).
   R2 und C_VS1 sitzen am Pico [G].
5. **TP1** (VIN_F) daneben, an C_IN1 Pin 1.

### [B] BMS-Steuerung (Spalte X 23–33, Y −8…5; unter J15; vorn X 31–40)

**Teile (22):** U_BMS1, C_VDD1, R_VDD1, C_AVDD1, R_IN1, R_IN2, R_IN3, R_IN4, C_IN2, C_IN3, C_IN4, R_HIB1, R_TSPU1,
R_OCD1, R_LD1, R_DSG1, R_CHG1, R_SRP1, R_SRN1, C_SNS1, TP7, TP16

**Ausführen:**
1. **U_BMS1** (TSSOP-24) in die Spalte zwischen J3, J15 und J_NTC_BMS1, X ≈ 25–32, Y ≈ −6…2:
   - Pins 1–12 (VDD, AVDD, VC3–VC0, SRP, SRN, DSG) nach **rechts**, zu J15 und R_SNS1.
   - Pins 13–24 (CHG, LD, OCDP, TS, VTB, PRES) nach links.
2. **R_IN1–4** und **C_IN2–4** (Zellfilter) direkt an den VC-Pins (BQ77915 Regel 2), zwischen IC und J15. Die
   Zellabgriffe von J15 (Pins bei Y 8,5) kommen von oben.
3. **R_VDD1**, **C_VDD1**, **C_AVDD1** direkt an VDD/AVDD (Pins 1/2). R_VDD1 bekommt BAT_POS über eine dünne Leitung von
   J14 Pin 2.
4. **R_SRP1**, **R_SRN1**, **C_SNS1** an SRP/SRN (Pins 10/11). Die beiden Leitungen zu R_SNS1 gleich lang und parallel
   führen (Regel 1), im Streifen unter J15 nach rechts.
5. **BAT_NEG-Insel:** Die Kleinteile mit Masse an BAT_NEG (C_VDD1, C_AVDD1, C_IN*, R_OCD1, R_TSPU1-Seite) bekommen eine
   eigene kleine BAT_NEG-Fläche. Diese hängt an **einem** Punkt am batterieseitigen Pad von R_SNS1 (Regel 3, „use BAT− as
   the mutual point“), **nicht** an GND.
6. **R_TSPU1** an VTB/TS, die Leitung geht kurz zu J_NTC_BMS1 Pin 1 (37,8 | −5,5). R_OCD1, R_LD1, R_HIB1 an ihre Pins.
7. **R_DSG1** und **R_CHG1** am IC (Pins 12/13). Die Gate-Leitungen laufen dünn zu den FETs in [C].
8. **TP7** (BAT_NEG) und **TP16** (GND) nebeneinander als Messpaar, von oben erreichbar.

### [E2] Ein/Aus (unter dem Tastenträger X 103–124)

**Teile (16):** Q_SW1, U_PWR1, R_G1, R_GS2, C_GS2, C_GD2, C_TMR1, C_VIN1, R_VIN1, R_ON1, R_ON2, R_INT1, R_KILL1,
JP_AUTOON1, TP4, TP13

**Ausführen:**
1. **Q_SW1** (AO4407A, Hand) links in [E2]:
   - Source (1–3, VSYS_PP) nach links. VSYS_PP kommt als 1,2-mm-Leitung auf F.Cu aus der Ecke [K]/[E1], Y ≈ −5…−7.
   - Drain (5–8, VSYS_SW) nach rechts, 4–6 Vias auf die VSYS_SW-Fläche in In2 und **TP4**.
2. Sanftanlauf direkt am FET: **R_GS2** (100 k) und **C_GS2** (1 µF) zwischen Source und Gate, **C_GD2** (47 nF)
   zwischen Gate und Drain.
3. **U_PWR1** (TSOT-23-8) daneben:
   - ~EN (7) → **R_G1** → Gate.
   - VIN (6) über **R_VIN1** von VSYS_PP, **C_VIN1** direkt an Pin 6.
   - TMR (3) mit **C_TMR1**.
   - ON (1) mit **R_ON2** nach GND und **R_ON1** vom Jumper.
   - PB (5): dünne Leitung zu J_PWR1 vorn rechts.
   - KILL (2) mit **R_KILL1** und **TP13**.
   - INT (8) mit **R_INT1**.
4. **JP_AUTOON1** (8,5 mm) in den hohen Streifen direkt vor dem Tastenträger-Rand, Y −2…−4,5, X ≈ 118–123 (Zone 16 mm).
   VIN_F holt er dünn von den Q_AC1-Vias in [E1].

### [F] 5-V-Wandler (über J2/J8, X 70–112, Y 5–11)

**Teile (16):** U1, L1, C3, C4, C_SDIN1, C5, C6, C7, C_5V1, R6, R7, C_FF1, R_EN1, R_EN2, TP5, TP6

**Ausführen** (TPS54302, Datenblatt 7.4):
1. **U1** (SOT-23-6) bei X ≈ 74:
   - Links liegen GND (1), SW (2), VIN (3).
   - Rechts liegen FB (4), EN (5), BOOT (6).
2. **C_SDIN1, C3** (10 µF) und **C4** (100 nF) direkt an VIN und GND, die kleinste Schleife. VSYS_SW kommt mit 4 Vias aus
   In2 an diese Kondensatoren.
3. **L1** direkt an SW, **C6** zwischen BOOT (6) und SW. SW-Kupfer klein halten.
4. **C5, C7** (22 µF) und **C_5V1** am Ausgang von L1. Ihre GND-Seite breit und kurz zu U1 Pin 1, dann 4–6 Vias für +5V
   nach In2 und **TP5**.
5. **R6, R7, C_FF1** an FB (4), **auf der von L1 abgewandten Seite**:
   - R6 mit eigener Leitung vom Ausgangskondensator („separate VOUT path“).
   - R7 mit Kelvin-Anschluss an U1-GND.
   - **R_EN1/R_EN2** an EN (5).
6. **Abstand zur Wägezelle** (geändert 16.10.2026): Aus Platzgründen sitzt der Wandler (U1, L1, C3, C_SDIN1, C5, C7)
   **unter dem HX711-Modul** zwischen J10 und J11 (Entscheidung des Nutzers, bleibt so). Nach oben trennen die
   8,4-mm-Buchsen: L1 ist 3 mm hoch, bis zum Modul bleiben ≥ 5 mm Luft. Dafür gilt beim Routing:
   - Unter L1 auf F.Cu keine fremden Leitungen und Vias; Signale (STEP, DIR, TMC_RX, HX_SCK, HX_DOUT) im Wandlerbereich
     nur auf B.Cu, In1-GND schirmt. Prüft die DRC-Regel „Keine Signale unter L1“.
   - Signale auf F.Cu ≥ 1 mm vom SW-Knoten (DRC-Regel „Signale weg vom SW-Knoten 5V“).
   - Analogleitungen von J10 nur zur J1-Seite (Y ≥ 33), nie in den Wandlerbereich. Unter ihnen auf In2 nichts außer GND;
     andere Leitungen kreuzen sie nur auf F.Cu (In1-GND dazwischen).
7. **TP5** (+5V) und **TP6** (+3,3 V, über ein Via an die +3,3-V-Fläche in In2) als Messpaar am rechten Ende,
   X ≈ 106–112.

### [L] TMC2209 (rechts neben J13)

**Teile (2):** C_VM1, C_VIO1, dazu C2 aus 1.3

1. **C_VM1** quer zwischen **J13 Pin 1** (VSYS_SW, 82,7 | 32,1) und **Pin 2** (GND), direkt rechts neben der Leiste.
2. **C_VIO1** zwischen **Pin 7** (+3,3 V) und **Pin 8** (GND), ebenso.

### [M] Pico-VSYS (vorn rechts)

**Teile (2):** D1, TP17

1. **D1** (SS34) vor **Pico Pin 39** (VSYS, 161,3 | 14,1), X ≈ 157–164, Y ≈ 8–11, rechts außerhalb der Sperrfläche von H3:
   - Anode an +5V (Vias nach In2).
   - Kathode kurz an Pin 39.
2. **TP17** (GND) neben J_PWR1, X ≈ 160–164, Y ≈ −6…−2.

### [G] Pico-Umgebung, Expander, Watchdog (unter dem Pico)

**Teile (28):** U_EXP1, C_EXP1, U_FRAM1, C_FRAM1, R_ALERT1, R_STAT1, U_WDT1, C_WDT1, R_WDEN1, R_RUN1, C_RUN1, R5, R_SV1,
R_SV2, R_TMCEN1, R2, C_VS1, R_VB2, C_VB1, R_S2, C_F2, R8, R9, Q1, R_SCL1, R_SDA1, TP10, TP11

**Pico-Pins:**
- Hintere Reihe Y 31,9: Pin 1 bei X 163,9 (USB-Ende) bis Pin 20 bei X 115,6.
- Vordere Reihe Y 14,1: Pin 21 bei X 115,6 bis Pin 40 bei X 163,9.
- Abstand 2,54 mm.

**Regeln:**
- Voraussetzung ist 1.5 (Courtyard-Regel für A1).
- Unter dem Pico ist Platz zwischen den Leisten, Y 15,5–30,5. Nur ab X 124, das Antennenende bleibt frei.
- Teile dort sind später nicht mehr erreichbar: keine Testpunkte, kein Jumper.
- FRAM vor den Buchsenleisten löten.

| Teil | Wohin |
|---|---|
| **U_EXP1** (TCA9555) + C_EXP1 | Mitte unter dem Pico, X ≈ 128–138; I²C-Pins (22/23) nach links zu Pico Pin 21/22; C_EXP1 an Pin 24 |
| **U_FRAM1** (Hand) + C_FRAM1 | daneben, X ≈ 140–147; C_FRAM1 an Pin 8 |
| R_ALERT1, R_STAT1 | an U_EXP1 Pin 19 bzw. 13 |
| **U_WDT1** + C_WDT1, R_WDEN1 | vorn unter dem Pico zwischen Pin 26 (WDT_KICK, X 128,3) und Pin 30 (RUN, X 138,5) |
| **R_RUN1, C_RUN1** | direkt an **Pin 30**; C_RUN1 höchstens 3 mm vom Pin (Anleitung 12) |
| R_VB2 + C_VB1 | an Pin 31 (VBAT_SENSE, X 141,0), GND-Via direkt |
| R2 + C_VS1 | an Pin 32 (VIN_SENSE, X 143,5) |
| R8, R9, Q1 | an Pin 34 (BUZZER, X 148,6); R8 direkt am Pin. BZ_G läuft auf B.Cu nach hinten zu Q_BZ1 [I] |
| R_S2 + C_F2 | an Pin 27 (LIMIT_LEFT_NC, X 130,8) |
| R5 | zwischen Pin 11 (TMC_TX, X 138,5) und Pin 12 (TMC_RX, X 135,9), hinten |
| R_TMCEN1 | an Pin 6 (EN, X 151,2), hinten |
| R_SV1 / R_SV2 | an Pin 7 (X 148,6) bzw. Pin 1 (X 163,9), hinten |
| **R_SCL1, R_SDA1, TP10, TP11** | **vor** dem Pico bei X 113–119, Y 6–11 (zwischen J8, C_SC1 und der vorderen Leiste), kurz zu Pin 21/22 |

**Kontrolle:** Nichts unter dem Pico ist höher als 2 mm. Am Antennenende X 113–124 liegt nichts.

### [H] Eingänge Endschalter und Start (Streifen Y 33,5–36)

**Teile (9):** R_PU2, R_PU3, R_PU4, R_S1, C_F1, R_S3, C_F3, R_S4, C_F4

**Regel:** Der Pull-up gehört an den Stecker, der RC-Filter an den Pico-Pin (Anleitung 10, 6.3). Hier liegen beide nah
beieinander. Der Streifen liegt im Courtyard von A1, Voraussetzung ist deshalb 1.5.

1. **R_PU2/3/4** direkt vor **J4/J5/J6 Pin 1** (X 134,7 / 143,6 / 152,5).
2. **R_S3 + C_F3** an Pin 20 (X 115,6), **R_S4 + C_F4** an Pin 19 (X 118,2), **R_S1 + C_F1** an Pin 17 (X 123,2).
3. Die vier Analogleitungen von **J1** (Wägezelle, X 115,9–123,4) nicht durch diese Teile führen, sondern auf B.Cu unter
   J1 nach links zu J10.
4. R_PU1 (Start) sitzt an J8 in [E3]. R_S2/C_F2 sitzen am Pico in [G].

### [E3] Bedienfeld (Reihe direkt vor J2/J8, Y −4,5…−2)

**Teile (10):** R_KC1, R_KC2, R_KC3, R_KR1, R_KR2, R3, R4, R_PU1, C_DISP1, TP12

Jeder Widerstand ≈ 4 mm vor seinem Pin. Die J8-Pins liegen bei Y 1,0:

| Teil | J8-Pin (X) |
|---|---|
| R_KC1 / R_KC2 / R_KC3 | Pin 1 / 2 / 3 (115,8 / 113,3 / 110,8) |
| R_KR1 / R_KR2 | Pin 4 / 5 (108,3 / 105,8), andere Seite an +3,3 V |
| R_PU1 | Pin 6 (103,3) |
| R3 | Pin 8 (98,3) |
| R4 | Pin 9 (95,8) |

Dazu **C_DISP1** quer an **J2 Pin 1/2** (87,3 / 84,8) und **TP12** (CHG_STAT) bei X ≈ 88–92.

### [E4] Stromausfall-Alarm, Watchdog-Jumper, Reset (X 124–152, vor C_SC1–3)

**Teile (20):** Q_SC1, Q_PF1, Q_HOLD1, Q_SET1, Q_CLR1, Q_ST1, R_SCG1, R_HOLD1, R_HPD1, R_PFG1, R_SETPD1, R_CLRPD1,
R_ALMST1, R_CH1, D_CH1, TP14, TP15, JP_ALM1, JP_WDT1, SW_RST1

**Ausführen:**
1. **R_CH1** (100 Ω, 1206) und **D_CH1** im Ladeweg +5V → VSC direkt an **C_SC1 Pin 1** (124,7 | 1,8). Die Pluspole der
   drei Elkos (Y 1,8–1,9) mit einer breiten VSC-Leitung verbinden.
2. **Q_SC1** (schaltet VSC auf ALM_BUS) und **R_SCG1** nahe an VSC, daneben **Q_PF1** (Erkennung „+5 V weg“) mit
   **R_PFG1**.
3. **Merkschaltung** kompakt: Q_HOLD1, Q_SET1, Q_CLR1 mit R_HOLD1, R_HPD1, R_SETPD1, R_CLRPD1.
4. **Q_ST1** mit **R_ALMST1**. ALM_SET/ALM_CLR/ALM_STATE laufen auf B.Cu zwischen den Elko-Pins zum Expander [G].
5. **JP_ALM1** (8,5 mm) in den hohen Streifen Y −2…−4,5 (16 mm), hinter Q_PF1. Von dort eine dünne Leitung nach hinten
   zu D_BZ1 [I].
6. **JP_WDT1** (8,5 mm) und **SW_RST1** am rechten Ende, X ≈ 140–152:
   - Der Jumper in den hohen Streifen.
   - WDT_RST zu Pico Pin 30 auf B.Cu zwischen C_SC2 und C_SC3.
   - Beide sind erreichbar, sobald das Pult abgenommen ist.
7. **TP14** (VSC) und **TP15** (ALM_BUS) erreichbar.

### [I] Summer-Treiber (hinten X 124–135, Y 43–57)

**Teile (4):** Q_BZ1, R_BZG1, R_BZ1, D_BZ1

1. **D_BZ1** (BAT54C): Kathode (Pin 3) direkt an **BZ_ALM1 +** (139,0 | 50,4).
2. **Q_BZ1** und **R_BZG1** daneben, +5V über ein Via aus In2.
3. **R_BZ1** zwischen Q_BZ1-Drain (BZ_5V) und D_BZ1 Pin 1.
4. D_BZ1 Pin 2 bekommt die Leitung von JP_ALM1 [E4].

### [J] Servo-Polyfuse (hinter J7)

**Teil:** F_SERVO1 (1812, Hand) bei X ≈ 62–68, Y ≈ 43,5–47. Rechts von H1 bleiben.

- +5V aus In2 → F_SERVO1 → +5V_SERVO.
- Von dort an **J7 Pin 2** (61,5 | 40) und gerade nach vorn an **C1 Pin 1** (61,6 | 31,6).

---

## Teil 5 – Prüfen

1. **Alle Teile auf der Platine:** Neben der Platine liegt nichts mehr.
2. **Luftlinien:** wenige Kreuzungen, keine langen Linien quer über die Platine, außer den geplanten:
   - VIN_F auf B.Cu.
   - PB zu J_PWR1.
   - I²C zu U_INA1.
   - TS zu J_NTC1.
   - Gate-Leitungen des BMS.
3. **DRC** (Prüfen → DRC): keine Courtyard-Überlappungen. „Nicht verbunden“ darf noch kommen.
4. **3D-Ansicht** (Alt+3): Ansicht von vorn, nichts ragt über die Zonen. Besonders prüfen:
   - Jumper nur in ≥ 12 mm.
   - Spulen nicht im 2,5-mm-Band.
   - Module 1.1.
5. **Zweite Prüfung durch Claude:** Speichern, Leiterplatten-Editor schließen, Bescheid geben. Ich prüfe mit einem
   Skript am gespeicherten Layout:
   - Block und Zonenhöhe je Teil.
   - Abstand der Entkoppelkondensatoren zum Pin.
   - Schleifen PVCC–C_PV–PGND und VIN–C3–GND.
   - R_SR1 zur Spule, C_RUN1 zu Pin 30.
   - L1 zu J10.
   - Handlöt-Abstände.
6. **Commit:** `git commit -am "PCB v2: Platzierung Kleinteile"`. Danach Routing (eigene Anleitung, Reihenfolge wie
   Anleitung 10 „Vorschau Routing“).

---

**Wenn ein Block nicht passt:** Die Grenzen zwischen [E1], [E2] und [E4] sind verschiebbar; [E2] hat Reserve (51 %).
Ganz frei sind außerdem der Streifen hinten (Y 43–57, X 70–124, max. 9 mm) und die Gasse X 91–113, Y 36–43.

**Rückfallebene für links:** Die Handlötteile von [C] (R_SNS1, Q_DSG1, Q_CHG1) können auf die **Unterseite** direkt
unter J14:
- Unter der Platine sind 3,2 mm frei, SO-8 ist 1,75 mm hoch.
- JLC bestückt weiter nur oben (`../berichte/Platzbedarf_Platine_v2_2026-10-14.md`, Option 1).
- Vorher im CAD prüfen, ob dort nichts unter der Platine liegt.
