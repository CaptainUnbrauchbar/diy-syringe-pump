# Finalcheck Platine v2 (Schaltplan und Layout), 17.10.2026

Geprüft: Platine gespeichert 17.10. 02:52, Schaltplan 15.10. 02:35, Fertigungspaket `production/pump_carrier_v2.zip`
von 02:39. Alles auf Kopien, an den Projektdateien wurde nichts geändert.
Werkzeuge: ERC, DRC mit neu gefüllten Flächen und Schaltplanabgleich (kicad-cli 10.0.6), eigene Prüfskripte
(Leistungswege, Kelvin-Messleitungen, Entkopplung, Schaltknoten, Analog, Masselagen, Mechanik), Netzliste,
Teileabfrage bei JLC (`tools/jlc_teile.py`).

Koordinaten in diesem Bericht sind **CAD-Maße wie im DXF und im Höhenzonenbild** (X ab linker Gehäuseaußenseite,
Y ab Front). Meine Angaben in den Chat-Prüfungen vom 16./17.10. lagen um etwa 2,9 mm (X) und 0,7 mm (Y) daneben.

## Ergebnis in Kürze

- **Keine Fehler, die die Platine unbrauchbar machen.**
  - DRC: 0 Fehler, 0 offene Verbindungen.
  - ERC: eine erwartete Warnung (GND und AGND am Pico verbunden).
  - Netzliste ohne Netze mit nur einem Anschluss.
  - Steckerbelegungen, IC-Pinbelegungen, I²C-Adressen, Teiler, Nennspannungen und Leistungswege stimmen.
- **Vor dem Upload zwingend:** A1–A5 (Bestückungsmerkmale, Fertigungsdaten, JLC-Einstellungen,
  Footprint-Probe, Umriss).
- **Empfohlen:** B1–B5, je wenige Minuten am Bestückungsdruck.
- Die 3D-Prüfung der bestückten Platine im Gehäuse (STEP 17.10. 01:47, `Platine_v2_STEP_Import`, „alles ok“)
  gilt weiter: Seit 01:39 sind kein Bauteil, keine Leiterbahn und der Umriss nicht verändert worden.

## A. Vor dem Upload erledigen

### A1 Handlötteile aus der Bestückung nehmen (Schaltplanabgleich meldet 11 Abweichungen)
**Erledigt am 17.10. um 03:09 (Claude per Skript):**
- DNP bei 25 Footprints zurückgenommen. Bis 03:07 waren es schon 25, nicht nur die 11 von unten.
- „Nicht in Bestückungsdateien“ bei allen 43 Handlötteilen gesetzt.
- Schaltplanabgleich: 0 Abweichungen. Probe-Bestückungsdatei: 154 Teile, nur JLC.
- Sicherung: `pump_carrier_pcb/sicherung/pump_carrier_pcb_2026-10-17_vor_Bestueckungsmerkmalen.kicad_pcb`.

- **Befund:** Bei 11 Footprints ist „Nicht bestücken“ (DNP) gesetzt, im Schaltplan aber nicht: Q_AC1, Q_RB1,
  Q_CHG1, Q_DSG1, U_FRAM1, C_SC1, C_SC2, C_SC3, JP_ALM1, JP_AUTOON1, JP_WDT1. Die übrigen 32 Handlötteile sind
  ohne Merkmal.
- **Folgen:**
  - Die Bestückungsdatei enthält alle 197 Teile, also auch die 43 Handlötteile.
  - Die Stückliste für JLC hat 32 Zeilen ohne LCSC-Nummer. JLC ordnet solchen Zeilen selbst Teile zu, oft
    nicht vorrätige („out of stock“).
  - DNP hilft im Fabrication Toolkit nur mit „EXCLUDE DNP“, das zurzeit aus ist.
- **Empfehlung:**
  1. DNP bei den 11 Footprints zurücknehmen.
  2. Bei **allen 43 Handlötteilen** in den Footprint-Eigenschaften „Nicht in Bestückungsdateien“ setzen.
     Das Merkmal gibt es nur am Footprint, der Schaltplanabgleich bleibt also sauber.
  3. Die Teile bleiben in deiner eigenen Stückliste für die Handbestückung (Feld `LCSC_Hand`).
  - Liste der 43: alle J…, JP_…, A1, BZ_ALM1, C1, C2, C_IN1, C_SC1–3, F1, F_BAT1, F_SERVO1, Q_AC1, Q_RB1,
    Q_CHG1, Q_DSG1, Q_BAT1, Q_SW1, R_AC1, R_INA1, R_SR1, R_SNS1, U_FRAM1.
  - Kann ich bei geschlossenem Editor per Skript setzen, wie beim Bestückungsdruck.

### A2 Fertigungsdaten neu erzeugen, und zwar nur mit den Fertigungslagen
- **Zeitstempel:** Das Paket ist von 02:39, die Platine von 02:52. Nach dem letzten Speichern also neu erzeugen.
- **Zusatzdateien:** Das Paket enthält 30 Dateien, darunter **„Höhenzonen.gbr“** (mit Umlaut), F_Fab (1 MB,
  mit Bezeichnern), F/B_Courtyard, User_2/3/4, User_Comments, User_Drawings, Margin, Eco1/2, Adhesive und
  Bohrpläne. JLC erkennt Lagen an der Dateiendung, unbekannte `.gbr` führen zu Rückfragen oder Fehlzuordnungen.
- **In das Paket gehören nur:**
  - F_Cu (.gtl), GND = In1 (.g1), PWR = In2 (.g2), B_Cu (.gbl)
  - F/B_Mask (.gts/.gbs), F/B_Silkscreen (.gto/.gbo), F/B_Paste (.gtp/.gbp), Edge_Cuts (.gm1)
  - PTH.drl, NPTH.drl
- **Einstellung:** Im Fabrication Toolkit „alle aktiven Lagen“ aus und „Zusatzlagen“ leer lassen. Danach den
  Inhalt der ZIP kontrollieren.
- **Bereits richtig:** Die Reihenfolge der Innenlagen (.g1 = GND, .g2 = PWR). Die Aussparungen über den Pads im
  Bestückungsdruck sind gewollt.

### A3 Einstellungen und Kontrolle beim JLC-Upload
- **Leiterplatte:** 4 Lagen, 1,6 mm, Lagenaufbau **JLC04161H-7628**, außen 1 oz, innen **0,5 oz** (so sind alle
  Breiten gerechnet). Vias abgedeckt (tented, so in KiCad eingestellt).
- **Oberfläche:** ENIG empfohlen wegen des BQ24133 (VQFN, 0,5 mm Raster, Massefläche). HASL ist für feine
  QFN-Pads uneben.
- **Bestückung:** oben. Die vorbestellten Teile **C2876947** (BQ77915) und **C683797** (LTC2955) aus „My Parts“
  zuordnen lassen. Alle übrigen 44 JLC-Nummern sind heute reichlich vorrätig, keine unter 4 700 Stück.
- **In der Bestückungsvorschau Pin 1 bzw. Polarität prüfen.** Das Toolkit korrigiert Drehungen nur für bekannte
  Gehäuse.
  - U_CHG1 (VQFN-24), U_BMS1 und U_EXP1 (TSSOP-24), U_INA1 (VSSOP-10), U1 (SOT-23-6), U_PWR1 (TSOT-23-8),
    U_WDT1 (SOT-23-5)
  - Dioden D1, D_AV1, D_AV2 (SMA), D_TVS1 (SMB, unidirektional), D_CH1 (SOD-123), D_BZ1 (SOT-23)
  - die acht SOT-23-FETs (Q1, Q_BZ1, Q_PF1, Q_SC1, Q_CLR1, Q_HOLD1, Q_SET1, Q_ST1)
  - L1, L_CHG1, SW_RST1
- **Bestückungsdruck:** Er bleibt bei 0,7 mm Schrifthöhe (deine Entscheidung). JLC nennt 0,8 mm als Untergrenze.

### A4 Eigene Footprints mit echten Teilen gegenprüfen (1:1-Ausdruck, etwa 10 min)
- **F_BAT1** (`Fuse_Blade_Mini_directSolder`, selbst erstellt): Langlöcher 3,5 × 2,0 mm im Abstand 8,0 mm. Mit
  der Mini-Flachsicherung 0297005 anprobieren.
- **J10/J11:** Das HX711-Modul muss auf beide Leisten passen (Reihenabstand 20,4 mm, Pin 1 jeweils am
  Quadrat-Pad). J10 Pin 1 = E+, J11 Pin 1 = GND.
- **J14 XT30U-M:** Bohrung Ø2,7, Raster 5,0. Das ist der Kabelstecker mit Lötkelchen, nicht die
  Leiterplattenversion (siehe Prüfbericht 13.10., Q10).
- **Weitere:** BZ_ALM1 (Raster 7,6), TMC2209-Leisten (12,7 mm Abstand) und Pico sind Standardmaße, kurz
  mitprüfen.

### A5 Umriss bestätigen (weicht vom CAD ab)
- **Was abweicht:** Im letzten Commit („PCB v2: große Teile final“) passte der Umriss genau zum DXF. Seitdem
  sind in KiCad von Hand dazugekommen:
  - eine Aussparung oben, X 68,2–96,8, bis Y 44,9 herunter;
  - links oben endet die Platine bei Y 49,7 statt 57,5 (X 54,5–66,2);
  - die obere Kante liegt bei Y 57,3 statt 57,5;
  - Fasen 2–4 mm an den oberen Ecken.
- **Was passt:** Die Platine ist überall kleiner als im CAD, sie passt also ins Gehäuse. Die fünf Löcher H1–H5
  und die beiden Ausschnitte für die Füße der Akkuwanne passen auf 0,01 mm zum DXF.
- **Bitte bestätigen, dass das gewollt ist.** Danach den Platzhalter `K_Platine_v2` im CAD nachziehen, damit
  Gehäuse, Höhenzonen und Doku zur bestellten Platine passen. War es ein Versehen, kostet es nur Fläche.
- Innenecken werden beim Fräsen mit etwa 0,5 mm Radius verrundet. Das betrifft die 9 rechtwinkligen Innenecken
  des Umrisses, darunter die Aussparung und die beiden Kerben vorn für die Pult-Haken.

### A6 Beim Bestellen der Teile beachten
- **XT30-Steckergeschlecht:** Auf der Platine sitzt XT30U-**M** (Stecker). Das Adapterkabel vom Deans-Akku
  braucht deshalb eine **XT30-Buchse (F)**. Plan 3.1 nennt noch „XT30 (Stecker)“ und „XT30PW“, das ist veraltet.
- **Balancer:** Belegung passt zur Messung vom 12.10. (Pin 1 = B−, schwarze Litze; Pin 4 = B+, rot).
  J15 Pin 1 → VC0, Pin 4 → VC3; VC4 und VC5 sind für 3S mit VC3 verbunden.

## B. Einfache Verbesserungen (empfohlen)

| Nr. | Was | Warum |
|---|---|---|
| B1 | Neben J15 „B− B1 B2 B+“ und „rot = B+“ in den Bestückungsdruck (Plan 7, noch offen) | Ein verdrehter Balancer schließt Zellen kurz, die Beschriftung kostet nichts |
| B2 | An J3 „+“ (Pin 1, VIN) und „−“ (Pin 2) | Die Schraubklemme hat keine Polaritätsmarke. Verpolung ist geschützt (RBFET, TVS, Polyfuse), legt aber das Gerät lahm |
| B3 | Text „Pump Carrier PCB v1.1“ in „v2.0“ ändern | Es ist die Platine v2 |
| B4 | „Made with Love in Potsdam“ (0,5 mm) und „Jona Edition“ (0,6 mm) auf mindestens 0,8 mm | Unter JLCs Untergrenze. 0,5 mm wird sicher unleserlich |
| B5 | „JLCJLCJLCJLC“ als Text an eine freie Stelle setzen, oder bei JLC „ohne Auftragsnummer“ wählen | Sonst druckt JLC die Nummer an eine beliebige Stelle |
| B6 | Fläche GND_FLÄCHE_GLOBAL (In1): Inseln „immer entfernen“. Danach „Leiterbahnen bereinigen“ mit „Kollineare zusammenführen“ | 4 Kupferinseln von 0,1–0,5 mm² (bei 105,8/−1,0, 107,1/0,2, 86,2/21,5, 102,5/22,5) und 8 doppelt gelegte Stücke. Harmlos, aber sauberer |
| B7 | Die beiden DRC-Regeln „Keine Signale unter L1“ und „Signale weg vom SW-Knoten 5V“ in die Projektdatei | Schützen bei späteren Änderungen. Der jetzige Stand besteht sie |
| B8 | Netzklassen-Muster `/Charge_PowerPath/VIN_F` auf `VIN_F` ändern | VIN_F hat sonst die Standardklasse (0,2 statt 0,3 mm Abstand). Bei 15 V unkritisch |

**Elektrische Feinheiten, alle funktionsfähig, nur wenn ohnehin Zeit ist:**
- U1-GND hat eine Via, eine zweite wäre besser. C4 hat keine eigene GND-Via.
- Die ACN-Messleitung greift an der Leistungs-Via (47,7/−13,8) statt am Pad von R_AC1 ab. Die Eingangsbegrenzung
  setzt dadurch etwa 5 % früher ein, das ist die sichere Richtung.
- Die FB-Leitung des 5-V-Wandlers ist etwa 18 mm lang (mit Umweg über In2). C_FF1 stützt, Ausgang rechnerisch
  5,18 V.
- VSYS_SW läuft auf B.Cu 10 mm mit 1,0 mm Breite zum Wandler, 1,5 mm wären besser.
- C_AVCC1 sitzt 7,6 mm vom AVCC-Pin.
- VSC liegt auf In2 unter dem Analogbus. VSC ist ruhig (6,6 mF), das ist unkritisch.
- VIN_ADP läuft 157 mm quer zu R1 am Pico. R1 an J3 wäre robuster gegen Lötbrücken.
- Unter L_CHG1 laufen VSYS_PP, die Zellabgriffe und VIN_ADP. Die Zellabgriffe sind am IC RC-gefiltert.

**Schaltplan-Kosmetik (Portfolio, Prüfbericht 13.10. Q13):** Notizen „Aua“ (power_switch), „Hier is oke“ und
„Nur cap wie im Datenblatt“ (battery_bms).

## C. Geprüft und in Ordnung

| Bereich | Ergebnis |
|---|---|
| ERC | 1 Warnung, erwartet: Pico GND/AGND verbunden |
| DRC | 0 Fehler, 0 offene Verbindungen. Warnungen nur: 4 Inseln (B6), 7 Meldungen am Bestückungsdruck von Footprint-Umrissen (Pico-Umriss am Rand und über D1, „+/−“ von J14, Pin-1-Marken von Q_RB1/Q_AC1), Pico-Footprint geändert (gewollt) |
| Netzliste | kein Netz mit nur einem Anschluss. Bewusst offen: Pico 3V3_EN, ADC_VREF, VBUS; BQ77915 LPWR und CBO (nur zum Stapeln); TCA9555 ~INT und P05–P07 (interne Pull-ups); J10 Pin 5/6 (Kanal B); J12 Pin 2/3/5/6 (MS1/MS2 intern nach Masse = UART-Adresse 0) |
| Stecker | J15 wie gemessen, J14 Pin 1 = BAT−, J3 Pin 1 = VIN, J2 = GND, 3V3, SCK, MOSI, RES, DC, CS, BL (übliche ST7789-Folge, Kabel passend crimpen), J13 VM/GND/Motor/VIO, J9 Spulenpaare nebeneinander, NTC-BMS an BAT_NEG, NTC-Lader an GND |
| IC-Pins | BQ24133 Pin für Pin gegen Symbol, KiCad-Footprint eigens für den BQ24133 (Datenblatt S. 40); TPS54302, LTC2955, STWD100, INA226, TCA9555, FM24CL64B, BQ77915 plausibel; Pads ohne Nummer am BQ24133 sind Pastenöffnungen |
| I²C | TCA9555 0x20, INA226 0x40, FRAM 0x50, kein Konflikt; Pull-ups 3,9 kΩ |
| Werte | 5-V-Teiler 100k/13k → 5,18 V; EN 330k/68k → Start ≈ 7,1 V; ISET 100k/7,5k → 0,58 A; ACSET 100k/33k → 2,05 A; OVP 47k/4,7k (Prüfbericht E2); VIN_SENSE 1M/220k; VBAT_SENSE 1M/220k → 2,27 V bei 12,6 V; TS 5,1k/30k |
| Nennwerte | Kondensatoren ≥ 25 V an 5 V, 50 V an 15 V, 35 V am Eingang (TVS klemmt ≤ 29 V); FETs 30 V; Sicherungen 3 A/30 V, 5 A, 1,5 A/24 V; Shunts ≤ 0,2 W |
| Leistungswege | Akkupfad 1,5 mm bzw. Kupferflächen; VSYS_PP und VSYS_SW 3 mm auf In2 mit 9/7/5/9 Vias; Servo-+5V 1,2 mm; Motor 1,2 mm; dünne Stücke nur an Mess- und Nebenzweigen |
| Kelvin | R_SNS1 beide Seiten am Pad (BMS-Insel und SNS_N), R_SR1 als Paar, R_INA1 am Pad, ACP am Pad (ACN siehe B) |
| Analog | Analogbus auf B.Cu ohne fremde Nachbarn unter 1 mm, +5V kreuzt nur auf F.Cu mit In1 dazwischen |
| Schaltknoten | nichts Fremdes unter L1, Signale ≥ 1 mm vom SW-Knoten (beide Regeln bestanden), TFT_SCK auf B.Cu |
| Masselage In1 | keine Leiterbahnen, durchgehend |
| Fertigung | keine Vias in SMD-Pads; Vias 0,6/0,3; Bohrungen der Stiftbauteile passend; Vias abgedeckt; Lagenaufbau 4 Lagen, 1,6 mm |
| Mechanik | H1–H5 und die Ausschnitte für die Akkuwannen-Füße auf 0,01 mm wie im CAD; 3D-Prüfung vom 17.10. gilt weiter |
| Bestand JLC | alle 46 JLC-Nummern lieferbar, Gehäuse passen zu den Footprints; die beiden knappen ICs sind vorbestellt |
| Bestückungsdruck | 51 Bezeichner plus 17 Testpunkt-Netznamen frei platziert, Rückseite leer |

## D. Nach der Bestellung bzw. beim Aufbau

- **Pins kürzen:** Die Pins der Pico-Buchsenleisten und des Summers unter der Platine auf ≤ 2,5 mm kürzen,
  denn die Grundplatte liegt 3,2 mm darunter (Projektdoku, 3D-Prüfung).
- **Erstinbetriebnahme:** Nach Plan 7. Zellspannungen am Balancer-Stecker messen, dann **XT30 zuerst und sofort den
  Balancer** (korrigiert 27.10.2026, Plan 3.2; „Balancer zuerst“ ließ das BMS in Unterspannung hängen).
- **BOOTSEL:** Auf der Platine ist nichts zu tun, weil der Taster auf dem Pico sitzt. Die Firmware springt per
  Software in den Bootloader; als Rückfall den gesteckten Pico abziehen.
- **Firmware:** Umstellung auf die v2-Hardware ist offen (TCA9555, INA226, FRAM, Watchdog, BTT TMC2209).
- **Doku:** CAD-Umriss (A5) und Plan 3.1 (A6) nachziehen, Plan 7 abhaken, Stand committen.
