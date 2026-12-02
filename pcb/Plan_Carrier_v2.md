# Carrier-PCB v2 – Plan Stromversorgung und Ausfallsicherheit

Stand 13.10.2026. Status: **Schaltplan v2 fertig und geprüft** (Anleitungen 1–9 in `alt/`, Prüfbericht
`berichte/Pruefung_Schaltplan_v2_2026-10-13.md`, alle Befunde umgesetzt, LCSC-Felder vollständig, ERC ohne Fehler,
Stand 13.10.2026). **Nächster Schritt: Layout.** Anleitung 11 (ein Summer, 3 × 2200 µF) am 13.10.2026 umgesetzt und geprüft.
Anleitung 12 (Korrekturen aus dem Review 14.10.) am 15.10.2026 gezeichnet und geprüft (214 Bauteile, ERC ohne Fehler). Offen: F8 in der Leiterplatte.
Kurzfassung der Entscheidungen: `DESIGN_DECISIONS.md`.
**Inbetriebnahme der ersten bestückten Platine seit 27.10.2026:** Netzteil- und Akkubetrieb laufen, Steckreihenfolge
des Akkus korrigiert (3.2).

Leitgedanke: **Jeder Fehler wird von mindestens zwei unabhängigen Stellen erkannt, mindestens eine
davon arbeitet ohne Firmware.** Das Gerät ist ein Portfolioprojekt und kein Medizinprodukt; die
Maßnahmen orientieren sich trotzdem an dem, was echte Infusionspumpen tun.

---

## 0. Entscheidungen auf einen Blick

| Thema | Entscheidung | Status |
|---|---|---|
| Akku | Gens ace 3S1P 1100 mAh 25C LiPo, Deans-T-Stecker, Balancer JST-XH 4P | gekauft |
| BMS | auf dem Carrier: **TI BQ7791501** (3–5S-Schutz mit Balancing, ohne MCU; OV 4,25 V, UV 2,8 V) | festgelegt, 3 × bei JLC vorbestellt (13.10.2026) |
| Laden + Power-Path | **TI BQ24133** (3S, 2,5 A, Schaltregler, Power-Path-Umschaltung integriert) | festgelegt (vorerst) |
| Netzteil | 15 V / 2,4 A, **Mean Well GSM36E15-P1J** (Medizin-Netzteil, 2×MOPP) | festgelegt |
| Ein/Aus | **ADI LTC2955ITS8-2** (Taster-Controller, 1,5–36 V, 1,2 µA, KILL/INT, TSOT-23-8) | festgelegt, JLC-Bestand knapp, 3 × bei JLC vorbestellt (13.10.2026) |
| Motortreiber | **BTT TMC2209** (zwei 1×8-Leisten). UART wie v1: GP8 über 1 kΩ und GP9 direkt an Pin 4 (PDN_UART), Pin 5 offen | festgelegt, Schaltplan v1 passt |
| Akkumessung | **TI INA226** (Strom und Spannung, Ladungszählung in Firmware) + ADC-Teiler als Gegenprobe | festgelegt |
| Überwachung | externer Watchdog **ST STWD100NYWY3F** (1,6 s, Enable-Pin) an RUN, Pull-up an TMC-EN | festgelegt |
| Stromausfall-Alarm | 3 Speicher-Elkos 2200 µF speisen den Piezo bei unkontrolliertem Ausfall (≈ 3–4 s). Derselbe Piezo piept auch für normale Meldungen (GP28), der Stecker BZ1 entfällt | festgelegt 13.10.2026 (3.10, Anleitung 8, Anleitung 11) |
| Fortschritt sichern | FRAM **Infineon FM24CL64B** am I²C | festgelegt |
| Pins | I²C-Bus + Port-Erweiterung **TI TCA9555** für Tastenmatrix und Statussignale | festgelegt |
| Bestückung | SMD-Teile bestücken lassen; Stiftleisten, Buchsenleisten, Elkos und andere große THT-Teile von Hand. **5 Leiterplatten, 3 davon bestückt** | festgelegt 13.10.2026 |
| Fertiger | **JLCPCB** (Aisler bei ≈ 42 Bauteilsorten zu teuer, Abschnitt 6). Alle SMD-Teile aus der JLC-Bibliothek, so viele Basic Parts wie möglich | festgelegt 12.10.2026, Stückliste Abschnitt 8 |
| Leiterplatte | **4 Lagen**, JLC04161H-7628, 1,6 mm (F.Cu Signale, In1 GND durchgehend, In2 Versorgung, B.Cu Signale); Economic PCBA ist auch bei 4 Lagen möglich | festgelegt 13.10.2026 (`anleitungen/Anleitung_10_Layout_Start.md`) |
| Einbau Akku | im Akkuhalter D18 oben hinten über Motor und Mitnehmer (X 14–119, Y 46–66, Z 56–73); Leitungen links heraus, rechts neben dem Motor vor dem Mitnehmer hinunter zur Platine (X 54–60, Y 30–43,5) | im CAD umgesetzt 13.10.2026 (`D18_Akkuhalter`) |
| Platinenumriss | bis 111 × 53,5 mm auf den 4 Domen von D01 (M3 bei (61,5 | 9,5), (61,5 | 32,5), (144,5 | 7,5), (144,5 | 22,5); rechte Dome am 13.10.2026 versetzt, `D01_Korrektur_2`). Höhenzonen: vorn 19 mm, Mitte 40 mm, Streifen unter dem Mitnehmer 5,4 mm (nur SMD). XT30, Balancer, NTC und Netzteileingang links hinten | festgelegt 13.10.2026, DXF `Platine_v2_Umriss.dxf` / `Platine_v2_Zonen.dxf`, Details `../docs/Vorschlag_Akku_Platine_Bedienfeld.md` Abschnitt 4 |
| Pico | gesteckt; flache Buchsenleisten (5 mm) empfohlen. USB-Fassung und BOOTSEL-Taste im Gehäuse werden nach dem Layout angepasst | festgelegt 13.10.2026, Gehäuse offen |
| Ein/Aus-Taster | Taster 12 × 12 im Bedienfeld oben rechts über Start/Stopp (versenkt), zwei Adern an PB des LTC2955 über J_PWR1 | im CAD umgesetzt 13.10.2026 (`D14_D16_Bedienfeld_5`) |
| Wippschalter | entfällt, Rückblende ohne Ausschnitt; Typenschild 15 V ⎓ 2,4 A | im CAD umgesetzt 13.10.2026 (`D15_Rueckwand` Stand 4) |
| Kabelschutz | Schlitze für eine Trennwand aus Folie bei Y ≈ 43, Kabelbinder-Löcher neben den Steckern, Stecker mit Abgang nach vorn, Gasse Y 38,5–43,5 flach | Ideen, Vorschlag Abschnitt 8 |

---

## 1. Befunde am Entwurf v1 (Schaltplanprüfung 12.10.2026)

### 1.1 Akku und Stromversorgung (Anlass für v2)

1. **Q1 (AO3401A) V_GS-Grenze überschritten:** Gate an GND, Source am Akku → bis −12,6 V, zulässig ±12 V.
2. **Q1 im Linearbetrieb bei Netzausfall mit eingestecktem Lader:** Ladeelkos halten +12V_RAW, Entladung
   nur über ≈ 34 kΩ → Q1 halb leitend, ≈ 1,5 W im SOT-23. Die Annahme „< 5 µs“ gilt nur beim Ziehen des Steckers.
3. **Akku wird nie voll:** Laden über D4 (SS34) → ≈ 12,15–12,2 V statt 12,6 V. Lader versorgt gleichzeitig
   das System und erkennt nie „voll“.
4. **SW1 (CAS-120A) zu schwach:** 100 mA, beim Schalten 6 V/100 mA; im Akkubetrieb fließt der volle Strom.
5. **SW1 schaltet nicht aus:** Mit Lader läuft das System über D2 weiter. Keine Selbstabschaltung → Tiefentladung.
6. **Keine Akkumessung, kein ADC frei:** GP27 misst nur den Lader. Firmware (`PowerMonitor`) kennt keinen Akku.
7. **Keine Sicherung, kein Temperaturfühler** am Akku.
8. **BMS auf 2×3-Buchsenleiste (J17):** gesamter Akkustrom über 2,54-mm-Kontakte; widerspricht der Doku.

### 1.2 Weitere Punkte im Schaltplan (in v2 mit erledigen)

| Prio | Punkt |
|---|---|
| hoch | Keine Bestellnummern (LCSC/Hersteller) an den Bauteilen; D1/D2 nur „D_Schottky“ |
| mittel | C1 (Stepdown) 10 µF/50 V in 0805: bei 12 V nur ≈ 2–4 µF → 2× 10 µF in 1206/1210 X7R |
| mittel | Endschalter, START_STOP, Flansch ohne externe Pull-ups/RC-Filter (lange Leitungen neben Motor) |
| mittel | AGND (Pico Pin 33) offen → auf GND |
| niedrig | Servos: ein gemeinsamer Stecker J11, nur ein Elko (Doku: zwei) |
| niedrig | HX711 an 3,3 V (kleinere Brückenspeisung) |
| niedrig | Netznamen am Motorstecker irreführend (J3.3 = Ausgang 2B heißt /A2), elektrisch richtig. **Erledigt 13.10.2026:** Das BTT TMC2209 v1.3 beschriftet A2/A1/B1/B2 wie die Netze |
| niedrig | `untitled.kicad_sch` wird nicht eingebunden → löschen |

---

## 2. Zielarchitektur

```
15 V Netzteil ─ Polyfuse ─ TVS ─ Verpolschutz ─► BQ24133 ─────────── Laden ──┐
  (GSM36E15)                                     │ Power-Path (ACFET/BATFET)  │
                                                 ▼                            ▼
                                               +SYS ◄── Shunt INA226 ── Sicherung 5 A ── BAT+ ┐
                                                 │                                             │
                                                 │                       LiPo 3S 1100 mAh      │
                                                 │                       (Balancer J14)        │
                                                 │                                             │
                                                 │            GND = P- ◄── CHG/DSG-FETs ◄── BAT-
                                                 │                         BQ77915 (BMS, 2× NTC am Akku)
                                                 ▼
                                   LTC2955-2 + P-FET (Taster, KILL, INT)
                                                 │
                                              +SYS_SW ─► TMC2209 (VMOT)
                                                 └────► TPS54302 ─► +5 V ─► Pico (VSYS), Servos, Summer
```

Entfällt aus v1: D2, D4, Q1, R3, SW1, J17. Balancer-Stecker bleibt, Akku- und Netzteilstecker werden ersetzt (siehe 3.1, 3.4).
Referenzen ab hier nach der Neuannotation vom 13.10.2026 (Tabelle in Abschnitt 7); Abschnitt 1 nennt die v1-Namen.

---

## 3. Bauteile und Festlegungen

### 3.1 Akku: Gens ace 3S1P 1100 mAh 25C

- 11,1 V nominal, 12,6 V voll, 3S LiPo (Standard 4,2 V/Zelle, **kein** LiHV).
- Energie ≈ 12,2 Wh. Laufzeit **Annahme** bei ≈ 3 W Durchschnitt (Pico, Display, Haltestrom Motor): ≈ 4 h.
  Mit dem INA226 später messen; Haltestrom des Motors ist der größte Hebel.
- **Anschluss:**
  - Hauptleitung: kurzes Adapterkabel Deans-T (Buchse) → XT30 (Stecker), Akku bleibt unverändert.
    Auf dem Board XT30PW (wie v1).
  - Balancer JST-XH 4P direkt in J15 (v1: J14; Pin 1 = B−, 2 = B1, 3 = B2, 4 = B+).
    **Gemessen 12.10.2026** gegen Deans-Minus, Blick auf die Kontakte, Rastnase oben, von links nach rechts:
    schwarz 0 V / schwarz 3,8 V / schwarz 7,6 V / rot 11,4 V. Entspricht dem RC-Standard (Kammer 1 = B−),
    Belegung wie in v1. Zellen bei Lieferung je 3,8 V, gleichmäßig.
- **25C heißt:** Der Akku kann Ströme weit über 100 A liefern. Kurzschlussschutz (BMS + Sicherung mit
  ausreichendem Ausschaltvermögen) ist Pflicht.
- **Ladestrom:** 0,5C ≈ 0,55 A (schonend). Maximal 1C = 1,1 A.
- **Einbau:** Weich gelagert, ohne Druck, mit Platz zum Aufblähen (≈ 10 %), weg von scharfen Kanten und
  vom Motor. Zwei NTC 10 kΩ (B = 3435 K, „103AT“) mit Kapton auf den Akku kleben (siehe 3.2, 3.3).

### 3.2 BMS auf dem Board: TI BQ77915

- 3–5S-Schutz ohne Mikrocontroller: Überspannung (3,0–4,575 V), Unterspannung (1,2–3,0 V), Überstrom,
  Kurzschluss (−40 … −340 mV am Shunt), Übertemperatur (Laden 45/50 °C, Entladen 65/70 °C),
  passives Balancing bis 50 mA (intern), Ruhestrom ≈ 8 µA.
- Schaltet Lade- und Entlade-FET (N-Kanal) auf der Minusseite → Systemmasse ist P−.
- **Variante BQ7791501** (Schwellen sind je Bestellnummer fest, Datenblatt Tabelle 6-1/6-2):
  OV 4,25 V (1 s), UV 2,8 V (1 s), OCD1 35 mV/180 ms, OCD2 60 mV/180 ms, SCD 120 mV/0,96 ms, OCC 20 mV,
  Übertemperatur Entladen 70 °C, Laden 50 °C, Untertemperatur −20 °C/0 °C, Balancing ab 3,8 V.
  - Die naheliegende 4,20-V-Variante (BQ7791500) scheidet aus: Der Lader regelt selbst auf 4,20 V/Zelle (±0,5 %),
    das BMS würde bei jeder Vollladung abschalten.
  - UV 2,8 V ist die harte Grenze. Die Firmware schaltet vorher geordnet ab (≈ 3,3 V/Zelle).
- **Shunt 5 mΩ** → OCD1 7 A, OCD2 12 A, Kurzschluss 24 A (< 1 ms), Ladeüberstrom 4 A.
  Normaler Entladestrom ≤ ≈ 3 A, Ladestrom 0,55 A.
- Eigener NTC auf dem Akku (unabhängig vom NTC des Laders), 103AT mit 10 kΩ an VTB.
- **Beschaltung** (Details `alt/Anleitung_03_Battery_BMS.md`):
  - Zellfilter 330 Ω / 1 µF → Balancing ≈ 6 mA.
  - VDD 1 kΩ / 1 µF, Strommessfilter 100 Ω / 100 nF.
  - R_DSG 4,7 kΩ, R_CHG 1 kΩ, Gate–Source 1 MΩ (DSG) bzw. 2 MΩ + 1 MΩ (CHG, Lasterkennung für die UV-Rückkehr).
  - R_LD 470 kΩ, PRES 10 kΩ an VDD, OCDP 100 kΩ.
  - CCFG/CTRC/CTRD/CBI an VSS.
- **Masse:** VSS = BAT_NEG (Zellminus) ist **nicht** GND (PACK−). Alles des BQ77915 an BAT_NEG.
- **Balancer J15 nur über die Zellfilter** an den Chip, **nicht** direkt mit dem Akkustecker J14 verbunden (in v1 falsch: Laststrom
  hätte über die dünnen Balancer-Litzen fließen können).
- **Steckreihenfolge: XT30 (J14) zuerst, dann sofort (≤ 1 s) den Balancer (J15)** (Befund Inbetriebnahme 27.10.2026):
  - Steckt nur der Balancer, versorgt sich der BQ77915 über die Schutzdioden der VC-Pins (gemessen 7 V an BAT_POS gegen
    BAT_NEG). Er läuft ohne festen VSS-Bezug an und merkt sich Unterspannung. Beim Stecken des XT30 startet er nicht neu.
  - Ohne Balancer meldet er nach 1 s Unterspannung (offene Zelleingänge), deshalb den Balancer sofort nachstecken.
  - Zurücksetzen: beide Stecker ziehen und ≥ 30 s warten. Abziehen in beliebiger Reihenfolge, aber immer beide.
    Nicht lange nur mit Balancer liegen lassen (Dauerstrom durch die Schutzdioden).
- **Rückkehr nach Unterspannung oder Überstrom nur ohne Last** (Datenblatt Tabelle 6-1 und 9-5: UV mit „Load Removal“,
  OCD1/OCD2/SCD „Load removal only“). Die Platine ist auch ausgeschaltet eine Last (≈ 35 µA, PACK− steht dann ≈ 8 V
  über BAT_NEG), das BMS schaltet also nicht von selbst wieder ein.
  - Erkennen: GND gegen BAT_NEG ≈ −8 V, G Q_CHG1 ≈ 10 V, Gate Q_DSG1 (TP8, ohne Beschriftung neben „G Q_CHG1“) 0 V.
    DSG aus und CHG an gibt es nur bei Unterspannung.
  - Zurück: Akku abstecken (siehe oben). Nach Unterspannung auch durch Laden: Fließt Ladestrom durch die Body-Diode des
    DSG-FETs, schaltet der Zustandskomparator DSG ein (Datenblatt 9.3.2.2), PACK− fällt auf BAT_NEG, die Last gilt als
    entfernt. **Am Muster noch nicht bestätigt.**
  - Für eine v3 prüfen: Bezug VC0–VSS beim Stecken nur des Balancers (Review 14.10., Gegenprüfung
    `berichte/review-14-10-26/review_pcb_explanations.md` 2.5 mit Korrektur).
- **Laden gesperrt nach dem Stecken eines vollen Akkus** (Befund am Muster 28.10.2026, Datenblatt 9.3.2.1 und Tabelle 6-1):
  Der BQ7791501 nimmt nach jedem Reset (Akku gesteckt) eine Überspannung an und gibt den CHG-FET erst frei, wenn alle
  Zellen unter 4,25 V − 0,20 V = **4,05 V** liegen. Darüber lädt der Akku nicht, Entladen geht normal.
  - Erkennen: Der BQ24133 sieht keinen Akku, STAT blinkt; BAT_POS pendelt zwischen Akku minus Body-Diode (≈ 0,5 V)
    und 12,3 V (gemessen 11,73–12,29 V bei 12,28 V am Akku, INA226 ≈ 11,8 V und 0 A).
  - Zurück: etwas vom Akku betreiben, bis er in Ruhe unter ≈ 12,15 V liegt.
  - Firmware: Die Platine kann ihr nicht sagen, warum nicht geladen wird (ein STAT-Pin, kein Signal vom BMS). Die
    Anzeige sagt deshalb nur „Akku wird gerade nicht geladen“, E33 steht nach 60 s im Service-Menü (Entscheidung des
    Nutzers 28.10.2026). Abhilfe in v3: siehe unten.
- **Für v3: Fakten statt Hinweise an die Firmware** (Entscheidung des Nutzers 28.10.2026). Am Muster musste die Firmware
  aus Spannungsverläufen erraten, ob der Lader gestört ist oder das BMS das Laden sperrt; das gab verwirrende Meldungen.
  - Mindestens: Gate von Q_CHG1 (Lade-FET, „G Q_CHG1“) über einen Pegelwandler an einen freien Expander-Eingang
    (P05–P07 sind frei). Das Gate liegt bei ≈ 10 V gegen PACK−, bei Unterspannung steht BAT_NEG bis ≈ 8 V unter GND:
    also kein einfacher Teiler, sondern z. B. ein kleiner N-FET (Gate über 100 kΩ, Klemmdiode) oder ein Optokoppler.
    Dann meldet die Firmware „BMS sperrt das Laden“ sicher. Gleich so für Q_DSG1 (Entladen gesperrt, Unterspannung).
  - Besser: ein Lader mit I²C und Statusregistern (z. B. BQ25713, BQ25798: Grund des Nichtladens, Eingang, Temperatur)
    und/oder ein Fuel-Gauge (z. B. BQ34Z100: Ladezustand, Strom, Temperatur; mit Zellspannungen und Schutzstatus ein
    Gauge mit Zellüberwachung wie der BQ40Z50). Dann entfallen auch die Schätzungen des Ladezustands aus der Spannung.
    Vor der Wahl die Datenblätter prüfen und in `datasheets/` ablegen.
  - **Akku gesteckt** als eigenes Signal (Entscheidung des Nutzers 28.10.2026). Am Muster hielt der Lader ohne Akku
    BAT_POS und den INA226 auf ≈ 12,5 V (er sucht den Akku, STAT blinkt); die Firmware erkennt das Fehlen nur
    indirekt (STAT blinkt und INA226 ≥ 12,45 V für 30 s) und kann es von einem Laderfehler bei vollem Akku nicht
    trennen. Möglichkeiten: Mikroschalter in der Akkuwanne D18, vom Akku gedrückt, an einen freien Expander-Eingang
    (einfach und sicher); oder die erste Balancer-Ader über einen hochohmigen Teiler mit Klemmdiode an einen Eingang
    (Bezug BAT_NEG beachten, siehe oben).
  - Grundsatz für die Anzeige bleibt: Der Nutzer sieht nur sichere Zustände, Diagnosen gehören ins Service-Menü.

### 3.3 Laden und Power-Path: TI BQ24133

- Synchroner Schaltregler 1,6 MHz, 2,5 A, 1–3 Zellen (CELL-Pin), 4,2 V/Zelle fest.
- Eingang 4,5–17 V Betrieb, 30 V Spannungsfestigkeit, Überspannungsabschaltung einstellbar.
- **Power-Path integriert** (Datenblatt 9.3.10):
  - Netzteil → System über zwei N-FETs Rücken an Rücken (ACFET Q1, RBFET Q2, Gate über ACDRV/CMSRC,
    Ladungspumpe CMSRC + 6 V, je 3,9 kΩ statt 4,02 kΩ (JLC Basic), 1 MΩ zwischen ACDRV und CMSRC
    (Datenblatt: mindestens 500 kΩ)).
  - Akku → System über einen P-FET (BATFET Q3, Gate über 1 kΩ an BATDRV, wird auf ACN − 6 V gezogen).
  - Netzteil da → System direkt am Netzteil, Akku wird geladen. Netzteil weg → ACFET aus, BATFET an, nahtlos.
    Break-before-make 10 µs, der Akku kann nicht ins Netzteil zurückspeisen.
  - Verpolschutz ist eingebaut: Q2 sperrt bei verpoltem Netzteil. Für AVCC eine kleine Schottky-Diode (Datenblatt 10.2.2.4).
- **Systemspannung:** am Netzteil ≈ 15 V, am Akku 8,4–12,6 V. TMC2209 (bis 28 V), TPS54302 (bis 28 V) und C2 (35 V) passen.
- Eingangsstrombegrenzung (DPM): Ladestrom sinkt automatisch, wenn das System mehr Strom braucht.
- TS-Pin mit NTC: lädt nur zwischen 0 und 45 °C (Datenblatt RT1 5,23 kΩ, RT2 30,1 kΩ; mit den JLC-Basic-Werten
  5,1 kΩ / 30 kΩ verschieben sich die Grenzen um ≈ 1 °C; nachgerechnet im Prüfbericht vom 13.10.2026 mit 103AT,
  B = 3435: Laden ab **1,5 °C**, Start bis **42 °C**, Abbruch bei **45,4 °C**). Lade-Timer.
- **Nur ein Statuspin** (STAT, Open-Drain): low = lädt, high = voll/Schlaf/aus, blinkt mit 0,5 Hz = Fehler
  (Übertemperatur, Überspannung, Timer, kein Akku). Geht an den Port-Expander. „Netzteil da“ kommt von VIN_SENSE.
- **Berechnete Werte** (Formeln Datenblatt Pin-Tabelle, nur JLC-Basic-Widerstände):
  - Ladestrom: I = V_ISET / (20 · R_SR). Mit R_SR = 20 mΩ, Teiler VREF 3,3 V: 100 kΩ / 7,5 kΩ → V_ISET = 0,230 V
    → **0,58 A** (≈ 0,5C). Vorladen und Abschaltschwelle = 1/10 = 58 mA (≈ C/20).
    (Mit 10 mΩ wäre V_ISET ≈ 0,11 V, also unter der Einschaltschwelle von 120 mV.)
  - Eingangsstrom (DPM): I = V_ACSET / (20 · R_AC). Mit R_AC = 20 mΩ, Teiler 100 kΩ / 33 kΩ → V_ACSET = 0,819 V
    → **2,05 A** (Netzteil 2,4 A, Toleranz ±6 %).
  - Eingangsüberspannung: OVPSET > 1,6 V (1,55–1,65 V) = Überspannung, < 0,5 V = Unterspannung.
    **Teiler 47 kΩ / 4,7 kΩ** (festgelegt 13.10.2026 nach Prüfbericht E2, vorher 47 kΩ / 5,1 kΩ; umgesetzt mit Anleitung 9; sicherer Wert, solange das Netzteil noch nicht gemessen ist):
    - Abschaltung bei **17,6 V**, mit Referenz- und 1-%-Widerstandstoleranz 16,7–18,5 V. Wieder ein 0,55 V darunter
      nach 30 ms.
    - Netzteil 15 V ±3 % ≤ 15,45 V → mindestens **1,3 V Abstand**. Mit 5,1 kΩ waren es 0,1 V (Schwelle ab 15,55 V).
    - Obergrenze: Bis 18,5 V hält alles dahinter sicher aus. BQ24133 AVCC/ACP/ACN 30 V, SW 26 V; TPS54302 und
      TMC2209 28 V; AO4407A dann V_GS −12,6 V (zulässig ±25 V); die TVS SMBJ18A bricht erst ab 20 V durch.
    - Die empfohlene Eingangsspannung des BQ24133 (bis 17 V) wird nur mit einem falschen Netzteil zwischen 17 und
      18,5 V überschritten (mit 5,1 kΩ ging die Schwelle auch schon bis 17,2 V). Darüber trennt er sicher.
    - Unterspannung unter 5,5 V (4,9–6,2 V).
  - Lade-Timer: 5,6 min/nF. 47 nF (gleiche Sorte wie der Bootstrap-Kondensator) → ≈ 4,4 h (Volladung bei 0,55 A ≈ 2,5 h).
  - CELL an VREF (3S).
  - Induktivität: derselbe 10-µH-Typ wie beim TPS54302 (eine Bauteilsorte weniger).
    Resonanzfrequenz mit 10 µF (bei 12,6 V effektiv ≈ 5–10 µF) ≈ 16–23 kHz, gefordert 15–25 kHz.
- Gehäuse VQFN-24 (5,5 × 3,5 mm): nur mit Reflow bzw. Bestückungsservice.

### 3.4 Netzteil (festgelegt)

- **Mean Well GSM36E15-P1J:** 15 V, 2,4 A, 36 W, Medizin-Zulassung EN 60601-1 mit 2×MOPP, Euro-Stecker,
  Hohlstecker 5,5/2,1 mm („P1J“ laut Mean-Well-Steckerschlüssel, Polarität vor Bestellung im Datenblatt prüfen).
  Für das Portfolio ein Pluspunkt: Ein echtes Medizin-Netzteil passt zur Geschichte.
- Günstigere Alternative: Industrieversion der Mean-Well-GST-Reihe mit 15 V.
- **Warum 15 V:** 3S braucht zum Laden ≥ ≈ 13,5 V am Eingang; der BQ24133 arbeitet bis 17 V. 12 V reichen nicht,
  19/20 V sind zu hoch.
- **Leistungsbudget (Schätzung):** Motor bis 12 W, Servos blockiert bis 8 W, Rest ≈ 2 W, Laden ≈ 7 W
  → Spitzen ≈ 30 W, DPM regelt den Ladestrom bei Bedarf herunter. 36 W reichen.
- Board-Seite: Einbau-Hohlbuchse an der Rückwand (D15), Leitung zu J3. J3 als JST-XH oder Schraubklemme.

### 3.5 Eingangsschutz

- Polyfuse 3 A / **30 V** (2920) + TVS SMBJ18A als Crowbar: Bei falschem Netzteil (z. B. 24 V) leitet die TVS,
  die Polyfuse löst aus. Achtung: Die meisten 3-A-Polyfuses sind nur für 6–8 V ausgelegt und dürfen am 15-V-Eingang
  nicht verwendet werden.
- Verpolschutz: Der RBFET des Power-Path sperrt (3.3), AVCC über eine Schottky-Diode. Bei Verpolung leitet die TVS
  in Durchlassrichtung, die Polyfuse löst aus. Kein zusätzlicher FET nötig.
- Dämpfung beim Einstecken: Elko mit hohem ESR am Eingang (Datenblatt 10.2.2.4 nennt das als Lösung), gleicher Typ
  wie C2 (100 µF/35 V, von Hand bestückt), dazu 10 Ω + 1 µF vor AVCC.

### 3.6 Sicherung im Akkupfad

- **Kfz-Mini-Flachsicherung (ATM) 5 A**, direkt hinter BAT+ **eingelötet** (Footprint `Fuse_Blade_Mini_directSolder`,
  seit 13.10.2026, Anleitung 8: Der Halter Keystone 3568 ist bei LCSC nicht lieferbar). Tauschen nur durch Auslöten;
  vertretbar, weil vorher das BMS abschaltet.
  Kfz-Sicherungen sind für 32 V DC mit hohem Ausschaltvermögen gebaut (Wert der gewählten Serie im Datenblatt prüfen),
  tauschbar und billig. Eine kleine SMD-Sicherung mit 50 A Ausschaltvermögen reicht bei einem 25C-LiPo nicht sicher aus.
- Polyfuse 1,5 A / 8 V im 5-V-Zweig der Servos: Ein blockiertes oder kurzgeschlossenes Servo legt nicht das ganze
  Gerät lahm. Das Display hängt am 3,3-V-Regler des Pico, der den Strom selbst begrenzt; dort keine eigene Polyfuse.

### 3.7 Ein/Aus: ADI LTC2955-2

- 1,5–36 V, 1,2 µA, Tastereingang ±36 V und ESD-fest, Variante „-2“ mit low-aktivem Enable für den P-FET-Schalter.
- **Ein:** Taster → LTC2955 schaltet den P-FET → +SYS_SW. Die Hardware hält, nicht der Pico.
- **Aus (normal):** Taster → INT an den Pico → Firmware fragt nach („Infusion läuft – wirklich ausschalten?“),
  sichert den Fortschritt, entschärft den Stromausfall-Alarm und zieht KILL.
- **Aus (hart):** Taster länger als die Zeit am TMR-Kondensator gedrückt halten (≈ 5,3 s) → aus, auch bei hängender Firmware.
- **Reset-fest:** KILL mit Pull-up nach 3,3 V → ein Reset oder Absturz des Pico schaltet das Gerät **nicht** aus.
- **Unterspannung:** Firmware schaltet geordnet bei ≈ 3,3 V/Zelle ab, das BMS hart bei 2,8 V/Zelle.
  Ein eigener Spannungswächter entfällt.
  - EN-Teiler am 5-V-Wandler (Anleitung 12 F, 15.10.2026): R_EN1 330 kΩ von VSYS_SW, R_EN2 68 kΩ nach GND → TPS54302
    startet bei ≈ 7,0 V und stoppt bei ≈ 6,0 V. Er zieht so beim langsamen Sperren von Q_SW1 (≈ 0,1 s) keinen
    steigenden Strom aus der sinkenden Schiene. Das ist kein Tiefentladeschutz, den machen BMS und Firmware.
- **Automatisches Einschalten beim Einstecken des Netzteils (Entscheidung 13.10.2026: bestückt):**
  - **Wozu:** Das Display zeigt beim Einstecken kurz den Ladestand (Firmware: 10 s, dann wieder aus; `AUTO_ON_FITTED`
    in `Config.h` muss zum Jumper passen, die Firmware kann ihn nicht lesen). Am ersten Muster gesteckt (28.10.2026).
  - **ON-Pin:** reagiert nur auf die steigende Flanke. Die fallende ignoriert die TSOT-Version immer.
  - **Netzteil ziehen** schaltet also nie aus, auch nicht während einer Infusion.
  - **Ausschalten bei gestecktem Netzteil** bleibt aus. Zum Wiedereinschalten braucht es eine neue steigende Flanke oder den Taster.
    Firmware seit 28.10.2026: erst 10 s Ladeanzeige, dann KILL (kein Neustart mehr); der BQ24133 lädt ohne System weiter.
  - Ablauf in der Firmware: Abschnitt 4.
- P-FET AO4407A (V_GS ±25 V). Gate über 100 kΩ an Source, ENB über 47 kΩ ans Gate → V_GS ≈ −0,68 · V
  (−5,7 V bei 8,4 V bis −11,1 V bei 16,3 V).
- **Sanftanlauf:**
  - C_GD 47 nF (Gate–Drain) begrenzt den Einschaltstrom in die ≈ 250 µF dahinter auf ≈ 1 A.
    Ohne ihn wären es > 20 A, das hätte den BMS-Kurzschlussschutz ausgelöst.
  - C_GS 1 µF (Gate–Source) verhindert ungewolltes Einschalten beim Anstecken des Akkus (V_GS ≈ −0,6 V).
  - Einschalten ≈ 15 ms, Ausschalten ≈ 0,1 s (τ = (100 k ∥ 947 k) · 1 µF ≈ 95 ms, Prüfbericht 13.10. Abschnitt 6).
  - Nicht verkleinern (Review 14.10. geprüft): Mit 4,7–22 nF an C_GD stiege der Einschaltstrom auf 4–18 A, und V_GS
    beim Anstecken des Akkus käme an die Schwelle des AO4407A (min −1,7 V). Begründung:
    `berichte/review-14-10-26/review_pcb_explanations.md` Abschnitt 2.2.
- TMR 1 µF → hartes Aus nach ≈ 5,3 s. VIN über 1 kΩ / 100 nF. KILL und ~INT mit 10 kΩ an +3,3 V.
  - **Nachtrag Inbetriebnahme 28./29.11.2026 (verifiziert am v2-Muster):** `R_KILL1` (10 kΩ an `+3,3 V`) allein erzeugt bei einem 1,8-V-Hänger des Pico-3,3-V-Reglers (`RT6154`) eine Selbsthaltefalle (`PWR_KILL > 0,80 V` hält `Q_SW1` dauerhaft an). Am v2-Muster behoben durch **2-Schicht-Mod direkt am Pico** (`1 µF` Keramik Pin 37 `3V3_EN`–Pin 38 `GND`, `4,7 kΩ` Pin 39 `VSYS`–Pin 38 `GND`, `5,6 kΩ`/`4,7 kΩ` Pull-down Pin 16 `PWR_KILL`–Pin 18 `GND`, optional `1N4148` Pin 37 → Pin 39); Details & Nachfolger-Maßnahmen (`APX803S-26` Supervisor an `PWR_KILL`, `PB`-Entstörung) in `pcb/todo.md`.
- ON-Teiler 100 kΩ / 18 kΩ über JP_AUTOON1 von **`VIN_F`** (hinter F1 und der TVS-Diode, Anleitung 12 A,
  15.10.2026; vorher `VIN_ADP` direkt an J3): 15 V → 2,3 V an ON (Schwelle 0,8 V, schaltet ab ≈ 5,2 V am Eingang).
  Dabei fließen 0,13 mA aus dem Netzteil, nicht aus dem Akku. Bei verpoltem Netzteil klemmt die TVS-Diode, am ON-Pin
  bleiben einige −0,1 V statt ≈ −2,3 V (zulässig −0,3 V). `VIN_F` ist dafür ein globales Label.
- Pinbelegung TSOT-8 (Datenblatt S. 2): 1 ON, 2 KILL, 3 TMR, 4 GND, 5 PB, 6 VIN, 7 ~EN, 8 ~INT.
- Geschaltete Schiene heißt `VSYS_SW` (vorher `+12V_SYS`). Details: `alt/Anleitung_04_Power_Switch.md`.
- **Gehäuse TSOT-23-8, LTC2955ITS8-2 (JLC C683797, 36 Stück auf Lager am 12.10.).** Die DFN-Version hat bei JLC
  nur 2 Stück. Der Bestand reicht für Prototypen, kann aber vor der Bestellung weg sein.
  - Ausweichteil mit großem Bestand: **LTC2954CTS8-1** (C683782, > 2000 Stück, 2,7–26,4 V, 6 µA). Der hat einen
    high-aktiven Enable, braucht also einen 2N7002 als Inverter vor dem P-FET (Basic Part, keine Mehrkosten).
    Er hat keinen ON-Eingang, das automatische Einschalten entfiele (vor einem Wechsel im Datenblatt prüfen).
- Laden funktioniert auch im ausgeschalteten Zustand (Schalter sitzt hinter dem Power-Path).
- Mechanischer Trennschalter entfällt. Lagerung/Versand: XT30 **und** Balancer ziehen (3.2, Steckreihenfolge).

### 3.8 Akkumessung

- **INA226** am eigenen Shunt **20 mΩ** im Akkupfad (High-Side, zwischen Sicherung und dem Knoten, an dem
  Ladeausgang SRN und BATFET zusammenkommen): Strom in beide Richtungen (Laden und Entladen) und Spannung.
  Messbereich ±4,1 A, Auflösung 0,125 mA. Firmware zählt die Ladung → Ladezustand in %, Restlaufzeit.
  - Nicht am BMS-Shunt: Der liegt auf der Minusseite; bei offenen BMS-FETs kann er unter die Masse des INA226 fallen
    (zulässig nur −0,3 V).
- **Zweiter Kanal:** Spannungsteiler **BAT_POS** → GP26 (ADC0), 1 MΩ / 220 kΩ (12,6 V → 2,27 V) mit 100 nF.
  Dauerstrom ≈ 10 µA. Beide Messungen werden gegeneinander geprüft.
  - R_VB1 sitzt an BAT_POS, also auf der Akkuseite von F_BAT1 (umgesetzt 13.10.2026, Prüfbericht E4, vorher BAT_F).
  - Der INA226 misst VBUS hinter Sicherung und Shunt (VBAT_CHG). Weichen VBAT_SENSE und VBUS deutlich stärker
    voneinander ab als der Spannungsabfall an Sicherung und Shunt, ist F_BAT1 durchgebrannt.
- **Ruhestrom im ausgeschalteten Zustand** (Schätzung aus Datenblättern): BQ24133 < 15 µA, BQ77915 ≈ 8 µA,
  LTC2955 1,2 µA, Teiler 10 µA → ≈ 35 µA. Der Akku wäre erst nach mehreren Jahren leer, die Selbstentladung ist größer.

### 3.9 Überwachung

- **Externer Watchdog ST STWD100NYWY3F** (SOT-23-5, JLC C46043, > 20 000 Stück): Zeitlimit 1,6 s (1,12–2,24 s),
  Open-Drain-Ausgang WDO direkt an RUN des Pico (RUN hat auf dem Pico schon einen Pull-up), Puls von GP20 (WDT_KICK),
  jede Flanke zählt. Datenblatt in `pcb/datasheets/STWD100.pdf`.
  - **RUN entstört** (Anleitung 12 B, 15.10.2026): Netz `WDT_RST` mit R_RUN1 10 kΩ nach 3,3 V und C_RUN1 100 nF nach
    GND, τ = 1 ms (Reset-Puls des STWD100 140–280 ms). Im Layout C_RUN1 direkt an A1 Pin 30.
  - **Abschaltbar über den EN-Pin** (low-aktiv, intern 32–100 kΩ Pull-down = ohne Beschaltung immer an).
    Externer Pull-up **4,7 kΩ** nach 3,3 V → nach dem Einschalten aus. Der Port-Expander (P12) zieht WDT_EN auf low = an.
    - **Warum nicht 10 kΩ:** Mit dem internen Pull-down von nur 32 kΩ ergäbe 10 kΩ 2,51 V, bei einer Schwelle von 2,31 V (0,7 · VCC).
      Mit 4,7 kΩ sind es 2,88 V.
    Die Firmware schaltet ihn nach dem Start ein und vor einem Firmware-Update aus.
  - Erstwahl war TI TPS3431; bei JLC ist er nicht vorrätig.
  - Warum nicht TPS3823: Der schaltet sich nur ab, wenn sein Eingang offen ist. Die RP2350-Pins haben nach einem
    Reset aber einen Pull-down; ob er das als „offen“ erkennt, ist nicht sicher. Im BOOTSEL-Modus würde er den
    Pico dann alle 1,6 s zurücksetzen, und kein Update ginge mehr.
  - Nach einem Watchdog-Reset bleibt WDT_EN im Expander gesetzt (der Expander wird nicht zurückgesetzt).
    Normaler Start muss den Watchdog also rechtzeitig bedienen. Wird das Gerät aus- und eingeschaltet, ist er wieder aus.
- **TMC-EN mit Pull-up 10 kΩ nach 3,3 V:** Ohne aktives Signal (Reset, Absturz, Pico tot) ist der Motor aus.
  - Gemessen am BTT-Modul (13.10.2026): EN–GND 0,76 MΩ, also kein nennenswerter Pull-down.
  - Schlechtester Fall, Pico im Reset (interner Pull-down ≈ 50 kΩ): 2,72 V an EN, Schwelle 2,31 V (0,7 · VIO).

### 3.10 Stromausfall-Alarm

- **Speicher: 3 × Elko 2200 µF / 10 V** (Anleitung 11, 13.10.2026; vorher 2 × 6800 µF Ø 12,5 × 25, davor
  Superkondensator 1 F), über Widerstand und Diode aus +5 V geladen.
- Fällt +5 V während einer Infusion weg, speisen sie den Piezo **≈ 3–4 s** lang (Rechnung unten).
  Festgelegt 13.10.2026: Ein deutliches Piepen reicht, die Dauer ist nicht wichtig.
- Bei geordnetem Ausschalten bleibt er still. Das „Entschärfen“ muss den Ausfall des Pico überstehen.
- Ein hartes Aus während einer Infusion löst den Alarm bewusst aus.
- **Festgelegt 13.10.2026** (Blatt `Power_Fail_Alarm`, `alt/Anleitung_06_Stromausfall_Alarm.md`):
  - **Speicher-Elkos C_SC1–C_SC3** (Anleitung 11): Rubycon 10PX2200MEFC10X16, 2200 µF / 10 V, Ø 10 mm, 16 mm hoch
    (mit Wulst höchstens 17,5 mm), Raster 5 mm, LCSC C136023 (von Hand, Bestand 3683 am 13.10.2026). Footprint
    `Capacitor_THT:CP_Radial_D10.0mm_P5.00mm`. Datenblatt `datasheets/Rubycon_PX_10PX2200MEFC10X16.pdf`:
    Reststrom ≤ 0,01 CV = 220 µA je Elko bei 10 V nach 2 min (bei 4,6 V und im Dauerbetrieb weit darunter).
    - Passen in Zone A (19 mm) und in Zone C unter dem Mitnehmer (17,4 mm seit `D05_Korrektur_2`).
    - 10 V statt 6,3 V: gleiche Größe, mehr Abstand zur Ladespannung.
  - **Laden:** über 100 Ω (1206, C17901) und 1N4148W aus +5 V auf ≈ 4,6 V.
    - Anfangs 43 mA, τ = 100 Ω · 6,6 mF ≈ 0,7 s: nach ≈ 2 s geladen.
    - Die Si-Diode statt Schottky gibt dem Wächter 0,5 V mehr Abstand: Alarm erst bei +5 V < ≈ 4,1 V.
  - **Summer:** aktiver Piezo GPD14075YB-3V (LCSC C530420, Ø 14 mm, Raster 7,6 mm, 3–25 V, ≈ 2 mA und
    ≈ 81 dB/10 cm bei 4 V). Footprint `Buzzer_Beeper:Indicator_PUI_AI-1440-TWT-24V-2-R`.
  - **Ein Summer für Alarm und Meldungen** (Anleitung 11, 13.10.2026; vorher eigener Stecker BZ1 für einen
    Hauptsummer):
    - Doppel-Schottkydiode **D_BZ1 BAT54C** (C37704, Preferred), gemeinsame Kathode an BZ_ALM1 +.
    - Anode 1 über Netz `BZ_5V` von **Q_BZ1** (AO3401A, Source an +5 V, Gate über **R_BZG1** 10 kΩ an +5 V).
      Q1 (AO3400A, GP28) zieht das Gate nach Masse. GP28 high = Ton, wie bisher.
    - **R_BZ1 0 Ω** zwischen `BZ_5V` und Anode 1 (Anleitung 12 G2, 15.10.2026): Platz für einen Vorwiderstand, falls
      die normalen Töne leiser sein sollen als der Alarm. Wert erst nach der Messung des Summerstroms am Muster.
    - Anode 2 vom Alarmweg (Q_PF → JP_ALM1).
    - Ohne Diode 1 würden die Speicher-Elkos über die Body-Diode von Q_BZ1 die tote +5-V-Schiene speisen.
      Ohne Diode 2 würde ein normaler Ton über die Body-Diode von Q_PF die ALM_BUS anheben und die Merkschaltung schärfen.
    - BAT54C laut Datenblatt (`datasheets/BAT54C_Nexperia_C37704.pdf`): V_F ≤ 0,32 V bei 1 mA, ≤ 0,40 V bei 10 mA.
      Am Piezo im Normalbetrieb ≈ 4,7 V.
    - D2 (Freilaufdiode) entfällt, der Piezo braucht sie nicht. JP_ALM1 offen schaltet nur noch den Alarm ab.
  - **Rückmeldung:** `ALM_STATE` über einen eigenen N-FET (Q_ST), **low = scharf**. Ein Widerstand direkt an P15 hätte
    über den internen Pull-up die Schiene auf ≈ 2,8 V gehoben und die Merkschaltung selbst geschärft.
    `ALM_STATE` hat zusätzlich R_ALMST1 10 kΩ nach 3,3 V (Anleitung 12 G3).
  - **N-FETs der Merkschaltung** Q_SET, Q_CLR, Q_HOLD, Q_ST: **AO3400A** (C20917, Basic) statt 2N7002 (Anleitung 12 G1,
    15.10.2026). Gleiche Pinfolge, schaltet mit 3,3 V sicherer durch, eine Bauteilsorte weniger (Q1 ist schon AO3400A).
  - Entschärfen: `ALM_CLR` ≥ 10 ms halten, sonst rastet die Selbsthaltung wieder ein.
  - **Merkschaltung (Selbsthaltung) aus den Speicher-Elkos:**
    - Q_SC (AO3401A, C15127, Basic) schaltet die Speicher-Elkos auf die Alarmschiene.
    - Q_HOLD (AO3400A) hält sich über R_HOLD 100k / R_HPD 1M selbst ein.
    - Q_SET schärft (zieht das Gate von Q_SC), Q_CLR entschärft (zieht das Gate von Q_HOLD).
  - `ALM_SET` und `ALM_CLR` mit 10 kΩ nach GND: Expander-Pins sind nach dem Einschalten Eingänge mit 100-kΩ-Pull-up.
    Ohne die Pull-downs würde das Einschalten schärfen.
  - **Erkennung „+5 V weg“:** Q_PF (AO3401A), Source an der Alarmschiene, Gate an +5 V (100 kΩ nach GND).
    Er leitet erst, wenn +5 V ≈ 0,5 V unter die Spannung der Speicher-Elkos fällt, und schaltet dann den Summer.
  - **Redundanz:** Der Alarmweg arbeitet weiter ohne Pico und ohne +5 V, teilt sich aber den Piezo mit den normalen
    Meldungen. Ein defekter Piezo fiele deshalb erst auf, wenn er gebraucht wird. Gegenmittel: Die Firmware piept beim
    Einschalten kurz (Selbsttest, siehe Firmware-Pflicht unten).
  - **Laufzeit:** Der Piezo braucht ≥ 3,0 V, dazu ≤ 0,4 V an der BAT54C: Ende bei ≈ 3,4 V an den Elkos.
    5,3 mF (6,6 mF − 20 % Toleranz) · (4,6 V − 3,4 V) / 2,0–2,5 mA ≈ **2,5–3,2 s**, mit Nennwert ≈ 3,2–4,0 s.
    Ruhestrom der Merkschaltung ≈ 9 µA.
    - Am Muster den Summerstrom bei 4 V messen: LCSC nennt 12 mA (vermutlich bei höherer Spannung), dann wären es ≈ 0,5 s.
- **Firmware-Pflicht:** Expander-Ausgangsregister vor dem Konfigurationsregister schreiben. Das Ausgangsregister steht
  nach dem Einschalten auf 1, `ALM_SET` würde sonst kurz high.
- **Firmware-Pflicht (Anleitung 11):** Beim Einschalten einen kurzen Ton (≈ 100 ms) als Selbsttest des Piezos.

### 3.11 Fortschritt sichern: FRAM

- I²C-FRAM **Infineon FM24CL64B** (8 KB, 2,7–3,65 V, Adresse 0x50, A0–A2 und WP an GND): 10¹⁴ Schreibzyklen,
  Schreiben ohne Wartezeit. KiCad-Symbol `Memory_NVRAM:FM24C64B` (gleiche Pinbelegung), Wert FM24CL64B.
- Inhalt: Infusionsfortschritt (laufend), Zyklenzähler Akku, Fehlerprotokoll, Zähler für Watchdog-Resets.

### 3.12 Pins

I²C0 auf GP16/GP17. Die Tastenmatrix und die nicht zeitkritischen Statussignale wandern auf einen TCA9555.
Sicherheitsrelevante Signale (Endschalter, Start/Stop, Flansch, KILL, Watchdog) bleiben direkt am Pico.

| GPIO | v1 | v2 |
|---|---|---|
| GP0 | SERVO_REAR | unverändert |
| GP1 | LED_GREEN | unverändert |
| GP2–4 | STEP, DIR, EN | unverändert, EN zusätzlich Pull-up |
| GP5 | SERVO_FRONT | unverändert |
| GP6/7 | HX_SCK, HX_DOUT | unverändert |
| GP8/9 | TMC_TX, TMC_RX | unverändert (Hardware-UART, 1 kΩ R5, BTT-Pin 4) |
| GP10/11 | TFT_SCK, TFT_MOSI | unverändert |
| GP12 | KEY_COL2 | **PWR_KILL** (LTC2955) |
| GP13 | START_STOP | unverändert |
| GP14/15 | SYR_FLANGE, LIMIT_RIGHT | unverändert |
| GP16 | KEY_COL0 | **I2C0 SDA** |
| GP17 | KEY_ROW0 | **I2C0 SCL** |
| GP18/19 | TFT_RES, TFT_DC | unverändert |
| GP20 | KEY_ROW1 | **WDT_KICK** |
| GP21/22 | LIMIT_LEFT, TFT_CS | unverändert |
| GP26 | KEY_COL1 | **VBAT_SENSE** (ADC0) |
| GP27 | VIN_SENSE | Teiler **1 MΩ / 220 kΩ** (15 V → 2,70 V, Messbereich bis 18,3 V), misst die Netzteilspannung vor dem Power-Path. Umgesetzt 13.10.2026 nach Prüfbericht E3 (vorher 100k/18k): Rückstrom in den ausgeschalteten Pico ≈ 13 µA statt 0,12 mA. Firmware-Faktor 1220/220 = `VIN_DIVIDER` in `Config.h` (122/22, unverändert) |
| GP28 | LED_RED/Summer | **nur noch Summer (BUZZER)**, direkt aufs Gate von Q1; rote LED an P17, Tiefpass R8/C8 entfällt (Anleitung 9 Teil C). Seit Anleitung 11 schaltet Q1 über Q_BZ1 den Piezo BZ_ALM1 auf der Platine (kein Stecker BZ1 mehr) |
| RUN | offen | Watchdog-Reset über Jumper JP_WDT, Reset-Taster SW_RST1 (Anleitung 9 Teile E, F) |
| AGND | offen | GND |

TCA9555 (Adresse 0x20, festgelegt 13.10.2026, Blatt „Ueberwachung“, `alt/Anleitung_05_Ueberwachung.md`):

| Port | Signal | Richtung | Port | Signal | Richtung |
|---|---|---|---|---|---|
| P00 | KEY_COL0 | aus | P10 | CHG_STAT | ein |
| P01 | KEY_COL1 | aus | P11 | PWR_INT | ein |
| P02 | KEY_COL2 | aus | P12 | WDT_EN (low = Watchdog an) | aus |
| P03 | KEY_ROW0 | ein (Pull-up 10 kΩ) | P13 | ALM_SET | aus |
| P04 | KEY_ROW1 | ein (Pull-up 10 kΩ) | P14 | ALM_CLR | aus |
| P05–P07 | Reserve | – | P15 | ALM_STATE (**low = scharf**, Pull-up 10 kΩ) | ein |
| | | | P16 | INA_ALERT (INA226 ~ALERT, umgesetzt 13.10.2026, Pull-up 10 kΩ) | ein |
| | | | P17 | LED_RED (rote Bedienfeld-LED über R3 22 kΩ, Anleitung 9 Teil C) | aus |

~INT des Expanders bleibt offen (kein Pico-Pin frei); die Firmware fragt alle 10 ms ab.
**Tastenmatrix geschützt** (Anleitung 12 C, 15.10.2026): Spalten J8 Pin 1–3 über R_KC1–R_KC3 1 kΩ an KEY_COL0–2
(Netze `KEY_COLx_J` am Stecker), Zeilen KEY_ROW0/1 mit R_KR1/R_KR2 10 kΩ nach 3,3 V (gedrückt 0,3 V, Schwelle ≈ 1,0 V).
Pull-ups 10 kΩ auch an den Open-Drain-Signalen INA_ALERT (R_ALERT1) und ALM_STATE (R_ALMST1).

**Schalter an J4–J6 (festgelegt 15.10.2026):** Endschalter links/rechts am Öffner (**C–NC**): Auslösen und Kabelbruch
lesen sich gleich als „ausgelöst“ (HIGH). Flanschschalter am Schließer (**C–NO**): schließt nach GND, wenn die Spritze
sitzt; Kabelbruch liest sich als „Spritze fehlt“ (HIGH). Firmware dazu `FLANGE_ACTIVE_HIGH = false` (Abschnitt 4).
Bis 15.10. war auch der Flanschschalter an NC verdrahtet; der Draht wird am Schalter von NC auf NO umgelötet.
Begründung: `berichte/review-14-10-26/review_pcb_explanations.md` Abschnitt 2.6.
I²C-Pull-ups 3,9 kΩ (Basic-Wert, der ohnehin vorkommt). Adressen: TCA9555 0x20, INA226 0x40, FRAM 0x50.
Alarm-Leitungen am Expander sind vertretbar: Die Ausgänge halten ihren Zustand, auch wenn der Pico abstürzt.
Fällt der I²C-Bus aus, gehen die Tasten nicht mehr, aber Start/Stop wirkt weiter direkt → Motor bleibt stoppbar.

---

## 4. Firmware-Maßnahmen (kostenlos)

> **Umgesetzt in Firmware 0.4.0 (22.10.2026, in der Simulation geprüft, Hardware offen):** alle Punkte dieses
> Abschnitts; Beschreibung in `firmware/docs/DESIGN.md` (3.9, 4.1, 5.5, 5.6, 6, 7, 9). Abweichungen: Den Ladeanzeige-Modus
> verlässt jede Bedientaste zum **Startbildschirm** (dann Referenzfahrt), nicht zum Hauptmenü. Den Akku-Selbsttest beim
> Motoranlauf (Innenwiderstand) gibt es nicht als eigenen Test: der Innenwiderstand geht als Schätzwert (0,15 Ω) in die
> Startschätzung ein, Zyklen zählt die Firmware. **`CHG_PG` gibt es nicht** (kein PG-Signal des Laders an Pico oder Expander,
> Schaltplan geprüft 20.10.2026): ob das Netzteil steckt, zeigt nur VIN_SENSE.

- Alarme in Stufen: Voralarm bei ≈ 30 min Restlaufzeit, Alarm bei ≈ 5 min, dann geordneter Stopp mit Sicherung.
- Restlaufzeit aus Ladezustand und aktuellem Verbrauch bei der eingestellten Förderrate.
- Plausibilitätsprüfungen: Lader „lädt“, aber die Spannung fällt; INA226 und ADC widersprechen sich;
  Netzteil da, aber das System läuft aus dem Akku; I²C-Zeitüberschreitung.
- Akku-Selbsttest beim Start: Einbruch beim Motoranlauf → Innenwiderstand → Alterung. Zyklenzähler im FRAM.
- Fehlerprotokoll im FRAM, im Servicemenü einsehbar.
- Flanschschalter am Schließer (C–NO, 3.12): `FLANGE_ACTIVE_HIGH = false` in `Config.h`, erst nach dem Umlöten.
  Prüfen in Service > Tests > Tasten & Schalter: Stecker J6 ziehen → „Spritze“ muss „frei“ zeigen.
- Wiederanlauf nach Watchdog-Reset: Fortschritt aus dem FRAM lesen, Infusion nicht stillschweigend fortsetzen,
  sondern Alarm und Bestätigung.
- `PowerMonitor` umbauen: Netzteil (VIN_SENSE), Akku (INA226, VBAT_SENSE), Ladestatus (CHG_STAT an P10).
  - VIN_SENSE hat jetzt 180 kΩ Quellwiderstand: τ = 180 kΩ · 100 nF ≈ 18 ms, für „Netzteil da“ reicht das.
  - Sicherung prüfen: VBAT_SENSE (vor F_BAT1) gegen INA226-VBUS (dahinter), siehe 3.8.
- **Ladeanzeige-Modus** (LTC2955 schaltet beim Einstecken des Netzteils ein, Abschnitt 3.7):
  - **Start:** Ist beim Start das Netzteil da (VIN_SENSE), erscheint zuerst der Ladebildschirm. Ob der Taster oder das
    Netzteil eingeschaltet hat, kann die Firmware nicht unterscheiden (TSOT-Version ohne PGD-Pin).
  - **Tasten:** Jede Bedientaste führt zum Hauptmenü. Ein kurzer Druck auf Ein/Aus (PWR_INT) schaltet sofort aus,
    ohne Rückfrage, denn es läuft keine Infusion.
  - **Netzteil wird im Ladebildschirm gezogen:** Gerät nach kurzer Entprellung selbst ausschalten (PWR_KILL).
    Der LTC2955 tut das nicht, und sonst liefe das Gerät aus dem Akku weiter.
  - **Netzteil wird im Betrieb gezogen:** weiterlaufen, Hinweis „Akkubetrieb“.

---

## 5. Fehlerarten-Analyse (FMEA, Startfassung)

| Fehler | Auswirkung ohne Maßnahme | Erkennt (HW) | Erkennt (FW) | Reaktion |
|---|---|---|---|---|
| Netzteil fällt aus / Wackelkontakt | Gerät aus | BQ24133 Power-Path | VIN_SENSE | nahtlos Akku, Hinweis „Akkubetrieb“ |
| Akku leer | Gerät aus mitten in der Infusion | BQ77915 UV (2,8 V/Zelle) | INA226 + ADC | Voralarm, Alarm, geordneter Stopp |
| Zelle überladen | Brand | BQ77915 OV je Zelle | – | Ladeweg getrennt |
| Zellen laufen auseinander | Kapazitätsverlust, Überladung einer Zelle | BQ77915 Balancing | – | Ausgleich beim Laden |
| Akku zu warm beim Laden | Brand, Alterung | BQ24133 TS-NTC | – | Laden pausiert |
| Akku zu warm beim Entladen | Brand | BQ77915 NTC | – | Entladeweg getrennt |
| Kurzschluss | Brand, Leiterbahn verdampft | BQ77915 Kurzschlussabschaltung | – | Abschaltung in µs, Sicherung als Rückfallebene |
| Falsches Netzteil (über ≈ 17,6 V, sicher ab 18,5 V) | Lader zerstört | TVS + Polyfuse, OVP BQ24133 | VIN_SENSE über 16,5 V (FW 0.4) | Eingang getrennt, Pumpe läuft aus dem Akku; Hinweis bzw. Alarm „Falsches Netzteil“ (E36) |
| Netzteil verpolt | Zerstörung | Verpolschutz; TVS klemmt, Polyfuse löst aus; ON-Teiler hinter F1 (3.7) | – | kein Strom |
| Kabelbruch End- oder Flanschschalter | Fahrt gegen den Anschlag, Infusion ohne Spritze | Endschalter am Öffner, Flansch am Schließer (3.12): Bruch = „ausgelöst“ bzw. „Spritze fehlt“ | Schalterzustand | Motor stoppt bzw. kein Start, Alarm |
| Firmware hängt | Motor läuft unkontrolliert oder steht ohne Alarm | Watchdog → Reset, EN-Pull-up | Reset-Zähler im FRAM | Motor aus, Neustart, Alarm |
| Pico-Reset während Infusion | Gerät aus, Fortschritt weg | LTC2955 hält (KILL-Pull-up) | FRAM | Gerät bleibt an, Alarm und Bestätigung |
| Totalausfall Versorgung | stiller Ausfall | Stromausfall-Alarm (Speicher-Elkos) | – | Summer ≈ 3–4 s |
| Piezo defekt | kein Ton bei Meldungen und Alarm | – | Selbsttest-Ton beim Einschalten | Nutzer bemerkt fehlenden Ton |
| Versehentliches Ausschalten | Infusion bricht ab | – | INT → Rückfrage | nur nach Bestätigung oder > 5,3 s halten |
| Kabelfehler Servo/Display | Gerät aus | Polyfuse am Ausgang | Servo-/Displayfehler | Rest läuft weiter, Alarm |
| I²C-Bus hängt | Tasten tot, keine Akkuwerte | – | Zeitüberschreitung | Start/Stop wirkt direkt, ADC als Rückfall, Alarm |

---

## 6. Fertigung und Bezug

- **Fertiger: JLCPCB** (Entscheidung 12.10.2026). Aisler wäre bei ≈ 42 Bauteilsorten deutlich teurer: Aisler berechnet
  je Bauteilsorte eine Gebühr (zuletzt veröffentlicht 05/2022: 7,50 €) → ≈ 380 € für das erste bestückte Board.
- **JLC-Regeln, nach denen die Stückliste optimiert ist:**
  - Basic Parts: keine Rüstgebühr. Extended Parts: ≈ 3 \$ je Sorte und Bestellung.
  - Darum: alle Widerstände und Kondensatoren als Basic-Werte (Werte notfalls angepasst und nachgerechnet, Abschnitt 3.3),
    ein N-FET-Typ, ein P-FET-Typ, eine Induktivität für beide Wandler, ein 20-mΩ-Shunt für drei Stellen.
  - Ergebnis: **16 Extended-Sorten**, alles andere Basic (Abschnitt 8).
  - **Entscheidung 13.10.2026:** 7 davon lötest du selbst (Gruppe 1: Polyfuses, Shunts; Gruppe 2: SOIC-8-FETs, FRAM),
    die TVS kommt als Preferred-Teil ohne Gebühr (C19077573). Es bleiben **8 Sorten mit Gebühr = 24 \$**
    (`alt/Anleitung_07_Hauptblatt_aufraeumen.md` Teil A3).
  - Alle SMD-Teile auf die Oberseite → „Economic PCBA“ möglich, auch mit 4 Lagen (geprüft 13.10.2026).
- **Kostenschätzung 3 bestückte Boards von 5 Leiterplatten** (13.10.2026 von 2 auf 3 Boards hochgerechnet;
  Teilepreise je C-Nummer aus der JLC-Teilesuche, Gebühren nach JLC-Preisliste, ohne Gewähr):

  | Posten | ca. |
  |---|---|
  | Leiterplatte 5 Stück, **4 Lagen**, 111 × 53,5 mm (vor der Bestellung im JLC-Rechner prüfen) | 10–25 \$ |
  | Einrichtung + Schablone (Economic PCBA) | ≈ 10 \$ |
  | Extended-Gebühr 8 × 3 \$ (7 Sorten von Hand, TVS als Preferred-Teil) | 24 \$ |
  | SMD-Teile von JLC: ≈ 137 Stück je Board, für 3 Boards (davon ≈ 26 \$ für LTC2955 + BQ7791501, mit der Vorbestellung schon bezahlt) | ≈ 48,50 \$ |
  | Lötstellen und Ausschuss | ≈ 4,50 \$ |
  | Handlöt-Teile bei LCSC: THT und Zubehör für 3 Boards (`Einkaufsliste_Handbestueckung.md` A, B) | 16–20 \$ |
  | Handlöt-SMD bei LCSC: Gruppe 1 + 2 für 3 Boards mit Reserve (Einkaufsliste A2) | ≈ 10–12 \$ |
  | Versand JLC + LCSC kombiniert | 15–25 \$ |
  | **Zwischensumme** | **≈ 135–170 \$** |
  | 19 % Einfuhrumsatzsteuer | ≈ 25–32 \$ |
  | **Gesamt** | **≈ 160–200 \$** |

  - **Teuerster Einzelposten:** LTC2955 mit 6,90 \$ je Board.
  - **Extended-Gebühr:** 24 \$ statt 48 \$, weil 13 SMD-Teile je Board von Hand gelötet werden (Ersparnis inkl. Steuer ≈ 25 \$).
  - **Nicht enthalten:** Netzteil, Akku-Adapterkabel.
- **Knappe Teile vorbestellt (13.10.2026):** LTC2955ITS8-2 (JLC-Bestand am 12.10. 36, am 13.10. abends 18) und
  BQ7791501PWR (318) **je 3 Stück per „Parts Pre-order“** bei JLC, also für die 3 bestückten Boards. Sie liegen im
  eigenen Teilelager bei JLC und werden bei der Bestückungsbestellung von dort genommen.
- **Bestückung (festgelegt):** SMD-Teile bestückt JLC, außer Gruppe 1 + 2 (13 Teile je Board, Abschnitt 6 oben).
  Von Hand außerdem: Stift- und Buchsenleisten (Pico, TMC2209, HX711), Elkos (auch die Speicher-Elkos), Summer BZ_ALM1,
  Akkusicherung, XT30, JST-Stecker, Schraubklemme.
  Im Schaltplan trägt jedes Teil, das JLC bestückt, das Feld `LCSC` (C-Nummer).
  Jedes Teil, das du selbst lötest, trägt die Nummer stattdessen im Feld `LCSC_Hand`.
  Die JLC-Stückliste bekommt nur die Spalte `LCSC`, deshalb bestückt JLC diese Teile nicht;
  `LCSC_Hand` dient als Bestellliste für LCSC (Anleitung 7, A3).
- **Netzteil, Akku, NTC, Sicherungen:** Bezug in Europa (Mouser, DigiKey, Reichelt, RS); stehen nicht in der JLC-Stückliste.

---

## 7. Nächste Schritte

- [x] Teileauswahl für JLC (Abschnitt 8): alle SMD-Teile mit C-Nummer, Bestand und Basic/Extended geprüft (12.10.2026).
- [x] Berechnungen BQ24133 (ISET, ACSET, OVPSET, TTC, TS), Shunt BQ77915, Gate-Teiler, Teiler VIN_SENSE und VBAT_SENSE
      (Abschnitte 3.2–3.8), auf JLC-Basic-Werte umgestellt.
- [x] Datenblätter vollständig in `pcb/datasheets/` (12.10.2026). LTC2955: Pinbelegung TSOT-8, TMR (5,2 s/µF) und
      ON-Pin geklärt (13.10.2026, Abschnitt 3.7).
- [x] Blätter Charge_PowerPath, Battery_BMS, Power_Switch gezeichnet und geprüft (12./13.10.2026).
- [x] Blatt „Monitoring“ (Datei `monitoring.kicad_sch`) und Pico-Umverdrahtung nach `alt/Anleitung_05_Ueberwachung.md`,
      geprüft 13.10.2026.
- [x] Blatt „Power_Fail_Alarm“ nach `alt/Anleitung_06_Stromausfall_Alarm.md`, geprüft 13.10.2026.
- [x] Entscheidung 13.10.2026: Gruppe 1 + 2 (7 Extended-Sorten, 13 Teile je Board) von Hand löten, TVS als Preferred-Teil.
      Umsetzung in Anleitung 7 Teil A3 (HandSolder-Footprints) und im LCSC-Durchgang (Skript schreibt deren Nummer in `LCSC_Hand` statt `LCSC`).
- [x] Hauptblatt aufräumen nach `alt/Anleitung_07_Hauptblatt_aufraeumen.md`, geprüft 13.10.2026 (Teil F entfällt) (v1-Punkte aus 1.2, Servo-Polyfuse,
      Eingangsfilter auf neuem Blatt „Inputs“, 5-V-Wandler 2× 10 µF/1206 und 13 kΩ → 5,18 V).
- [x] ERC-Fehler „Stromausgang an Stromausgang“ (A1 GND/AGND) **ausschließen** (erledigt 13.10.2026). Das KiCad-Pico-Symbol führt beide als
      Stromausgang und zeichnet AGND innen schon mit GND verbunden; die Verbindung ist laut Pico-Datenblatt zulässig.
- [x] Footprints U_CHG1 (`…_ThermalVias`) und A1 (`RaspberryPi_Pico_Common_THT`) zurückgesetzt (13.10.2026).
- [x] BTT-TMC2209-Modul: EN–GND gemessen 0,76 MΩ (13.10.2026) → R_TMCEN 10 kΩ bleibt (Abschnitt 3.9).
- [x] TS-Grenzen nachgerechnet (Prüfbericht 13.10.2026): 1,5 °C / 42 °C / 45,4 °C. Superkondensator durch
      2 Speicher-Elkos ersetzt (Anleitung 8).
- [x] ERC-Prüfung „Globales Label kommt nur einmal vor“ steht wieder auf Warnung (13.10.2026).
      Erwartet bis Anleitung 6: ALM_SET, ALM_CLR, ALM_STATE.
- [x] F_BAT1 direkt eingelötet (13.10.2026, Anleitung 8): Halter Keystone 3568 bei LCSC nicht lieferbar.
- [x] Bauhöhe der Speicher-Elkos: ersetzt durch 3 × Ø 10 × 16 mm (Anleitung 11), passen in Zone A und C.
- [x] **Anleitung 11** (`anleitungen/Anleitung_11_Summer_Speicherelkos.md`): ein Summer für Alarm und Meldungen
      (BAT54C, Q_BZ1, R_BZG1; BZ1 und D2 entfallen), Speicher-Elkos 3 × 2200 µF / 10 V. Geprüft 13.10.2026:
      Netzliste wie geplant (197 Bauteile), ERC ohne Fehler, LCSC-Felder eingetragen, BAT54C-Symbol Pin 3 = Kathode.
      Blatt LowPassFilter heißt jetzt „Buzzer“. Offen: Leiterplatte aus Schaltplan aktualisieren (F8).
- [x] Prüfbericht `berichte/Pruefung_Schaltplan_v2_2026-10-13.md` ausgewertet: F1 (D2 verpolt) behoben, E1 LTC2955 vorbestellt.
- [x] Prüfbericht E3 (R1/R2 1 MΩ / 220 kΩ), E4 (R_VB1 an BAT_POS) und Q1 (INA_ALERT an P16) umgesetzt (13.10.2026).
- [x] LTC2955ITS8-2 und BQ7791501PWR je 3 × bei JLC vorbestellt (13.10.2026; 5 Leiterplatten, 3 bestückt).
- [x] **Anleitung 9** (`alt/Anleitung_09_Feinschliff_vor_Layout.md`, erledigt 13.10.2026, Kosmetik-Notizen bleiben bewusst stehen): R_OVP2 4,7 kΩ, LCSC-Nummern R1/R2
      nachziehen (stehen noch auf 100k/18k), rote LED an P17 und Tiefpass weg, Testpunkte, Jumper JP_ALM/JP_AUTOON/JP_WDT,
      Reset-Taster, zuletzt Kosmetik. Danach Layout.

**Referenzen nach der Neuannotation (13.10.2026)**, wichtig beim Vergleich mit v1 und älteren Notizen:

| Teil | jetzt | v1 / vorher |
|---|---|---|
| Akkustecker XT30 | J14 | J15 (v1), J12 |
| Balancer JST-XH 4P | J15 | J14 |
| Netzteil-Eingang | J3 | J16 |
| Bedienfeld JST-XH 10P | J8 | J13 |
| TMC2209 links / rechts | J12 / J13 | J2 / J3 |
| HX711 oben / unten | J10 / J11 | J4 / J5 |
| Motor, Wägezelle, Display, Servos | J9, J1, J2, J7 | J1, J6, J7, J11 |
| Endschalter links / rechts, Flansch | J4, J5, J6 | J8, J9, J10 |
| Elko TMC 100 µF / Servos 470 µF | C2 / C1 | C6 / C7 |
| TMC-UART 1 kΩ | R5 | R10 |
| VIN_SENSE-Teiler 100k / 18k | R1 / R2 | R4 / R5 |
- [x] Balancer-Belegung gemessen (12.10.2026, Abschnitt 3.1): Pin 1 = B−, 4 = B+ (rot), Belegung wie v1.
- [ ] J15 (Balancer) im Schaltplan/Bestückungsdruck beschriften: „B− B1 B2 B+“ und „rot = B+“.
- [ ] Adapterkabel Deans → XT30 besorgen bzw. löten.
- [x] Erstinbetriebnahme Akku (27.10.2026): Zellen an J15 gemessen (0 / 3,80 / 7,56 / 11,34 V), dann **XT30 zuerst und
      sofort den Balancer** (3.2): GND gegen BAT_NEG 0 V. Die vorher hier stehende Reihenfolge „Balancer zuerst, dann
      XT30“ ließ das BMS in Unterspannung hängen.
- [ ] Rückkehr des BMS nach Unterspannung durch Laden am Muster bestätigen (3.2).
- [x] (überholt durch die Anleitungen 1–7) Schaltplan: neue Hierarchieblätter „Laden_PowerPath“, „BMS“, „EinAus“, „Ueberwachung“ (Watchdog, Alarm, FRAM, I²C);
      v1-Teile D2, D4, Q1, R3, SW1, J17 entfernen; Punkte aus 1.2 erledigen; Feld `LCSC` an jedem SMD-Teil.
- [x] **LCSC-Felder für alle Blätter in einem Durchgang eintragen** (13.10.2026: 135 Teile `LCSC`, 39 Teile `LCSC_Hand`,
      8 Extended-Sorten mit Gebühr + TVS als Preferred-Teil, ERC ohne Fehler).
      Skript `pcb/tools/lcsc_eintragen.py` (Probelauf ohne, Schreiben mit `--write`). Beim Akku-Blatt hat KiCad die
      Felder am 13.10. beim Speichern wieder überschrieben.
- [ ] Vor der Bestellung: Bestand aller Extended-Teile prüfen (`python pcb/tools/jlc_teile.py <Teil> …`);
      LTC2955 und BQ7791501 sind vorbestellt.
- [x] `DESIGN_DECISIONS.md` nachgezogen (13.10.2026).
- [x] Firmware: TCA9555/INA226/FRAM-Treiber, `PowerMonitor`, Alarme, Ein/Aus-Ablauf, Watchdog (STWD100 über WDT_EN).
      Dazu nach Anleitung 9: Summer allein an GP28 (`Pins.h` BUZZER), rote LED über P17 (ein/aus, keine PWM), INA_ALERT an P16,
      Tastenmatrix mit hochohmigen inaktiven Spalten, KILL nach dem Ausschalten wieder freigeben (USB), ADC-Eingangspuffer
      GP26/27 aus (RP2350-Erratum E9). Details im Prüfbericht Abschnitt 5. **Umgesetzt in Firmware 0.4.0 (22.10.2026)**,
      in der Simulation geprüft; am Gerät mit `firmware/tools/board_bringup/` prüfen.
- [ ] Firmware auf BTT TMC2209 umstellen: `Config.h` nennt noch Adafruit 6121. Sense-Widerstand auf dem BTT-Board
      ablesen (`TMC_R_SENSE` steht auf 0,11 Ω), Adresse 0 setzt MS1/MS2 offen voraus (am BTT-Board prüfen).
      Stand 0.4.0: Kommentare umgestellt, Adresse 0; offen nur das Ablesen von R_SENSE am Modul (Inbetriebnahme `t`).
- [x] **Platzbedarf:** Bauteile belegten 87 % der alten Platine (14.10.2026, `berichte/Platzbedarf_Platine_v2_2026-10-14.md`).
      Mit dem Flachpult-Umriss (9075 mm²) überholt: Anleitung 13 platziert alle Kleinteile ohne Platzsparmaßnahmen auf der
      Oberseite (Belegung je Block ≤ 73 %, 15.10.2026). Rückfallebene bleibt Option 1 (Handlöt-Teile unten).
- [x] **Anleitung 12** (`anleitungen/Anleitung_12_Review_Korrekturen.md`, 14.10.2026): Korrekturen aus dem Review vom
      14.10. nach Gegenprüfung (`berichte/review-14-10-26/review_pcb_explanations.md`), alle Teile A–H gezeichnet.
      Geprüft 15.10.2026 (Netzliste, ERC 0 Fehler): JP_AUTOON1 an VIN_F (3.7), RUN 10 k / 100 nF (3.9), Spalten 1 k
      (3.12), C_5V1, C_VM1, C_VIO1, C_DISP1, EN-Teiler (3.7), AO3400A und R_BZ1 0 Ω (3.10), Pull-ups INA_ALERT und
      ALM_STATE, Texte. LCSC-Felder auf allen Blättern vollständig. `Anleitung_SCH_FIXES.md` nicht abarbeiten.
  - [x] **Nacharbeit** (Befund 15.10.2026, erledigt und geprüft 15.10.2026, 214 Bauteile, ERC 0 Fehler):
    - [x] Blatt StepDown: EN-Teiler lag falsch (U1 Pin 5 direkt an VSYS_SW, EN verträgt höchstens 7 V, Datenblatt S. 4).
          Jetzt Netz `EN_5V`: VSYS_SW → R_EN1 → U1 Pin 5 → R_EN2 → GND.
    - [x] Hauptblatt: R_KR1/R_KR2 lagen in Reihe zwischen J8 und KEY_ROWx. Jetzt Pull-ups KEY_ROW0/1 → +3.3V,
          J8 Pin 4/5 direkt an KEY_ROW0/1.
    - [x] Blatt StepDown: C_FF1 `68pF` (75 pF gibt es bei JLC nur als Extended-Teil; 68 pF C0G C28262 ist Preferred,
          Nullstelle 23 statt 21 kHz).
- [x] Leiterplatte aus Schaltplan aktualisieren (**F8**), deckt Anleitung 11 und 12 ab (15.10.2026, 214 Footprints).
- [ ] **Anleitung 13** (`anleitungen/Anleitung_13_Platzierung_Kleinteile.md`, 15.10.2026): Kleinteile nach Blockplan
      platzieren. Vorab: Dom H4 fehlt unter F_BAT1 (CAD-Dom versetzen, empfohlen), C2 an J13, J_PWR1 nach vorn rechts,
      flache Buchsenleisten für Pico/TMC2209/HX711 (12-mm-Zone unter der Akkuwanne; Einkaufsliste nennt 8,5 mm),
      Courtyard-Regel für A1.
- [ ] Flanschschalter am Schalter von NC auf NO umlöten (3.12); danach Firmware `FLANGE_ACTIVE_HIGH = false`.
- [ ] Layout neu nach `anleitungen/Anleitung_10_Layout_Start.md` (Einrichtung und Platzierung), danach Routing (eigene Anleitung). Umriss (bis 111 × 53,5 mm), Höhenzonen, Befestigung auf den Domen von D01 und Lage des Pico:
      `../docs/Vorschlag_Akku_Platine_Bedienfeld.md` Abschnitt 4, DXF `Platine_v2_Umriss.dxf` (Edge.Cuts) und
      `Platine_v2_Zonen.dxf` (Vorschlag 13.10.2026).

---

## 8. Stückliste für JLC (Stand 12.10.2026)

Geprüft gegen die JLC-Teilebibliothek am 12.10.2026 (Bestand und Preis bei 1 Stück schwanken).
B = Basic Part (keine Rüstgebühr), E = Extended Part (≈ 3 \$ je Sorte).

### 8.1 Bestückt von JLC (SMD)

**ICs und Halbleiter**

| Funktion | Teil | LCSC | Typ | Bestand | Preis | Menge | Bemerkung |
|---|---|---|---|---|---|---|---|
| Laden + Power-Path | TI BQ24133RGYR, VQFN-24 | C44478 | E | 4727 | 2,95 \$ | 1 | |
| BMS | TI BQ7791501PWR, TSSOP-24 | C2876947 | E | 321 | 1,74 \$ | 1 | OV 4,25 V / UV 2,8 V |
| Ein/Aus | ADI LTC2955ITS8-2, TSOT-23-8 | C683797 | E | **36** | 6,90 \$ | 1 | Ausweichteil LTC2954CTS8-1 (C683782) + 2N7002 |
| Akkumessung | TI INA226AIDGSR, VSSOP-10 | C49851 | E | 48 070 | 0,76 \$ | 1 | |
| Port-Expander | TI TCA9555PWR, TSSOP-24 | C465732 | E | 38 367 | 0,73 \$ | 1 | |
| FRAM 8 KB | Infineon FM24CL64B-GTR, SOIC-8 | C9829 | E | 17 120 | 1,53 \$ | 1 | **von Hand**; Alternative MB85RC64TAPNF (C189804) |
| Watchdog 1,6 s | ST STWD100NYWY3F, SOT-23-5 | C46043 | E | 21 374 | 0,39 \$ | 1 | ersetzt TPS3431 (nicht vorrätig) |
| 5-V-Wandler | TI TPS54302DDCR, SOT-23-6 | C311983 | E | 73 275 | 0,30 \$ | 1 | aus v1 |
| N-FET 30 V | AO4406A, SO-8 | C2944312 | E | 33 833 | 0,12 \$ | 4 | **von Hand**; ACFET, RBFET, BMS-CHG, BMS-DSG |
| P-FET 30 V | AO4407A, SO-8 | C2841482 | E | 102 967 | 0,13 \$ | 2 | **von Hand**; BATFET, Ein/Aus |
| N-FET klein | AO3400A, SOT-23 | C20917 | B | – | – | 5 | Summer Q1 (Anleitung 9), Stromausfall-Alarm Q_SET, Q_CLR, Q_HOLD, Q_ST (Anleitung 12 G1, vorher 2N7002 C8545) |
| P-FET klein | AO3401A, SOT-23 | C15127 | B | 675 748 | 0,10 \$ | 3 | Stromausfall-Alarm (Q_SC, Q_PF), Summer (Q_BZ1, Anleitung 11) |
| Schottky 3 A | SS34, SMA | C8678 | B | 4,1 Mio. | 0,03 \$ | 3 | VSYS (D1), AVCC-Diode-ODER (D_AV1, D_AV2) |
| Kleinsignaldiode | 1N4148W, SOD-123 | C81598 | B | 4,8 Mio. | 0,01 \$ | 1 | Laden Speicher-Elkos (D_CH); D2 am Summer entfällt (Anleitung 11) |
| Doppel-Schottky | Nexperia BAT54C,215, SOT-23, gemeinsame Kathode | C37704 | **P** | 288 555 | 0,02 \$ | 1 | Summer: Normalweg und Alarmweg (D_BZ1, Anleitung 11); Preferred = keine Gebühr |
| Reset-Taster | XKB TS-1187A-B-A-B, SMD 5,1 × 5,1 mm | C318884 | B | 340 343 | 0,02 \$ | 1 | RUN → GND (SW_RST1, Anleitung 9) |
| TVS 18 V | SMBJ18A, SMB | **C19077573** | **P** | 28 518 | 0,05 \$ | 1 | Netzteileingang; Preferred Extended = keine Gebühr (vorher C168805) |

**Passive Bauteile mit Sonderfunktion**

| Funktion | Teil | LCSC | Typ | Bestand | Menge | Bemerkung |
|---|---|---|---|---|---|---|
| Induktivität 10 µH | Changjiang FXL0630-100-M, 7 × 6,6 mm, 4,5 A, I_sat 5,5 A, 68 mΩ, gekapselt | C167223 | E | 200 932 | 2 | TPS54302 und BQ24133; KiCad-Footprint `Inductor_SMD:L_Changjiang_FXL0630` passt exakt (ersetzt SLO0630H100MTT, für das es keinen exakten Footprint gibt) |
| Shunt 20 mΩ 1 % 1 W | RLS12FTCR020, 1206 | C163047 | E | 25 671 | 3 | **von Hand** (HandSolder-Footprint); R_AC, R_SR, INA226 |
| Shunt 5 mΩ 1 % 2 W | RLM25FEER005, 2512 | C185817 | E | 89 353 | 1 | **von Hand** (HandSolder-Footprint); BMS |
| Polyfuse Eingang 3 A / 30 V | BSMD2920-300-30V, 2920 | C7190311 | E | 25 279 | 1 | **von Hand** (HandSolder-Footprint); 30 V nötig, nicht die 6-V-Typen |
| Polyfuse Servo 1,5 A | JK-MSMD150-24V, 1812 (1,5 A halten, 3 A auslösen, 24 V) | C369174 | E | 30 934 | 1 | **von Hand** (HandSolder-Footprint); 5-V-Zweig der Servos (F_SERVO1) |

**Widerstände 0603 1 % (alle Basic)**

| Wert | LCSC | Verwendung |
|---|---|---|
| 10 Ω | C22859 | AVCC-Filter |
| 0 Ω | C21189 | Brücke im Summer-Normalweg (R_BZ1, Anleitung 12 G2) |
| 1 kΩ | C21190 | BATDRV, LED grün (R4), TMC-UART (v1), Eingangsfilter (4×), Servo-Signale (2×), Tastenspalten (R_KC1–R_KC3) |
| 3,9 kΩ | C23018 | ACDRV/CMSRC, I²C-Pull-ups |
| 5,1 kΩ | C23186 | TS (RT1) |
| 7,5 kΩ | C23234 | ISET unten |
| 10 kΩ | C25804 | Pull-ups (TMC-EN, KILL, INT, STAT, 4 Eingänge), VTB, Gate-Widerstand Summer (R8), Gate–Source Q_BZ1 (R_BZG1), Pull-downs ALM_SET/ALM_CLR; Anleitung 12: RUN (R_RUN1), Tastenzeilen (R_KR1/R_KR2), INA_ALERT (R_ALERT1), ALM_STATE (R_ALMST1) |
| 13 kΩ | C22797 | TPS54302 FB unten (5,18 V statt 5,08 V mit 13,3 kΩ, das nur Extended ist; für VSYS bis 5,5 V zulässig) |
| 18 kΩ | C25810 | Teiler ON-Pin (R_ON2) |
| 22 kΩ | C31850 | Vorwiderstand rote LED an P17 (R3, Anleitung 9; vorher 1 kΩ mit PWM) |
| 30 kΩ | C22984 | TS (RT2) |
| 33 kΩ | C4216 | ACSET unten |
| 47 kΩ | C25819 | OVPSET oben, Gate Ein/Aus-FET |
| 68 kΩ | C23231 | EN-Teiler TPS54302 unten (R_EN2, Anleitung 12 F) |
| 100 kΩ | C25803 | ISET/ACSET oben, FB oben, Gate-Source Ein/Aus-FET, Pull-down (v1) |
| 220 kΩ | C22961 | VBAT_SENSE und VIN_SENSE unten |
| 330 kΩ | C23137 | EN-Teiler TPS54302 oben (R_EN1, Anleitung 12 F) |
| 1 MΩ | C22935 | VBAT_SENSE und VIN_SENSE oben, ACDRV–CMSRC, Gate–Source BMS-FETs |
| 100 Ω | C22775 | BMS Strommessfilter |
| 100 Ω **1206** | C17901 | Ladewiderstand Speicher-Elkos (R_CH, 0,2 W für wenige Sekunden) |
| 330 Ω | C23138 | BMS Zellfilter / Balancing |
| 4,7 kΩ | C23162 | BMS Gate DSG, Pull-up WDT_EN, OVPSET unten |
| 470 kΩ | C23178 | BMS Lasterkennung LD |
| 2 MΩ | C22976 | BMS Gate–Source CHG (mit 1 MΩ in Reihe = 3 MΩ) |

**Kondensatoren (alle Basic außer 68 pF)**

| Wert | Gehäuse | LCSC | Verwendung |
|---|---|---|---|
| 68 pF 50 V C0G | 0603 | C28262 (**P**) | Feed-Forward TPS54302 parallel zu R6 (C_FF1, Anleitung 12 D; Datenblatt 75 pF, das nur Extended ist) |
| 4,7 nF 50 V X7R | 0603 | C53987 | C_GD ACFET (Einschaltstrom begrenzen) |
| 47 nF 50 V X7R | 0603 | C1622 | Bootstrap BQ24133, TTC (Timer ≈ 4,4 h), C_GS ACFET |
| 100 nF 50 V X7R | 0603 | C14663 | Entkopplung, Sense-Filter, BOOT TPS54302, Eingangsfilter (4×), VIN_SENSE; Anleitung 12: RUN (C_RUN1), +5 V (C_5V1), TMC2209 VM/VIO (C_VM1, C_VIO1), Display (C_DISP1) |
| 220 nF 25 V X7R | 0603 | C21120 | **entfallen** (C8 mit Anleitung 9 gelöscht) |
| 1 µF 50 V X5R | 0603 | C15849 | AVCC, VREF, REGN, LTC2955 |
| 10 µF 50 V X5R | 1206 | C13585 | Eingang/Ausgang BQ24133, Eingang TPS54302 (2×) |
| 22 µF 25 V X5R | 1206 | C12891 | Ausgang TPS54302 (2×) |

Summe: 18 Extended-Sorten, davon 7 von Hand gelötet und 3 als Preferred-Teil (TVS, BAT54C, 68 pF) → **8 mit Gebühr**;
35 Basic-Sorten (Stand 15.10.2026, inkl. Anleitung 12: 2N7002 entfällt, 0 Ω, 68 kΩ, 330 kΩ neu). P = Preferred Extended (bei Economic-Bestückung ohne Gebühr).
Teile je Board ≈ 18 \$ (Extended ≈ 16,80 \$, davon LTC2955 6,90 \$).

### 8.2 Von Hand bzw. nicht über JLC

| Funktion | Teil | Bemerkung |
|---|---|---|
| Netzteil | Mean Well GSM36E15-P1J | Hohlstecker 5,5/2,1 mm |
| Einbaubuchse Rückwand | Hohlbuchse 5,5/2,1 mm zum Einschrauben | Leitung zu J3 |
| Akku | XT30U-M (J14), Adapterkabel Deans → XT30 | |
| Balancer | JST-XH 4P (J15) | Belegung gemessen 12.10., Pin 1 = B− |
| Sicherung | Kfz-Mini-Flachsicherung 5 A, Littelfuse 0297005.WXNV (LCSC C151093), direkt eingelötet (Footprint `Fuse_Blade_Mini_directSolder`) | Halter Keystone 3568 entfällt (bei LCSC nicht lieferbar, 13.10.2026) |
| NTC | 2 × NTC 10 kΩ B = 3435 (MF52A103F3435, LCSC C84036; gleichwertig zum 103AT) | auf den Akku kleben |
| Einkauf | alle Handlöt-Teile und Zubehör | `Einkaufsliste_Handbestueckung.md` |
| Speicher-Elkos | 3 × Rubycon 10PX2200MEFC10X16, 2200 µF / 10 V (LCSC C136023) | Ø 10 × 16 mm, Abschnitt 3.10 (Anleitung 11; vorher 2 × 6800 µF, C1597482) |
| Summer | aktiver Piezo GPD14075YB-3V (LCSC C530420) für Alarm und Meldungen | Abschnitt 3.10; Stecker BZ1 für einen externen Hauptsummer entfällt (Anleitung 11) |
| Taster Ein/Aus | Taster am Bedienfeld, eigener Stecker J_PWR1 (JST-XH 2P) | festgelegt |
| Jumper | 3 × Stiftleiste 1×2 (C32713268) + Jumper-Kappe (C100114) | JP_ALM, JP_AUTOON, JP_WDT; gesteckt = Betrieb (Anleitung 9 Teil E) |
| Testpunkte | nur Kupfer (TP1–TP17), keine Teile | Anleitung 9 Teil D |
| Elkos | 100 µF/35 V (C2 am TMC2209, C_IN1 am Lader-Eingang), 470 µF/10 V (C1 Servos) | wie v1 |
| Stift-/Buchsenleisten, JST-XH | wie v1 | |

---

Quellen: TI-Produktseiten [BQ24133](https://www.ti.com/product/bq24133), [BQ77915](https://www.ti.com/product/BQ77915),
[TPS2121](https://www.ti.com/product/de-de/TPS2121) (verworfen, Power-Path steckt im BQ24133);
ADI [LTC2955](https://www.analog.com/en/resources/technical-articles/pushbutton-onoff-controller-includes-automatic-turn-on.html);
[GSM36E15 bei RS](https://de.rs-online.com/web/p/steckernetzteile/0424775); [Aisler](https://aisler.net/partners/kicad);
[CAS-120A](https://www.buerklin.com/en/smd-slide-switches/p/11g187); [AO3401A](https://aosmd.com/sites/default/files/res/data_sheets/AO3401A.pdf);
[TPS3431](https://ti.com/product/ko-kr/TPS3431); [TPS3823 WDI offen](https://ti.com/document-viewer/TPS3820/datasheet/GUID-D889C2F2-DB2E-446D-8F53-A2F5C52619A4);
[AO4406A](https://aosmd.com/res/datasheets/AO4406A.pdf); [AO4407A](https://www.aosmd.com/sites/default/files/res/datasheets/AO4407A.pdf);
[BQ24133 bei LCSC](https://www.lcsc.com/product-image/C44478.html); [LTC2955IDDB-2 bei LCSC](https://www.lcsc.com/product-detail/C683794.html);
[STWD100 Datenblatt](https://www.farnell.com/datasheets/2308885.pdf); JLC-Teilebibliothek (Abfrage 12.10.2026 mit `pcb/tools/jlc_teile.py`);
Aisler-Preise: [Komponentenbeschaffung](https://community.aisler.net/t/component-sourcing-for-assembly/2464),
[Preissenkung 05/2022](https://community.aisler.net/t/amazing-assembly-gets-radical-price-cuts/905),
[Preisübersicht](https://community.aisler.net/t/our-simple-pricing/102).
