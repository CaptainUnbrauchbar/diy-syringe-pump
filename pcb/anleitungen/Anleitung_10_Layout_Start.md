# Anleitung 10: Layout neu anfangen – Einrichtung und Platzierung

Stand 13.10.2026. Der Schaltplan v2 ist fertig (Anleitungen 1–9 in `../alt/`). Das alte Layout (v1, 48 Bauteile) passt
weder zum Schaltplan noch zum Gehäuse und wird nicht weiterverwendet.

Diese Anleitung führt bis zu **fertig platzierten Bauteilen**. Das Routen folgt in Anleitung 12 (Anleitung 11 ist eine Schaltplanänderung
während der Platzierung: ein Summer, kleinere Speicher-Elkos). Die Platzierung
entscheidet über 80 % der Layoutqualität: Gut platziert routet sich fast von selbst.

> **14.10.2026: Gehäuse Flachpult – neuer Umriss, neue Löcher, neue Höhenzonen.** Die Platine ist jetzt 153 × 73,5 mm
> (X 12,5–165,5, Y −16–57,5, 9075 mm²) und reicht vorn unter Display und Tasten. Die Abschnitte 3.2–3.4 sind
> angepasst. Die Platzierungsvorschläge ab Teil 4 nennen noch die alten Zonen A/B/C (Stand 13.10.) und werden nach der
> Entscheidung zum Platzbedarf überarbeitet; bis dahin gelten die Höhen aus 3.3. Schon importierte Grafiken in Edge.Cuts
> und User.1 löschen und beide DXF neu importieren; schon platzierte Bauteile auf den neuen Umriss schieben.

Grundlagen:
- Umriss und Zonen-DXF erzeugt das FreeCAD-Makro `makros/Platine_v2_DXF.FCMacro` aus dem Modell (Stand 2, 14.10.2026):
  Umriss aus dem Platzhalter `K_Platine_v2` (Makro `Platine_v2_Platzhalter`), Höhenzonen aus allen Teilen über der
  Platine berechnet, bewegte Teile über den ganzen Weg. Nach Änderungen an Gehäuse oder Mechanik erneut ausführen.
- Passt die Platine ins Gehäuse? Der Platzhalter `K_Platine_v2` ist Teil des Modells; `Platine_v2_Platzhalter` meldet
  Überschneidungen. Draufsicht der Zonen: `../../skizzen/Platine_v2_Hoehenzonen.png`.
  (`Pruefung_Platine_v2` gehörte zum alten Umriss und liegt im Archiv `makros/alt/Stand_2026-10-14_vor_Flachpult/`.)
- Hintergrund Gehäuse: `../../docs/Vorschlag_Gehaeuse_PlanB.md` (Variante 2b), Platzfrage:
  `../berichte/Platzbedarf_Platine_v2_2026-10-14.md`.
- Schaltung und Ströme: `../Plan_Carrier_v2.md`.

---

## Teil 0 – Zwei Grundsatzentscheidungen vorab

### 0.1 Vier Lagen statt zwei (festgelegt 13.10.2026)

| | 2 Lagen | 4 Lagen |
|---|---|---|
| Masse | Fläche auf der Unterseite, wird von jeder Leitung zerschnitten | **durchgehende Massefläche innen (In1)**, ungestört |
| Schaltregler (BQ24133 1,6 MHz, TPS54302 400 kHz) | Rückstrom sucht sich Umwege, strahlt in HX711 und ADC | Rückstrom direkt unter der Leitung, kleine Schleifen |
| Routing | eng, viele Vias und Umwege | Versorgung auf In2, oben und unten nur Signale |
| Preis JLC, 5 Stück, 111 × 53,5 mm | ≈ 5–15 \$ | ≈ 10–25 \$ (vor der Bestellung im JLC-Rechner prüfen) |

**Entscheidung: 4 Lagen**, Aufbau JLC04161H-7628 (1,6 mm):

| Lage | Verwendung |
|---|---|
| F.Cu (oben) | Bauteile, Signale, kurze Leistungsflächen |
| In1.Cu | **GND, durchgehend, keine Leitungen** |
| In2.Cu | Versorgungsflächen (VSYS_SW, +5V, +3.3V) und wenige Leitungen |
| B.Cu (unten) | Signale, GND-Fläche als Füllung |

„Economic PCBA“ ist bei JLC auch für 4 Lagen möglich (geprüft 13.10.2026). Plan, DESIGN_DECISIONS und Projektdoku
sind nachgezogen.

### 0.2 Alle SMD-Teile oben

Bleibt so (Economic PCBA). THT-Teile ebenfalls oben, gelötet wird unten.

---

## Teil 1 – Vorbereitung

1. KiCad schließen.
2. Altes Layout ablegen (im Ordner `diy-syringe-pump`):
   ```
   git mv pcb/pump_carrier_pcb/pump_carrier_pcb.kicad_pcb legacy/pcb_v1/pump_carrier_pcb_v1.kicad_pcb
   git commit -m "PCB v2: altes Layout v1 nach legacy"
   ```
3. Projekt öffnen und den **Leiterplatten-Editor** starten. KiCad legt eine leere `pump_carrier_pcb.kicad_pcb` an.
   Regeln und Netzklassen stehen in der `.kicad_pro` und bleiben erhalten.

---

## Teil 2 – Platine einrichten (Datei → Platineneinstellungen)

### 2.1 Lagenaufbau

**Platinenaufbau → Physischer Aufbau:**
- Kupferlagen: **4**, Dicke 1,6 mm.
- Außen 35 µm (1 oz), innen 17,5 µm (0,5 oz). Das ist der JLC-Standard.
- Lagennamen: In1.Cu = „GND“, In2.Cu = „PWR“. Typ jeweils „Stromversorgung“.

### 2.2 Entwurfsregeln (JLC-tauglich mit Reserve)

**Entwurfsregeln → Einschränkungen:**

| Regel | Wert | JLC-Minimum |
|---|---|---|
| Mindest-Leiterbahnbreite | 0,15 mm | 0,127 mm |
| Mindestabstand | 0,15 mm | 0,127 mm |
| Kupfer zur Platinenkante | 0,5 mm | 0,3 mm |
| Via-Durchmesser / Bohrung | 0,6 / 0,3 mm | 0,45 / 0,3 mm (0,3 mm kostet nichts extra) |
| Bohrung zu Bohrung | 0,25 mm | – |
| Siebdruck: Mindesthöhe / Strich | 0,8 / 0,15 mm | 0,8 / 0,15 mm |

### 2.3 Netzklassen

**Designregeln → Netzklassen.** Das Fenster hat zwei Tabellen: oben die Klassen, unten die Zuweisungen.

**Schritt 1 – Default anpassen** (Zeile „Default“ in der oberen Tabelle):

| Spalte | Wert |
|---|---|
| Freiraum | 0,2 mm |
| Leiterbahnbreite | **0,25 mm** (statt 0,2) |
| Via-Größe / Via-Loch | 0,6 / 0,3 mm |
| µVia-Größe / µVia-Bohrung | lassen (Microvias nutzen wir nicht) |
| DP-Breite / DP-Abstand | lassen (keine Differenzpaare) |

**Schritt 2 – Klassen anlegen** (oben links **+**, Name kurz und ohne Klammern; leere Felder übernimmt KiCad von Default):

| Name | Freiraum | Leiterbahnbreite | Via-Größe | Via-Loch | Wofür |
|---|---|---|---|---|---|
| `Akku` | 0,3 | **1,5** | 0,8 | 0,4 | Akkupfad, bis 3 A, im Kurzschluss bis zur Abschaltung mehr |
| `Leistung` | 0,3 | **1,2** | 0,8 | 0,4 | Netzteil- und Systempfad, bis 2–3 A |
| `Wandler` | 0,25 | **1,0** | 0,8 | 0,4 | Schaltknoten und Spulenausgänge |
| `5V` | 0,2 | **0,8** | 0,6 | 0,3 | 5-V-Verteilung, Servos bis 2 A |
| `Motor` | 0,2 | **0,6** | 0,6 | 0,3 | Motorphasen, bis ≈ 1,5 A |

Die Klasse, die du gerade angelegt hast (im Bild „Akku (bis 3 A und Kurzschluss)“), bitte in `Akku` umbenennen
(Doppelklick auf den Namen) und die Werte eintragen. Abstimmungsprofil und Leiterplattenfarbe leer lassen.

**Schritt 3 – Zuweisungen** (untere Tabelle „Netzklassenzuweisungen“, unten links **+**, je Zeile ein Muster):

| Muster | Netzklasse |
|---|---|
| `/Battery_BMS/*` | Akku |
| `VBAT_CHG` | Akku |
| `Net-(Q_CHG1-D*` | Akku |
| `VIN_ADP` | Leistung |
| `/Charge_PowerPath/VIN_F` | Leistung |
| `/Charge_PowerPath/AC_S` | Leistung |
| `/Charge_PowerPath/ACP` | Leistung |
| `VSYS_PP` | Leistung |
| `VSYS_SW` | Leistung |
| `Net-(C_BTST1-Pad2)` | Wandler |
| `/Charge_PowerPath/SRP` | Wandler |
| `Net-(U1-SW)` | Wandler |
| `+5V` | 5V |
| `/+5V_SERVO` | 5V |
| `/PICO_VSYS` | 5V |
| `/A1` | Motor |
| `/A2` | Motor |
| `/B1` | Motor |
| `/B2` | Motor |

- **Ein Muster pro Zeile.** Kommas trennen keine Muster; `/A1, /A2` sucht ein Netz mit genau diesem Namen.
- Die Muster verstehen `*` als Platzhalter. `/Battery_BMS/*` trifft BAT_POS, BAT_F, BAT_NEG und SNS_N.
  Die Motornetze nicht als `/A?` zusammenfassen, das träfe auch `/A+` und `/A-` der Wägezelle.
- Die Vorschau rechts („passende Netze“) bleibt leer, bis die Platine in Teil 4 aus dem Schaltplan aktualisiert ist.
  Die Zuweisungen gelten trotzdem.
- **Kontrolle nach OK:** Im Leiterplatten-Editor links **Netze** öffnen (Ansicht → Fenster → Netze). In der Spalte
  „Netzklasse“ müssen die 19 Netze oben ihre Klasse zeigen. Ein Netz mit „Default“, das oben steht, hat einen
  Tippfehler im Muster.

**Hinweise:**
- **Breiten:** IPC-2221, Außenlage 1 oz, ≈ 10 °C Erwärmung: 1 A ≈ 0,3 mm, 2 A ≈ 0,75 mm, 3 A ≈ 1,25 mm.
- **Innenlagen** brauchen etwa die doppelte Breite. Leistung deshalb außen oder als Fläche führen.
- **Kleine Pads:** Die Klassenbreite gilt beim Routen als Vorgabe. An 0603-Pads (z. B. die BMS-Kondensatoren an BAT_NEG)
  die Breite kurz vor dem Pad von Hand verringern (Taste **W** schaltet durch die vordefinierten Breiten).
- **Ausnahme Messleitungen:** Die Nachbarnetze der Shunts (`/Battery_BMS/BAT_NEG` an SRP, VSYS_PP an ACN usw.) laufen
  als dünne Messleitung (0,25 mm) direkt vom Pad. Dafür beim Routen die Breite von Hand umstellen (Teil 6 Shunts).
- **GND** bekommt keine Klasse. Es läuft über die Innenlage und Flächen.

**Schritt 4 – Vordefinierte Größen** (Designregeln → Vordefinierte Größen), damit **W** und **V** beim Routen schnell
umschalten:
- Leiterbahnbreiten: 0,25 / 0,4 / 0,6 / 0,8 / 1,0 / 1,2 / 1,5
- Vias: 0,6/0,3 und 0,8/0,4

---

## Teil 3 – Umriss, Löcher, Sperrflächen

### 3.1 Koordinaten wie im CAD

Ziel: Im Editor gelten dieselben Koordinaten wie in FreeCAD (X von links, Y von vorn).

**Einstellungen → Einstellungen … → Leiterplatteneditor → Anzeigeoptionen**, Gruppe **„Ursprünge & Achsen“**:
- Ansichtsursprung: **Rasterursprung**
- X-Achse: **Erhöht sich nach rechts**
- Y-Achse: **Erhöht sich nach oben**

(Gespeichert in `%APPDATA%/kicad/10.0/pcbnew.json` als `origin_mode = 2`, `origin_invert_y_axis = true`.)

Mit dieser Einstellung liest auch der Importdialog seine Position relativ zum Rasterursprung und mit Y nach oben, genau
wie das DXF. Darum: erst den Rasterursprung setzen, dann an **0 / 0** importieren.

### 3.2 Umriss

Der Blattrahmen hängt fest an KiCads eigenem Nullpunkt (linke obere Blattecke) und bewegt sich nie. Die Platine wird
deshalb über den Rasterursprung aufs Blatt gelegt:

1. **Rasterursprung setzen:** Werkzeug **„Rasterursprung festlegen“** (Menü *Platzieren* bzw. rechte Werkzeugleiste,
   Symbol Fadenkreuz). Ins Blatt klicken, **unten links** im Rahmen (etwa 2 cm über der unteren und 2 cm rechts von der
   linken Rahmenlinie). Die genaue Stelle ist egal: Sie ist der CAD-Nullpunkt, die Platine liegt rechts daneben
   (X 12,5–165,5, Y −16–57,5; seit dem Flachpult reicht sie 16 mm unter den Nullpunkt, also den Ursprung etwa 4 cm
   über der unteren Rahmenlinie setzen).
   Findest du das Werkzeug nicht: **Einstellungen → Tastenkürzel**, nach „Rasterursprung“ suchen, eine Taste
   zuweisen.
2. **Datei → Importieren → Grafiken importieren …:** `pcb/Platine_v2_Umriss.dxf`, Lage **Edge.Cuts**, Einheit mm.
   Bei **Platzierung** nicht „Interaktive Platzierung“, sondern feste Position **X 0 / Y 0**.
3. Genauso `pcb/Platine_v2_Zonen.dxf` auf **User.1**, ebenfalls an **X 0 / Y 0** (siehe 3.3).
4. Prüfen: Maus auf die Ecke vorn links (unten links an der Platine). Die Statusleiste zeigt **X 12,5 / Y −16,0**
   (KiCad zählt Y nach unten; je nach Einstellung steht dort Y 16,0). Im Umriss sind außerdem zwei Löcher Ø8 für die
   Füße der Akkuwanne (seit 15.10.2026; das dritte Loch hinter dem Pico entfällt, dort ist jetzt Platz). Die Kerbe vorn bei X 40 (Dom v2) entfällt seit 14.10.2026 spät. Seit 15.10.2026 hat die
   Vorderkante zwei kleine Kerben 11 × 1,3 mm bei X 14,5–25,5 und 134,5–145,5 für die Haken unten am Pult (die Platine
   liegt tiefer: Unterseite Z 9,2, Oberseite Z 10,8, 3,2 mm über dem Sockel; zu lange Lötstellen unten kürzen).
   Liegt die Platine nicht im Rahmen: beide Grafiken löschen, den Rasterursprung an eine andere Stelle setzen und neu
   importieren.
5. **Drill/Place-Datei-Ursprung** (Werkzeug „Ursprungspunkt für Bohrdateien und Bauteilplatzierungsdateien setzen“,
   gleiches Menü) auf die Ecke vorn links klicken. Das ist der Nullpunkt für Bohr- und Bestückungsdateien an JLC.
6. Ecken mit R1 verrunden (Rechtsklick auf die Ecklinien → Verrunden, oder so lassen).
7. **Prüfen → DRC:** keine Meldung „Platinenumriss nicht geschlossen“.

### 3.3 Höhenzonen als Hilfslage

1. `pcb/Platine_v2_Zonen.dxf` auf **User.1** importieren, fest an **X 0 / Y 0** (3.2.3).
2. Lage umbenennen in „Hoehenzonen“ (Platineneinstellungen → Lagen).
3. Die Lage nicht drucken und nicht in die Gerberdateien übernehmen. Sie ist nur Hilfe beim Platzieren.

Die Zonen-DXF enthält Grenzlinien zwischen den Höhenstufen 0 / 1 / 1,5 / 2,5 / 4 / 6 / 9 / 12 / 16 / 20 / 25 mm und in
jeder Fläche den Text „max x mm“ (abgerundet auf die Stufe darunter, Luft 0,5 mm zu festen und 1 mm zu bewegten
Teilen schon abgezogen). Grob (Blick von oben, Front unten, Stand 15.10.2026, Platine Oberseite Z 10,8):

| Bereich | Lage (CAD, mm) | max. Bauteilhöhe |
|---|---|---|
| vorn unter dem Tastenträger | X 67–154, Y −12…−8 | **2,5 mm** (flache SMD: 0402–1206, SOT-23, SOIC) |
| Ränder des Tastenträgers | X 67–154, Y −8…−2 | nach hinten steigend 4 / 6 / 12 / 16 / 20 mm (je 1–2 mm breit) |
| vorn unter dem Display | X 12,5–64, Y −16…−12 | 6 mm, dahinter bis Y −8 steigend 9–20 mm |
| Vorderkante unter den unteren Tasten | X 64–154, Y −16…−12 | 6–16 mm (unter den Kappen 6 mm); Kerben bei X 14,5–25,5 und 134,5–145,5 |
| Streifen hinter dem Pult | X 56–163, Y −1…10 (links vom Tastenträger ab Y −8) | über 25 mm (Elkos Ø10 × 16, Stecker, Module) |
| Lasche vor dem Motor | X 12,5–56, Y −8…11,5 | über 25 mm |
| unter der Akkuwanne | X 56–165, Y 10–36 | 12 mm |
| Gasse zwischen Akkuwanne und Mitnehmer | X 54,5–158, Y 36–43 | über 25 mm (bis 13.10. Servo-Kabelschlaufe: prüfen, ob sie noch hier läuft) |
| hinten unter dem Mitnehmer | X 54,5–158, Y 43–57,5 | 9 mm |
| Pico | X 113,9–164,9, Y 12,5–33,5 | fest, darunter (zwischen den Buchsenleisten) 6 mm |
| Ecke vorn rechts | X 163–165,5, Y −5…5 | 4 mm (Federzunge des Unterteils); daneben X 155–163, Y −2…10: 16–20 mm (Magnetturm) |

Genaue Grenzen in der DXF und im Bild `../../skizzen/Platine_v2_Hoehenzonen.png`.

### 3.4 Befestigungslöcher

- **Seit 16.10.2026 fünf Löcher**, vom Nutzer beim Platzieren gesetzt (Footprint
  `MountingHole_2.2mm_M2_DIN965_Pad`), die Dome im CAD folgen ihnen (`D01_Korrektur_3`, Aliase `GP_H1_X` … `GP_H5_Y`):
  **H1 (57,34 | 27,27), H2 (155,28 | 45,71), H3 (162,85 | 7,91), H4 (127,44 | −11,90), H5 (75,47 | −11,49)**.
  Wer ein Loch in KiCad verschiebt, hinzufügt oder löscht: speichern, STEP nach `pcb/models/platine_v2.step`
  exportieren und in FreeCAD `Platine_v2_STEP_Import` ausführen; es setzt die Dome selbst (seit 17.10.2026). Bis 15.10.
  waren es vier Löcher bei
  (57,9 | 7,6), (57,9 | 49,9), (153,6 | 7,6), (153,6 | 49,9).
  Die Löcher stehen auch in `Platine_v2_Zonen.dxf` (Kreise Ø2,2 und Ø6): Footprint mittig auf den kleinen Kreis setzen.
- Referenzen H1–H4. In den Eigenschaften **„Nicht im Schaltplan“** anhaken, sonst löscht „Aus Schaltplan
  aktualisieren“ sie wieder. „Von Positionsdaten ausschließen“ und „Von Stückliste ausschließen“ bleiben angehakt
  (Vorgabe des Footprints; JLC bestückt die Löcher nicht). Dann **sperren** (Rechtsklick → Sperren).
- Um jedes Loch einen **Regelbereich (Sperrfläche) Ø 7 mm** auf **allen Kupferlagen** (oben liegt der Schraubenkopf,
  unten der Dom). KiCad zeichnet Regelbereiche nur als Vieleck, darum über einen Kreis:
  1. *Platzieren → Kreis zeichnen*, beliebige Lage (z. B. User.1). Auf die Lochmitte klicken (fängt am Pad),
     ziehen, klicken. Doppelklick auf den Kreis: Mittelpunkt = Lochmitte, **Radius 3,5 mm** (bei M2,
     `MountingHole_2.2mm_M2`, Entscheidung 13.10.2026: **Radius 3,0 mm**, Dom unten Ø6, Kopf oben Ø3,5).
  2. Für alle vier Löcher wiederholen, dann die vier Kreise markieren, Rechtsklick → **Aus Auswahl erstellen →
     Regelbereich aus Auswahl erstellen**.
  3. Im Dialog: Lagen **F.Cu, In1.Cu, In2.Cu, B.Cu**. Angehakt: **Leiterbahnen, Durchkontaktierungen, Kupferflächen**.
     **Nicht** angehakt: Pads und Bauteile (sonst meldet der DRC das Loch selbst; andere Bauteile hält schon der
     Hof des Lochs, Ø 6,9 mm, fern).
  4. Bleiben die Hilfskreise stehen: löschen. Regelbereich sperren. Wird ein Loch verschoben, den Bereich mitnehmen.

### 3.5 Pico-Antenne

- Der Pico 2 W hat seine Antenne am **USB-fernen Ende**, hier links bei X ≈ 114.
- Unter diesem Bereich (laut Pico-W-Datenblatt, Abschnitt Antenne, etwa die letzten 10 mm × 21 mm; vor dem Zeichnen dort
  nachmessen) eine Sperrfläche auf allen Lagen: keine Kupferflächen, keine Leiterbahnen.
- Auch keine hohen Bauteile direkt daneben.

---

## Teil 4 – Bauteile einlesen

1. **Werkzeuge → Leiterplatte aus Schaltplan aktualisieren** (F8):
   - „Fehlende Footprints löschen“ aus
   - „Footprints ersetzen“ an
   - „Aktualisieren“
2. Alle ≈ 195 Teile liegen als Haufen neben der Platine. Das ist normal.
3. **Ansicht → 3D-Viewer** einmal öffnen und prüfen, ob die Modelle kommen. Fehlende 3D-Modelle (z. B. BTT-Modul)
   notieren; sie werden in Teil 7 gebraucht.

**Blockweise holen (Kreuzauswahl):**
- Im Schaltplan ein Blatt öffnen, **Strg+A**.
- Im Leiterplatten-Editor sind jetzt genau dessen Footprints markiert. Mit **M** als Block auf die Platine ziehen.
- So hat jede Funktionsgruppe ihren eigenen Haufen und vermischt sich nicht.

---

## Teil 5 – Grobplatzierung: feste Teile zuerst

Reihenfolge: Was durch das Gehäuse festliegt, kommt zuerst und wird **gesperrt**.

| Schritt | Teil | Wohin | Grund |
|---|---|---|---|
| 1 | **A1 Pico** | Umriss des Pico auf User.1 (X 113,9–164,9, Y 12,5–33,5), USB nach rechts, Kante bei X ≈ 166 | USB-Fassung in D11 |
| 2 | H1–H4 | siehe 3.4 | Dome |
| 3 | **J14 XT30, J15 Balancer, J_NTC1, J_NTC_BMS1, J3 Netzteil** | links hinten (X 55–70, Y 26–43,5), Stecköffnung nach oben | Akku- und Netzteilkabel kommen dort von oben |
| 4 | **J9 Motor** | ganz links vorn (X 55–62) | Motor steht bei X ≤ 53 |
| 5 | **J2 Display, J8 Bedienfeld, J_PWR1 Ein/Aus** | Zone A vorn, unter dem Bedienfeld | kurze Kabel nach oben zum Bedienfeld |
| 6 | **J1 Wägezelle, J4/J5 Endschalter, J6 Flansch, J7 Servos** | an die Gasse (Y ≈ 36–38), Stecker nach hinten | Mechanik liegt hinten |
| 7 | **J12/J13 TMC2209** | Zone A oder B, links vom Pico (X 70–112) | siehe Hinweis unten |
| 8 | **J10/J11 HX711** | neben J1, weg vom Wandlerteil | kurze, ruhige Messleitungen |

**Hinweis TMC2209:**
- Das BTT-Modul mit Kühlkörper ist auf 8,5-mm-Buchsenleisten ≈ 20 mm hoch.
- **Zone B** (40 mm) ist nur 12,5 mm tief (Y 26–38,5). Die Buchsenreihen liegen 12,7 mm auseinander, das Modul ist 15 mm
  breit, die hintere Reihe käme in die Gasse.
- **Zone A** erlaubt nur 19 mm.
- Lösungen:
  - (a) flache Buchsenleisten 5 mm wie beim Pico (≈ 16–17 mm hoch), dann passt Zone A.
  - (b) Reihen quer zur Front in Zone B, Modul ragt mit der flachen Kante 2 mm in die Gasse.
- **Vor dem Festlegen** Modulhöhe mit Kühlkörper messen und Zone A/B im 3D-Viewer prüfen.

---

## Teil 6 – Platzierung der Funktionsblöcke

> **Ersetzt durch `Anleitung_13_Platzierung_Kleinteile.md` (15.10.2026):** Blockplan für den Flachpult-Umriss mit den
> heutigen Höhenzonen. Die Abschnitte unten nennen noch die alten Zonen A/B/C und bleiben nur zum Nachschlagen stehen.

Grundregeln für alle Blöcke:
- **Leistungsfluss als Linie:** Netzteil → Lader → VSYS → Schalter → Wandler → Verbraucher. Akku → Sicherung → Shunt →
  Power-Path. Kein Hin und Her über die Platine.
- **Entkoppelkondensatoren** direkt an den Pin. Der Weg Pin → Kondensator → GND-Via ist so kurz wie möglich, Via direkt
  am GND-Pad des Kondensators.
- **Schaltknoten** (SW von U_CHG1 und U1) klein halten, keine Messleitungen darunter oder daneben.
- **Selbst gelötete Teile** (SOIC-8-FETs, FRAM, Shunts, Polyfuses) mit ≥ 1,5 mm Abstand zu Nachbarn, damit die
  Lötspitze hinkommt.
- **Teile nur in 0°/90°**, Beschriftung lesbar von unten oder rechts.

### 6.1 Zone C hinten: Laden, Power-Path, BMS, Messung

Seit `D05_Korrektur_2` ist Zone C 17,4 mm hoch: Auch die Elkos, F_BAT1 und die Speicher-Elkos (Anleitung 11) dürfen
dorthin. Die Hinweise „nicht in C“ unten stammen aus der Zeit mit 5,4 mm und gelten nicht mehr.

Von links nach rechts, so wie der Strom fließt:

1. **Eingang:** F1 (Polyfuse 2920), D_TVS1, C_IN1 *(Elko 11 mm hoch → nicht in C, sondern links hinten bei J3)*,
   Q_AC1, Q_RB1, R_AC1.
2. **BQ24133 (U_CHG1):**
   - **Hochstromschleife** C_PV2/C_PV3/C_PV1 an PVCC (Pin 2/3) und PGND (22/23) so eng wie möglich. Das ist die
     wichtigste Schleife des Laders.
   - L_CHG1 direkt an SW (Pin 1/24), C_BTST1 zwischen BTST und SW direkt am IC.
   - R_SR1 hinter L_CHG1, C_OUT1/C_OUT2 an R_SR1.
   - Die Teiler (ISET, ACSET, OVPSET, TS, TTC) und C_REGN1/C_VREF1/C_AVCC1 auf der **ruhigen Seite** des IC (Pins 9–18),
     weg von SW.
   - Thermal-Pad: Footprint hat schon Vias. Darunter in In1 nur GND.
3. **BATFET Q_BAT1** zwischen VBAT_CHG und VSYS_PP.
4. **Akkupfad:** F_BAT1 *(eingelötet ≈ 16 mm hoch → nicht in C, sondern links hinten neben J14)* → R_INA1 → VBAT_CHG.
   U_INA1 direkt neben R_INA1.
5. **BMS (U_BMS1):**
   - R_SNS1, Q_DSG1, Q_CHG1 in einer Reihe, kurz und breit.
   - U_BMS1 daneben.
   - R_IN1–4/C_IN2–4 direkt an den VC-Pins, C_SNS1 und R_SRP1/R_SRN1 direkt an SRP/SRN.
   - **BAT_NEG-Insel:** Die Kleinteile des BMS (C_VDD1, C_AVDD1, C_IN*, R_OCD1, R_TSPU1) haben ihre Masse auf BAT_NEG,
     nicht auf GND. Diese Insel nur an **einem** Punkt mit dem batterieseitigen Pad von R_SNS1 verbinden (TI-Layoutregel 3).
6. **Q_SW1 + LTC2955** am Übergang von VSYS_PP nach VSYS_SW, nahe am Wandler.

### 6.2 5-V-Wandler (TPS54302)

- Zone B oder A, in der Nähe von Q_SW1 und der Verbraucher.
- C3, C_SDIN1, C4 direkt an VIN (Pin 3) und GND (Pin 1). Das ist die Hochstromschleife.
- L1 direkt an SW (Pin 2), C6 (BOOT) direkt zwischen Pin 6 und SW.
- C5/C7 an L1. R6/R7 nahe am FB-Pin (4). Die FB-Leitung weit weg von L1/SW.
- Hinter den Ausgangskondensatoren verteilt sich +5V: D1 zum Pico, F_SERVO1/C1 zu J7, Summer.

### 6.3 Pico-Umgebung

- R_TMCEN1, R5, R_SV1/R_SV2, Teiler R1/R2/C_VS1 und R_VB2/C_VB1 nahe an den Pico-Pins.
- **Input Management:** R_PU* an den Steckern, R_S* + C_F* direkt an den Pico-Pins.
- **Monitoring:** TCA9555, INA226-Leitungen, FRAM, Watchdog zusammen, I²C-Pull-ups R_SCL1/R_SDA1 einmal, nahe am Pico.
  U_WDT1, JP_WDT1 und **SW_RST1** nahe RUN (Pin 30); SW_RST1 von oben gut erreichbar.

### 6.4 Alarm, Summer, Jumper, Testpunkte

- C_SC1–C_SC3 (Ø 10 × 16 mm, Anleitung 11) in Zone A, B oder C (in C bleiben ≈ 0,9 mm Luft zum Mitnehmer).
- BZ_ALM1 ist seit Anleitung 11 der einzige Summer (Alarm und Meldungen): nicht unter Pico oder Modulen, dort, wo im
  Gehäuse Schall rauskommt (später mit dem CAD abstimmen).
- Merkschaltung (Q_SC1 … Q_ST1) als kleiner Block daneben.
- **Jumper** JP_ALM1, JP_AUTOON1, JP_WDT1 (8,5 mm hoch): nicht in Zone C, von oben erreichbar, Siebdruck
  „gesteckt = Betrieb“.
- **Testpunkte:** an der Leitung des Netzes, von oben mit Messspitze erreichbar. TP16/TP17 (GND) an zwei Enden,
  TP7 (BAT_NEG) neben TP16. Wert von TP16/TP17 im Schaltplan noch „VSC“ → auf „GND“ ändern.

### 6.5 Analog getrennt halten

- HX711 (J10/J11) und J1 mit Abstand ≥ 15 mm zu L_CHG1, L1 und den SW-Knoten.
- Die Leitungen E+/E−/A+/A− kurz und parallel, über durchgehender Masse.

---

## Teil 7 – Prüfen, bevor geroutet wird

1. **Ratsnest ansehen** (Luftlinien): Wenige kreuzende, kurze Linien = gute Platzierung. Lange Linien quer über die
   Platine → Bauteil verschieben oder um 90° drehen.
2. **Höhen im 3D-Viewer:**
   - Zone C darf nichts über 17,4 mm haben (X 154–158: 16 mm).
   - Gasse ≤ 3 mm.
3. **STEP-Export zum Gehäuse:**
   - **Datei → Exportieren → STEP** (mit Bauteilen).
   - In FreeCAD in eine Kopie von `Spritzenpumpe_Neuaufbau.FCStd` einsetzen, Platinenunterseite auf Z 9,2 (seit 15.10.2026,
     vorher 11,0).
   - Mitnehmer bei Kopf_Pos 0 und Hub prüfen.
   - Das geht auch über Claude (Testskript mit FreeCADCmd, Skill `spritzenpumpe-makros`).
4. **DRC** einmal laufen lassen: Es darf noch „nicht verbunden“ geben, aber keine Überlappungen von Bauteilflächen
   (Courtyard).
5. **Commit:** `git commit -am "PCB v2: Platzierung"`. Danach Anleitung 12 (Routing).

---

## Vorschau Routing (Anleitung 12)

Reihenfolge:
1. Hochstromschleifen der Wandler
2. Messleitungen der Shunts (Kelvin)
3. Akku- und Netzteilpfad als Flächen
4. GND-Durchkontaktierungen (Vias) an jedem Massepad
5. Versorgungsflächen auf In2
6. Analog (HX711)
7. Digital, I²C, SPI
8. Rest
9. Masseflächen oben/unten füllen
10. Stitching-Vias
11. DRC
12. Siebdruck (J15 „B− B1 B2 B+ (rot = B+)“, Polaritäten, Jumper)
