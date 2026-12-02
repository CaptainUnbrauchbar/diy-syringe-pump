# Gehäuse Plan B: Mehr Platz für die Platine

Stand 14.10.2026. Hintergrund: Die Bauteile der Platine v2 belegen 87 % der Fläche, machbar sind etwa 55–60 %
(`../pcb/berichte/Platzbedarf_Platine_v2_2026-10-14.md`). Plan A ist dort beschrieben: Platz sparen auf der Platine.
Dieses Dokument ist **Plan B**: Gehäuseformen, die mehr Platz für Elektronik schaffen, ohne dass das Gerät deutlich größer,
schwerer oder weniger professionell wird. **Noch nichts davon ist umgesetzt.**

Bild: `../skizzen/Gehaeuse_PlanB_Varianten.png` (Prinzipskizzen im Seitenschnitt, alle im selben Maßstab).

---

## 1. Rahmen

### 1.1 Heute

- **Außen:** 169 × 100 × 80 mm (X × Y × Z), dazu der Antriebskopf rechts außen. Volumen ≈ 1,35 l.
- **Platine:** 111 × 53,5 mm Hüllmaß, 5688 mm², unten vor der Mechanik (Y 4–57,5, Unterseite Z 11).
- **Was die Platine begrenzt:**
  - links der Motor (X ≤ 53, Y 13,5–55,8),
  - hinten Wagen, Schiene und Mitnehmer (ab Y 58,5),
  - rechts die Stirnwand mit Buchse und D04,
  - vorn die Frontwand mit dem schrägen Bedienfeld (25° gegen die Senkrechte, Knick bei Z 39).
- **Formsprache** (bisherige Entscheidungen): eckige senkrechte Kanten, Fasen 45° lückenlos, keine sichtbaren Löcher
  außen, Schattenfugen, Deckelhälften einzeln abnehmbar, matt weiß mit grauem Bedienfeld und blauen/grünen Akzenten.

### 1.2 Vergleich mit Spritzenpumpen aus der Klinik

| Gerät | B × H × T | Gewicht | Bauform |
|---|---|---|---|
| B. Braun Perfusor Space | 249 × 68 × 152 mm | 1,4 kg | flach und tief, stapelbar, waagerecht oder senkrecht montierbar |
| Fresenius Kabi Agilia SP MC | 345 × 135 × 170 mm | ≈ 2 kg | Stangenklemme hinten, bis 3 Geräte stapelbar |
| Mindray BeneFusion eSP | 257 × 150 × 73 mm | ≤ 1,6 kg | kompakt, flach |
| **DIY-Perfusor heute** | **169 × 80 × 100 mm** | – | Spritze oben, Antriebskopf außen rechts |

Folgerungen:
- Unser Gerät ist schon jetzt deutlich kleiner als die Klinikgeräte (≈ 1,35 l gegen 2,6–7,9 l). **10–20 % mehr Volumen
  sind vertretbar**, ohne dass es unhandlich wird.
- Klinikgeräte sind eher **flach und tief** als hoch. Mehr Tiefe wirkt deshalb vertrauter als mehr Höhe.
- **Typische Merkmale:** Die Rückseite trägt Netzanschluss und Stangenklemme (oft in einem eigenen, dunkleren Teil). Die
  Bedienfront ist geneigt, mit einem großen Display. Die Elektronik sitzt meist auf einer großen Platine hinter der Front
  oder im Boden.

### 1.3 Bewertung

Je Variante: Außenmaße, zusätzliche Platinenfläche, Bauhöhe dort, eine oder zwei Platinen, Wirkung (Optik), Aufwand im CAD
(Makros), Service (wie kommt man an die Platine), Risiken.

---

## 2. Varianten

### Variante 0: Innen umordnen, außen unverändert

Keine neue Gehäuseform, aber zuerst zu prüfen, weil es nichts kostet.

**0a: Lasche vor dem Motor** (gehört zur jetzigen Platine)
- Die Platine läuft vorn links vor dem Motor weiter: X 12–54,5, Y 4–13 (≈ 42 × 9 mm, **≈ 380 mm²**).
- **Höhe:** Bauteile bis ≈ 11 mm (darüber ab Z 25 ein Steg der Unterschale, bei X 3–11,5 die vordere linke Säule).
  Im CAD frei bei allen Stellungen des Mitnehmers (14.10.2026).
- **Geeignet für:** Motorstecker J9 (der Motor steht direkt dahinter), flache Stecker, SMD-Teile.
- **Aufwand:** nur Edge.Cuts erweitern, `Platine_v2_DXF` nachziehen.

**0b: Energie-Etage über der Mechanik**
- Zweite, waagerechte Platine hinter dem Akku über der Mechanik, unter dem Deckel: Unterseite Z ≈ 55.
- **Fläche:** X 12–60 × Y 72–96 und X 80–118 × Y 78–96, verbunden bei Y 72–78. Dazwischen steht die DC-Buchse
  (X 60–80). U-förmig, **≈ 1900 mm²**.
- **Höhe:** links bis ≈ 18 mm (Deckel ab Z ≈ 76), rechts bis ≈ 14 mm (Deckel ab Z ≈ 70).
  Im CAD frei bei allen Stellungen des Mitnehmers (14.10.2026).
- **Inhalt:** der ganze Energieteil: DC-Eingang, Lader BQ24133, Power-Path, BMS, Akkusicherung, XT30 und Balancer,
  INA226. Der Akku liegt direkt davor, die DC-Buchse daneben: kurze, dicke Leitungen.
- **Verbindung zur Hauptplatine:** ein 10- bis 12-poliges Kabel (VSYS, 2–3 × GND, I²C, CHG_STAT, VIN_SENSE, VBAT_SENSE,
  KILL/INT).
- **Hauptplatine wird frei** von Lader, BMS und Power-Path (geschätzt 1200–1500 mm²), der Platzmangel ist damit gelöst.
- **Service:** sehr gut. Deckelhälfte ab, dann liegt die Etage oben frei.
- **Aufwand:** keine Gehäuseänderung. Halter auf D02 (oben Z 54) und am Turm von D03/D18, zweite Platine bei JLC
  (≈ +15–20 \$). Schaltplan in zwei Projekte bzw. Blätter aufteilen.
- **Risiken:**
  - Wärme des Laders (≈ 1 W beim Laden) nahe am Akku: Abstand halten, der NTC überwacht.
  - Kabel dürfen nicht nach unten zum Mitnehmer hängen.
  - Die Bügel der Haube (D10H, X 80–130, Y 66–78) und die Werkzeugwege zu den Zellschrauben frei halten.

### Variante 1: Rucksack hinten (+16 mm tief)

- **Form:** Die Rückwand wandert 16 mm nach hinten. Den neuen Streifen als eigenes Bauteil in Bedienfeld-Grau absetzen,
  mit Schattenfuge zum weißen Körper. Er trägt die DC-Buchse und später die **Stangenklemme**, wie bei Agilia und den
  Alaris-Geräten, wo Netzanschluss und Stangenhalter hinten in einem eigenen Teil sitzen.
- **Außen:** 169 × 116 × 80 mm, **+16 % Volumen**, ≈ +40–60 g PLA.
- **Platine:** senkrechte Rückwandplatine X ≈ 8–160, Z ≈ 8–68, **≈ 9000 mm²**, Bauteile bis ≈ 11 mm (nach vorn).
  Zusätzlich zur Hauptplatine. Dorthin: der ganze Energieteil wie bei 0b, dazu Platz für die Speicher-Elkos (liegend).
  Auch der Pico ließe sich dort unterbringen (USB-Buchse dann hinten statt rechts).
- **Aufwand: mittel.** Die Tiefe hängt an `Gehaeuse_T` (heute 100), das 15 Makros benutzen: D11, D12 und Hälften,
  Rastzungen, D15, Gestaltung, außerdem D04, D10, D20. Die Mechanik steht mit festen Y-Werten von vorn und bleibt, wo sie
  ist. Prüfen, ob D04 und D20 mit `Gehaeuse_T` mitwachsen (sie sollen es nicht). Neuer Halter für die Platine. Danach
  einmal `Aufbau_Alles`.
- **Service:** Die Rückwandplatine hängt am Unterteil, der Deckel geht wie heute nach oben ab. Steckverbinder oben anordnen.
- **Risiken:** Die Rastzungen hinten (D11/D12) brauchen Abstand zur Platine (≈ 4 mm). Die Zweiteilung der Elektronik
  bringt ein Kabel mehr.

### Variante 2: Pultfront (+18 mm vorn, flacheres Bedienfeld)

- **Form:** Die Front wandert unten 18 mm nach vorn, der Knick sinkt auf Z ≈ 30. Das Bedienfeld steht dadurch flacher
  (≈ 40° statt 25° gegen die Senkrechte). So sehen viele Klinikpumpen aus: geneigtes Pult mit großem Display, gut von oben
  ablesbar, wenn das Gerät auf dem Tisch steht.
- **Außen:** 169 × 118 × 80 mm, **+18 % Volumen**, ≈ +30–50 g.
- **Platine: bleibt eine einzige Platine.**
  - Nach vorn +18 mm über die ganze Breite: ≈ +2000 mm².
  - Die Lasche vor dem Motor (0a) wird 26 statt 9 mm tief: ≈ +1300 mm².
  - Zusammen **≈ 9000 mm²**, über 50 % mehr. Vorn unter dem Pult Bauteile bis ≈ 15 mm.
- **Bonus:** Das Pult wird größer. Platz für ein größeres Display (z. B. 2,0–2,4") oder weiter auseinander liegende Tasten.
- **Aufwand: hoch.** Die Front liegt in allen Makros bei Y 0, die Mechanik und die Spritzenachse (`Achse_Y` aus `Wand`)
  hängen an festen Y-Werten von vorn. Entweder alle Y-Werte der Mechanik um 18 mm verschieben (`Schiene_Y`, `Spindel_Y`,
  `Stange_Y`, Konstanten in D02/D04/D07/D08/D10/D20 …) oder die Front ins Negative bauen. Bedienfeld D14/D16 neu, D11
  vorn, D12 vorn, Gestaltung.
- **Service:** wie heute.
- **Risiken:** größter Umbau. Die Spritze liegt 18 mm weiter hinter der Vorderkante (Einlegen bleibt gut, sie ist oben).

### Variante 2b: Flachpult (gewählt 14.10.2026, Entwurf)

> **Umgesetzt im CAD (14.10.2026).** Mit den Änderungswünschen des Nutzers: Tasten in fünf gleich breiten Spalten
> (Ein/Aus und Start/Stopp bei X 145), DC-Buchse hinten über dem linken Endschalter, robuster Zusammenbau in zwei
> Varianten (2 Teile: Unterteil + Deckel; 4 Teile: beide bei X 84,5 geteilt, auf den Stirnseiten druckbar). Die Optik
> bleibt die des Entwurfs. Unterteil von unten mit dem Sockel verschraubt (9 × M3), Pult am Unterteil, Deckel mit
> verdeckten Federzungen auf einer Lippe. Beschreibung in der Projektdoku (Kopf 14.10. und Abschnitt 8 „Gehäuse
> Flachpult“), 3D-Ansicht beider Varianten mit Explosion: https://claude.ai/artifact/K1Bn1Ck5aTUFZthGauP5Tw
> (Exporter `entwuerfe/gehaeuse_export.py`, Vorlage `entwuerfe/gehaeuse_vorlage.html`). Die offenen Punkte unten sind
> erledigt: Mutter über dem Wagen (`D05_Korrektur_3`), Riementrieb (Motor_Y folgt dem Achsabstand), Fuß der Haube
> (2-mm-Sockel). Neu dazugekommen: Endschalter (der große Schalter passte nicht mehr, jetzt der kleine wie in D07).
>
> **Zweite Runde (14.10.2026 abends):** Wände bis auf den Sockel (keine Lücke), Senkschrauben 5 mm nach innen, Tasten
> größer (Ø10,5) und tiefer auf der Linie der Display-Mitte, Podest des Niederhalters als Teil von `D10H_Fuss` über den
> Schraublöchern, Akku ganz nach rechts, keine Schattenfuge an den Teilungen. Die 4-Teile-Variante macht jetzt
> `D11_D12_Teilung`: Lippen der B-Hälften und (seit 14.10. nachts) Magnete 6 × 2 in Domen an der Teilung statt
> Klemmschrauben, damit nichts klafft; dazu 2 Magnetpaare zwischen Unterteil und Deckel. Bodenschale D27 unter dem Sockel.
> Platinenumriss und Höhenzonen für KiCad: `Platine_v2_DXF` Stand 2 (aus dem Modell berechnet).

Weiterentwicklung von Variante 2 auf Wunsch des Nutzers: flacher und schnittiger, Display und Tasten wie beim Perfusor
Space an der Front, Akku vor der Mechanik, Spritze mit Wägezelle und Antrieb nach unten.

**3D-Ansicht:** https://claude.ai/artifact/DAXGibEsexSRL46bk2vjbY (umschaltbar Entwurf/Heute, Innenleben, Höhenzonen,
Profilvergleich). Erzeugt aus dem CAD mit `entwuerfe/flachpult_mesh_export.py` (FreeCADCmd, Kopf_Pos 50) und der Vorlage
`entwuerfe/flachpult_vorlage.html` (Platzhalter `__DATA__` durch die exportierte JSON ersetzen).

| | heute | Flachpult |
|---|---|---|
| Außen (X × Y × Z) | 169 × 100 × 80 mm + Füße 5 | **169 × 120 × 70 mm** mit Sockel |
| Höhe gesamt | 85 mm | **70 mm (−18 %)** |
| Volumen | 1,35 l | 1,42 l (+5 %) |
| Spritzenachse über Boden | 86 mm | **78 mm** |
| Platine | 5688 mm² | **≈ 9160 mm² (+61 %)**, eine Platine |

**Entscheidungen im Entwurf**
- **Front:** 20 mm weiter vorn (Y −20), nur 12° gegen die Senkrechte geneigt, Radius in die Oberseite. Darauf das Pult
  (Grau) mit Display 1,69" links und den 8 Tasten in der Anordnung von Bedienfeld Stand 5, LED oben links im Kreuz.
- **Antrieb 8 mm tiefer:** Spindel und Stange auf Z 32 statt 40. Mit ihnen Mitnehmer, Lagerböcke D02/D04 (in der Höhe
  gekürzt), Wägezelle, D07, Spritze, Antriebskopf D08, Ärmchen D09 und Haube D10H. Grund: Die Wägezelle kreuzt die Bahn des
  Mitnehmers (X 143–156), die Spritze sitzt auf der Zelle; beide können nur zusammen mit dem Antrieb tiefer.
- **Motor bleibt** (Z 8–55), ebenso Schiene, Wagen, Hub und Puffer, Länge 169 mm.
- **Akku vor der Mechanik:** unter Spritze und Wägezelle, über dem Pico: X 54,5–159,5, Y 13–33, Z 27–44. Der einzige Platz
  für 105 mm Länge: links steht der Motor (bis Z 55), rechts kreuzt die Wägezelle (ab Z 46).
- **Oberseite** Z 70 statt 80, Spritze 7,8 mm tief in der Mulde. Hinten R14 statt Kante.
- **Zweifarbig:** hellgraues Unterteil bis Z 30 mit V-Fuge zum weißen Deckel, darunter ein dunkler Sockel, 3 mm eingezogen.
  Das nimmt Höhe aus dem Bild.
- **Platine** nach vorn bis Y −16 und als Lasche vor dem Motor bis X 12. DC-Buchse in der Rückwand 11,5 mm tiefer.

**Bauhöhen über der Platine:** vorn unter dem Pult ≈ 15 mm; unter dem Akku 13 mm (Pico, flache Teile); Zone B (Y 33–44)
≈ 30 mm (Elkos, TMC2209); unter dem Mitnehmer 9,4 mm (heute 17,4; nur flache SMD-Teile, Power-Path passt).

**Offene Punkte (vor dem CAD-Umbau klären)**
- [ ] **Mutter über dem Wagen:** Bei Spindel Z 32 bleiben 2 mm zwischen Mutter (Ø 22) und Wagen. Die Grundplatte des
      Mitnehmers (Z 19–25) braucht eine Aussparung für den Mutterkörper.
- [ ] **Riementrieb:** Achsabstand und Motorlage neu rechnen (`Motor_Y` aus `Spindel_Z`).
- [ ] **Haube D10H:** Fuß 2 mm länger (Oberseite 10 mm tiefer, Spritze 8).
- [ ] **Akku über dem Pico:** Halter als Brücke; für den Zugang zum Pico muss der Akku heraus. Kabel kurz zur Platine.
- [ ] **Wägezelle** läuft 0,6 mm unter der Mulde durch (heute ähnlich knapp).
- [ ] **Ablesbarkeit:** Front fast senkrecht, gut auf Augenhöhe am Ständer; auf dem Tisch flacherer Blick als heute.
- [ ] **CAD-Aufwand:** Die Y-Lage der Front und die Z-Lagen der Mechanik sind feste Werte (siehe Variante 2 und 3). Umbau
      auf einer Kopie, Kette danach einmal komplett.

### Variante 3: Sockel mit Doppelboden (+11 mm hoch)

- **Form:** Ein dunkler Sockel (Anthrazit) mit Schattenfuge, darüber der weiße Körper wie heute. Der Sockel lässt das Gerät
  optisch schweben, die zusätzliche Höhe fällt kaum auf.
- **Aufbau:** Die Grundplatte D01 wird ein Deck auf Säulen. Darunter liegt eine Bodenplatine über (fast) die ganze
  Grundfläche, mit Durchbrüchen für die Säulen. Die ganze Mechanik und die Spritze gehen 11 mm nach oben.
- **Außen:** 169 × 100 × 91 mm, **+14 % Volumen**, ≈ +30 g. Spritzenachse 97 statt 86 mm über dem Tisch.
- **Platine:** **≈ 14 000 mm²**, eine Platine.
  - vorn (heutiger Bereich) mit 8 mm mehr Bauhöhe als heute,
  - unter dem Deck ≈ 7 mm hoch (SMD, flache Stecker).
- **Aufwand: mittel bis hoch.** Die Z-Werte der Mechanik sind feste Zahlen (`Spindel_Z` 40, `Stange_Z` 40, `Achse_Z` 86,
  `Teilung_Z` 28, `BV_Knick_Z` 39) oder hängen an `Grundplatte_OK` (10 Makros). D01 als Deck mit Rippen und Säulen neu
  (es trägt die Kräfte der Wägezelle), D11-Boden, `Gehaeuse_H`.
- **Service: schlechter.** Die Platine liegt unter der Mechanik. Lösung: Platine auf einem Bodendeckel, der von unten
  abgeschraubt wird (Schrauben nur unten sichtbar).
- **Risiken:** Steifigkeit des Decks, Kräfte der Wägezelle, Service.

### Variante 4: Seitenturm (verworfen)

- **Rechts:** geht nicht. Die Stirnwand trägt die Buchse für das Antriebsrohr, und der Hub ist auf 3,1 mm Puffer
  ausgelegt.
- **Links:** Ein senkrechtes Fach mit ≈ 6000 mm² Platine wäre möglich. Aber alle X-Werte zählen von der linken Wand, das
  Gerät wird breiter, und links geht die Infusionsleitung ab (Clips D24/D25). Kein Vorteil gegenüber Variante 1.

---

## 3. Vergleich

| | Außen (mm) | Volumen | Platinen | Fläche gesamt | Bauhöhe neu | Optik | Aufwand CAD | Service |
|---|---|---|---|---|---|---|---|---|
| Heute | 169 × 100 × 80 | – | 1 | 5688 mm² | – | – | – | gut |
| 0a Lasche | gleich | 0 | 1 | ≈ 6070 mm² | ≤ 11 mm | gleich | sehr gering | gut |
| 0b Energie-Etage | gleich | 0 | 2 | ≈ 7600 mm² | ≤ 14–18 mm | gleich | gering | sehr gut |
| 1 Rucksack | 169 × 116 × 80 | +16 % | 2 | ≈ 14 700 mm² | ≤ 11 mm | Rückteil grau, Stangenklemme | mittel | gut |
| 2 Pultfront | 169 × 118 × 80 | +18 % | 1 | ≈ 9000 mm² | ≤ 15 mm vorn | flaches Pult, größeres Display | hoch | gut |
| 3 Sockel | 169 × 100 × 91 | +14 % | 1 | ≈ 14 000 mm² | ≤ 7 mm unter dem Deck | dunkler Sockel, „schwebt“ | mittel bis hoch | schlechter |

Die Varianten lassen sich kombinieren, z. B. 0a mit jeder anderen oder 0b mit 1.

## 4. Empfehlung (14.10.2026)

1. **Sofort und kostenlos:** 0a (Lasche vor dem Motor) in die jetzige Platine übernehmen, zusammen mit dem Paket ohne
   Mehrkosten aus dem Platzbedarf-Bericht.
2. **Reicht das nicht:** 0b (Energie-Etage). Das löst den Platzmangel ohne Änderung am Gehäuse und bringt den
   Energieteil direkt an Akku und DC-Buchse.
3. **Wenn das Gehäuse ohnehin neu soll:**
   - Variante 1 (Rucksack): mäßiger Aufwand, weil `Gehaeuse_T` schon in der Tabelle steht. Wirkt wie die Klinikgeräte
     mit grauem Rückteil und Stangenklemme.
   - Variante 2 (Pultfront): wenn zugleich ein größeres Display und ein flacheres Pult gewünscht sind. Der schönste, aber
     teuerste Weg.
4. **Variante 3** nur, wenn sehr viel Fläche gebraucht wird; Service und Steifigkeit sprechen dagegen.

## 5. Nächste Schritte

- [x] Entscheiden (14.10.2026): Variante 2, verfeinert als **2b Flachpult**. Entwurf als 3D-Ansicht (siehe 2b).
- [ ] Entwurf 2b mit dem Nutzer verfeinern, dann offene Punkte von 2b klären und CAD-Umbau planen.
- [ ] Für die gewählte Gehäusevariante ein Massenmodell auf einer Kopie im CAD (schattierte Ansichten zum Vergleich der
      Optik, wie `skizzen/Gehaeuse_Stand4_*.png`).
- [ ] 0b: Halterung und Kabelweg im CAD, Werkzeugwege zu den Zellschrauben, Bügel der Haube.
- [ ] 1: prüfen, welche der 15 Makros mit `Gehaeuse_T` unerwünscht mitwachsen (D04, D10, D20).

---

Quellen: [Soma Technology: B. Braun Perfusor Space](https://www.somatechnology.com/wp-content/uploads/2017/08/B-Braun-Perfusor-Space-Syringe-Pumps.pdf);
[Fresenius Kabi: Agilia SP Connect Datasheet](https://fresenius-kabi.com/content/dam/fresenius-kabi/gb/products/product-documents/medtech/agilia-connect-sp/IFT265%20Agilia%20SP%20Connect%20Datasheet.pdf.coredownload.inline.pdf);
[Fresenius Kabi: Agilia Connect SP MC WiFi](https://www.fresenius-kabi.com/gb/healthcare-professional-area/medtech/infusion-and-nutrition-systems/agilia-connect-range/agilia-connect-sp-mc-wifi);
[Mindray-Datenblätter (Ausschreibung Moldau)](https://storage.mtender.gov.md/get/c974656d-18c5-466e-9722-34db953d4968-1625498456028).
Freiräume und Parameter aus dem CAD (`Spritzenpumpe_Neuaufbau.FCStd` mit `D05_Korrektur_2`, 14.10.2026).
