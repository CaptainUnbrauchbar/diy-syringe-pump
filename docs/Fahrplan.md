# Fahrplan zur Todo-Liste

Stand 29.09.2026. Grundlage: `todo.txt`, Projektdoku, Modell nach den Messwerten vom 29.09.
Reihenfolge: erst die Punkte, die viele gedruckte Teile betreffen (Weg in X), dann die Pakete, die
jeweils nur ein Teil neu drucken lassen. So wird nichts zweimal gedruckt.

## Phase 0 – Kleinigkeiten aus dem Aufbau-Protokoll (erledigt 29.09.)

| Punkt | Ergebnis |
|---|---|
| Motorwelle 21 statt 20 mm | in `Messwerte`; Wellenende 0,5 mm vor der Gehäusewand (knapp, stößt nicht an). `Messwerte` prüft das jetzt |
| D17: „Alias … zum Überschreiben nicht gefunden“ | behoben: D17 legt `Pico_Z0`, `HX711_Z0`, `TMC_Z0` selbst an |
| D11: „Boolean operation failed“ | harmlos: Nur zwischen `D11_Unterschale` und `D11_Korrektur_1` ist die Vereinigung der Werkzeuge ungültig (OpenCascade, viele berührende Flächen, kein einzelnes Werkzeug schuld). Nach der Korrektur ist D11 immer gültig. Bleibt als bekannte Meldung |
| Muldenschale 0,95 mm über der Wägezelle | Mulde jetzt mit 0,4 statt 0,5 mm Luft um den Zylinder (`Mulde_R` in `Messwerte`); Schale 1,05 mm. D12 und D10 ändern sich um 0,1 mm |
| D05 fährt bei vollem Hub 2 mm in die Bronzebuchse | echt im Modell: Die Buchse (10 mm Körper) sitzt nur 7 mm in D04 (X 157,5–164,5) und ragt 3 mm links heraus; D05 fährt bis X 156,5. → Phase 1, Messung am Gerät nötig |
| Hauptdatei `Spritzenpumpe_Aufbau.FCStd` | `sp_helfer.start()`, `Param_Export`, `STL_Export_2` finden das Dokument jetzt unabhängig vom Dateinamen; `Aufbau_Alles` speichert als `Spritzenpumpe_Neuaufbau.FCStd` |

## Phase 1 – Weg in X: Puffer an beiden Enden, D05-Mutter, Endschalter links (umgesetzt 29.09.)

**Ergebnis (Paket 3, `Hub_Korrektur_2`, D20 Stand 6):** Puffer 3,1 mm je Seite, Gehäuse 169, Gewindestange
152 aus der 200er, Rohr 159 unverändert (Klemmung Mitnehmer 11,2 / Kopf 21), Mutter 28, Mitnehmerplatte 8 mit
Gewindeeinsätzen für den Mutterflansch (Todo 3), Bronzebuchse mit Bund in der Stirnwand, Endschalter links mit
gemessenen Hebelmaßen (Todo 8), rechts kurz vor dem Anschlag. Offen: Stößelmaße des rechten Schalters
(`ES_Stoessel`, `ES_Stoessel_PT`, Platzhalter) messen; Druck und Test am Gerät.

Ursprüngliche Planung:

Todo-Punkte 3, 6, 8 und das offene Problem aus der Doku (Abschnitt 0.5). Sie hängen zusammen: alles
spielt am linken Anschlag (Mutter, Stellring, D02, Endschalter) und am rechten (D05 vor D04).

**Was das Modell heute sagt:**
- **Linkes Ende:** Die Druckfläche steht am Anschlag laut Modell 26,5 mm außerhalb des Gehäuses (Stange 159). Gemessen hast du 28,6 mm; **2,1 mm sind in der Antriebskette unerklärt**. Der Kolbenflansch der leeren Spritze liegt 26,8 mm außerhalb. Deshalb fehlen am Gerät etwa 1,8 mm bis „leer“.
- **Puffer:** links 1 mm Luft (Mutter bis Stellring), rechts 82 − 80,8 = 1,2 mm Hub und 0,8 mm bis D04. Das ist sehr knapp.
- **Reserven ohne längeres Gehäuse:**
  - `Mutter_Paket_L`: Das Layout rechnet mit 30, gemessen sind 27,4. Das sind 2,6 mm.
  - Stellring 8 → 4 mm (gedruckter Gewindering Tr8, PETG): 4 mm.
  - Luft und Wandabstände nachrechnen.

**Schritte:**
1. **Messen** (du), mit Kopf am harten linken Anschlag:
   - D02 rechte Fläche bis Mitnehmerplatte links;
   - Mitnehmerplatte links bis Kopffläche;
   - Stellringbreite und Lage des Mutterflanschs;
   - verbaute Gewindestange: 150 oder auf 156 gekürzt?
   - Bronzebuchse in D04: Steht sie links (zum Mitnehmer) aus D04 heraus, und wie weit? Wie weit ist
     es bei vollem Hub (Mitnehmer ganz rechts) von der Hülse des Mitnehmers bis zur Buchse bzw. zu D04?

   Damit finden wir die 2,1 mm.
2. **Weg-Haushalt** (ich): alle Maße der Kette in X als Tabelle, Soll und Ist, dazu Vorschläge. Ziel: je Seite mindestens 3 mm Puffer. Die Gehäuselänge bleibt 168, die 150er-Stange wird bevorzugt.
3. **Entscheidung** (du): welche Reserven genutzt werden und welche Teile neu gedruckt werden.
4. **Umsetzen** in den Makros, mit einem Teil-Makro je betroffenem Teil:
   - D05 Mutterflansch: Einsätze oder eine bessere Muttertasche statt Muttern ohne Platz (Todo 3);
   - Endschalter links (Todo 8): Hebelmodell nach deinen Maßen (Rolle etwa 12 mm über dem Gehäuse, 4 mm Schaltweg), dazu die Lage so, dass der Schalter sicher vor dem Anschlag der Mutter an D02 schaltet;
   - rechtes Ende: D05 und Buchse, Endschalter rechts.
5. **Test:** betroffene Makros auf einer Kopie, Vergleich, Kettenprüfung. Danach Druck und Messung am Gerät.

## Phase 2 – Antriebskopf-Paket (umgesetzt 29.09., Probedruck offen)

**Ergebnis:** D08 Stand 3 mit fünfter Klappenschraube (mittig unter den Servos, Dom mit Einsatz), Klappe
mit Wand und Boden 2 mm (`D08_Korrektur_1`), neues Teil `D22_Druckpolster` (TPU Ø28 × 1,5, drei Noppen
Ø2 × 1,5 in Löcher in der Druckfläche, geklebt). Dazu der Querstift an beiden Rohrenden (siehe unten).
Offen: Probedruck (Punkt 3).

**Querstift (Rohr gegen Herausziehen, 29.09.):** Beim Fördern steht die Stange unter Zug; die Klemmen
halten nur durch Reibung. Die vorhandenen M4 × 16-Madenschrauben sind zu groß: Über dem Rohr hat der
Mitnehmer nur 2 mm Material, und 16 mm reichen an beiden Enden bis zu den Servokabeln ins Rohr. Deshalb normale **M3-Senkkopfschrauben
ISO 10642** als Stift. Sie greifen etwa 1 mm in ein Loch Ø3,2 in **einer** Rohrwand und ragen nicht ins
Rohr (Kabel bleiben frei, kein durchbohrter Stift).

| Ende | Teil | Schraube | Lage |
|---|---|---|---|
| Kopf | D08_Klemmdeckel | M3 × 5 Senkkopf | von unten, mittig auf der Klemmlänge |
| Mitnehmer | D05_Mitnehmer | M3 × 12 Senkkopf | waagerecht von vorn, 2 mm unter der Rohrachse, 3 mm vor dem Hülsenende; die Klemmschrauben rücken dafür 3,5 mm an das Rohrende (Kabelausgang) |

Montage: Teile mit Rohr zusammenbauen, durch das Kernloch mit 2,4 mm die Rohrwand anbohren, Rohr ausbauen,
auf 3,2 aufbohren und entgraten, wieder einbauen und die Schraube eindrehen (sie schneidet ihr Gewinde
im Kunststoff selbst). Beide Enden im eingebauten Zustand bohren, dann sitzt das Rohr genau wie im Modell.

Ursprüngliche Planung:

Todo-Punkte 2 und 4, dazu der Probedruck von D09 (Todo 5 ist mit D09 Stand 4 konstruiert).

1. **Klappe steifer:**
   - eine fünfte Schraube mittig unter den Servos, gegenüber den zwei oberen (dort laufen keine Kabel);
   - ein Dom mit Einsatz im Hauptteil;
   - Wand prüfen. Die Klappe ist mit Stand 3 schon 8,5 statt 6 mm dick, der Boden 1,6 statt 0,7 mm.
2. **Druckpolster TPU:** neues Teil (D22), 1,5 mm (`FK_Polster_T`), höchstens Ø30, damit es nicht an das Band der Arme stößt. Kleine Noppen greifen in Löcher in der Druckfläche von D08, das Polster wird geklebt.
3. **Probedruck:** D08 Hauptteil, Klappe und ein Arm D09 zusammen drucken. Sitz auf der Welle, Griff am Flansch und Öffnen testen.

## Phase 3 – Elektronik und Blenden (umgesetzt 29.09., zusammen mit der neuen Front aus Phase 4)

**Ergebnis:**

| Todo | Teil | Umsetzung |
|---|---|---|
| Display hält nicht von selbst (7) | D14 | Neues Teil `D14_Displayhalter`: Rahmen hinter der Platine (Stege oben/unten, Stiftleiste frei), drückt sie 0,2 mm an, 2 × M2 × 5 direkt ins Plastik. Die Zapfen dienen nur noch der Lage, kein Verstemmen |
| Pico-Stecker stoßen an den Tastenträger | D14 | erledigt durch das geneigte Bedienfeld: Die Tasten liegen höher und weiter vorn, keine Überschneidung mehr |
| Pin-Kanal unter dem Pico zu kurz (12) | D17 | Schlitze beginnen bündig an der linken Taschenwand (0,57 mm vor der ersten Lötstelle) und laufen rechts 1 mm über die letzte Lötstelle aus dem Träger hinaus |
| Alle Platinen mit M2 direkt ins Plastik (13) | D17 | TMC2209, HX711 und Pico mit M2 × 6, Kernloch 1,8 (`ET_M2_Kern`), keine Muttern |
| Step-down-Halter fester (15) | D18 | Rastzungen 9 statt 6 mm breit, 1,35 statt 1,2 dick, Haken 0,6 statt 0,5 über der Kante, Wände 1,5 über der Platine. Etwa doppelte Haltekraft, Dehnung 2,4 % |

Ursprüngliche Planung:

| Todo | Teil | Vorschlag |
|---|---|---|
| Display hält nicht von selbst (7) | D14 | Rastnasen oder zwei Klemmstege an der Platine statt nur verstemmter Zapfen |
| Pico-Stecker (Dupont) stoßen an den Tastenträger D14 (227 mm³, im Modell gefunden) | D14/D17 | Tastenträger oder Pico-Lage anpassen |
| Pin-Kanal unter dem Pico zu kurz (12) | D17 | Kanal an beiden Enden verlängern (Lötstellen plus 1 mm Luft) |
| Alle Platinen mit M2 direkt ins Plastik (13) | D17 | TMC2209 und HX711 wie den Pico: Kernloch für M2 selbstschneidend, keine Muttern |
| Step-down-Halter fester (15) | D18 | Rastzungen dicker bzw. mehr Übergriff, Dehnung bleibt unter 3 % |

## Phase 4 – Gesamtbild (Front umgesetzt 29.09., weitere Punkte offen)

**Umgesetzt: geneigtes Bedienfeld** (Bilder `skizzen/Gehaeuse_Stand4_*.png`, `skizzen/Bedienfeld_Stand4.png`)
- Display und Tasten liegen auf einem Bedienfeld, das um 25° nach hinten geneigt ist. Mehr geht nicht,
  ohne dass das Gehäuse tiefer wird: Das Display liegt vor dem Motor (bei 25° bleiben knapp 2 mm), und
  oben begrenzt die Muldenschale.
- Form zwischen den Wangen: unten senkrecht bis zum Knick Z 39 (Band an der Unterschale), darüber die
  Schräge bis unter die Spritzenmulde. Die Muldenschale bildet oben die Lippe; vorn reicht die Mulde
  jetzt nur noch bis 11 mm unter die Spritzenachse. Die Spritze lässt sich so leichter einlegen, und die
  Skala ist von vorn zu sehen.
- Links bleibt eine schmale Wange (X 0–12), rechts der Turm über Wägezelle und Flanschgabel
  (ab X 140), beide in der bisherigen Kastenform mit R8. Das Gehäuse bleibt 169 × 100 × 80.
- Tastenlayout nach dem Perfusor Space: 2-zeiliges Steuerkreuz (▲ oben, ▼ unten, ◀ ▶ auf halber
  Höhe), rechts unten OK und Start/Stopp, oben Spritze und die Duo-LED. Die Symbole sind in die
  Kappen eingeprägt (▲ ▼ ◀ ▶, Ring für OK, Spritze, ▶‖ für Start/Stopp). Ein klassisches Kreuz mit
  drei Reihen passt unter der Muldenschale nicht.
- Montage wie bisher: Das Bedienfeld steht mit einer Nut auf der Feder des Bands und bleibt beim
  Abheben des Deckels mit seinen Kabeln an der Unterschale. Der Deckel fängt es von oben: Die Wangen
  greifen vor die seitlichen Zungen, die Muldenschale liegt über der Oberkante.

**30.09.:** Oben hält jetzt eine Lippe des Deckels die obere Zunge des Bedienfelds (Fuge 0,15 statt knapp 1 mm), dahinter eine senkrechte Anschlagfläche (0,05 mm Luft): Das Feld sitzt oben vorn und hinten fest.

**30.09.:** Niederhalter mit zwei gleichen Federn (doppelte Haltekraft). Die Stifte bleiben 4 × 20 und 4 × 12: weniger Axialluft auf der Federseite und langer Stift etwas tiefer in der Wange, Führung im Bügel ca. 3,4 mm. Ein Tragegriff am verlängerten Lagerbock wurde entworfen und wieder verworfen.

**Noch offen:**
- Kanten der Wangen neben Display und Tasten: Entwürfe in `skizzen/Entwurf_Wangen_Varianten.png`. Variante 3 (links bündig mit der Schrägen, Turm mit 4-mm-Fase) liegt als `D12_Korrektur_2` bereit (Bilder `skizzen/Variante3_*.png`), ist aber nicht in der Kette: Der Nutzer lässt das Design vorerst wie `D12_Deckel_4` (30.09.).
- ~~Senkrechte Gehäusekanten runden~~ ausprobiert und am 30.09. abends verworfen (Nutzer: eckig gefällt
  besser). `DK_Ecke_V` = 0, im Makro `D11_D12_Ecken_Rastnase` wieder einschaltbar.
- ~~Lippe der Mulde brechen~~ erledigt 30.09.: Fase 0,5 (`DK_Lippe_Fase`, D12_Deckel_4).
- ~~Deckel hinten links ohne Befestigung~~ erledigt 30.09.: Rastnase in Nut und Feder der Rückwand.
- ~~Taster, LED, Hall-Sensor messen~~ erledigt 30.09. (Messwerte); D07 mit flachen M2-Köpfen.
- Probedruck: Bedienfeld, Displayhalter und Tastenträger zusammen; Sitz des Displays und Tastengefühl
  prüfen.

Ursprüngliche Planung: Wenn Phasen 0–3 umgesetzt sind: Gehäuse und Bedienung nach der Designregel „so kompakt wie möglich,
so viel Platz wie nötig“ durchsehen. Dazu gehören Anschaulichkeit (Beschriftung und Symbole auf den
Kappen, Sicht auf die Spritze, Lage von Display und Tasten) und die Frage, ob sich durch Phase 1
Gehäuselänge sparen lässt.

## Arbeitsweise

- Je Punkt: Makro ändern → auf einer Kopie testen → Vergleich vorher/nachher → dir die geänderten Teile nennen. Kein kompletter Neuaufbau pro Änderung.
- Neue Messwerte immer in `Messwerte.FCMacro`.
- Nach jeder Phase: Doku (Abschnitte 0, 8, 9) und dieser Fahrplan werden aktualisiert.
