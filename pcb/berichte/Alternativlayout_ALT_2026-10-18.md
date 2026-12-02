# Alternativ-Layout ALT für Platine v2 (18.10.2026)

Ein zweiter, unabhängiger Vorschlag für Platzierung und Routing der Platine v2, zum Vergleich mit deinem Layout
vom 17.10. Gleiche Netzliste, gleicher Umriss (dein Stand mit Aussparung und Fasen). Pico A1 und die HX711-Leisten
J10/J11 stehen an derselben Stelle wie bei dir, alles andere ist neu platziert und neu geroutet. Der Schraubendom H5
entfällt (deine Freigabe vom 18.10.: vier Löcher reichen), H1–H4 sind unverändert.

- Platine: `pcb/pump_carrier_pcb/pump_carrier_pcb_ALT.kicad_pcb` (dazu `…_ALT.kicad_pro` und `…_ALT.kicad_dru`).
- Bilder: `pcb/berichte/ALT_2026-10-18_*.png`, Liste am Ende.
- Deine Projektdateien sind unverändert.
- Koordinaten wie im Finalcheck in CAD-Maßen (X ab linker Gehäuseaußenseite, Y ab Front).

## 1. Ergebnis in Kürze

- **Produktionsreif aus Layoutsicht.** DRC in KiCad 10 mit neu gefüllten Flächen und allen Schweregraden:
  **0 Fehler, 0 offene Verbindungen.** Übrig sind nur Warnungen zum Siebdruck – fast alle von der Umrisslinie des
  Pico-Footprints, die über die Kleinteile unter dem Modul läuft (wird beim Fertigen an den Pads automatisch
  ausgespart) – und dieselben drei wie bei dir (Pico-Footprint weicht von der Bibliothek ab, 2 × Pico-Umriss an der
  Platinenkante). Dein Layout hat zusätzlich 4 × „isolierte Kupferinsel“ in der GND-Fläche, ALT keine.
- **Sauberes Routing:** alle 1 368 Leiterbahnabschnitte verlaufen unter 0°, 45° oder 90°; keine Treppenstufen, keine
  aus Kurzstücken angenäherten Bögen, keine doppelten oder parallelen Wege desselben Netzes, Abzweige exakt auf der
  Mittellinie, Enden in Pad- bzw. Via-Mitte, eine Breite je Leitungszug.
- **Weniger Vias und kürzere Wege:** 347 statt 627 Vias, 4,8 m statt 6,1 m Leiterbahn.
- **Näher am Datenblatt:** Entkopplung am Lader (C_VREF1 1,6 statt 9,3 mm, C_SRPN1 6,1 statt 12,0 mm, C_AVCC1 4,1
  statt 7,6 mm), Akkuschutz 11,5 statt 48 mm vom Shunt, Zellfilter 1,9–3,5 statt 9,4–12,6 mm vom Pin, FB-Netz des
  5-V-Reglers 5,2 statt 25,8 mm, Wägezelle 5,5 statt 17–34 mm, Schleife am Laderausgang 61 statt 95 mm², am
  5-V-Ausgang 23 statt 39 mm².
- **Was es kostet:** Stecker und Bedienteile stehen an anderen Stellen (Gehäuse anpassen, Abschnitt 8), Motorleitungen
  38–44 statt 15–27 mm, H5 entfällt (im CAD per STEP-Import automatisch, Abschnitt 8), die Eingangsschleife des
  Laders ist mit 4,7 mm² größer als bei dir (1,3 mm², Masse über Via, Abschnitt 7).
- **Meine Einschätzung:** Elektrisch ist ALT an den kritischen Stellen (Lader, Akkuschutz, 5-V-Regler, Wägezelle)
  näher am Datenblatt und aufgeräumter; dein Layout passt ohne Gehäuseänderung. Wenn das Gehäuse noch angepasst
  werden kann, würde ich ALT bestellen, sonst die Punkte aus Abschnitt 9 in dein Layout übernehmen.

## 2. So ist ALT entstanden

1. **Platzierung nach Leistungsfluss.** Blöcke in der Reihenfolge, in der der Strom fließt: Netzteil → Sicherung →
   Eingangs-FETs → Lader → Knoten VSYS_PP → Schalter → Motor/5 V; Akku → Akkuschutz → Knoten. Geprüft gegen die
   Höhenzonen aus dem DXF, Courtyards, Umriss, Sperrflächen und Lötzugang der Handlötteile.
2. **Kritisches von Hand.** Alle Leistungswege als Kupferflächen, Schaltknoten, Kelvin-Messleitungen, Entkopplung,
   Rückkopplung des 5-V-Reglers, Wägezelle, Motor, der ganze Akkuschutz-Block und die rechte Seite des Laders
   (BATDRV, OVPSET, ACSET, VREF, siehe 4.4). „Von Hand“ heißt hier: per Python-Skript mit festen Koordinaten über die
   KiCad-API, jede Leitung bewusst gesetzt.
3. **Der Rest automatisch.** Die übrigen Signale hat ein eigener Labyrinth-Router (A*, Raster 0,1 und 0,05 mm, mit
   den Abständen aus den DRC-Regeln) verlegt, die letzten Verbindungen mit Aufreißen und Neuverlegen.
4. **Aufräumen auf 0°/45°/90°.** Danach wurde jede Leitung zwischen zwei festen Punkten (Pad, Via, Abzweig) neu als
   Zug mit nur 0°-, 45°- und 90°-Abschnitten und möglichst wenigen Knicken aufgebaut, mit voller Abstandsprüfung
   (auch Schaltknoten-, Spulen-, Sperr- und Randregeln). Doppelte Parallelwege und Schleifen aus dem Aufreißen sind
   entfernt, Abzweige liegen exakt auf der Mittellinie, Leitungen laufen bis in die Padmitte bzw. Via-Mitte, jede
   Leitung hat eine durchgehende Breite. Zum Schluss DRC mit neu gefüllten Flächen.
5. **Freerouting** habe ich ausprobiert, aber nicht verwendet: Es zerschnitt die Kupferflächen und ließ über
   50 Verbindungen offen.

Werkzeuge: KiCad 10.0.6 (Python-API, `kicad-cli pcb drc --refill-zones`), eigene Skripte.

## 3. Lagenaufbau und Regeln

| Lage | Inhalt |
|---|---|
| F.Cu | Bauteile, Leistungsflächen (Akku, Eingang, Knoten, Schaltknoten), Signale |
| In1 „GND“ | durchgehende Massefläche, keine einzige Leitung |
| In2 „PWR“ | Versorgungsflächen: VIN_F (Sicherung → Eingangs-FET, Finger zu C_IN1), VSYS_PP, VSYS_SW, +5V, +3V3, Rest GND; eine 0,3-mm-Leitung VSYS_PP zu R_VIN1 |
| B.Cu | Signale, Motorleitungen, Zellabgriffe, Massefüllung |

Zusätzliche DRC-Regeln in `…_ALT.kicad_dru` (alle mit Begründung kommentiert):
- Fremde Leitungen mindestens 1,0 mm vom Schaltknoten des 5-V-Reglers und 0,6 mm von dem des Laders.
- Keine fremden Leitungen auf F.Cu unter den Speicherdrosseln L1 und L_CHG1 (Regelbereiche „Spule …“).
- Dünne Mess- und Steuerleitungen von Leistungsnetzen (≤ 0,3 mm) und Vias mit 0,2 mm Abstand wie Signale,
  zwischen IC-Pins 0,15 mm.
- THT-Massepads in den Außenlagen mit mindestens einer Wärmefallen-Speiche (Hauptverbindung über In1).

Netzklassen wie bei dir, mit der Korrektur aus dem Finalcheck (B8): Muster `VIN_F` statt `/Charge_PowerPath/VIN_F`.

## 4. Platzierung und Führung je Block

Jeder Block: was die Datenblattregel verlangt, wie ALT sie umsetzt, wo ein Kompromiss bleibt.

### 4.1 Akkuschutz BQ77915 (Blatt Battery_BMS)

Datenblatt 12.1:
1. SRP und SRN gleich führen.
2. Eingangsfilter, VDD- und AVDD-Filter nah an die Pins.
3. Eigene Masse für den Baustein (Kleinstrom), getrennt vom Hochstrompfad; Filterkondensatoren beziehen sich auf diese
   Masse.
5. Gate-Source-Widerstände nah an die FETs.

Umsetzung:
- **IC zwischen Shunt und Balancer:** U_BMS1 sitzt zwischen J15 (Balancer, oben) und R_SNS1 (5 mΩ, rechts). Die
  Messpins SRP/SRN (10/11) liegen an der rechten unteren Ecke, also auf der Shunt-Seite. Bei dir lag der BMS-IC bei
  X ≈ 100, der Shunt links: rund 48 mm Weg vom Shunt zum IC.
- **Hochstrompfad als Kupferflächen in einer Linie:** J14.1 (BAT−) → R_SNS1 → Q_DSG1 → Q_CHG1 (gemeinsamer Drain) →
  Systemmasse über vier 0,8-mm-Vias direkt neben den Source-Pins von Q_CHG1. Die FETs stehen als Säule unter dem Shunt.
- **SRP/SRN unter dem Gehäuse (Punkt 1):** Die beiden Messleitungen gehen von den Innenenden der Pins 10 und 11 als
  Paar unter dem IC-Körper zur rechten Stirnseite und direkt in C_SNS1 (3 mm vom Pin) und die Filterwiderstände
  R_SRP1/R_SRN1. Dadurch kreuzen sie DSG (Pin 12) nicht, und DSG läuft ohne Via nach unten zum FET. Leitungen unter
  einem TSSOP-Körper sind üblich (Lötstopplack, Abstand zu den Pads 0,25 mm).
- **Kelvin-Abgriffe** an den Innenkanten der Shunt-Pads, nicht aus den Flächen: SRP vom BAT−-Pad (oben) unter dem
  Shunt-Körper hindurch zu R_SRP1, SRN von der Innenkante des SNS_N-Pads zu R_SRN1. Die SNS_N-Fläche ist an dieser
  Ecke zurückgenommen, damit der Abgriff nicht in der Stromfläche liegt.
- **Zellfilter direkt an den Pins (Punkt 2):** VC3…VC0 laufen von den Pins senkrecht in vier Spalten im 1,5-mm-Raster
  nach unten. C_IN2 und C_IN4 sitzen 1,9 mm unter den Pins, C_IN3 eine Reihe tiefer, darunter R_IN1…R_IN4. Die drei
  VC3-Pins (bei 3S sind VC5/VC4 mit VC3 verbunden) sind direkt an den Pin-Enden gebrückt.
- **Zellabgriffe ohne Kreuzung:** J15 liegt oben, die VC-Pins unten und in umgekehrter Reihenfolge (J15: B−, B1, B2,
  B+ von links; IC: VC3, VC2, VC1, VC0 von links). Die vier Abgriffe laufen deshalb auf B.Cu ineinander geschachtelt
  rechts um den IC herum und kommen von rechts zu ihren Vias an den R_IN-Pads (VC0 innen, VC3 außen). Je Abgriff genau
  ein Via, keine Kreuzung; die gefilterte Seite liegt ganz auf F.Cu.
- **Lokale VSS-Masse (Punkt 3):** Unter dem IC-Körper liegt eine kleine BAT−-Fläche auf F.Cu, an die alle VSS-Pins
  (9, 16, 20, 23, 24) direkt gehen. C_VDD1 ist über die linke Stirnseite angebunden, C_AVDD1 über ein Via und 5 mm
  B.Cu, R_OCD1 und der NTC-Rückleiter über Pin 16. Die Insel hat **genau eine** Verbindung zu BAT−: eine eigene
  Leitung zur Innenkante des BAT−-Pads von R_SNS1 – das ist der gemeinsame Punkt aus Bild 12-1. Darüber fließt nur der
  Ruhestrom des IC.
- **Obere Pinreihe ohne Kreuzung:** R_HIB1, R_TSPU1, R_OCD1 und R_LD1 stehen in einer Reihe in der Reihenfolge der
  Pins (PRES, VTB, TS, OCDP, VSS, LD); TS geht durch eine Lücke zwischen R_TSPU1 und R_OCD1 nach oben und von oben in
  R_TSPU1. TS und der Rückleiter laufen als Paar zu J_NTC_BMS1. R_CHG1 sitzt direkt neben CHG (Pin 13).
- **VDD:** C_VDD1 1,5 mm neben Pin 1, R_VDD1 direkt daneben. BAT+ kommt von J14.2 auf B.Cu oberhalb von J15.
- **Gate-Netz am FET (Punkt 5):** R_DSG1 direkt vor dem Gate von Q_DSG1, R_GSD1 zwischen Gate und Source am FET,
  Prüfpunkt TP8 daneben. Das CHG-Gate läuft auf B.Cu entlang der FET-Säule zu Q_CHG1, R_GSC1/R_GSC2 und TP9.
- **Kompromiss:** Die Kelvin-Leitungen am Shunt sind nicht gleich lang (SRN ≈ 1,5 mm, SRP ≈ 6 mm), weil das BAT−-Pad
  oben und das SNS_N-Pad unten liegt. Ab den Filterwiderständen laufen SRP und SRN als Paar. Beide Leitungen führen
  keinen Strom (nur Eingangsströme im nA-Bereich), deshalb ist der Längenunterschied für die Messung ohne Bedeutung.

### 4.2 Akku-Plus-Pfad und Strommessung INA226

Datenblatt INA226 8.4.1: IN+ und IN− als Kelvin-(Vierleiter-)Anschluss an den Shunt; Bypass-Kondensator so nah wie
möglich an VS und GND.

- **Pfad als eine Linie:** J14.2 → F_BAT1 (direkt am Stecker) → R_INA1 (20 mΩ) → Q_BAT1, alles Flächen auf F.Cu.
- **INA226 direkt unter dem Shunt** (U_INA1 um 90° gedreht): IN+ und IN− gehen senkrecht in die Innenkanten der
  Shunt-Pads, Länge 0,9 bzw. 2,5 mm, VBUS hängt ohne Strom an IN−. Bei dir 8,5 mm Abstand Shunt–IC.
- **GND-Pin 7** mit eigener Via unter dem Gehäuse, **C_INA1** 2,5 mm vom VS-Pin.

### 4.3 Eingang und Power-Path (BQ24133-Eingangsseite)

- **VIN_F über eine Ebene:** F1 → TVS → Innenlage 2 (VIN_F-Streifen, 32 × 8 mm, 4 + 2 Vias 0,8/0,4) → Drain von Q_AC1.
  Auf F.Cu und B.Cu ist links unten dadurch kein Leistungsweg im Weg.
- **C_IN1 (100 µF) über einen Ebenen-„Finger“** in Innenlage 2 bis unter den Elko: niederinduktiv angebunden, keine
  lange Leiterbahn.
- **VIN_ADP** von der Klemme J3 über eine Fläche direkt zu F1. Bei dir lief VIN_ADP 165 mm über die Platine zu R1
  am Pico; hier sitzt R1 (oberer Widerstand des VIN_SENSE-Teilers) an J3, wie im Finalcheck unter B empfohlen.
- **ACP-Kelvin:** Abgriff zwischen den Pads von R_AC1 (Via unter dem Widerstandskörper), dann auf B.Cu zum
  Filterkondensator-Paar C_ACPN1/C_ACP1 am Lader und von dort zum ACP-Pin.
- **Kompromiss ACN:** ACN (Pin 5) geht über eine eigene Via auf die VSYS_PP-Ebene direkt neben PVCC, also nicht als
  Kelvin-Leitung zu R_AC1. Wie bei dir; die Eingangsstrombegrenzung setzt dadurch etwas früher ein (sichere Richtung).

### 4.4 Lader BQ24133 (Datenblatt 12.1, Prioritätenliste)

| Nr. | Regel | ALT |
|---|---|---|
| 1 | Eingangskondensator dicht an PVCC und Masse, gleiche Lage | C_PV1 2,5 mm am PVCC-Pin, PVCC-Fläche auf F.Cu. Masse über Via auf In1 (0,2 mm unter F.Cu) und die Thermal-Vias zurück – PVCC und PGND liegen im RGY-Gehäuse auf gegenüberliegenden Seiten der SW-Pins, eine Verbindung auf F.Cu ginge nur zwischen den SW-Pins hindurch |
| 2 | Spule dicht an SW, kleine SW-Fläche, nicht auf mehreren Lagen | SW-Fläche nur auf F.Cu, ≈ 14 mm²; nichts Fremdes unter der Spule auf F.Cu (DRC-Regel) |
| 3 | Ladeshunt direkt an der Spule; Messleitungen als Paar auf **einer** Lage, nicht durch Hochstrom; Filter am IC | R_SR1 direkt an L_CHG1; Kelvin-Vias zwischen den Shunt-Pads, Paar auf B.Cu im Abstand 0,7 mm bis zum Filterblock C_SRPN1/C_SRP1/C_SRN1 neben den Pins 15/16 |
| 4 | Ausgangskondensator am Shunt-Ausgang | C_OUT1/C_OUT2 am Pad 2 von R_SR1 in der Ausgangsfläche |
| 5 | Masse von Aus- und Eingangskondensator auf gleichem Kupfer | beide über eigene Vias auf die durchgehende In1-Masse |
| 6 | Analog- und Leistungsmasse getrennt, Sternpunkt unter dem Thermal-Pad | PGND-Pins 22/23 direkt aufs Thermal-Pad, Analogteile (C_VREF1, R_ISET2, C_AVCC1, C_TTC1) mit eigenen Vias. Keine getrennte Analogfläche – Kompromiss, weil In1 durchgehend Masse ist |
| 7 | Thermal-Pad mit genug Vias | 6 Thermal-Vias im Footprint |
| 8 | Entkopplung direkt an den Pins | C_BTST1 1,5 mm, C_REGN1 3,1 mm, C_VREF1 1,6 mm, C_AVCC1 4,1 mm (bei dir 3,8 / 3,2 / 9,3 / 7,6 mm) |
| 9 | Genug Vias für den Strompfad | Leistungsflächen auf F.Cu, Übergänge in die Innenlagen mit 0,8/0,4-mm-Vias: VIN_F 4 an der TVS + 2 am Eingangs-FET, VSYS_PP 3, VSYS_SW 3, Akku-Minus 4 |

- **Lage:** Der IC sitzt mittig zwischen Eingangsseite (links) und Ausgangs-/Filterseite (rechts), die Spule L_CHG1
  direkt über den SW-Pins. Links daneben ist seit dem Wegfall von H5 Platz für die Auffächerung.
- **Auffächerung links (0,5-mm-Raster):** Zwischen 0,5-mm-Pins passt keine 0,6-mm-Via. Die Pins laufen deshalb
  zuerst auseinander und enden in einer schräg versetzten **Via-Treppe**; TTC bleibt auf F.Cu bis zu C_TTC1. Jede
  Leitung hält 0,2 mm zur Via daneben. AVCC (Pin 4) geht oben heraus direkt zum RC-Filter C_AVCC1/R_AVCC1.
- **Rechte Seite – das Nadelöhr des ganzen Layouts:** Zwischen REGN (Pin 20) und SRP (Pin 16) liegen BATDRV, OVPSET
  und ACSET im 0,5-mm-Raster; dort passt kein einziges Via, und über ihnen stehen C_BTST1/C_REGN1 direkt an den Pins
  (Datenblatt Punkt 8). Gelöst so:
  - **Teiler nicht gemischt:** Beide OVPSET-Widerstände (R_OVP1 von VIN_F, R_OVP2 nach GND) stehen nebeneinander
    rechts von C_REGN1, OVPSET läuft direkt vom Pin auf F.Cu hinein; VIN_F kommt von rechts zwischen den Pads von
    R_OVP2 hindurch. Beide ACSET-Widerstände (R_ACSET1 von VREF, R_ACSET2 nach GND) stehen nebeneinander über C_BTST1,
    ACSET kommt über ein Via am Ende der Pinreihe und B.Cu, VREF über ein Via direkt neben Pin 14 und B.Cu.
  - **BATDRV** läuft auf F.Cu durch die 0,65-mm-Gasse zwischen C_REGN1 und R_OVP1 nach oben, dann auf B.Cu unter der
    Spule (In1 schirmt) zum BATFET-Widerstand R_BATDRV1.
  - **CHG_STAT und TS** (Pins 9/10, links) kommen schräg unter dem IC durch. CHG_STAT wechselt rechts neben der Spule
    für 4 mm auf F.Cu, damit BATDRV und TS auf B.Cu darunter durchlaufen; TS läuft danach unter der Spule zu J_NTC1.
  - Damit bleibt kein Kreuzungsproblem, und alle drei Teiler-Knoten sind kurz und weit weg vom Schaltknoten.
- **Filterblock SRP/SRN:** C_SRPN1, C_SRP1 und C_SRN1 neben den Pins 15/16. Die Kelvin-Vias vom Ladeshunt gehen
  senkrecht in den Filterblock, gerade Stege verbinden die Kondensatorpads (SRP: C_SRPN1–C_SRP1, VBAT_CHG:
  C_SRPN1–C_SRN1).
- ISET und VREF gehen nach unten zu C_VREF1/R_ISET2/R_ISET1.

### 4.5 Leistungsknoten BATFET Q_BAT1 und Schalter Q_SW1

- Q_BAT1 und Q_SW1 teilen sich eine VSYS_PP-Fläche (Source an Source). Bei dir lag der Schalter bei X ≈ 140, VSYS
  lief dadurch hin und zurück.
- VSYS_SW (Drain von Q_SW1) als Fläche mit drei 0,8-mm-Vias in die VSYS_SW-Ebene (In2), die TMC und 5-V-Regler
  versorgt.

### 4.6 5-V-Regler TPS54302 (unter dem TMC-Modul)

Datenblatt 7.4 (Layout Guidelines):
- Eingangskondensator dicht an VIN und GND: C4 1,7 mm vom VIN-Pin, Schleife ≈ 2,7 mm².
- SW kurz: SW-Pin → L1 1,3 mm Leitung 0,6 mm.
- Getrennter VOUT-Weg zum oberen FB-Widerstand: eigene Messleitung vom Ausgangskondensator C_5V1 auf B.Cu zu
  R6/C_FF1; In1 und In2 liegen dazwischen und schirmen sie vom Schaltknoten auf F.Cu ab.
- FB-Knoten so klein wie möglich: R7/R6/C_FF1 direkt unter dem FB-Pin, FB-Netz 5,2 mm (bei dir 25,8 mm).
- Kelvin zu GND für den FB-Teiler: R7 an eigener GND-Via neben dem IC.
- Kein Schaltstrom unter dem IC; fremde Leitungen ≥ 1 mm vom SW-Knoten (DRC-Regel).

### 4.7 TMC2209 und Motorleitungen

- Modul um 180° gedreht: Logikreihe (STEP, DIR, EN, UART) zeigt zu HX711 und Pico, VM liegt vorn beim Schalter.
- Motorleitungen THT zu THT ganz auf B.Cu (keine Vias), paarweise geschachtelt ohne Kreuzung, 0,6 mm.
- **Nachteil:** Die Motorleitungen sind mit 38–44 mm länger als bei dir (15–27 mm), weil J9 und die Motorpins jetzt auf
  verschiedenen Seiten liegen. Die Spulenpaare laufen dafür nebeneinander (kleine Schleife).

### 4.8 HX711 und Wägezelle

- J1 (Wägezelle) direkt über J10 (HX711-Eingang): E+/E−/A+/A− je 5,5 mm gerade auf F.Cu. Bei dir 17–34 mm.

### 4.9 Logik

- Pico-Antennenende frei (Sperrfläche X 113,9–125 zwischen den Leisten, alle Lagen).
- Sperrkreise 3 mm um alle Schraubendome H1–H4 (Schraubenkopf/Dom), alle Lagen. H5 entfällt.
- TCA9555 (Datenblatt 12.1): C_EXP1 1,5 mm vom VCC-Pin, Masse- und Versorgungsanschlüsse mit Vias direkt neben
  dem Pad in die Innenlagen.

## 5. Kennzahlen im Vergleich

Abstände Pad-Mitte zu Pad-Mitte, Schleifenflächen als Hülle um die Pad-Mitten (grobe, aber vergleichbare Maße).

| Größe | dein Layout | ALT |
|---|---|---|
| Vias | 627 | 347 |
| Leiterbahnlänge gesamt | 6065 mm | 4795 mm |
| … davon F.Cu | 3563 mm | 2140 mm |
| … davon B.Cu | 1644 mm | 2588 mm |
| … davon In2 (PWR) | 858 mm | 67 mm |
| **Entkopplung** (Kondensator → Pin) | | |
| C_PV1 -> PVCC (U_CHG1.2) | 3,22 mm | 2,51 mm |
| C_AVCC1 -> AVCC (U_CHG1.4) | 7,56 mm | 4,13 mm |
| C_VREF1 -> VREF (U_CHG1.12) | 9,33 mm | 1,61 mm |
| C_REGN1 -> REGN (U_CHG1.20) | 3,23 mm | 3,12 mm |
| C_BTST1 -> BTST (U_CHG1.21) | 3,76 mm | 1,53 mm |
| C_SRPN1 -> SRP (U_CHG1.16) | 12,0 mm | 6,13 mm |
| C_ACPN1 -> ACP (U_CHG1.6) | 6,10 mm | 6,12 mm |
| C4 -> VIN (U1.3) | 2,58 mm | 1,69 mm |
| C6 -> BOOT (U1.6) | 1,79 mm | 1,60 mm |
| C_INA1 -> VS (U_INA1.6) | 3,63 mm | 2,46 mm |
| C_VDD1 -> VDD (U_BMS1.1) | 2,91 mm | 1,36 mm |
| C_AVDD1 -> AVDD (U_BMS1.2) | 2,67 mm | 1,99 mm |
| C_SNS1 -> SRP (U_BMS1.10) | 3,96 mm | 3,70 mm |
| C_IN2 -> VC2 (U_BMS1.6) | 9,39 mm | 1,94 mm |
| C_IN3 -> VC1 (U_BMS1.7) | 10,6 mm | 3,49 mm |
| C_IN4 -> VC0 (U_BMS1.8) | 12,6 mm | 2,51 mm |
| C_EXP1 -> VCC (U_EXP1.24) | 2,19 mm | 1,50 mm |
| **Schleifenflächen** | | |
| TPS54302 Eingang C4-VIN-GND | 3,30 mm² | 2,70 mm² |
| TPS54302 Ausgang SW-L1-C5-GND | 39,1 mm² | 23,1 mm² |
| BQ24133 Eingang C_PV1-PVCC-PGND | 1,30 mm² | 4,70 mm² |
| BQ24133 Ausgang SW-L-R_SR-C_OUT1 | 94,9 mm² | 60,8 mm² |
| **Shunt → IC** (Luftlinie) | | |
| R_SR1 -> U_CHG1 SRP/SRN | 13,8 mm | 12,2 mm |
| R_AC1 -> U_CHG1 ACP | 7,87 mm | 19,7 mm |
| R_INA1 -> U_INA1 IN+ | 8,51 mm | 2,32 mm |
| R_SNS1 -> U_BMS1 SRP | 48,1 mm | 11,5 mm |
| **Leitungslängen** (Summe je Netz) | | |
| `/StepDown/EN_5V` | 6,80 mm | 8,10 mm |
| `Net-(U1-FB)` | 25,8 mm | 5,20 mm |
| `VIN_ADP` | 165,2 mm | 10,8 mm |
| `/VIN_SENSE` | 5,20 mm | 158,7 mm |
| `/E+` | 17,4 mm | 5,50 mm |
| `/E-` | 22,9 mm | 5,50 mm |
| `/A+` | 34,0 mm | 5,60 mm |
| `/A-` | 28,5 mm | 5,60 mm |
| `/A1` | 17,8 mm | 41,8 mm |
| `/A2` | 14,5 mm | 43,8 mm |
| `/B1` | 21,4 mm | 39,8 mm |
| `/B2` | 26,8 mm | 37,7 mm |
| `I2C_SDA` | 102,3 mm | 97,8 mm |
| `I2C_SCL` | 98,0 mm | 125,3 mm |
| `/HX_SCK` | 58,2 mm | 71,9 mm |
| `/HX_DOUT` | 53,5 mm | 70,3 mm |
| `/TFT_SCK` | 82,2 mm | 99,2 mm |
| `/TFT_MOSI` | 96,2 mm | 118,8 mm |
| `Net-(U_BMS1-SRP)` | 6,00 mm | 5,80 mm |
| `Net-(U_BMS1-SRN)` | 5,70 mm | 4,70 mm |
| `Net-(U_CHG1-ACDRV)` | 14,5 mm | 33,4 mm |
| `Net-(U_CHG1-CMSRC)` | 15,1 mm | 37,0 mm |
| `Net-(U_CHG1-~{BATDRV})` | 43,3 mm | 42,3 mm |
| `CHG_STAT` | 159,6 mm | 55,5 mm |
| `Net-(J_NTC1-Pin_1)` | 32,1 mm | 45,6 mm |

## 6. Was mir in deinem Layout aufgefallen ist

Unabhängig davon, welches Layout du bestellst. Erst die Punkte, die im Finalcheck vom 17.10. noch nicht stehen:

1. **Pico-Antennenbereich belegt.** In der Sperrfläche aus Anleitung 13 (X 113–124, Y 12,5–33,5, alle Lagen) liegen
   141 Kupferelemente sowie U_FRAM1, R_S1, R_S3 und C_F3. Kupfer und Bauteile direkt am Antennenende verstimmen die
   Antenne des Pico W und kosten WLAN-Reichweite. ALT hält X 113,9–125 zwischen den Leisten auf allen Lagen frei.
2. **5-V-Regler unter dem HX711.** U1 und L1 sitzen unter dem HX711-Modul (J10/J11). Der Schaltknoten (400 kHz,
   steile Flanken) liegt damit direkt unter dem 24-Bit-Wandler. In ALT sitzt der Regler unter dem TMC-Modul, das
   selbst schaltet und unempfindlich ist.
3. **JP_ALM1 in einer zu niedrigen Höhenzone.** Jumper brauchen nach Anleitung 13 eine Zone ≥ 12 mm; JP_ALM1 steht
   bei (119,5 | 54,1) in der 9-mm-Zone.
4. **Lader-Kondensatoren weit vom Pin.** C_VREF1 9,3 mm und C_SRPN1 12,0 mm von ihren Pins (BQ24133-Datenblatt 12.1,
   Punkte 3 und 8). C_AVCC1 (7,6 mm) steht schon im Finalcheck.
5. **Akkuschutz weit vom Shunt.** U_BMS1 sitzt 48 mm vom Shunt R_SNS1, die SRP/SRN-Leitungen laufen entsprechend weit
   über die Platine (BQ77915-Datenblatt 12.1 Punkt 1 und Bild 12-1).
6. **Wägezelle J1 → HX711** 17–34 mm statt 5,5 mm.
7. **Kupfer nah an den Schraubenlöchern** (Hinweis): Bei H2–H5 liegt Kupfer schon 2,1–2,9 mm vom Lochmittelpunkt.
   Dein Schraubenkopf (Ø 3,5) reicht bis 1,75 mm, das passt. Drückt aber ein Dom oder eine Scheibe auf die Platine,
   liegt er auf Leiterbahnen. ALT hält 3 mm Radius auf allen Lagen frei.

Schon im Finalcheck, in ALT umgesetzt:
- **B8 Netzklasse VIN_F** (Muster `/Charge_PowerPath/VIN_F`, das Netz heißt `VIN_F`): In deiner Projektdatei noch
  offen, in ALT korrigiert.
- **R1 an J3** statt VIN_ADP 165 mm quer über die Platine; **FB-Leitung** des 5-V-Wandlers kurz (5,2 statt 25,8 mm
  Leitungslänge); **C_AVCC1** 4,1 statt 7,6 mm vom Pin; **B1–B4** (Siebdruck) und **B7** (DRC-Regeln in der Regeldatei).

## 7. Kompromisse und offene Punkte in ALT

- **Stecker an anderen Stellen** (Abschnitt 8). Das Gehäuse müsste angepasst werden – der größte Nachteil von ALT.
- **Motorleitungen länger:** 38–44 mm statt 15–27 mm. Sie laufen dafür paarweise nebeneinander auf B.Cu ohne Via.
- **ACN des Laders nicht als Kelvin-Leitung** zu R_AC1, sondern über ein eigenes Via auf die VSYS_PP-Fläche neben
  PVCC (wie bei dir). Die Eingangsstrombegrenzung setzt dadurch etwas früher ein, also in der sicheren Richtung.
- **C_PV1 (Lader-Eingang)**: Der Masseanschluss geht über ein Via auf In1, nicht auf derselben Lage zu PGND
  (Datenblatt 12.1 Punkt 1). Im RGY-Gehäuse liegen PVCC und PGND auf gegenüberliegenden Seiten der SW-Pins; eine
  Verbindung auf F.Cu ginge nur zwischen den SW-Pins hindurch.
- **Abstand zum Lader-Schaltknoten 0,6 mm** statt 1,0 mm wie beim 5-V-Regler, weil die Teiler für ACSET/OVPSET und
  die SRP/SRN-Filter direkt am IC sitzen müssen.
- **Kelvin-Leitungen am Akku-Shunt ungleich lang** (siehe 4.1).
- **Autorouter-Leitungen:** 73 Netze hat mein Router ganz verlegt, bei 14 weiteren hat er handgeroutete
  Anfänge (Auffächerungen an Fine-Pitch-ICs) verbunden. Alle Leitungen sind danach auf 0°/45°/90° umgebaut (siehe
  Abschnitt 2, Schritt 4). Wo es eng ist, bleiben Umwege; die längsten: `/TFT_DC` 162 mm, `/VIN_SENSE` 159 mm, `KEY_ROW0` 143 mm, `KEY_ROW1` 127 mm, `Net-(U_PWR1-~{EN})` 125 mm.
- **Breiten:** Signale 0,2 mm, Leistungswege als Flächen bzw. 0,5–1,0 mm. Die +5V-Versorgung des Pico (über D1)
  läuft als 0,25-mm-Leitung rund 95 mm von der +5V-Ebene über R_CH1 und Q_PF1 nach rechts (≈ 0,2 Ω, bei 0,4 A
  Spitzenstrom ≈ 0,08 V Abfall); der Pico regelt VSYS selbst (1,8–5,5 V), das ist unkritisch, aber kein Musterweg.
- **Eingangsstrom-Messung:** R_AC1 sitzt rund 20 mm vom Lader (bei dir knapp 8 mm). ACP läuft als einzelne
  Messleitung über B.Cu und wird am IC von C_ACP1/C_ACPN1 gefiltert; für die Strombegrenzung (keine Regelschleife
  mit Schaltfrequenz) reicht das.
- **Lötzugang der Handlötteile:** R_SNS1 und Q_DSG1 haben nur etwa 0,5 mm Pad-Abstand zu den 0603-Teilen daneben
  (R_SRP1/R_SRN1 bzw. R_DSG1/R_GSD1), TP8 hält 0,56 mm Courtyard-Abstand zu Q_CHG1. Mit feiner Spitze gut machbar,
  aber enger als die 0,6 mm, die ich sonst für Handlötteile einhalte.
- **Siebdruck:** Bezeichner sind automatisch verschoben; für J_NTC_BMS1, R_AC1 und J15 war kein ganz freier Platz, die Bezeichner berühren dort anderen Siebdruck; der Wert-Text von TP8 („Gate Q_DSG1“) steht auf F.Fab statt im Siebdruck. Einmal im 3D-Viewer ansehen.

## 8. Was im Gehäuse und CAD nachzuziehen wäre

Stecker und Bedienteile, die in ALT an anderer Stelle stehen (Mitte des Footprints, CAD-Maße):

| Teil | Funktion | dein Layout (X, Y) | ALT (X, Y) | Drehung |
|---|---|---|---|---|
| J1 | Wägezelle | 115,9; 40,1 | 102,5; 39,3 | +180° |
| J2 | Display | 87,3; 1,0 | 60,2; 7,5 | +180° |
| J3 | Netzteil (Klemme) | 18,0; 2,0 | 18,0; 1,5 | – |
| J4 | Endschalter links | 134,7; 40,1 | 115,0; 39,3 | +180° |
| J5 | Endschalter rechts | 143,5; 40,1 | 124,5; 39,3 | +180° |
| J6 | Spritzenflansch-Schalter | 152,5; 40,1 | 134,0; 39,3 | +180° |
| J7 | Servo | 66,7; 39,0 | 57,6; 40,3 | +180° |
| J8 | Bedienfeld (Tasten) | 115,8; 1,0 | 93,4; 7,5 | +180° |
| J9 | Motor | 80,3; 39,0 | 79,9; 40,3 | +180° |
| J12 | TMC2209-Modul (Leiste links) | 72,9; 32,8 | 85,6; 15,0 | +180° |
| J13 | TMC2209-Modul (Leiste rechts) | 85,6; 32,8 | 72,9; 15,0 | +180° |
| J14 | Akku XT30 | 46,4; 8,1 | 43,2; 8,2 | – |
| J15 | Balancer | 32,8; 8,6 | 29,0; 8,2 | – |
| J_NTC1 | NTC Lader | 63,7; -4,5 | 83,8; 7,5 | +180° |
| J_NTC_BMS1 | NTC Akkuschutz | 96,2; 39,0 | 15,8; 8,6 | +180° |
| J_PWR1 | Ein/Aus-Taster | 159,0; 0,9 | 157,4; 0,9 | – |
| SW_RST1 | Reset-Taster | 156,4; 8,0 | 140,5; -8,8 | +180° |
| BZ_ALM1 | Alarm-Summer | 102,5; 48,2 | 139,2; 50,0 | – |
| F1 | Sicherung Netzteil | 17,9; 8,0 | 17,6; -11,4 | – |
| F_BAT1 | Sicherung Akku | 56,9; 11,5 | 53,7; 4,0 | +180° |
| F_SERVO1 | Sicherung Servo | 61,3; 46,0 | 60,4; 46,4 | – |
| JP_ALM1 | Jumper Alarm | 119,5; 54,1 | 118,5; -2,6 | – |
| JP_AUTOON1 | Jumper Auto-Ein | 129,1; -2,3 | 158,2; -4,0 | +180° |
| JP_WDT1 | Jumper Watchdog | 120,7; -2,3 | 139,5; -2,3 | – |

Gleich geblieben: Pico A1, HX711-Leisten J10/J11, Löcher H1–H4, Umriss. Die Höhenzonen sind eingehalten
(geprüft mit den Bauteilhöhen aus den 3D-Modellen).

**H5 entfällt.** Im CAD geht das ohne Handarbeit: STEP aus `…_ALT.kicad_pcb` exportieren (Befehl im Kopf von
`Platine_v2_STEP_Import`), das Makro ausführen – es schreibt `pcb/models/platine_v2_loecher.json` mit vier Löchern,
und `D01_Korrektur_3` entfernt den Dom H5 beim nächsten Lauf selbst. Unter dem Tastenträger des Pults (dort lagen H4 und H5)
bleibt dann nur H4; sollte sich die Platine beim Drücken der Tasten durchbiegen, wäre eine einfache Stütze ohne
Schraube (Dom ohne Loch) an der Stelle von H5 die Abhilfe – auf ALT liegt dort unten nur Lötstopplack über
Leiterbahnen.

## 9. Vergleichen und übernehmen

- **Ansehen:** In KiCad `pump_carrier_pcb_ALT.kicad_pro` öffnen (die Platine lässt sich ohne Schaltplan ansehen)
  oder im PCB-Editor über Datei → Öffnen die `…_ALT.kicad_pcb` laden. Ansicht → 3D-Viewer für die Höhen.
- **Einzelne Ideen übernehmen** geht auch ohne ALT als Ganzes, zum Beispiel:
  1. Netzklasse VIN_F korrigieren (Finalcheck B8).
  2. Pico-Antennenbereich räumen, JP_ALM1 umsetzen.
  3. R1 an J3 (VIN_SENSE statt VIN_ADP über die Platine).
  4. Lader-Kondensatoren C_VREF1, C_AVCC1, C_SRPN1 an die Pins.
  5. 5-V-Regler weg vom HX711.
- **ALT als Ganzes übernehmen:** deine Platine sichern, dann `…_ALT.kicad_pcb` als `pump_carrier_pcb.kicad_pcb`
  speichern, die Regeldatei `…_ALT.kicad_dru` übernehmen und in deiner Projektdatei das Netzklassen-Muster VIN_F
  korrigieren (B8). Danach:
  1. DRC mit neu gefüllten Flächen (bei mir 0 Fehler, 0 offene Verbindungen; Warnungen siehe Abschnitt 1).
  2. Gehäuse an die neuen Steckerpositionen anpassen, `Platine_v2_STEP_Import` neu prüfen.
  3. Fertigungsdaten wie im Finalcheck A2/A3 erzeugen. Die Bestückungsmerkmale (65 Teile „nicht in
     Bestückungsdateien“, 22 „nicht in Stückliste“) sind wie bei dir gesetzt.
  4. Siebdruck einmal ansehen (Bezeichner sind automatisch gesetzt).

## Bilder

| Datei | Inhalt |
|---|---|
| `ALT_2026-10-18_F_Cu.png` | Oberseite: Flächen, Leiterbahnen, Vias |
| `ALT_2026-10-18_B_Cu.png` | Unterseite |
| `ALT_2026-10-18_In2.png` | Innenlage 2 mit den Versorgungsflächen |
| `ALT_2026-10-18_Lader.png` | Lader BQ24133 mit der neu geordneten rechten Seite |
| `ALT_2026-10-18_BMS.png` | Akkuschutz BQ77915 |
| `ALT_2026-10-18_Knoten.png` | Eingang, INA226, BATFET und Schalter |
| `ALT_2026-10-18_5V.png` | 5-V-Regler und Motorleitungen |
| `ALT_2026-10-18_Platzierung_Nutzer.png` / `…_Platzierung_ALT.png` | Platzierung im Vergleich (nur Pads und Courtyards) |

## Nachtrag: Masse-Stitching (18.10.)

Auf F.Cu und B.Cu gab es schon Massefüllungen (je ca. 50 % der Fläche), aber viele Stücke hingen nur an 0–2 Vias an In1.
Ergänzt: 129 GND-Vias (Ø 0,6 / 0,3 mm), 37 im 5-mm-Raster, 92 zur Nachfüllung dort, wo noch Fläche weiter als 3,6 mm vom
nächsten Masseanschluss lag. Gesperrt blieben Pico-Antenne, Löcher, Spulenbereiche, Schaltknoten, Pads, Siebdruck und
Leistungsflächen auf In2 (dort nur mit 2 mm Abstand zum Rand). Anteil Füllung ohne Anschluss in Reichweite: 63 % → 22 %;
der Rest sind schmale Streifen ohne erlaubten Via-Platz. DRC: 0 Fehler, 0 nicht verbunden (Warnungen unverändert).
Nicht gefüllt wird eine Fläche, die KiCad als Insel entfernt (Inselmodus „immer“): F 670 mm², B 808 mm².
