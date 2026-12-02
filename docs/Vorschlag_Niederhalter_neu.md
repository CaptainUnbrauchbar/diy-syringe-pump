# Vorschlag: Neuer Niederhalter (27.11.2026)

Feste Vorgaben: Gehäuse bleibt, gleiche Löcher wie heute (2 × M3 von unten bei X 102/118, Y 69,55), Spritze muss fixiert
sein. Ziel: intuitiv bedienbar, kleines Profil. Auf Wunsch zusätzlich Vorschläge mit neuer Befestigung, bei denen nur
Deckel B neu gedruckt wird.

Sechs Konzepte, alle als Probekörper auf einer Kopie des Testlaufs gebaut und geprüft (Einlegeweg frei, keine
Überschneidung mit Deckel, Spritze, Akku, Mitnehmer und untereinander, zu und offen). Nichts davon ist in der Makrokette,
Hauptdatei und Testlauf sind unverändert.

![Übersicht](../skizzen/Niederhalter_neu_Uebersicht.png)

**Empfehlung:** **A1 Rastriegel** – passt auf die heutigen Löcher, ist niedriger als die Spritze, rastet beim Eindrücken
von selbst ein und sperrt formschlüssig ohne Druck auf die Spritze. Wenn Deckel B ohnehin neu gedruckt wird: **B1
Klappbügel** (sichtbar zu, keine Mechanik außer Scharnier und Magneten, kleinste Deckeländerung) oder **B3
Schnappschelle** (gar nichts zu bedienen, am flachsten, hält aber nur über Federkraft).

## Worauf es ankommt

- **Was sperrt, was federt.** Die Mulde hält die Spritze nur bis 8 mm unter ihrer Achse. Ein Halter, der nur von hinten
  greift, muss die Schulter mehr als 26° über der Mitte berühren; dann klemmt er die Spritze gegen die vordere Muldenkante.
  Ein Teil, das sich dort um eine Achse dreht oder biegt, gibt beim Hochziehen immer nach – deshalb braucht der heutige
  Bügel Federkraft. Formschlüssig ohne Vorspannung halten nur:
  ein Riegel, der quer zur Hebekraft gleitet (A1, B2), ein Kniehebel über dem Totpunkt (A3) oder ein Bügel, der vorn und
  hinten verankert ist (B1).
- **Vorspannung stört die Kraftmessung.** Jedes Newton, mit dem der Halter die Spritze in die Mulde drückt, erzeugt
  Reibung (PP auf PETG, μ ≈ 0,3) parallel zur Wägezelle. Am 31.10. wurden ±0,6 N Reibung im Kraftweg gemessen. A1, A3,
  B1, B2 und B3 liegen mit 0,15–0,3 mm Luft an und drücken nicht.
- **Einlegen mit einer Hand.** Heute muss eine Hand den Bügel halten. A1, B2 und B3 rasten beim Eindrücken von selbst
  ein, A3 und B1 bleiben offen stehen, A2 bleibt weggedreht.

## Vergleich

| | Gehäuse | Einlegen | Entnehmen | Halt | Druck auf die Spritze | Höchster Punkt (zur Spritze oben) | Breite × Tiefe | sichtbar über dem Deckel |
|---|---|---|---|---|---|---|---|---|
| heute: Haube D10H | bleibt | Bügel anheben und halten, einlegen, loslassen | Bügel anheben | Federkraft ≈ 1,3–3 N | ja, Federkraft | Z 96,7 (+3,3) | 45 × 52 | 28,2 cm³ |
| **A1 Rastriegel** | bleibt | eindrücken, klick | Taste drücken, herausheben | formschlüssig | nein (0,25 Luft) | **Z 91,5 (−1,8)** | 30 × 34 | 11,9 cm³ |
| A2 Drehriegel | bleibt | Arm anheben, zur Seite drehen, einlegen, zurückdrehen | Arm wegdrehen | Federkraft | ja, Federkraft | Z 99,1 (+5,8) | 20 × 59 (Arm 11) | 7,7 cm³ |
| A3 Kniehebel | bleibt | Hebel hoch (bleibt offen), einlegen, Hebel runter | Hebel hoch | formschlüssig (3° über Totpunkt) | nein (0,16 Luft) | Z 97,4 (+4,0) | 28 × 62 | 9,6 cm³ |
| **B1 Klappbügel** | Deckel B neu (2 Magnettaschen) | Bügel nach hinten klappen (bleibt offen), einlegen, zuklappen: klick | Lasche vorn anheben | formschlüssig, Magnete halten zu | nein (0,3 Luft) | Z 96,1 (+2,8) | 28 × 74 (Band 18) | 8,4 cm³ |
| B2 Rastriegel im Deckel | Deckel B neu (Schlitz, Führung innen) | eindrücken, klick | Taste drücken, herausheben | formschlüssig | nein (0,25 Luft) | Z 90,9 (−2,4) | 18 × 26 | 2,8 cm³ |
| **B3 Schnappschelle** | Deckel B neu (2 Lippentaschen) | eindrücken, klick | herausziehen | Federkraft der Lippen | nein (0,2 Luft im Sitz) | **Z 87,3 (−6,0)** | 24 × 35 | 1,7 cm³ |

Maße in mm, Werte aus dem Modell. „Sichtbar über dem Deckel“ = Volumen aller Teile oberhalb Z 70.

## A – mit den heutigen Löchern

### A1 Rastriegel mit Drucktaste (empfohlen)

![A1](../skizzen/Niederhalter_neu_A1.png)

Ein Riegel (blau, 20 × 8 mm) gleitet in einem flachen Gehäuse hinter der Spritze schräg auf und ab, 35° gegen die
Senkrechte. Eine Druckfeder schiebt ihn nach vorn oben, bis seine Vorderkante 0,25 mm über der Zylinderschulter steht
(35° über der Mitte).

- **Einlegen:** Spritze von oben eindrücken. Der Zylinder drückt über die Schräge oben am Riegel diesen 3,3 mm zurück und
  läuft vorbei, dann schnappt der Riegel vor (Hub 5 mm).
- **Hält:** Beim Hochziehen drückt die Spritze genau quer zur Gleitrichtung auf den Riegel, er kann nicht ausweichen.
  Das gilt unabhängig von der Feder. Es gibt keine Vorspannung, nur 0,25 mm Luft.
- **Entnehmen:** Die Stirnfläche des Riegels ist die Taste. Sie steht 7 mm aus dem Gehäuse und wird bis fast bündig
  gedrückt, dann die Spritze herausheben. Mit einer Hand möglich (Daumen auf der Taste, Finger heben die Spritze).
- **Profil:** Der höchste Punkt liegt 1,8 mm unter der Oberkante der Spritze. Das Gehäuse ist 30 × 34 mm groß, die Skala
  bleibt bis auf 30 mm frei.
- **Teile:** Gehäuse (PETG weiß, 2 Einsätze M3 wie heute, 2 × M3 × 8 von unten durch den Deckel), Riegel (PETG blau,
  liegend gedruckt), Druckfeder ≈ Ø5 × 18 mm, Draht 0,5 (Sortiment) in einer Bohrung des Riegels. Haube, Stifte und
  Schenkelfedern von D10H entfallen.
- **Fehlbedienung:** Nicht ganz eingedrückt liegt der Riegel auf der Spritze, die Spritze steht zu hoch. Dann sitzt der
  Flügel nicht im Schalter (J6) und die Firmware meldet es wie heute.
- **Offen:** Riegel und Gehäuse müssen leicht gleiten (0,3 mm Spiel, Druckprobe). Der Anschlag oben fehlt im Modell noch
  (zwei Nasen am Riegel in Schlitzen der Gehäusewände). Die Federkraft liegt im Ziel bei 3–5 N, Eindrücken ≈ 5–8 N.

### A2 Drehriegel (Prinzip der Klinikpumpen)

![A2](../skizzen/Niederhalter_neu_A2.png)

Eine senkrechte Säule hinter der Spritze (Achse Y 52) trägt einen schmalen Arm (11 mm) mit TPU-Polster. Eine Druckfeder
im Sockel zieht die Säule nach unten, der Arm drückt dadurch von oben auf die Spritze. So halten auch der B. Braun
Perfusor Space und die BD Alaris.

- **Bedienung:** Arm 2,5 mm anheben und 90° nach links drehen, dort hält ihn eine Nocke oben. Spritze einlegen, Arm
  zurückdrehen.
- **Vorteil:** Sehr schmal, die Skala bleibt sichtbar, und der Arm passt sich an andere Durchmesser an.
- **Nachteil:** Der Arm hält nur mit Federkraft und drückt dauerhaft auf die Spritze (Reibung wie heute). Er steht mit
  5,8 mm über der Spritze am höchsten, und die Säule braucht eine Sicherung unten (Scheibe und M3).

### A3 Kniehebel-Spanner

![A3](../skizzen/Niederhalter_neu_A3.png)

Wie ein Schnellspanner aus der Werkstatt: Arm, Koppel und Hebel, alle auf einem Sockel an den beiden Löchern. Gefunden mit
einer Kinematik-Suche (`toggle_suche.py`): Gelenke bei Y/Z 50/84 (Arm), 66/80 (Hebel), Koppel 10,9 mm.

- **Bedienung:** Der Hebel liegt hinten flach. 90° hochklappen öffnet den Arm um 101°, er bleibt offen stehen. Spritze
  einlegen, Hebel herunterdrücken: Der Arm legt sich über die Spritze, die Koppel geht 3° über den Totpunkt und sperrt.
- **Vorteil:** Formschlüssig, gut sichtbar zu/offen, mit einer Hand bedienbar.
- **Nachteil:** Vier Gelenke (Stifte Ø3 oder M3-Schrauben). Spiel summiert sich an der Kralle (≈ 0,3–0,5 mm), Bauhöhe
  4 mm über der Spritze, offen steht der Arm 41 mm über dem Deckel. Alternative: kleinsten waagerechten Schnellspanner kaufen und nur
  Sockel und Kralle drucken (robust, sieht aber nach Werkstatt aus).

## B – neue Befestigung, nur Deckel B neu

### B1 Klappbügel mit Magnetraste

![B1](../skizzen/Niederhalter_neu_B1.png)

Ein Band aus PETG (18 × 2,5 mm) umschließt die Spritze von hinten über die Oberseite bis vor die Spritze, 0,3 mm Luft
rundum. Hinten dreht es auf einem Stift Ø4 × 20 (vorhanden) in einem niedrigen Bock, der auf den **heutigen Löchern**
sitzt. Vorn steht es mit einem Fuß auf dem Deckel. Zwei Magnete Ø6 × 2 im Fuß ziehen zu zwei Magneten Ø6 × 3 im neuen
Deckel B unter 0,6 mm Haut. Von außen ist kein Loch zu sehen.

- **Bedienung:** Lasche vorn anheben. Der Bügel klappt 93° nach hinten und bleibt liegen (Schwerpunkt 11 mm hinter dem
  Scharnier). Spritze einlegen, Bügel vorklappen, die Magnete schnappen ein.
- **Hält:** Formschlüssig, das Band ist vorn und hinten verankert. Die Magnete halten nur den Bügel zu. Geschätzt sind
  10–20 N nötig, bis die Spritze den Bügel aufdrückt (Probe).
- **Gehäuse:** Deckel B bekommt nur zwei Dome für die Magnete vor der Mulde (innen, 7 mm über dem Akku). Der Bock
  sitzt auf den heutigen zwei Löchern.
- **Vorteil:** Am leichtesten zu verstehen (wie ein Deckel), zu sieht man sofort, keine Feder, wenig Teile.
- **Nachteil:** Das Band verdeckt 18 mm der Skala. Offen steht es 53 mm über dem Deckel. Magnetkraft durch die Haut vorher
  messen.

### B2 Rastriegel im Deckel

![B2](../skizzen/Niederhalter_neu_B2.png)

Das Prinzip von A1, aber Führung und Feder liegen in einem Kasten unter dem Deckel (18 mm vom Mitnehmer, 22 mm vom
Akku). Aus einem Schlitz an der Hinterkante der Mulde schaut nur der blaue Riegel heraus, 18 mm breit und niedriger als
die Spritze.

- **Bedienung, Halt:** wie A1.
- **Vorteil:** Kleinstes sichtbares Teil eines formschlüssigen Halters (2,8 cm³).
- **Nachteil:** Großer Umbau an Deckel B (Kasten, Deckel des Kastens zum Einsetzen). Spritzwasser läuft durch den
  Schlitz in den Kasten (braucht Ablauf oder Lippe). Zum Tauschen des Riegels muss der Deckel ab. Die heutigen Löcher
  werden nicht gebraucht.

### B3 Schnappschelle in der Mulde

![B3](../skizzen/Niederhalter_neu_B3.png)

Zwei Lippen (24 mm breit) stehen vorn und hinten in Taschen an den Muldenkanten, ihr Fuß ist unten im Deckel geklemmt.
Oben biegen sie nach innen bis 32° über die Mitte. Im Sitz sind sie entspannt (0,2 mm Luft über der Schulter). Wie eine
Rohrschelle, oder wie die Lippen aus Entwurf E, aber in der Mulde und ohne Umbau der Kraftmessung.

- **Bedienung:** Spritze eindrücken, die Lippen weichen je 2,2 mm aus und schnappen zurück. Herausziehen genauso.
- **Hält:** Mit der Federkraft der Lippen. PETG 2 mm hat 25 mm freie Länge und 1,0 % Dehnung. Auszugskraft geschätzt
  5–15 N, einstellbar über die Dicke 2–2,5 mm (Druckprobe). TPU müsste dafür 3–4 mm dick sein.
- **Vorteil:** Nichts zu bedienen, am flachsten (6 mm unter der Spritzenoberkante), nichts hinter der Spritze, die
  Lippen sind Tauschteile.
- **Nachteil:** Kein echter Verschluss. Wer kräftig zieht, nimmt die Spritze heraus, das ist zugleich die Entnahme.
  Deckel B bekommt zwei Taschen mit Klemmleiste (2 mm über dem Akku), die Schlitze neben der Mulde sind offen.

#### B3 mit Federbacken (28.11.2026, auf Wunsch: ohne Verschleiß und Materialermüdung)

Seite mit 3D-Modell, Schnitten und Federrechnung: https://claude.ai/artifact/PSYKDydUW9FfMMC6xepidk
(`docs/entwuerfe/Niederhalter_neu/Perfusor_Federbacken.html`, gebaut mit `fb_bau.py`, zusammengesetzt mit `fb_seite.py`).

Statt federnder Lippen zwei starre PETG-Backen (14 mm breit), die sich auf Zylinderstiften Ø4 × 20 drehen. Die Kraft
kommt aus den beiden Schenkelfedern von D10H, je eine pro Backe, eine davon umgedreht eingesetzt. Die Stifte stecken in
Lagerböcken einer Wanne unter Deckel B; die Wanne hat einen abclipsbaren Boden für die Montage.

- Im Sitz liegt eine Nase hinter dem Drehpunkt unten am Deckel an. Die Spitzen (32° über der Mitte) haben 0,2 mm Luft,
  die Spritze bleibt kraftfrei.
- Beim Einlegen öffnen die Backen höchstens 6,0° (bei 9,5 mm Höhe), Platz für 9°. Der höchste Punkt liegt 4,8 mm unter
  der Spritzenoberkante.
- Kein Kunststoff federt. Im Draht liegt die Spannung bei 35–54 % Rm (0,8–1,2 mm Draht, 45° Vorspannung + 6°), sie
  schwankt je Klick um 130–200 MPa. Kriechen und Ermüdung sind damit kein Thema; die Pressung am Stift beträgt 0,6 MPa.
- Haltekraft (Herausziehen, mit Reibung μ 0,3): Draht 0,8 ≈ 2,3 N, 1,0 ≈ 5,4 N, 1,2 ≈ 10,9 N; Eindrücken etwas mehr. Die
  Drahtstärke der eingebauten Federn ist noch nicht gemessen.
- Ein zweiter Stift 4 × 20 wird gebraucht (der 4 × 12 ist zu kurz). Alternativen mit denselben Backen: Magnete,
  Federstahlband, kleine Druckfeder.

## Nächste Schritte

1. Konzept auswählen (auch Mischungen sind möglich, z. B. A1 jetzt, B2 mit demselben Riegel später).
2. Für A1: Makro `D10_Rastriegel` mit eigenen Tabellenwerten statt `D10_Niederhalter_Haube` in der Kette, mit
   Prüfungen wie oben. Dazu eine Druckprobe aus Gehäuse und Riegel, Feder aus dem Sortiment, Gleiten und Einrastkraft
   ausprobieren.
3. Für B1/B3: zuerst den Probekörper drucken (Bügel mit Magneten bzw. Lippen in einem Stück Mulde), erst danach
   Deckel B.

Offene Fragen: Welche Druckfedern sind vorhanden? Sollen außer der 50-ml-Perfusorspritze (Ø 30,7) weitere Spritzen
passen (dann nur A2)?

## Entstehung

Skripte in `docs/entwuerfe/Niederhalter_neu/`: `nh_bau.py` baut und prüft die sechs Konzepte auf einer Kopie des
Testlaufs (FreeCADCmd, Ausgabe `pruef.json`, `bau_log.txt`), `nh_export.py` schreibt Szenen (OBJ) und Schnitte X 110,
`render_alle.sh` rendert mit Blender 4.2 (`docs/archiv/CAD_Entwicklung/skripte/bl_render.py`), `blaetter.py` setzt die
Bildtafeln zusammen, `toggle_suche.py` sucht die Kniehebel-Kinematik. Grundlage: `Spritzenpumpe_Neuaufbau_Testlauf.FCStd`
(Hub_Reserve 5, Akkuwanne Stand 6).
