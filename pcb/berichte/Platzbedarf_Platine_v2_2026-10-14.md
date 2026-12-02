# Platzbedarf Platine v2: Optionen zum Platzsparen

Stand 14.10.2026. Brainstorming während der Platzierung (Anleitung 10, Teil 6). Ergebnis: Die Bauteile passen in der
jetzigen Form nicht auf die Platine. Hier stehen alle Möglichkeiten mit Gewinn, Kosten und Aufwand, damit später
entschieden werden kann. **Noch nichts davon ist umgesetzt.**

---

## 1. Ausgangslage

Gemessen am gespeicherten Layout vom 14.10.2026 (Courtyards aller Footprints, ohne Löcher und Testpunkte):

| Posten | Fläche |
|---|---|
| Platine (seit 14.10. mit gefüllter Ecke hinten links) | 5688 mm² |
| Courtyards aller Bauteile | **4969 mm² = 87 %** |
| davon Stecker (JST, XT30, Schraubklemme, Summer) | 1510 mm² (30 %) |
| davon Pico | 1243 mm² |
| davon THT gesamt | 3365 mm² |
| davon SMD gesamt | 1603 mm² |
| 105 Teile in 0603 | 454 mm² |
| selbst gelötete SMD-Teile (Gruppe 1 + 2) | 430 mm² |
| 3 Speicher-Elkos Ø 10 | 327 mm² |

- **Machbar** sind auf 4 Lagen erfahrungsgemäß etwa **55–60 %** Belegung. Es fehlen also **≈ 1600–1800 mm²**.
- **Unter der Platine** sind **5 mm frei** (Grundplatte Z 6, Platinenunterseite Z 11). Im Weg sind nur die 4 Dome (Ø 7).
  Im CAD geprüft am 14.10.2026, für die ganze Platinenfläche.
- **Höhenzonen** (Anleitung 10, Abschnitt 3.3): A vorn 19 mm, B Mitte 40 mm, Gasse ≤ 3 mm, C hinten 17,4 mm (seit
  `D05_Korrektur_2`, Ecke hinten links eingeschlossen), links hinten 40 mm.
- **Freier Raum im Gehäuse** links vorn vor dem Motor: X 3,5–53, Y 3,5–13,5, Z 6–38 (≈ 49 × 10 × 30 mm), im CAD frei
  bei allen Stellungen des Mitnehmers.

---

## 2. Optionen

Übersicht, nach Aufwand sortiert. „Gewinn oben“ = Fläche, die auf der Oberseite frei wird.

| # | Maßnahme | Gewinn oben | Kosten | Aufwand |
|---|---|---|---|---|
| 1 | Selbst gelötete SMD-Teile auf die Unterseite | ≈ 430 mm² | 0 \$ | gering |
| 2 | SMD-Teile unter den Pico | ≈ 500–600 mm² | 0 \$ | gering |
| 3 | Stecker JST-PH statt XH, Stecker zusammenlegen | ≈ 400–450 mm² | neue Gegenstecker | mittel |
| 4 | 0402 statt 0603 | ≈ 270 mm² | 0 \$ | mittel |
| 5 | Schraubklemme J3 ersetzen | ≈ 60–90 mm² | 0 \$ | gering |
| 6 | Jumper als Lötbrücken, kleinere Testpunkte | ≈ 90 mm² | 0 \$ | gering |
| 7 | Ein Speicher-Elko weniger | 109 mm² | 0 \$ | Messung nötig |
| 8 | HX711-Modul an die Wägezelle | ≈ 190 mm² + ≈ 700 mm² hohe Zone | Halter drucken | mittel |
| 9 | TMC2209 in die Ecke hinten links | ≈ 150–300 mm² hohe Zone | 0 \$ | mittel |
| 10 | Beidseitige Bestückung durch JLC | ≈ 700 mm² zusätzlich | ≈ +115 \$ je Bestellung | mittel |
| 11 | Alarm-Unterplatine links vor dem Motor | ≈ 600 mm² | kleine zweite Platine | hoch |
| 12 | Speicher-Elkos ersetzen (Superkondensator, Akku) | bis 327 mm² | je nach Lösung | mittel bis hoch |
| 13 | Gehäuse vergrößern | +111 mm² je mm Tiefe | Neudruck Gehäuse | sehr hoch |
| 14 | Funktionen streichen | je 30–70 mm² | – | nicht empfohlen |
| 15 | Lasche vor dem Motor (nachgetragen 14.10.2026) | ≈ 380 mm² | 0 \$ | sehr gering |

### Option 1: Selbst gelötete SMD-Teile auf die Unterseite

- **Teile (13 je Board):** Q_AC1, Q_RB1, Q_CHG1, Q_DSG1 (AO4406A), Q_BAT1, Q_SW1 (AO4407A), U_FRAM1 (FM24CL64B),
  R_AC1, R_SR1, R_INA1 (20 mΩ 1206), R_SNS1 (5 mΩ 2512), F1 (Polyfuse 2920), F_SERVO1 (Polyfuse 1812).
- **Warum es nichts kostet:** JLC bestückt (Economic PCBA) nur die Oberseite. Diese Teile lötest du ohnehin selbst
  (`LCSC_Hand`), also dürfen sie unten liegen.
- **Höhe:** alle ≤ 2 mm, unter der Platine sind 5 mm frei.
- **Beachten:**
  - In KiCad den Footprint mit **F** auf die Unterseite spiegeln.
  - Um die Dome Ø 7 (Sperrfläche) frei halten.
  - Leistungswege mit mehreren Vias je Anschluss; Shunts mit Kelvin-Leitungen.
  - Unten nur Teile mit `LCSC_Hand`, sonst verlangt JLC beidseitige Bestückung.
  - Lötreihenfolge: erst die bestückte Platine von JLC, dann unten selbst löten, zuletzt THT-Teile.

### Option 2: SMD-Teile unter den Pico

- **Fläche:** zwischen den Buchsenreihen (Mitten Y 14,1 und 31,9, innen frei Y 15,4–30,6), ohne Antennenende
  (X ≈ 114–124): etwa 39 × 15 mm ≈ 590 mm².
- **Höhe:** Mit 5-mm-Buchsenleisten liegt der Pico 7,5 mm über der Platine; nutzbar ≈ 6,5 mm. Die Unterseite des Pico ist
  flach (nur Testpads).
- **Geeignet:** TCA9555, FRAM, Watchdog, Merkschaltung des Alarms (SOT-23), Widerstände und Kondensatoren.
- **Nicht geeignet:** Teile, an die man ran muss (Jumper, Testpunkte, Reset-Taster), und Teile mit Funkstörungen nahe der
  Antenne.
- **KiCad:** Der Courtyard des Footprints `RaspberryPi_Pico_Common_THT` bedeckt das ganze Modul. Footprint im Projekt
  anpassen (Courtyard nur um die Buchsenleisten) oder die Courtyard-Meldungen im DRC einzeln ausschließen.
- **Dasselbe Prinzip** gilt unter dem TMC2209-Modul (≈ 10 × 18 mm, ≈ 10 mm hoch) und dem HX711-Modul.

### Option 3: Stecker JST-PH statt XH, zusammenlegen

- **Raster 2,0 statt 2,5 mm**, ≈ 40 % weniger Fläche. PH hält 2 A je Kontakt; das reicht für alle Stecker (Motor ≤ 1,2 A,
  Servos über F_SERVO1 ≤ 1,5 A).

| Stecker | jetzt (XH) | PH (geschätzt) |
|---|---|---|
| J8 Bedienfeld 10-polig | 192 mm² | ≈ 120 mm² |
| J2 Display 8-polig | 158 mm² | ≈ 100 mm² |
| J1, J7, J9 je 4-polig | je 90 mm² | je ≈ 56 mm² |
| 2-polige (J4, J5, J6, J_NTC1, J_NTC_BMS1, J_PWR1) | je 57 mm² | je ≈ 34 mm² |

- **Bleiben XH:** J15 (muss auf den Balancer-Stecker des Akkus passen), J14 XT30.
- **Zusammenlegen:**
  - J_PWR1 in J8: Beide gehen zum Bedienfeld, J8 wird 12-polig.
  - J_NTC1 und J_NTC_BMS1 zu einem 4-poligen: Beide NTC sitzen am Akku.
  - J4/J5/J6 zu einem 6-poligen nur, wenn die Kabel ohnehin gebündelt laufen. Die Endschalter sitzen links (D02), rechts
    (D04) und am Flansch (D07), also weit auseinander.
- **Zubehör:** Gehäuse PHR-n, Kontakte SPH-002T-P0.5S. Die Crimpzange (z. B. Engineer PA-09) kann auch PH. Einkaufsliste
  Teil B anpassen.
- Abgewinkelte Stecker sparen keine Fläche, nur Höhe.

### Option 4: 0402 statt 0603

- 105 Teile, 454 mm² → ≈ 185 mm² (Courtyard 0402 ≈ 1,75 mm², 0603 ≈ 4,3 mm²).
- JLC bestückt sie, also kein Handlöten.
- **Prüfen je Wert:** Gibt es ihn als Basic Part in 0402 (`pcb/tools/jlc_teile.py`)? Werte, die nur Extended sind,
  bleiben 0603 (sonst Rüstgebühr).
- **In 0603 lassen:** Kondensatoren an Spannungen über ≈ 16 V (0402 gibt es meist nur bis 16–25 V; z. B. 1 µF 50 V am
  LTC2955 und an REGN/AVCC prüfen) und Widerstände mit nennenswerter Leistung (0402: 63 mW statt 100 mW).
- `pcb/tools/lcsc_eintragen.py` um die 0402-Nummern erweitern.

### Option 5: Schraubklemme J3 (Netzteil-Eingang) ersetzen

- Jetzt 123 mm², Eingangsstrom ≤ 2,4 A.
- Möglichkeiten:
  - JST-VH 2-polig (3,96 mm, bis 10 A): ≈ 60 mm².
  - XT30 wie beim Akku: 69 mm².
  - Lötpads mit Kabelbinder-Löchern zur Zugentlastung: ≈ 30 mm².

### Option 6: Jumper als Lötbrücken, kleinere Testpunkte

- JP_ALM1, JP_AUTOON1, JP_WDT1 (je 1×2 Stiftleiste, 8,5 mm hoch) → KiCad-Footprint
  `Jumper:SolderJumper-2_P1.3mm_Bridged_RoundedPad1.0x1.5mm`: ab Werk geschlossen, zum Öffnen durchtrennen.
- **Nachteil:** Umstecken geht nicht mehr, nur noch Schneiden bzw. Zulöten. Für die Inbetriebnahme abwägen, z. B. nur
  JP_AUTOON1 und JP_WDT1 als Lötbrücke.
- Testpunkte TP1–TP17 als `TestPoint:TestPoint_Pad_D1.0mm`.
- Zusammen ≈ 130 → 40 mm².

### Option 7: Ein Speicher-Elko weniger

- **Erst messen:** den Strom des Piezos GPD14075YB-3V bei 4 V (LCSC nennt 12 mA, der Plan rechnet mit ≈ 2 mA).
- **Laufzeit** = C · (4,6 V − 3,4 V) / I, mit C = Nennwert − 20 %:

| Elkos | C (−20 %) | bei 2 mA | bei 2,5 mA | bei 12 mA |
|---|---|---|---|---|
| 3 × 2200 µF | 5,3 mF | 3,2 s | 2,5 s | 0,5 s |
| 2 × 2200 µF | 3,5 mF | 2,1 s | 1,7 s | 0,35 s |
| 1 × 2200 µF | 1,8 mF | 1,1 s | 0,85 s | 0,2 s |

- Bei ≈ 2 mA reichen 2 Elkos. Bei ≥ 5 mA alle 3 behalten oder Option 11/12.

### Option 8: HX711-Modul an die Wägezelle

- Das Modul sitzt dann direkt an der Zelle (Zelle X 143–156, Y 6–86, Z 54–67, unter dem Deckel D12). Zur Platine laufen
  nur noch 4 digitale Leitungen (3,3 V, GND, DT, SCK).
- **Messtechnisch besser:** Die empfindlichen analogen Brückenleitungen werden kurz und kommen nicht mehr an Spule und
  Schaltreglern vorbei.
- **Auf der Platine:** J10/J11 (Buchsenleisten) und J1 (4-polig Wägezelle) entfallen, ein 4-poliger Stecker kommt dazu.
  Das Modul hat ≈ 34 × 21 mm belegt, ≈ 700 mm² in den hohen Zonen A/B, genau dort, wo die Elkos Platz brauchen.
- **Offen:** Platz und Halter im CAD suchen. Halter an einem festen Teil (D04), nicht am Deckel, damit D12_B ohne
  Kabelzug abnehmbar bleibt. Welche HX711-Variante (Maße) verbaut ist, nachmessen.
- **Weiter gedacht:** HX711 als Chip (SOP-16) direkt auf die Platine statt Modul (flach, ≈ 150 mm², passt in Zone C oder
  unter den Pico). Dann aber Schaltplanänderung mit Referenzschaltung.

### Option 9: TMC2209 in die Ecke hinten links

Untersucht am 14.10.2026:

- **Höhe passt ohne Kühlkörper:** 8,5-mm-Buchsenleiste (JXTCONN C42431840) + 2,5 mm Stiftleiste + 1,6 mm Platine + ≈ 2 mm
  Bauteile oben ≈ 14–14,5 mm. Zone C erlaubt 17,4 mm. Mit BTT-Kühlkörper ≈ 20 mm, das passt nicht.
  **Nachmessen:** von der Unterkante der Stiftleiste bis zum höchsten Punkt des Moduls, höchstens 8,9 mm.
- **Kühlkörper nicht nötig:** bei 400 mA (Firmware-Vorgabe) ≈ 0,1 W im Chip. Ein Wärmeleitpad allein bringt nichts. Ohne
  Kühlkörper `MOTOR_CURRENT_MAX_MA` in `Config.h` von 1200 auf ≈ 800 mA senken (≈ 0,5 W).
- **Fläche passt nicht ganz:** Das Modul ist 15,2 × 20,3 mm, die Ecke 15,5 × 14 mm.
  - Stiftreihen in Y: X 54,6–69,8, Y 37,2–57,5. Es ragt 6,3 mm in die Zone „links hinten“. Dort laufen die
    Akku-/Netzkabel herunter (X 54–60, Y 30–43,5), und J14 sitzt dort; beides müsste nach vorn auf Y 30–37.
  - Stiftreihen in X: Es ragt 1,5 mm in die Gasse (≤ 3 mm hoch, Servoschlaufe, Trennwand). Nicht empfohlen.
- **Unter dem Modul:** ≈ 10 × 20 mm für flache SMD-Teile (z. B. Power-Path), ≈ 10 mm hoch. Beim BTT-Modul sitzt der Chip
  unten (am Modul prüfen).
- Der Mitnehmer steht am linken Anschlag ≈ 4 mm über dem Modul. Beim Einsetzen der Platine den Mitnehmer nach rechts fahren.

### Option 10: Beidseitige Bestückung durch JLC (Standard PCBA)

Economic PCBA bestückt nur eine Seite. Preise laut JLCPCB (Stand Oktober 2026, vor der Bestellung im Angebot prüfen):

| | Economic (jetzt) | Standard, beidseitig |
|---|---|---|
| Einrichtung | 8,18 \$ | 51,12 \$ |
| Schablone | 1,53 \$ | 16,42 \$ |
| Rüstgebühr | 3,07 \$ nur je Extended-Sorte → 8 × = 24,56 \$ | 1,53 \$ je Sorte, auch Basic → ≈ 43 × = 65,79 \$ |
| Bearbeitungsgebühr | – | ≥ 14,93 \$ |
| **Fixkosten je Bestellung** | **≈ 34 \$** | **≈ 148 \$** |

- Lötstellen kosten gleich (0,0016 \$ je Stelle).
- **Aufpreis ≈ 115 \$**, mit 19 % Einfuhrumsatzsteuer ≈ 135 \$, einmal je Bestellung (nicht je Board). Projekt gesamt von
  ≈ 160–200 \$ auf ≈ 300–335 \$ (Plan Abschnitt 6).
- **Gewinn:** alle Kleinteile (0603, SOT-23, ICs) nach unten, ≈ 700 mm² zusätzlich zu Option 1.
- Eine 2-lagige statt der 4-lagigen Platine wäre ein paar Dollar billiger, aber schwerer zu routen. Sie kostet eher Platz.

### Option 11: Alarm-Unterplatine links vor dem Motor

- **Inhalt:** Merkschaltung (Q_SC1, Q_PF1, Q_HOLD1, Q_SET1, Q_CLR1, Q_ST1 mit Widerständen), Ladeweg (R_CH1, D_CH1),
  Speicher-Elkos, Piezo BZ_ALM1, D_BZ1, JP_ALM1.
- **Ort:** freier Raum X 3,5–53, Y 3,5–13,5, Z 6–38 vor dem Motor, senkrecht an die Front gestellt. Halter in D11 drucken.
- **Grenze:** 10 mm Tiefe. Ø-10-Elkos (mit Hülle bis Ø 10,5) passen nicht, also Elkos Ø 8 nehmen, z. B. Rubycon PX
  1000 µF 10 V Ø 8 × 11,5 (mehrere).
- **Verbindung:** 6-poliges Kabel (+5V, GND, ALM_SET, ALM_CLR, ALM_STATE, BZ_5V).
- **Fertigung:** als Ausbrechteil (Mausbisse) im selben Nutzen wie die Hauptplatine oder als eigene kleine Bestellung.
- **Vorteile:** Der Alarm ist räumlich von der Hauptplatine getrennt (unabhängiger), der Piezo sitzt nahe der Front.
- **Aufwand:** eigenes kleines Layout, CAD-Halter, Kabel.

### Option 12: Speicher-Elkos ersetzen

- **Superkondensator 5,5 V in Knopfform** (z. B. Kemet FC/FM-Serie, 0,22–1 F, Ø 11–21 mm, 5–7 mm hoch) von Mouser/DigiKey;
  LCSC führt keine 5,5-V-Typen mehr. Flach, könnte unter den Pico (Option 2).
  **Prüfen:** Innenwiderstand (oft 30–75 Ω) gegen den Piezo-Strom. Bei 12 mA fielen bis ≈ 0,9 V ab.
- **Alarm aus dem Akku speisen** (VBAT über einen LDO mit wenigen µA Ruhestrom statt Speicher-Elkos):
  - Vorteil: keine Elkos, beliebig lange.
  - Nachteil: kein Alarm, wenn das BMS abgeschaltet hat, die Akkusicherung durch ist oder der Akku fehlt. Die Tiefentladung
    kündigt die Firmware vorher an.
  - Erfordert eine Schaltplanänderung (Versorgung der Merkschaltung).
- **Knopfzelle (CR2032):** 3 V reichen nicht für Piezo (≥ 3 V) plus Diode. Verworfen.

### Option 13: Gehäuse vergrößern

Werte in `Param`: `Gehaeuse_T` 100 (Y), `Gehaeuse_H` 80 (Z), `Gehaeuse_L` 169 (aus der Mechanik berechnet).

- **Vorn tiefer** (z. B. 110): Die Platine wächst um 111 mm² je mm (+10 mm = +1110 mm², +20 %). Die Mechanik steht aber
  mit festen Y-Werten in der Tabelle (`Schiene_Y` 72, `Stange_Y` 61, `Spindel_Y` 83 …); alles müsste um denselben
  Betrag mitwandern, durch fast alle Makros. Vom neuen Layout ist noch nichts gedruckt, möglich wäre es also. Aufwand sehr
  hoch, Gerät 10 % tiefer.
- **Hinten tiefer:** einfacher (Mechanik bleibt), bringt aber nur Platz hinter der Mechanik (Y > 97), z. B. für eine
  zweite kleine Platine an der Rückwand.
- **Höher:** nur mehr Bauhöhe in Zone A, keine Fläche.
- **Länger:** Links begrenzt der Motor, rechts D04 und die Stirnwand mit der Buchse. Bringt der Platine nichts.

### Option 14: Funktionen streichen

FRAM (≈ 45 mm²), INA226 mit Shunt (≈ 60 mm²), externer Watchdog STWD100 (≈ 25 mm²), TCA9555 (≈ 70 mm² + Pull-ups).
Jede davon ist Teil des Sicherheitskonzepts (Plan, Leitgedanke: jeder Fehler wird von zwei unabhängigen Stellen erkannt).
**Nicht empfohlen.**

### Option 15: Lasche vor dem Motor (nachgetragen)

- Die Platine läuft vorn links vor dem Motor weiter: X 12–54,5, Y 4–13 (≈ 42 × 9 mm, ≈ 380 mm²), Bauteile bis ≈ 11 mm.
  Im CAD frei bei allen Stellungen des Mitnehmers (darüber ab Z 25 ein Steg der Unterschale, bei X 3–11,5 die vordere
  linke Säule).
- Geeignet für den Motorstecker J9 und flache Teile. Nur Edge.Cuts und `Platine_v2_DXF` ändern.
- Ausführlich in `../../docs/Vorschlag_Gehaeuse_PlanB.md`, Variante 0a. Dort auch die Gehäusevarianten (Plan B).

---

## 3. Empfehlung (14.10.2026)

1. **Paket ohne Mehrkosten:** Optionen 1 + 2 + 3 + 4 + 5 + 6 (+ 15), zusammen ≈ 1900 mm² (mit 15 ≈ 2300 mm²). Belegung dann ≈ 54 %, platzierbar.
   JLC bleibt bei Economic PCBA.
2. **Für die hohen Teile (Elkos):** Option 8 (HX711 an die Wägezelle) gibt in den Zonen A/B ≈ 700 mm² frei.
   Alternativ Option 7 nach der Strommessung.
3. **Rückfallebene:** Option 10 (≈ +115 \$) oder Option 13 (großer CAD-Umbau).

Umsetzung des Pakets als neue Schaltplananleitung vor dem Routing (PH-Stecker, Zusammenlegen, 0402, Lötbrücken, J3), danach
die Platzierung fortsetzen.

## 4. Offene Messungen

- [ ] Strom des Piezos GPD14075YB-3V bei 4 V (Option 7, Plan 3.10)
- [ ] BTT-TMC2209: Höhe ab Unterkante Stiftleiste bis höchster Punkt, Chip oben oder unten (Option 9)
- [ ] HX711-Modul: Variante und Maße (Option 8)
- [ ] 0402-Basic-Verfügbarkeit je Wert mit `pcb/tools/jlc_teile.py` (Option 4)

---

Quellen: [JLCPCB: PCB Assembly Cost](https://jlcpcb.com/help/article/pcb-assembly-price) (Gebühren Economic/Standard);
[techoverflow: JLCPCB PCBA assembly price overview](https://techoverflow.net/2024/04/09/jlcpcb-pcba-assembly-price-overview/);
[NextPCB: JLCPCB vs PCBWay vs NextPCB 2026](https://www.nextpcb.com/blog/jlcpcb-vs-pcbway-vs-nextpcb-comparison-2026).
Flächen aus `pcb/pump_carrier_pcb/pump_carrier_pcb.kicad_pcb` (14.10.2026), Freiräume aus dem CAD
(`Spritzenpumpe_Neuaufbau.FCStd` mit `D05_Korrektur_2`).
