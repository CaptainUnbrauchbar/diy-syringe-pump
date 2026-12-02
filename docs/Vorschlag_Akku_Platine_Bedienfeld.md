# Vorschlag: Platz für Akku und Trägerplatine v2, Bedienfeld mit Ein/Aus-Taste

Stand 13.10.2026 (Claude Code). **Status: entschieden und umgesetzt** (F2, Bedienfeld B, Akkuhalter, Rückblende;
Abschnitte 6 und 7, auf einer Kopie getestet). Pico gesteckt: USB-Fassung und BOOTSEL-Finger folgen nach dem
Platinenlayout. Kabelschutz zwischen Platine und Mitnehmer: Ideen in Abschnitt 8.
Grundlage: `Spritzenpumpe_Neuaufbau.FCStd` (Stand 06.10., neues Layout 169 mm), `pcb/Plan_Carrier_v2.md`,
`pcb/alt/Anleitung_04_Power_Switch.md`. Vorgabe Akku: 105 × 20 × 17 mm, 73 g (Gens ace 3S 1100 mAh).

## 1. Ergebnis in Kürze

| Thema | Vorschlag |
|---|---|
| Akku | Wo heute das Step-down-Modul liegt: in der Bucht über Motor, D02 und Mitnehmer, längs in X. **X 14–119, Y 46–66, Z 56–73.** Neuer Halter D18 (Wanne) auf dem vorhandenen Turm von D03, gleiche 2 × M3. |
| Konflikt | Der Werkzeugweg zur vorderen Zellschraube (`D12_Korrektur_1`, Y 66, Z 60,35) läuft genau durch diese Bucht. Es gibt keine Lage für den Akku, die beide Werkzeugwege frei lässt (gerechnet). Lösung F2 (empfohlen) oder F1, Abschnitt 3.3. |
| Platine v2 | Größter Umriss **111 × 53,5 mm, 5471 mm²** (v1: 108,5 × 38 = 4123 mm², +33 %), befestigt auf den **4 vorhandenen Domen von D01** (M3-Einsätze, D01 bleibt). Drei Höhenzonen, davon ein 88 × 14 mm großer Streifen unter dem Mitnehmer nur für flache SMD-Teile. Umriss als DXF für KiCad. |
| Bedienfeld | Drei Entwürfe. Empfohlen **A „Ecktaste“**: kleine, versenkte Ein/Aus-Taste in der freien Ecke oben links im Steuerkreuz; Tastenträger größer, 8 Schrauben am Rand (deine M2 × 10 Flachkopf) und eine Längsrippe. Optional **C**: dasselbe Layout mit einer kleinen Bedienplatine statt des gedruckten Trägers. |

Bilder in `skizzen/`: `Akku_Draufsicht.png`, `Akku_Platine_Schnitte.png`, `Akku_Platine_3D_hinten.png`,
`Akku_Platine_3D_oben.png`, `Platine_v2_Umriss.png`, `Bedienfeld_Entwuerfe.png`, `Bedienfeld_Schnitte.png`.
KiCad: `pcb/Platine_v2_Umriss.dxf` (Edge.Cuts), `pcb/Platine_v2_Zonen.dxf` (Höhenzonen, Löcher, Pico, Kabelgasse).

**So wurde gerechnet:** Freiraumraster (0,5 mm) aus dem Neuaufbau mit den Gehäusehälften. Bewegte Teile (Wagen, Mutter,
Mitnehmer, Stange, Kopf) sind über den ganzen Hub verschmiert. D17, D18, Step-down, TMC2209, HX711 und der Netzschalter
sind herausgenommen, weil sie in v2 entfallen oder neu platziert werden. Die Bedienfeld-Entwürfe sind zusätzlich als
Körper im 3D-Modell gegen Deckel, Unterschale, Mulde und Displayhalter geprüft: überall mindestens 0,8 mm Luft.

## 2. Platzbilanz im Gehäuse

- Innen sind 164 × 95 × 75,5 mm. Unten liegt die Mechanik auf der Grundplatte. Vorn steht der Motor (X 3–53), dahinter
  fährt der Mitnehmer (Y 44–94, bis Z 51).
- **Oben hinten ist der größte freie Raum:** über Motor, D02 und Mitnehmer bis unter die Decke, X 3–122, Y 40–97,
  Z 52–77,5 (Bild `Akku_Draufsicht.png`). Lichte Höhe 22–26 mm. Dort liegt heute das Step-down-Modul.
- **Unten vorn liegt die Platine:** vor dem Mitnehmer und unter dem Bedienfeld (heute D17). Unter dem Mitnehmer bleiben
  6,4 mm über der Platine frei.
- Unter der Mulde vor dem Mitnehmer (Y 26–44, Z 13–68) wäre auch Platz, aber dort rollt die Servo-Kabelschlaufe, und ein
  Akku über der Platine müsste bei jeder Arbeit an der Elektronik heraus. Deshalb nicht dorthin.

## 3. Akku

### 3.1 Lage

Akku längs in X, flach (17 mm hoch): **X 14–119, Y 46–66, Z 56–73**, Anschlussleitungen an der linken Stirnseite.

| Richtung | Nachbar | Luft |
|---|---|---|
| unten | Halterboden Z 53,5–55,5 + 0,5 mm Schaumstoff; darunter Mitnehmer und Mutter (bis Z 51) | 2,5 mm unter dem Boden |
| unten | Motor (Oberseite Z 50,3), Motorstecker (Y ≤ 42,2, bis Z 55,5) | 3,2 mm bzw. 1,8 mm zur Vorderwand des Halters |
| unten links | Turm von D03 (Oberkante Z 55, X 15,8–23,8) | 1 mm (Fenster im Halterboden) |
| oben | Decke Z 77,5 | 4,5 mm |
| oben | Überlappungslippe der Deckelhälften (X 78,5–88,5, ab Z 75) | 2 mm |
| oben | M3-Köpfe des Niederhalter-Lagerbocks (X 102/118, ab Z 74,5) | 1,5 mm |
| hinten | Schwalbenschwänze der Deckelfuge (ab Y 74, Z ≥ 70,5), DC-Buchse (ab Y 81,8) | > 6 mm |
| vorn | Muldenschale | > 4 mm |
| rechts | Stütze in D12_B (ab X 124,9) | 5,9 mm (3,9 mm zur Halterwand) |

- **Aufblähen um 10 % (1,7 mm):** ist nach oben überall frei, an den M3-Köpfen bleibt kaum Rest. Ein sichtbar
  aufgeblähter LiPo wird ohnehin getauscht.
- **Gewicht:** 73 g sitzen oben hinten, die Standfestigkeit ändert sich kaum.
- **Wärme:** Der Motor liegt 5–7 mm unter dem Akku, getrennt durch den Halterboden. Den NTC des Laders (TS, lädt nur bis
  45 °C) auf die Unterseite des Akkus über dem Motor kleben, den NTC des BMS auf die Oberseite.

### 3.2 Halter (neues D18, ersetzt `D18_Modulhalter_3`)

- **Form:** Wanne aus PETG, Boden 2 mm (Z 53,5–55,5) mit Fenster über dem D03-Turm. Längswände 2 mm bis Z 63, Stirnwände,
  links ein Schlitz für Hauptleitung und Balancer. Bild: grün in `Akku_Platine_3D_hinten.png`.
- **Befestigung:** Arm auf dem Turm von D03 wie bei D18 Stand 3. Die 2 Gewindeeinsätze sind schon im Turm,
  **D03 bleibt unverändert**, Schrauben 2 × M3 × 10. Der Halter wandert beim Riemenspannen mit dem Motor in Y; das war bei
  D18 genauso.
- **Akku halten:**
  - zwei Klettbänder (10–12 mm) durch Schlitze im Boden,
  - unten 0,5–1 mm Schaumstoff (EVA oder Silikon),
  - keine scharfen Kanten, alle Innenkanten mit Fase.
- **Statik:** Der Halter hängt 100 mm frei am Turm, weil darunter der Mitnehmer fährt. Als U-Profil biegt er sich unter
  ca. 100 g (Akku und Halter) rechnerisch um 0,1 mm. Der Turm trägt dann gut 100 g statt bisher etwa 30 g.

### 3.3 Konflikt mit den Zellschrauben (`D12_Korrektur_1`)

- **Wie heute montiert wird:** Die beiden M5-Zellschrauben (Y 66 und Y 81, Z 60,35) gehen durch die Stütze in D12_B,
  durch den Arm von D04 und in die Wägezelle. Angezogen werden sie mit D12_A ab, von links: Der Innensechskant läuft in X
  von der Fuge (X 84,5) bis zur Stütze (X 124,9).
- **Wo es klemmt:** Ein 105 mm langer Akku muss in jeder Lage über X 85–105 liegen. Der Weg zur Schraube bei Y 66 führt
  mitten durch ihn. Der Weg bei Y 81 bleibt frei; er war bisher vom Netzschalter versperrt (Doku 9.20), und der fällt in
  v2 weg.

**F2 (empfohlen): Stütze als reiner Anschlag, Deckel ohne Werkzeug abnehmbar.**
- **Schrauben:** Die Zellschrauben werden wieder M5 × 12 und gehen nur durch den Arm in die Zelle, wie vor
  `D12_Korrektur_1`.
- **Stütze:** Statt der Senkungen von links bekommt sie von rechts zwei nach unten offene Schlitze, Ø10 und 5,5 tief, für
  die Schraubenköpfe. D12_B lässt sich so über die Köpfe absenken.
- **Wirkung beim Fördern bleibt:** Die Stütze fängt den Arm weiter ab; das ist die Richtung, in der er mm-weise nachgab
  (Luft `DK_ZS_Luft` 0,3, bei Bedarf eine Folie).
- **Was entfällt:** die Verspannung in Gegenrichtung (Aufziehen). Dort sind die Kräfte klein, und das ist der Zustand vor
  der Korrektur.
- **Gewinn:** Deckel abnehmen heißt nicht mehr Zellschrauben lösen und danach neu tarieren.
- **Aufwand:** D12_B neu drucken. Ist D12_B schon gedruckt, lassen sich die Schlitze mit Bohrer und Messer von unten in
  die Stütze schneiden.

**F1: alles bleibt, der Akkuhalter wird zur Schublade.**
- **Ablauf vor dem Abnehmen von D12_B:**
  1. D12_A ab.
  2. Akku abstecken.
  3. Die 2 M3 am Turm lösen (von oben zugänglich).
  4. Den Halter 2 mm anheben und nach links über die Unterschale herausziehen; ohne D12_A ist links oberhalb der
     Unterschale (Z 31) frei.
- Danach sind beide Zellschrauben wie bisher erreichbar.
- Keine Änderung an gedruckten Teilen, aber jedes Abnehmen von D12_B kostet diese Schritte zusätzlich.

### 3.4 Kabelweg

- **Akkukabel:** XT30, Balancer und die 2 NTC verlassen den Akku links. Sie laufen an der Vorderwand des Halters nach
  rechts und gehen rechts neben dem Motor, vor dem Mitnehmer, senkrecht hinunter zur Platine: X 54–60, Y 30–43,5, von
  Z 55 bis zur Platine frei (gerechnet).
- **Netzteilkabel:** Die Leitung von der DC-Buchse (Rückwand, X 70) zum Eingang J3 nimmt denselben Weg. Dazu läuft sie
  hinter dem Halter (unter Z 70, Schwalbenschwänze) nach links, um seine linke Stirnseite herum nach vorn und mit den
  Akkuleitungen hinunter. Am Halter dafür Clips vorsehen. Rechts um den Halter geht es nicht, dort rollt die
  Servoschlaufe.
- **Folge für die Platine:** Alle Leistungsanschlüsse kommen auf die Platine links hinten (Abschnitt 4.4).

### 3.5 Folgen für andere Teile

- `D18_Modulhalter_3` und `K_StepDown` entfallen (der TPS54302 sitzt auf der Platine). Neues Makro für den Akkuhalter mit
  Kaufteil `K_Akku`.
- **D15 Rückblende:** Der Wippschalter entfällt (Ein/Aus läuft über den LTC2955), also kein Ausschnitt mehr. Im
  Typenschild (`Gehaeuse_Gestaltung`) wird „12 V ⎓ 2 A“ zu „15 V ⎓ 2,4 A“ (GSM36E15), das Ein/Aus-Zeichen an der
  Rückwand fällt weg. Die DC-Buchse 5,5/2,1 bleibt.
- **D17** wird durch die Platine ersetzt. In CAD kommt ein Platzhalter mit Umriss und Höhenzonen dazu.
- **Bei F2:** `D12_Korrektur_1` (Schlitze statt Senkungen, Prüfung des Werkzeugwegs entfällt).

## 4. Trägerplatine v2

### 4.1 Umriss (größte mögliche Platine)

Koordinaten wie im CAD (Blick von oben, X 0 = linke Gehäuseaußenseite, Y 0 = Front). Unterseite Z 11,0 auf den Domen
von D01, Oberseite Z 12,6 (Stand 13.10.; seit 15.10.2026 Unterseite Z 9,2 und Oberseite 10,8, `Traeger_Hoehe` 3,2). Bild `skizzen/Platine_v2_Umriss.png`.

| Punkt | X | Y | Grund |
|---|---|---|---|
| vorn links | 54,5 | 4,0 | 1,5 mm zum Motor (X 53), 0,5 mm zum Band der Unterschale |
| Kerbe vorn | 77,5–89,5 | 5,3 | Überlappungslippe D11_B vorn (bis Y 4,8 ab Z 20); die Platine muss beim Einsetzen daran vorbei |
| vorn rechts | 157,0 | 4,0 → 12,2 | Säule vorn rechts der Unterschale (ab X 157,8, bis Y 11,2) |
| rechts | 165,5 | 12,2 → 35,5 | 1 mm zur Stirnwand; der Pico steht wie heute mit dem USB-Stecker über |
| hinten rechts | 158,0 | 35,5 → 57,5 | vorderes Bein von D04 (ab X 158,8, Y 36–57) |
| hinten | 54,5–158,0 | 57,5 | 1 mm zum Wagen (Y 58,5) |
| ~~hinten links~~ | ~~54,5–70,0~~ | ~~43,5~~ | entfallen 14.10.2026: Die Ecke war für den Mitnehmer am linken Anschlag frei (senkrechtes Einsetzen). Seit `D05_Korrektur_2` liegt seine Unterkante dort bei Z 31 wie über dem ganzen Streifen, die Ecke ist jetzt Teil von Zone C |

Ecken nach Belieben mit R1 verrunden. Fläche 5688 mm² (mit der Ecke hinten links; vorher 5471 mm²).

**Befestigung:** die 4 vorhandenen Dome von D01 mit M3-Einsätzen.
- Löcher Ø3,2 bei **(61,5 | 9,5), (61,5 | 32,5), (144,5 | 7,5), (144,5 | 22,5)**. Die rechten Dome sind seit 13.10.2026
  versetzt (`D01_Korrektur_2`, vorher Y 9,5/32,5): Bei Y 32,5 lag das Loch mitten in der hinteren Pico-Buchsenleiste, bei
  Y 9,5 reichte die Sperrfläche in die vordere. Der Dom hinten rechts sitzt jetzt zwischen den Buchsenreihen unter dem
  gesteckten Pico (zum Schrauben Pico abziehen).
- Ø7 frei halten, oben für den Schraubenkopf, unten für den Dom.
- Relativ zur Ecke vorn links (54,5 | 4,0): (7 | 5,5), (7 | 28,5), (90 | 5,5), (90 | 28,5).

### 4.2 Höhenzonen (freie Bauteilhöhe über der Platinenoberseite, mit 1 mm Luft)

| Zone | Bereich | max. Bauteilhöhe | begrenzt durch |
|---|---|---|---|
| A vorn | Y 4–26 | **19 mm**; X 54,5–66 bis 25 mm, X 140–157 bis 23 mm | Tastenträger (Entwurf A/C reicht gut 3 mm tiefer als heute), Display |
| B Mitte | Y 26–43,5 | **40 mm** | Muldenschale |
| C unter dem Mitnehmer | X 70–158, Y 43,5–57,5 | **17,4 mm** (X 154–158: 16 mm); bis 13.10.2026 5,4 mm, nur SMD | Unterkante Mitnehmer Z 31 über den ganzen Hub (`D05_Korrektur_2`, vorher Z 19); rechts D04 und Buchse |
| Gasse | X 70–158, Y 38,5–43,5 | flach halten (≤ 3 mm empfohlen) | Hier rollt die Servo-Kabelschlaufe vor dem Mitnehmer |
| Pico | X 113,9–164,9, Y 12,5–33,5 (`Pico_Y0` seit 13.10.2026 12,5, ganz über der Platine) | – | Lage fest (USB-Fassung in D11, BOOTSEL-Finger in D12_B reicht bis Z 20) |

Nachtrag 13.10.2026: Seit `D05_Korrektur_2` ist Zone C 17,4 mm hoch, dort passen jetzt auch Elkos, Sicherung und die
Speicher-Elkos (Anleitung 11). Ursprünglicher Text: In Zone C passen der ganze Leistungsteil und die Messung (BQ24133 VQFN, BQ77915, FETs SO-8 1,75 mm, Spulen FXL0630
3,0 mm, Shunts 2512, TVS SMB, Polyfuse 2920, INA226). Die Mini-Flachsicherung (ca. 16 mm), Elkos, Module und Stecker
gehören nach A, B oder links hinten.

### 4.3 Pico: gesteckt (Entscheidung 13.10.2026)

Der Pico wird auf Buchsenleisten gesteckt. Die Platine bleibt ohne Scheiben auf den Domen (Oberseite Z 12,6), Zone C
bleibt 5,4 mm hoch. USB-Fassung in D11 und BOOTSEL-Finger in D12_B werden angepasst, sobald Lage und Höhe des Pico im
Platinenlayout feststehen. Heute passen sie zu Pico-Unterseite Z 15,5.

Wie hoch der Pico liegt, bestimmt die Buchsenleiste (Pico mit Stiftleiste, deren Kunststoff 2,5 mm unter dem Pico
liegt):

| Buchsenleiste | Pico-Unterseite | USB-Mitte etwa | Folge |
|---|---|---|---|
| Standard 8,5 mm | Z 23,6 | Z 26 | Fassung 8 mm höher, knapp unter der Trennfuge Z 28: dort ist der Falz der Stirnwand, die Fassung käme hinein. Schwierig. |
| flach 5,0 mm | Z 20,1 | Z 22,5 | Fassung 4,6 mm höher, liegt noch gut in D11. |
| Präzisionsleiste (rund) ca. 3 mm | Z 18,1 | Z 20,5 | Fassung 2,6 mm höher. Nur für runde Pins; die Stiftleiste am Pico muss dazu passen. |

Empfehlung: flache Buchsenleisten (5 mm) und den Pico mit der USB-Kante wie heute bei X 166,0 und Y 12,5–33,5 platzieren.
Dann ändern sich nur die Höhe der Fassung und die Länge des Fingers.

### 4.4 Vorschlag zur Aufteilung

- **Links hinten (X 55–70, Y 26–43,5, Zone B):** XT30 (J14), Balancer (J15), NTC-Stecker, Netzteileingang (J3). Hier
  kommen Akku- und Netzteilkabel von oben an.
- **Zone C rechts daneben:** Laden, Power-Path, BMS, Shunts und Ein/Aus-FET. Kurze Wege für den Akkustrom, alles flach.
- **Zone B:** TMC2209-Modul (mit Kühlkörper ca. 20 mm), HX711-Modul, Elkos (auch die Speicher-Elkos Ø 12,5 × 25 mm), Sicherung. Stecker für
  Wägezelle, Endschalter, Flansch und Servos zur Gasse hin, dort ist die Mechanik.
- **Zone A:** Stecker für Display (J2), Bedienfeld (J8) und Ein/Aus-Taster (J_PWR1) vorn links bzw. mittig unter dem
  Bedienfeld. Motorstecker (J9) ganz links, der Motor steht bei X ≤ 53.
- **4 Lagen** (festgelegt 13.10.2026, Economic PCBA möglich) erleichtern das Routing mehr als jeder Millimeter Fläche: innen eine durchgehende Massefläche, eine Lage für
  Versorgung. Bei JLCPCB kosten 4 Lagen in kleiner Stückzahl nur wenig mehr (vor der Bestellung nachsehen).
- **Einsetzen:**
  1. Bedienfeld abnehmen.
  2. Mitnehmer an den linken Anschlag fahren (Riemenrad drehen).
  3. Platine senkrecht von oben einsetzen; der Streifen beginnt rechts vom Mitnehmer.
  - **Geändert 14.10.2026:** Senkrecht geht es nicht mehr. Der Akkuhalter D18 liegt über dem hinteren Streifen
    (X 54,5–121,5, ab Z 53,5), und seit die Ecke hinten links gefüllt ist, steht der Mitnehmer in jeder Stellung über
    einem Teil des Streifens (Unterkante Z 31, 18,4 mm über der Platine). Einsetzen deshalb schräg: Mitnehmer über eine
    Stelle mit flachen Teilen fahren, Platine vorn angehoben mit der Hinterkante zuerst unter Mitnehmer und Akkuhalter
    schieben, dann vorn absenken. Mit dem STEP-Export der bestückten Platine im CAD nachprüfen (Anleitung 10, Teil 7).

### 4.5 Prüfung im CAD

Makro `makros/Pruefung_Platine_v2.FCMacro` (nur Ansicht, nicht in der Makrokette, nicht speichern): setzt die Platine aus
`pcb/Platine_v2_Umriss.dxf` (Z 11,0–12,6, Löcher) und die Höhenzonen als durchsichtige Körper in das geöffnete Modell und
prüft bei Kopf_Pos 0 und Hub. Ergebnis 13.10.2026 auf `Spritzenpumpe_Neuaufbau.FCStd`: Platine frei (Abstand D04 und D11_B
0,5 mm, Wagen 1,0 mm, Motor und D11_A 1,5 mm, liegt auf D01). Zonen frei bis auf den BOOTSEL-Finger von D12_B über dem Pico
(X 152–166, Y 24–28, ab Z 20; wird nach dem Layout angepasst) und die v1-Elektronik (D17 mit Modulen, entfällt).
Schnitte: `skizzen/Platine_v2_Schnitte_Zonen.png`. `ZURUECK = True` entfernt die Prüfkörper.

### 4.6 DXF in KiCad

- **Umriss:** Datei → Importieren → Grafik → `pcb/Platine_v2_Umriss.dxf`, Lage **Edge.Cuts**, Einheit mm.
- **Zonen:** `pcb/Platine_v2_Zonen.dxf` auf eine User-Lage (z. B. User.1). Darin sind die Höhenzonen mit Text, die 4 Löcher
  (Ø3,2 und Ø7), der Pico, die Kabelgasse und der Kabeleintritt.
- Beide Dateien nutzen dasselbe Koordinatensystem wie das CAD und lassen sich zusammen verschieben.
- Die Platine liegt so, wie man von oben ins Gehäuse schaut: Front unten, Pico rechts. v1 lag in KiCad um 90° gedreht.

## 5. Bedienfeld mit Ein/Aus-Taste

### 5.1 Ausgangslage

- **Tastenträger heute:** Er hängt an zwei Domen oben links und unten rechts im Kreuz. Laut todo.txt fehlt am gedruckten
  Träger eine Schraube rechts. Der dritte Dom zwischen LED und Start/Stopp, der inzwischen im Makro steht, lässt zwischen
  Kopfsenkung und Tastertasche nur etwa 0,15 mm Wand und stützt nur an einer Stelle.
- **Warum er nachgibt:** Ohne den dritten Dom hängen OK und Start/Stopp knapp 30 mm frei. Hinter den Tastern sind nur
  1,5 mm Material, deshalb biegt der Träger beim Drücken nach hinten.
- **Ein/Aus-Taste (LTC2955, `Anleitung_04`):**
  - Kurzer Druck: Abfrage durch die Firmware.
  - Langer Druck (5,3 s): Aus ohne Firmware.
  - Darf nicht versehentlich gedrückt werden.
  - Zwei Adern zu J_PWR1. PB verträgt ±36 V und ESD, braucht also keine Schutzbauteile.

Bilder: `skizzen/Bedienfeld_Entwuerfe.png` (Blick senkrecht aufs Feld, maßstäblich) und `skizzen/Bedienfeld_Schnitte.png`.

### 5.2 Gemeinsam für A, B und C: Träger am ganzen Rand verschraubt

- **Träger:** größer, X 67,5–139,65 und W 0,7–35,2 (W = Weg entlang der Schräge). Oben bei X 77,5–89,5 eine Kerbe auf
  W 34,4, dort hängt die Überlappungslippe der Deckelhälften.
- **8 Dome am Rand** statt 3 im Feld:
  - unten bei W 2,9: X 71 / 124,75 / 137,5, dazu X 103,5 bei W 6 unter ▶,
  - oben bei W 31–32,3: X 82,2 / 103,5 / 126 / 137,5.
- **Schrauben:** M2 × 10 mit deinem Flachkopf (1,8 × Ø3,5), Kopf hinten auf dem Träger, keine Senkung.
- **Rippe:** hinten in Längsrichtung 2,8 × 4 mm bei W 16,8–19,6, genau zwischen den Beinchen der drei Tastenreihen.
- **Umgesetzt (Entwurf B, Stand 5):** Oberkante W 35,4, Kerbe W 34,6, Rippe 3 mm hoch. Die Dome oben sitzen bei
  X 81,6 / W 32,6, X 103,5 / W 31,0, X 124,75 / W 33,3 und X 137,2 / W 33,55.
- **Geprüft im 3D-Modell:** mindestens 0,8 mm Luft zu Deckel, Unterschale und Displayhalter. Der Deckel lässt sich weiter
  senkrecht aufsetzen. Die alten Dome im Feld entfallen.

### 5.3 Entwürfe

**A „Ecktaste“ (empfohlen).**
- **Layout:** wie bisher (Perfusor Space).
- **Ein/Aus:** neu in der freien Ecke oben links im Kreuz (X 75,5, W 29,6), als 6 × 6-Taster (THT, z. B. 6 × 6 × 7 mm)
  mit eigener Kappe D16_Kappe_8: Ø7, Symbol ⏻.
  - **Versenkt:** Die Kappe sitzt 0,4 mm hinter der Front in einer Mulde Ø10,5 × 1. Man drückt sie bewusst mit der
    Fingerkuppe; beim Wischen oder Bedienen der Pfeile trifft man sie nicht.
  - **Platz:** 1,4 mm Steg zum Loch von ◀, 1,6 mm zur Oberkante.
- **LED:** bleibt über Start/Stopp.
- **Einkauf:** ein 6 × 6-Taster.

**B „Ein/Aus oben rechts“.**
- **Ein/Aus:** großer 12 × 12-Taster an der Stelle der LED, über Start/Stopp. Kappe Ø9 mit ⏻, versenkt in einer Mulde
  Ø12 × 1.
- **LED:** wandert in die Ecke oben links (neben dem Display, gut als Statuslicht).
- **Dome:** zwei Dome oben rechts sitzen höher (W 33,2/33,5).
- **Einkauf:** ein achter 12 × 12-Taster.
- **Nachteil:** Ein/Aus und Start/Stopp liegen direkt übereinander und sehen gleich groß aus, Verwechslung möglich.

**C „Bedienplatine“ (Ergänzung zu A oder B).**
- **Aufbau:** Statt des gedruckten Trägers eine Leiterplatte 72 × 34,5 × 1,6 mit allen Tastern, der LED, Ein/Aus,
  den 6 Matrixdioden und einem Stecker auf der Rückseite.
- **Befestigung:** dieselben 8 Dome, nur länger bis zur Platine (Tiefe 12,6), M2 × 6.
- **Steifigkeit:** FR4 ist etwa zehnmal steifer als PETG gleicher Dicke.
- **Verdrahtung:** Statt rund 30 Lötstellen an Beinchen und Litzen gibt es ein Kabel. Lässt sich mit der Trägerplatine bei
  JLC mitbestellen.
- **LED:** Abstandshalter (ca. 7,5 mm) oder Lichtleiter, weil sie jetzt auf der Platine sitzt.
- **Höhe:** Zone A der Trägerplatine bleibt bei 19 mm (geprüft: 20,3 mm frei).

| | A | B | C (mit A) |
|---|---|---|---|
| Layout Perfusor Space | bleibt | bleibt, LED wandert | bleibt |
| Schutz gegen versehentliches Drücken | gut (klein, versenkt, abseits) | mittel (groß, neben Start/Stopp) | gut |
| Steifigkeit Träger | gut (8 Schrauben, Rippe) | gut | sehr gut |
| Neue Teile | D14, D14_Tastentraeger, D16_Kappe_8, 6×6-Taster | D14, Träger, Kappe, 12×12-Taster | D14, Bedienplatine, Kappe, 6×6-Taster |
| Aufwand | gering | gering | Platine entwerfen |

## 6. Entscheidungen (13.10.2026)

1. **Zellschrauben: F2.** Die Stütze in D12_B ist ein reiner Anschlag, die Zellschrauben sind M5 × 12 nur durch den Arm.
2. **Bedienfeld: Entwurf B.** Ein/Aus oben rechts über Start/Stopp, versenkt; LED oben links im Kreuz.
   Das Ein/Aus-Symbol muss mit der 0,4-mm-Düse sicher drucken.
3. **Pico gesteckt.** USB-Fassung und BOOTSEL-Finger werden erst nach dem fertigen Platinenlayout angepasst (Abschnitt 4.3).
4. **Alles darf neu gedruckt werden.**
5. **Rückblende** wie geplant ohne Wippschalter.
6. **Kabelschutz** zwischen Platine und Mechanik: erst Ideen sammeln, muss nicht gedruckt sein (Abschnitt 8).

## 7. Umsetzung (13.10.2026)

Alle Makros auf einer Kopie von `Spritzenpumpe_Neuaufbau.FCStd` getestet, alle Prüfungen ok, keine Überschneidungen.
Bilder: `skizzen/Bedienfeld_Stand5_vorn.png`, `Bedienfeld_Stand5_EinAus.png`, `Bedienfeld_Stand5_hinten.png`,
`Akkuhalter_D18.png`, `Stuetze_F2_Kopftaschen.png`.

| Makro | Was | Druckteile, die sich ändern |
|---|---|---|
| `D12_Korrektur_1` (Stand 2) | Stütze als Anschlag: Kopftaschen Ø10 × 5,2 von rechts, nach unten offen; Durchgang und Senkung links entfallen. Kaufteil `K_Zellschrauben` (Köpfe M5) für die Prüfungen. Deckel ohne Werkzeug aufsetzbar (geprüft) | D12_B (Deckel rechts) |
| `D14_D16_Bedienfeld_5` (ersetzt Stand 4) | Ein/Aus-Taste oben rechts, Mulde Ø12 × 1 mit Fase 0,5, Kappe 8 versenkt (Symbol 0,4 hinter der Front); Symbol ⏻: Ring Ø6, Strich 1,0 breit, Lücken 0,91. LED oben links im Kreuz. Tastenträger mit 8 Domen am Rand und Rippe | D14_Bedienfeld, D14_Tastentraeger, neue D16_Kappe_8_ein |
| `D15_Rueckwand` (Stand 4) | ohne Wippschalter, `K_Netzschalter` entfernt | D15_Rueckwand |
| `Gehaeuse_Gestaltung` | Typenschild „15 V ⎓ 2,4 A“, Ein/Aus-Zeichen an der Rückwand entfällt | D15 (Gravur) |
| `D18_Akkuhalter` (neu, ersetzt `D18_Modulhalter_3`) | Wanne für den Akku auf dem D03-Turm, `K_Akku`; entfernt Step-down-Halter und `K_StepDown` | neu D18_Akkuhalter (PETG) |
| `Messwerte` | Akkumaße `AK_L/B/H`; Wippschalter-Werte entfernt | – |
| `Kaufteile_Elektronik` | legt den Wippschalter nicht mehr an | – |
| `Farben` | Symbol der Ein/Aus-Kappe wie Start/Stopp gefärbt | – |
| `Aufbau_Alles`, `Param_Aufraeumen` | Kette und Aufräumlisten nachgezogen (Präfix `AK` → D18) | – |

**Kaufteile neu:** ein achter Taster 12 × 12 (Ein/Aus), 2 × M5 × 12 ISO 4762 (Zellschrauben, statt M5 × 20),
2 × M3 × 10 (Akkuhalter), 8 × M2 × 10 mit flachem Kopf (Tastenträger, statt 2 × M2 × 8), Klettpad und 0,5–1 mm
Schaumstoff unter dem Akku. Der Wippschalter und das Step-down-Modul entfallen.

## 8. Kabelschutz zwischen Platine und Mechanik: Ideen

Gefahrenstellen:
- **Streifen unter dem Mitnehmer:** Der Mitnehmer fährt über den Streifen der Platine (Y 43,5–57,5) mit nur 6,4 mm Luft.
  Ein Kabel, das dort hineinrutscht, wird gequetscht oder bremst den Antrieb.
- **Kabelschlaufe des Servos:** Sie rollt vor dem Mitnehmer (Gasse Y 38,5–43,5) und darf nicht nach hinten unter den
  Mitnehmer oder auf Bauteile fallen.
- **Lose Kabelbündel:** Motor, Wägezelle, Endschalter, Display, Bedienfeld, Akku und Netzteil können in den Weg geraten,
  wenn sie zu lang sind.

| Idee | Wie | Aufwand / Bemerkung |
|---|---|---|
| **1. Trennwand aus Folie** (empfohlen) | Streifen aus 0,5 mm Polycarbonat oder PET (z. B. Makrolon, Overheadfolie) senkrecht bei Y ≈ 43 über X 70–158, von der Platine bis ca. Z 32. Unten in 2–3 Schlitze der Platine (Fräsungen 0,6 × 10 mm) gesteckt, oben frei. | Billig, nichts gedruckt. Hält alles vor dem Mitnehmer. Die Servoschlaufe rollt vor der Wand. Auf der Platine nur die Schlitze vorsehen. |
| **2. Servoschlaufe mit Rücken** (empfohlen) | Die 4 Litzen auf einen 6–8 mm breiten Streifen aus 0,2–0,3 mm PET-Folie oder Federstahlband kleben (Kapton- oder Gewebeband). Der Streifen rollt wie ein Maßband in einer Ebene. | Wie bei Druckerköpfen. Kein Durchhängen, kein Verdrehen. |
| **3. Flachkabel (FFC/FPC) für die Servos** | Flexibles Flachkabel 4- bis 6-polig, Raster 1,0 mm, vom Mitnehmer zu einem FFC-Stecker auf der Platine. Am Mitnehmer Übergang auf die Litzen ins Rohr. | Sehr sauber und dünn. Braucht FFC-Stecker auf der Platine und einen Übergang am Mitnehmer. |
| **4. Mini-Schleppkette** | Kunststoff-Energiekette 7 × 7 mm (Biegeradius ca. 18 mm) in der Gasse, ein Ende am Mitnehmer, eins auf der Platine. | Robust, braucht aber ca. 40 mm Höhe und eine durchgehend freie Gasse auf der Platine. |
| **5. Feste Bündel sichern** (empfohlen) | Kabel auf Länge schneiden; Geflechtschlauch oder Spiralband; Klebesockel für Kabelbinder an Boden und Wänden; Stecker auf der Platine seitlich gesteckt (JST-XH S…B-XH, Kabelabgang nach vorn, weg von der Mechanik); Kabelbinder-Löcher in der Platine neben den Steckern. | Teils Platinendesign (Steckerrichtung, Löcher). |
| **6. Abdeckfolie über dem Streifen** | Kapton- oder PET-Folie (0,1–0,3 mm) auf die Bauteile im Streifen unter dem Mitnehmer kleben oder mit Abstandshaltern darüber. | Schützt die SMD-Teile, falls doch etwas hineinfällt. Bauteile dann höchstens ca. 4,5 mm. |

**Empfehlung:** 1 + 2 + 5. Auf der Platine dafür vorsehen:
- 2–3 Schlitze für die Trennwand bei Y ≈ 43,
- Kabelbinder-Löcher neben den Steckern,
- seitlich gesteckte Stecker mit Kabelabgang nach vorn,
- die Gasse Y 38,5–43,5 flach halten.

Den festen Punkt der Schlaufe auf der Platine etwa in die Mitte des Hubs legen (X ≈ 95), dann ist ihr Weg am kürzesten.
