# Anleitung 14 – Bedienfeld verdrahten (Tastenmatrix mit Dioden)

Stand 28.10.2026, Nachtrag 18.11.2026: **Matrix ohne Dioden** und **Tastenmodul** (zweiteiliger Tastenträger), siehe
die beiden Abschnitte am Ende. Gilt für die Trägerplatine v2 (Stecker J8 und J_PWR1), das Bring-up und die Firmware
0.4.0 ohne Änderung (`KEY_SCAN_ROWS = false` in `Config.h`). Quelle: Netzliste des Schaltplans,
`hw/PortExpander.cpp`, Lage der Tasten aus `makros/D14_Pult.FCMacro`. Bilder erzeugt mit
`pcb/tools/bilder_anleitung_14.py` und `pcb/tools/bilder_tastenmodul.py`.

## Die drei Regeln

1. Jede der sechs Matrix-Tasten sitzt zwischen **einer Zeile** und **einer Spalte**, mit einer Diode in Reihe.
2. **Der Ring der Diode zeigt zur Spalte** (J8 Pin 1–3), die Anode zum Taster.
3. Am Taster immer **zwei diagonal gegenüberliegende Beinchen** benutzen.

> **Achtung:** Das alte Bauhandbuch (Elektronik v1) legt den Ring zur Zeile. Für die Platine v2 gilt die
> umgekehrte Richtung. Der Grund: Die Firmware zieht die Spalten auf 0 V und liest die Zeilen, die auf der Platine
> mit 10 kΩ an 3,3 V hängen. Beim Drücken fließt der Strom also von der Zeile durch Taster und Diode in die Spalte.

## Belegung

| Taste | Zeile | Spalte |
|---|---|---|
| ▲ hoch | Zeile 0 = J8 Pin 4 | Spalte 0 = J8 Pin 1 |
| ▼ runter | Zeile 0 = J8 Pin 4 | Spalte 1 = J8 Pin 2 |
| ◀ links | Zeile 0 = J8 Pin 4 | Spalte 2 = J8 Pin 3 |
| ▶ rechts | Zeile 1 = J8 Pin 5 | Spalte 0 = J8 Pin 1 |
| OK | Zeile 1 = J8 Pin 5 | Spalte 1 = J8 Pin 2 |
| Spritze | Zeile 1 = J8 Pin 5 | Spalte 2 = J8 Pin 3 |

Nicht in der Matrix, **ohne Diode**:

| Teil | Anschluss |
|---|---|
| Start/Stopp | J8 Pin 6 und Pin 7 (GND), diagonale Beinchen |
| Duo-LED | rot → Pin 8, grün → Pin 9, Kathode → Pin 10 (GND). Die Vorwiderstände sitzen auf der Platine. Welches Bein welche Farbe hat, mit dem Diodentest prüfen. |
| Ein/Aus | eigener Stecker J_PWR1, beide Pins, Polung egal, diagonale Beinchen |

Pin 1 von J8 ist auf der Platine das eckige Pad. Markiere Pin 1 auch am Kabelstecker.

## Schaltbild

![Schaltbild der Tastenmatrix an J8](bilder/Anleitung_14_Schaltbild.png)

## Rückansicht: so liegt der Tastenträger beim Löten vor dir

Von hinten gesehen sind links und rechts vertauscht. Im Bild hängt die Zeile am Beinchen oben links und die Diode am
Beinchen unten rechts. Die andere Diagonale geht genauso. Der Drahtverlauf ist frei, es zählen nur die Lötpunkte.

![Rückansicht des Tastenträgers mit allen Leitungen](bilder/Anleitung_14_Rueckansicht.png)

![Eine Taste mit Diode im Detail](bilder/Anleitung_14_Taster.png)

## Schritte

1. **Taster prüfen:** Multimeter auf Durchgang an zwei diagonal gegenüberliegende Beinchen. Es piept nur, solange du
   drückst.
2. **Dioden anlöten:** an jedem Matrix-Taster die Anode (Seite ohne Ring) an ein Beinchen, Ring nach außen. Die
   blanken Drähte kurz halten oder mit Schrumpfschlauch überziehen, damit nichts ein Nachbarbeinchen berührt.
3. **Zeilen:** Zeile 0 verbindet ◀, ▲ und ▼, Zeile 1 verbindet ▶, Spritze und OK. Der Draht kommt jeweils an das
   diagonal gegenüberliegende Beinchen.
4. **Spalten** an die Ring-Enden der Dioden: Spalte 0 = ▲ + ▶, Spalte 1 = ▼ + OK, Spalte 2 = ◀ + Spritze.
5. **Start/Stopp, LED, Ein/Aus** nach der zweiten Tabelle.
6. Die Adern in den J8-Stecker crimpen: Pin 1–3 Spalten, 4–5 Zeilen, 6 Start/Stopp, 7 GND, 8–9 LED, 10 GND.

## Prüfen, bevor das Kabel an die Platine kommt

Multimeter auf **Diodentest**, am losen Kabelstecker messen:

| Rot an | Schwarz an | Taste | Anzeige |
|---|---|---|---|
| Zeile (Pin 4 oder 5) | Spalte (Pin 1, 2 oder 3) | die Taste aus der Belegung gedrückt | ≈ 0,6 V (1N4148) |
| Zeile | Spalte | losgelassen oder eine andere Taste | OL |
| Spalte | Zeile | gedrückt | OL, sonst ist die Diode verkehrt |

Die sechs Paare der Belegung einzeln durchgehen: Bei jedem Paar darf nur genau eine Taste etwas anzeigen.
Zusätzlich auf Durchgang: Zwischen den fünf Matrix-Adern (Pin 1–5) und Pin 6, 7 oder 10 darf nie etwas piepen.

## Prüfen mit der Platine (Bring-up `3`)

- Die Platine ausschalten und das Kabel an J8 stecken. Dann einschalten, das Bring-up läuft.
- Taste `3` senden und jede Taste einzeln drücken.
- Richtig: Die Taste erscheint **links** unter `cols:` mit dem richtigen Namen, z. B. `cols: R0C0=Up`. Die Namen:
  Up = ▲, Down = ▼, Left = ◀, Right = ▶, OK, Syringe = Spritze.
- Erscheint eine Taste nur rechts unter `rows:`, ist ihre Diode verkehrt herum eingelötet.
- Start/Stopp erscheint hier nicht, er hat seinen eigenen Pin.

## Typische Fehler

| Was du siehst | Ursache |
|---|---|
| Taste nur unter `rows:` | Diode verkehrt (Ring zur Zeile wie in v1). Umlöten. Sind alle sechs verkehrt, geht auch `KEY_SCAN_ROWS = true` in `Config.h`. |
| Taste dauernd gedrückt oder nie | Zwei Beinchen derselben Seite statt der Diagonale benutzt |
| Falsche Taste gemeldet | Auf der Rückseite spiegelverkehrt verdrahtet, oder Spalten bzw. Zeilen vertauscht |
| Mehrere Tasten falsch oder gar nichts | Stecker andersherum, Pin 1 prüfen |
| LED leuchtet in der falschen Farbe | Beinchen der Duo-LED vertauscht. Am besten die Crimpkontakte 8 und 9 im Stecker tauschen. Sonst `LED_COLORS_SWAPPED = true` in `Config.h` (am ersten Bedienfeld seit 28.10. so gesetzt), dann hängt Grün aber an den 22 kΩ und ist nicht mehr dimmbar. |
| Taste reagiert nur manchmal | Im Bring-up-Menü (nicht in Test `3`) die Taste halten und die Zeile gegen GND messen (Pin 4 oder 5). Richtig ist ≈ 0,8 V, der Expander erkennt „gedrückt“ bis 0,99 V. Liegt der Wert darüber, eine Schottky-Diode (z. B. BAT43) statt der 1N4148 einsetzen. |

## Ohne Dioden (seit 18.11.2026)

Die Dioden dürfen wegfallen. Ohne sie gibt es nur dann Phantomtasten, wenn **drei** Matrix-Tasten gleichzeitig gedrückt
sind. Die Firmware verwirft solche Fälle schon heute: Bei mehr als zwei Tasten bleibt der letzte Zustand
(`hw/PortExpander.cpp`, `popcount(mask) <= 2`). Beim Abfragen ist nur eine Spalte auf 0 V geschaltet, die anderen sind
hochohmig. Zwei Tasten gleichzeitig, z. B. ▲ + ▼ für den Service, werden deshalb weiter richtig erkannt.

Elektrisch ist es sogar besser: Gedrückt liegt die Zeile bei ≈ 0,3 V (10 kΩ zu 1 kΩ) statt bei ≈ 0,8 V mit der 1N4148.
Die Schwelle des Expanders liegt bei ≈ 1,0 V. Der Fehler „Taste reagiert nur manchmal“ fällt damit weg.

Was sich ändert:

- **Verdrahten:** Zeile und Spalte direkt an die zwei diagonalen Beinchen. Die Belegung (Tabelle oben) bleibt.
  Regel 2 (Ring zur Spalte) entfällt.
- **Prüfen am losen Stecker:** Multimeter auf **Durchgang** statt Diodentest. Für jedes Paar aus der Belegung piept es
  nur, solange genau diese Taste gedrückt ist. Die Richtung der Messspitzen ist egal.
- **Bring-up `3`:** Jede Taste erscheint jetzt links unter `cols:` **und** rechts unter `rows:`. Das ist richtig. Es
  zählt nur, dass links der richtige Name steht.
- **Typische Fehler:** Die Zeilen zu verkehrten Dioden gelten nicht mehr. Alle anderen Zeilen bleiben.

## Tastenmodul (zweiteiliger Tastenträger, seit 18.11.2026)

Das Tastenmodul ersetzt den einteiligen Tastenträger. Es wird in Param mit `GH_TT_Variante` = 2 gewählt, dann
`D14_Pult` ausführen. Das Pult bleibt gleich.

Aufbau des Moduls:

- **Rahmen** `D14_Tastenrahmen`: Die Taster werden von hinten eingelegt. Vorn hält eine Lippe sie fest.
- **Schale** `D14_Tastenschale`: ein geschlossener Kasten dahinter. Er verdeckt alle Lötstellen und Litzen.
- **Ausgänge:** Hinten kommt ein Bündel zu J8 heraus, direkt über dem Stecker. In der rechten Wand gehen zwei Litzen
  zu J_PWR1.
- **Löten:** am Tisch, nicht mehr am eingebauten Kunststoff.

![Tastenmodul: Ansichten](../../skizzen/D14_Tastenmodul_Ansichten.png)

**Teile:**

- Litze, außen höchstens Ø1,0 mm, z. B. 28 AWG. Für dickere Litze `GH_TM_Draht_D` messen, eintragen und `D14_Pult`
  neu laufen lassen: Ausgänge und Stege passen sich an.
- Schrumpfschlauch 1,6 mm.
- 4 × M2 × 12 und 3 × M2 × 6, beide mit flachem Kopf.
- XH-Gehäuse 10P und 2P mit Crimpkontakten.

**Verdrahtungsplan (Rückansicht, so liegt das Modul beim Verdrahten vor dir):**

![Verdrahtung des Tastenmoduls ohne Dioden](bilder/Anleitung_14_Tastenmodul.png)

Benutzt werden immer zwei diagonale Beinchen. In der Vorderansicht sind das oben links (Zeile bzw. Start/Stopp und
Ein/Aus) und unten rechts (Spalte bzw. GND). Dadurch liegen die Lötstellen weg von den Säulen der Befestigung.

**Litzenlängen innen:** Strecke × 1,3 + 10 mm, gerundet. Außen kommen bis zum Stecker etwa 50 mm (J8) bzw. 40 mm (PWR)
dazu. Am Muster anpassen.

| Netz | Stecker | Stücke innen (mm), in Reihenfolge der Kette |
|---|---|---|
| S0 (▶ → ▲) | J8 Pin 1 | 40 + 25 |
| S1 (OK → ▼) | J8 Pin 2 | 60 + 30 |
| S2 (Spritze → ◀) | J8 Pin 3 | 80 + 30 |
| Z0 (◀ → ▲ → ▼) | J8 Pin 4 | 40 + 40 + 30 |
| Z1 (Spritze → OK → ▶) | J8 Pin 5 | 40 + 40 + 25 |
| Start/Stopp | J8 Pin 6 / Pin 7 (GND) | 70 / 85 |
| Duo-LED (rot, grün, K) | J8 Pin 8, 9, 10 | je 45 |
| Ein/Aus | J_PWR1 | 40 und 25 |

**Schritte:**

1. **Beinchen kürzen:** An jedem Taster die zwei unbenutzten Beinchen bündig abknipsen, die zwei benutzten auf etwa
   2,5 mm kürzen. Hinter dem Taster sind 5,5 mm Platz.
2. **Ketten löten (am Tisch):** Schrumpfschlauch aufschieben, Beinchen und Litze verzinnen, kurz löten, Schlauch über
   die Lötstelle schrumpfen. An einem mittleren Taster der Kette kommen zwei Litzen an dasselbe Beinchen. Sauberer ist
   es, die durchgehende Litze dort auf 3 mm abzuisolieren und um das Beinchen zu legen. Die Duo-LED genauso: drei
   Litzen, jede Lötstelle mit Schlauch.
3. **Einlegen:** Den Rahmen mit der Lippe nach unten auf den Tisch legen. Die Taster in die Taschen setzen, die
   Beinchen zeigen nach oben. Die Litzen der LED durch das LED-Loch nach vorn führen, die LED hängt vorerst lose davor.
4. **Ausgänge:** Die 10 Litzen zu J8 als zwei Lagen zu fünf durch den Ausgang im Boden der Schale fädeln, die zwei
   Ein/Aus-Litzen durch das Fenster in der rechten Wand. Noch nicht crimpen.
5. **Schließen:** Die Litzen flach am Boden zwischen den Stützfüßen verlegen. Die letzten Zentimeter vor jedem Ausgang
   liegen unter einem Steg des Rahmens, das ist die Zugentlastung. Die Schale aufsetzen, das Modul umdrehen und
   3 × M2 × 6 von vorn eindrehen (Köpfe versenkt). Nichts darf klemmen: Jede Taste muss frei klicken.
6. **Prüfen** wie oben („Ohne Dioden“) mit Durchgang, dann die XH-Stecker crimpen (Pin 1 = Spalte 0, siehe Tabelle
   „Belegung“) und noch einmal prüfen.
7. **Einbauen:** Die LED von hinten in ihre Hülse im Pult stecken und wie bisher sichern. Das Modul auf die vier Dome
   setzen und 4 × M2 × 12 von hinten eindrehen, die Köpfe liegen versenkt. Danach Bring-up `3`.
