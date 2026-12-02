# Vorschlag: großes Touch-Display statt Tastenmatrix (28.10.2026)

Frage des Nutzers: Das 1,69″-Display und die Tastenmatrix (2 × 3) durch ein großes Touch-Display ersetzen, sodass nur
Ein/Aus und Start/Stopp als Tasten bleiben (beide haben eigene Pins). Breite mindestens 10 cm, Schwerpunkt Bedienung:
flüssig und optisch ansprechend. Das Pult darf neu gedacht werden.

**Vorgaben (Nachträge des Nutzers):**

- Passend zur Platine v2, ohne Änderung an der Platine. Erlaubt sind nur die heutigen Display-Pins (J2) und die frei
  gewordenen Matrix-Pins (J8, Pin 1–5).
- Das Display muss in Europa bestellbar sein. Matrix Orbital ist nicht lieferbar.

- Möglichst **keine zweite Platine** (Kosten, Zeit). Gesucht ist ein fertiges Modul mit eigenem Grafikchip, das über die
  vorhandenen Pins am Pico hängt.

Nichts davon ist umgesetzt. Entscheidung offen (Abschnitt 6).

## Marktplatz-Suche: bessere SPI-Displays (Nachtrag 28.10.)

![SPI-Displays im Pult](../skizzen/Display_Vergleich_SPI.png)

| Display | aktiv | Modul | passt? | Bewertung |
|---|---|---|---|---|
| **2,4″ IPS ST7789, 240 × 320** (BuyDisplay ER-TFTM024IPS-3; eBay.de „IPS 2,4″ ST7789 mit Rahmen“, ≈ 15 €) | 48,96 × 36,72 | 42,72 × 70,3 | ja (Öffnung s ≈ 5–48) | **Favorit**. Das Amazon-Modul nennt kein IPS. Viele 2,4″-Module sind TN (meist ILI9341). Bei ST7789 ist IPS üblich, aber nicht sicher: in Angebot oder Fotos auf „IPS“ achten |
| 2,8″ IPS ST7789, 240 × 320 (Massenmodule 50 × 69,2; Waveshare 2.8inch) | 57,6 × 43,2 | 50 × 69,2 | nur mit höherer Front | gleiche Firmware, 2,7-mal heute; die gerade Front müsste länger werden (Deckel vorn neu, Rundung kleiner), Pult höher |
| 3,5″ IPS ST7796S, 480 × 320 (Waveshare) | 73,4 × 49,0 | 61 × 92,4 | nein | mehr Pixel, aber 61 mm hoch; Bildpuffer 307 kB, ≈ 62 ms je Bild |
| 3,12″ OLED SSD1322, 256 × 64, einfarbig (AZ-Delivery) | 76,8 × 19,2 | 102 × 35 | ja | sehr kontrastreich, aber einfarbig (keine Alarmfarben), nur 19 mm hoch, alle Bildschirme neu |
| Farb-OLED über SPI | – | – | – | nur bis 1,5″ (SSD1351, 128 × 128); größere AMOLED (RM67162, SH8601, RM690B0) brauchen QSPI (≥ 6 Leitungen) und gibt es kaum als einzelnes Modul |

**Bezug 2,4″ IPS mit ST7789 (Stand 28.10.2026; das eBay-Angebot war veraltet):**

| Quelle | Teil | Bemerkung |
|---|---|---|
| Amazon | Senzooe „2.4 inch IPS LCD module 240x320 SPI ST7789“, ASIN B0BZMLPXSH / B0C74L78BS | auf amazon.com gelistet; auf amazon.de nach der ASIN suchen |
| AliExpress | „2.4 Inch IPS TFT LCD Display Module 240x320 SPI with ST7789, IPS Full View 12-pin Header“ (Artikel 3256810323333762) | Versand nach DE; IPS steht im Titel, die Beschreibung ist maschinell erzeugt |
| BuyDisplay | ER-TFTM024IPS-3 (4-Draht-SPI: Variante -4123), mit Adapterplatine | Hersteller mit Datenblatt und 3D-Modell (gut fürs CAD); Größe der Adapterplatine dort prüfen |
| DigiKey (EU-Lager) | Focus LCDs E24RA1-FW420-N, IPS, ST7789V, £16,84, 26 Stück | nur mit Flachkabel: FPC-Adapter und Vorwiderstand fürs Licht nötig (löten) |
| DigiKey | Newhaven NHD-2.4-CSXP-BREAKOUT (IPS, ST7789VI) | entfällt: Platine 85 × 69 mm, ab Werk parallel bzw. 3-Draht-SPI |
| Eckstein, Welectron, Voelkner | Waveshare 2″ LCD, IPS, ST7789VW (≈ 16 €) | sicher IPS und lieferbar, aber nur 1,4-mal heute (Plan C) |

Das ursprüngliche Amazon-Modul (2,4″, ST7789, 42,72 × 70,3 mm) nennt kein IPS. 2,4″-Module mit TN sind meist ILI9341.
ST7789 sitzt häufig auf IPS-Glas, sicher ist das aber nicht.

Prüfung am Teil: Ein IPS-Panel bleibt auch von sehr schräg (60–80°) farbtreu. Ein TN-Panel wird aus einer Richtung
blass oder zeigt umgekehrte Farben.

Fazit: Mehr Pixel als 240 × 320 gibt es über SPI erst ab 3,5″, und das passt nicht in die Front. Der Gewinn liegt in
**IPS statt TN** beim 2,4″. Größer geht nur mit 2,8″ (gleiche Auflösung) und höherer Front.

Die Tiefe ist kein Hindernis. Ohne Gehäusewände sind hinter dem Displaybereich (X 12–85) von s 7 bis s 59 überall
≥ 15 mm frei; unten begrenzt die Platine (s < 6), oben nur das Gehäuse.

## Umsetzung (28.10.2026 spät)

- **Bestellung:** Der Nutzer nimmt vorerst das günstige 2,4″ ST7789 von Amazon.
- **CAD:** `D14_Pult` Stand 7 hat zwei Varianten (`GH_Pult_Variante` 1 = 1,69″, 2 = 2,4″ mit den Tasten wie Variante 1,
  nur enger (das Steuerkreuz aus Stand 6 ist auf Wunsch des Nutzers verworfen), und den
  Tastenverbesserungen unten). Bilder `skizzen/D14_Pult_Variante24_*.png`, STL `STL/*_24.stl`; Einzelheiten in der
  Projektdoku (Nachtrag 28.10. spät).
- **Nächste Platine:** Das Bar-Display steht in `pcb/todo.md`.
- **Firmware für 320 × 240:** noch nicht umgestellt.

## Favorit des Nutzers: 2,4″ ST7789 (Amazon) mit Steuerkreuz (Nachtrag 28.10.)

Modul laut Händler: 2,4″, 240 × 320, ST7789, SPI, 3–5 V, 42,72 × 70,3 × 3,85 mm, aktiv 36,72 × 48,96 mm.

![Vorschau Pult mit 2,4″](../skizzen/Pult_Vorschau_TFT24.png)

**Firmware:** Der Controller ist derselbe wie heute. Im Scratchpad habe ich die Vorschau-Tour der echten Firmware mit
320 × 240 übersetzt. Geändert waren nur `SCREEN_W` 280 → 320 in `ui/Theme.h` und `DISPLAY_NATIVE_H` 280 → 320 in
`Config.h`, dazu der Display-Stub. Alle 242 Bildschirme liefen ohne Fehler; Menüs, Editor und Alarme nutzen die Breite
von selbst.

![Firmware bei 320 × 240](../skizzen/Firmware_320x240_Vorschau.png)

Auf der Hardware ist noch zu prüfen:

- Spaltenversatz des Panels (das 1,69″ hatte einen eigenen).
- `DISPLAY_ROTATION`.
- Bildpuffer 154 statt 134 kB.
- Ein Bild dauert bei 40 MHz etwa 31 statt 27 ms.

**Pult:**

- Display links, Fenster 50 × 38 mm.
- Steuerkreuz im Raster 14,5 mm mit OK in der Mitte, die Spritzen-Taste links oben.
- Rechts Start/Stopp und Ein/Aus (in der Mulde), oben rechts die LED. Dort sind wegen des Tropfkragens D31 nur
  ≈ 12 mm frei.
- Hinter allen Tastern ≥ 15 mm frei.
- Die Öffnung in der Front wächst von s 7–46,5 auf etwa s 4,6–48. Unterteil, Deckel und D30 werden neu gedruckt, D01
  und D27 bleiben.

**Tasten besser machen (gedruckte Kappen behalten):** Diese Ursachen sind aus dem Makro `D14_Pult` abgeleitet und noch
nicht am Gerät gemessen.

1. **Vorspannung:** Zwischen Bund der Kappe und Pultrückseite ist nur `TK_Spalt` 0,1 mm Luft. Schon kleine
   Drucktoleranzen drücken den Taster in Ruhe etwas an, dann fehlt der Knackpunkt.
   - Abhilfe: 0,4 mm, die Kappe sitzt dann nur auf dem Stößel.
   - Probe am Gerät: Lässt sich eine Kappe nicht spürbar ein Stück vor- und zurückschieben, ist sie vorgespannt.
2. **Doppelte Führung:** Die Kappe wird im Loch (0,2 mm Luft je Seite) und auf dem Stößel geführt. Sitzen Tastenträger
   und Pult nur 0,2 mm versetzt, reibt die Kappe, sie geht schwer und kommt träge zurück.
   - Abhilfe: Loch 0,4 mm Luft je Seite und eine Fase, die Kappe wird nur über den Stößel zentriert.
   - Material: PETG gleitet besser als PLA.
3. **Weicher Tastenträger:**
   - Unter den Tastern sind nur 1,5 mm (`GH_TT_T`), und Beinchenschlitze laufen durch die ganze Dicke.
   - Gehalten wird er von 4 Domen zwischen den Spalten. Die mittleren Tasten liegen weit weg, der Träger federt dort
     nach und schluckt den Klick.
   - Abhilfe: 3 mm, Rippen zwischen den Taschen, Dome nah an jedem Tasterpaar.
4. **Kappe kaum über dem Pult:** Die Kappe steht nur 0,8 mm vor (`TK_Ueber`), der Finger trifft leicht den Rand.
   - Abhilfe: 1,8 mm, Oberseite leicht gewölbt nach innen (0,3–0,4 mm), Kante gerundet.
5. **Besserer Taster:**
   - Omron B3F-4055: 12 × 12 × 7,3 mm wie heute, 2,55 N, klarer Knackpunkt, 10 Mio. Schaltspiele, Prellen höchstens
     5 ms.
   - Er hat einen runden Stößel: Die Kappe braucht einen runden Sitz und eine Abflachung im Loch gegen Verdrehen
     (Symbole).
6. **Firmware:**
   - Den Tastenklick (Einstellung „Tastenklick“) einschalten.
   - Wo es keinen langen Druck gibt, beim Drücken statt beim Loslassen auslösen.
   - Bei OK sofort sichtbar quittieren, auch wenn die Aktion erst beim Loslassen kommt.

Punkte 1–4 sind reine CAD-Änderungen an Pult, Tastenträger und Kappen. Gemeinsam mit dem neuen Pult für das 2,4″
gedruckt kosten sie nichts extra.

## Größeres Display ohne Touch und bessere Tasten (Nachtrag)

Anlass:

- Die gedruckten Kappen sind nicht ideal.
- Die Taster sind verlötet, ein Tausch geht nur mit dem Lötkolben.
- Ohne Touch bleiben Bedienlogik und Bildschirme der Firmware erhalten.

![Display ohne Touch und Tastenvarianten](../skizzen/Touch_Vergleich_Tasten.png)

**Display:** Das größte, das in die Front passt und die Firmware kaum ändert, ist das **2,4″ mit 320 × 240**
(Waveshare 2.4inch LCD Module, ILI9341, 70,5 × 43,3 mm, aktiv 48,96 × 36,72 mm).

- Fläche 2-mal so groß wie heute.
- Pixel 0,153 statt 0,117 mm. Die heutigen Bildschirme werden dadurch ohne Umbau 1,3-mal größer und bekommen 40 px mehr
  Breite.
- Treiber `Adafruit_ILI9341` statt `Adafruit_ST7789`, gleicher Bildpuffer (320 × 240 × 2 = 154 kB).
- Anschluss an J2 wie heute.
- Die Öffnung muss 3,8 mm höher werden (Unterteil, Deckel, D30; D01 und D27 bleiben).
- Es ist ein TN-Panel. Quer eingebaut ist die Ablesbarkeit von oben meist gut, von der Seite schwächer. Am Muster prüfen.
- Ohne Gehäuseänderung: 2″ IPS (Waveshare, ST7789), aber nur 1,4-mal so groß.

**Tasten:**

| | Lösung | Wartung | Gefühl, Reinigung | Aufwand, Kosten | Platz |
|---|---|---|---|---|---|
| T1 | Metalltaster 12 mm, z. B. Onpow GQ12 oder RND 210 (IP65, IK08), von hinten verschraubt; Kabel gesteckt oder gecrimpt, keine Kappen, kein Tastenträger | Mutter lösen, Stecker ab | klarer Druckpunkt, Edelstahl/Alu, dicht | Teile von der Stange; Symbole nur, wo der Hersteller sie anbietet, sonst Gravur im Pult | 8 Taster als 2 × 4; oben rechts nur 12 mm Tiefe (Säule, `D31_Tropfkragen`), dort ein kurzer Taster oder die LED; Bautiefe laut Datenblatt prüfen (angenommen 22 mm) |
| T2 | Folientastatur nach eigenem Layout mit Metallkuppen, aufgeklebt, ein Flachkabel mit 2,54-mm-Buchse | ganze Folie tauschen (Ersatz billig) | wie bei Klinikpumpen, abwischbar | Sonderanfertigung: Werkzeug einige 100 \$, dann wenige \$ je Stück; das Layout mit Symbolen kann ich als Zeichnung liefern | frei, flach (≈ 1 mm) |
| T3 | Taster 12 × 12 auf einer kleinen, bei JLC bestückten Tastenplatine mit JST-Stecker, fertige Kappen (z. B. Omron B32) | Stecker ab, Platine tauschen | wie heute, aber glatte Kappen | kleine zweite Platine (einfach, billig) | wie heute |

- **Matrix ohne Dioden:** Bei T1 und T2 hängen die 6 Tasten der Matrix direkt an J8 (Spalten 1–3, Zeilen 4–5).
  Start/Stopp liegt an J8-6/7, Ein/Aus an J_PWR1. Ohne Dioden gibt es nur bei drei gleichzeitig gedrückten Tasten
  Phantomtasten; die Firmware verwirft solche Fälle. Zwei Tasten wie ▲ + ▼ für den Service gehen weiter.
- **Keine Platinenänderung:** Alle drei Varianten kommen ohne Änderung an der Platine v2 aus.

## Einfache Lösungen: SPI-Module mit Stiftleiste (Nachtrag, weniger Aufwand)

Die Firmware zeichnet heute in einen Bildpuffer (280 × 240) und schickt ihn mit `Adafruit_ST7789` über SPI. Ein
SPI-Modul mit etwa 320 × 240 behält deshalb Treiber und Bildschirme fast unverändert. Grenze ist die Höhe der Front
(≈ 47 mm): Module im Format 4:3 passen nur bis 2,4″ (2,8″-Module sind etwa 50 mm hoch).

![Einfache Lösungen im Pult](../skizzen/Touch_Vergleich_einfach.png)

| | Modul | aktiv | Fläche | Gehäuse | Anschluss | Firmware |
|---|---|---|---|---|---|---|
| M1 | Waveshare 2″ LCD, IPS 320 × 240, ST7789VW, 58 × 35 mm | 40,8 × 30,6 | 1,4 × | passt | J2 wie heute | Breite 280 → 320 (≈ 1 Tag); Tasten bleiben |
| **M2** | **Waveshare 2″ Capacitive Touch LCD**, IPS 320 × 240, ST7789T3 + Touch CST816D (I²C), 58,8 × 37,1 mm, Stecker GH1.25 mit Kabel auf Einzelstecker | 40,8 × 30,6 | 1,4 × | passt | J2 + J8 (Tabelle unten) | Breite 320, Gesten als Tasten (wenige Tage); Matrix entfällt |
| M3 | AZ-Delivery 2,4″, 320 × 240, ILI9341 + XPT2046 (resistiv), 77 × 42,7 × 8,7 mm | 48,9 × 36,7 | 2,0 × | Öffnung +3,2 mm | J2 + J8, MISO auf GP18 | Treiber ILI9341, Touch selbst auswerten; TN-Panel (Blickwinkel) |

Bezug: M1 und M2 bei Eckstein und Welectron, M3 bei AZ-Delivery (alle Deutschland).

**M2 an der Platine v2** (nur J2 und J8, keine Platinenänderung):

| Modul | Platine v2 |
|---|---|
| VCC | J2-2 (+3,3 V) |
| GND | J2-1 |
| SCLK | J2-3 (GP10) |
| MOSI | J2-4 (GP11) |
| DC | J2-6 (GP19) |
| CS | fest an GND (einziges Gerät am SPI-Bus) |
| BL | J2-8 (+3,3 V), wie heute |
| RST (LCD) | J8-1 (TCA9555 P00 über 1 kΩ) |
| TP_SCL / TP_SDA | J2-5 (GP18) / J2-7 (GP22), I²C in Software; Pull-ups prüfen (sonst 4,7 kΩ nach 3,3 V im Kabel) |
| TP_RST | J8-2 (P01 über 1 kΩ) |
| TP_INT | J8-4 (P03, Pull-up vorhanden), wahlweise; sonst abfragen |

**Firmware bei M2:**

- Es bleibt beim Adafruit-Treiber, mit `SCREEN_W` 320 statt 280. Die Bildschirme bekommen 40 px mehr Breite und
  müssen nicht neu entworfen werden.
- Der Touch-Chip erkennt Gesten selbst: Wischen in vier Richtungen, Tippen, langes Drücken. Das steht in den üblichen
  CST816-Datenblättern, für den CST816D noch prüfen.
- Diese Gesten werden zu den heutigen Tastenereignissen ◀ ▶ ▲ ▼ OK und „OK halten“. Dazu kommt Tippen auf Zeilen und
  Softkeys. Die Bedienlogik bleibt.

**Preis dafür:** Die Anzeige wird nur 1,4-mal so groß. Größer geht nur im Bar-Format, und dann müssen alle Bildschirme
neu entworfen werden (A, B).

## Alle Vorschläge im Pult (maßstäblich)

![Vergleich im Pult](../skizzen/Touch_Vergleich_Pult.png)

| | Display | Modul | rechts frei | Höhe | eigene Platine |
|---|---|---|---|---|---|
| A | 3,9″ EVE FT811, 480 × 128 (Crystalfontz) | 105,5 × 37,0 | 40 mm | passt in die Öffnung von heute | **nein** |
| B | 4,58″ 960 × 320 (BuyDisplay) | 117,9 × 40,4 | 28 mm | Öffnung +1 mm (Unterteil, Deckel, D30) | HMI: nein, braucht aber 5 V; sonst ja |
| C | 5,2″ 480 × 128 (Winstar, Raystar) | 140,4 × 49,9 | 5 mm, Tasten passen nicht | 3 mm zu hoch | ja |
| D | 4,3″ 16:9 EVE (Riverdi) | 105,5 × 67,2 | 40 mm | 20 mm zu hoch | nein |
| E | 5″ 16:9 EVE | 120,7 × 75,8 | 25 mm | 29 mm zu hoch | nein |

## Variante B als HMI: was man braucht (Nachtrag, der Nutzer tendiert dazu)

Modul: BuyDisplay ER-TFT4.58-1-5982, 4,58″ 960 × 320 mit eigener Steuerplatine (LT7689, 150 MHz, 1 Gbit NAND für
Bilder und Schriften). Option „Capacitive Touch Panel with Controller“ (+\$12): Touchglas mit eigenem Touch-Chip (bei
BuyDisplay meist GT911), den die Steuerplatine selbst ausliest.

- **Schnittstelle:** UART, nicht SPI. Das ist kein Nachteil. Zwei Pins an J2 werden über PIO zur UART (`SerialPIO`):
  - GP18 (J2-5, heute RES) als TX zum Display,
  - GP19 (J2-6, heute DC) als RX vom Display,
  - J2-1 als GND.
- **Strom:** 5 V aus J7 Pin 2 (+5V_SERVO) und GND aus J7 Pin 3, über ein Y-Kabel am JST-XH-4P.
  - +5V entsteht im TPS54302 und versorgt über D1 auch den Pico. Es liegt also immer an, wenn der Pico läuft, auch bei
    der Ladeanzeige nach dem Ausschalten.
  - J7 hängt hinter der Polyfuse F_SERVO1 (1,5 A) und C1 (470 µF). Display und Servos teilen sich diese Sicherung.
    Löst sie aus (Servo blockiert), geht auch das Display aus; der Pico läuft weiter (vor der Sicherung) und muss das
    erkennen und Alarm geben.
  - Alternative: +5V an TP5 vor der Sicherung abgreifen (ein Draht), dann mit eigener Sicherung im Kabel (z. B.
    500 mA).
- **Mitbestellen:**
  - Debug-/Update-Platine von BuyDisplay (etwa \$3,7) oder ein USB-UART-Adapter mit 3,3 V. Darüber kommt das
    UI-Projekt aus dem „UI Editor II“ (Windows) in den Flash des Displays.
  - Das passende Anschlusskabel.
- **Vor dem CAD aus dem Datenblatt:**
  - Maße mit Touchglas und Steuerplatine.
  - Lage und Typ des Steckers.
  - Strom an 5 V.
  - UART-Pegel: Der LT7689 arbeitet mit 3,3 V, das passt zum Pico. Bei 5-V-Pegel gehört ein Spannungsteiler ins Kabel.
- **Gehäuse:** Das Modul ist 40,4 mm hoch (ohne Touchglas), die Öffnung heute 39,5 mm. Unterteil, Deckel und D30 müssen
  um etwa 1 mm wachsen, das Pult wird neu (Fenster 110,3 × 36,8, Tasche für das Touchglas). D01 und D27 bleiben.
- **Firmware:**
  - Die Oberfläche entsteht im UI Editor (Seiten, Bilder, Schriften mit Umlauten, Touch-Flächen).
  - Der Pico schaltet nur Seiten um, setzt Werte und Texte und bekommt Touch-Ereignisse zurück.
  - Die heutigen `Painter`-Bildschirme, Vorschau-Bilder und Simulator-Ansichten gelten dafür nicht mehr; die Logik
    (Zustände, Alarme, Assistent) bleibt.
  - Dazu ein Lebenszeichen vom Display: Bleibt es aus, Alarm über Summer und LED.
  - Start/Stopp und Ein/Aus bleiben echte Tasten.

## Ohne eigene Platine (Nachtrag 28.10. abends)

Das passt zu allen Vorgaben (nur J2 + J8, 3,3 V vom Pico, fertig kaufbar, in die Front):

**Crystalfontz CFA480128E0-039TC: 3,9″, 480 × 128, Grafikchip EVE FT811, kapazitiver Touch, SPI**

| | Datenblatt (Release 2025-11-14) |
|---|---|
| Modul | 105,5 × 37,0 × 10,7 mm; passt in die **heutige** Öffnung (145 × 39,5), Unterteil, Deckel und D30 bleiben |
| Aktive Fläche | 95,0 × 25,3 mm (knapp unter 10 cm), 0,198 mm je Pixel (128 ppi), 300–400 cd/m² |
| Versorgung | Logik 3,3 V, höchstens 36 mA; Hintergrundlicht 3,3–5,5 V, an 3,3 V höchstens 124 mA → **zusammen ≈ 160 mA an J2** |
| Schnittstelle | SPI (einfach oder Quad), /CS, /PD, /INT, 30-pol. Flachkabel 0,5 mm (Kontakte unten) |
| Preis | \$83–112 bei Crystalfontz (USA); Lieferung in die EU beim Händler bestätigen |

Anschluss ohne eigene Platine: eine fertige Adapterplatine für 30-pol. FFC 0,5 mm auf 2,54 mm (Massenware) und Kabel
zu den JST-XH-Steckern.

| Platine v2 | Modul (J_HOST) |
|---|---|
| J2-1 GND | GND (alle GND-Pins 1, 4, 7, 9, 11, 13, 15, 17, 19, 24, 27, 30) |
| J2-2 +3,3 V | 3V3 (Pins 2, 3, 5, 6) |
| J2-8 +3,3 V | BLPWR, Hintergrundlicht (Pins 25, 26, 28, 29) |
| J2-3 SCK (GP10) | SCK (8) |
| J2-4 MOSI (GP11) | MOSI (10) |
| J2-6 DC (GP19) | MISO (12); der Pico liest über PIO-SPI oder kurz per Software (nur wenige Bytes je Bild) |
| J2-7 CS (GP22) | /CS (18) |
| J2-5 RES (GP18) | /PD (22) |
| J8-4 KEY_ROW0 (TCA9555 P03, 10 kΩ Pull-up) | /INT (20), wahlweise; Touch und Status lassen sich auch je Bild abfragen |

Bewertung:

- **Flüssig:** Der FT811 zeichnet selbst, der Pico schickt nur Befehlslisten (wenige KB je Bild).
- **Geglättet:** Schrift und Kanten sind geglättet, es gibt fertige Bedienelemente (Tasten, Schieber, Balken), und der
  Touch arbeitet über Tags.
- **Gröber als das 4,58″:** 480 × 128 entspricht etwa einem Autoradio. Die Fläche ist 2,6-mal so groß wie heute.
- **FT811 (EVE2) hat keinen Flash:** Eigene Schriften mit Umlauten lädt der Pico beim Start in den 1 MB großen
  Grafikspeicher.

![Pult mit 3,9″-EVE-Modul](../skizzen/Touch_Entwurf_Pult_EVE39.png)

![Bildschirm 480 × 128](../skizzen/Touch_Entwurf_Bildschirm_480x128.png)

**Andere fertige Module mit eigenem Grafikchip:**

| Modul | Warum nicht |
|---|---|
| BuyDisplay 4,58″ 960 × 320 Smart UART HMI (Grafikchip LT7689, UART) | Bestes Bild und passt in die Front, aber die Geschwistermodelle brauchen **5 V**, und an J2 gibt es nur 3,3 V. Ginge nur mit 5 V vom Servo-Stecker J7 (Y-Kabel, außerhalb der Pin-Vorgabe). Die Oberfläche entsteht im UI-Editor des Herstellers. |
| Matrix Orbital EVE4x-52A (5,2″ 480 × 128, BT817) | nicht lieferbar |
| Riverdi, Bridgetek, Newhaven, Crystalfontz EVE in 4,3″ / 5″ | nur 16:9 (67–76 mm hoch), passen nicht in die Front |
| Nextion, 4D Systems, DWIN | 16:9 oder < 10 cm, meist 5 V |
| Waveshare ESP32-S3-Touch-LCD-3.49 | nur ≈ 85 mm breit, eigene Firmware |

Alles mit dem 4,58″-Panel ohne eigenen Chip (Varianten A, B, D unten) braucht eine zweite Platine.

## Kurzfassung (erste Fassung, mit eigener Pultplatine)

- **Platz:** Die Front ist breit und flach. Heute ist in der Gehäusefront eine Öffnung von **145 × 39,5 mm**, dahinter
  sind fast überall **≥ 15 mm** frei. Mit kleinen Änderungen an Unterteil, Deckel und D30 (nicht an D01/D27) passt ein
  Modul bis etwa **155 × 47 mm**. Ein übliches 16:9-Display mit ≥ 10 cm Breite ist 65–76 mm hoch und passt nicht. Es
  passen **Bar-Displays** im Format um 3:1.
- **Platine v2:** J2 bietet 5 schnelle GPIOs (GP10, GP11, GP18, GP19, GP22) und nur **3,3 V vom Regler des Pico**
  (empfohlen höchstens 300 mA). Die 5 Matrix-Pins an J8 hängen am Portexpander TCA9555. Sie taugen für langsame
  Signale (einmalige Einstellung beim Start, Interrupt-Abfrage), nicht für Bilddaten.
- **Empfehlung:** **4,58″ IPS, 960 × 320, kapazitiver Touch**, angesteuert über den **Grafikchip EVE BT817** auf einer
  kleinen Pultplatine.
  - Der Pico schickt über SPI an J2 nur kurze Zeichenlisten, der BT817 zeichnet das Bild und liest den Touch.
  - Der frühere DC-Pin wird MISO, der frühere Reset-Pin PD_N.
  - Die Matrix-Pins stellen das Panel beim Start ein.
  - Strombedarf etwa 120–210 mA an 3,3 V (Schätzung, Datenblatt fehlt).
  - Es bleibt bei einer Firmware auf dem Pico.
- Ein **ESP32-S3** als Bedienprozessor ginge an denselben Pins (UART), braucht aber 200–310 mA an 3,3 V. Das passt
  nur mit gedrosseltem Hintergrundlicht.
- **Bezug in Europa:**
  - Das 4,58″ mit Touch gibt es nur direkt beim Hersteller (BuyDisplay/EastRising, Versand aus Shenzhen nach
    Deutschland, mit Einfuhrumsatzsteuer) oder über AliExpress. Ein EU-Lager mit Touch habe ich nicht gefunden.
  - Ohne Touch liegt es bei Mouser und DigiKey (Adafruit 5805).
  - Ein Bar-Display ab 10 cm mit Touch und RGB **aus EU-Lager** gibt es nur in 5,2″ mit 480 × 128 (Winstar bei
    Unisystem, Polen). Es ist gröber und passt knapper in die Front (Abschnitt 2a).
  - BT817Q: DigiKey, LCSC/JLC C3228597.
  - EVE-Modul zum Entwickeln: Riverdi (Polen).

## 1 Messung im Modell

Testlauf-Stand vom 28.10. (mit `D14_Pult` Stand 5). Gemessen wurde senkrecht zur Front, mit einem Raster von 0,5 mm,
ohne die Teile, die neu gedacht werden (Pult, Tastenträger, Displayhalter, Kappen, Display, Taster, LED).

| Größe | Wert |
|---|---|
| Front | 12,1° gegen die Senkrechte, gerades Stück 54,8 mm lang (Sockel Z 7,4 bis Z 61), darüber die Rundung zum Deckel |
| Pult heute | 156 × 46 mm (X 6,5–162,5, s 2,5–48,5), 3 mm dick, 1,6 mm vor der Front |
| Öffnung in der Front heute | X 12–157, s 7–46,5 (145 × 39,5 mm); seitlich die Pultsäulen, unten Frontleiste D30 und Platine v2, oben das Band des Deckels |
| Freie Tiefe hinter der Öffnung | ≥ 10 mm auf 145 × 39,5 mm, ≥ 15 mm auf 145 × 35,5 mm, meist 20–40 mm (bis Akkuwanne D18, Motor, Platine) |
| Engstellen | rechts oben (X 139–157, s 42–46) und rechts (X 152–157, s 21–33) 12–17 mm (Säule, `D31_Tropfkragen`); unten s < 7 die Platine (3,4 mm hinter der Front) |
| Größtes mögliches Modul | etwa 155 × 47 mm (Öffnung bis s 5–52; D01 und D27 bleiben unverändert) |

![Freie Tiefe hinter der Front](../skizzen/Front_freie_Tiefe.png)

Die Tiefe reicht für ein Modul mit Platine (2–5 mm Panel, etwa 10 mm mit Platine). Es begrenzt nur die **Höhe** (s).

## 2 Was passt (Breite ≥ 10 cm)

Maße aus den Datenblättern und Shops. Mit „gerechnet“ markierte Maße folgen aus Diagonale und Auflösung.

| Display | Auflösung | aktiv (mm) | Modul (mm) | ppi | Schnittstelle | Touch | Front |
|---|---|---|---|---|---|---|---|
| **4,58″ Bar** (BuyDisplay ER-TFT4.58-1, RJY GX046-40RA-A1, tw-display, Youritech ET046BA02) | 960 × 320 | 110,3 × 36,8 | 117,9 × 40,4 × 2,0 (ohne Touch; RJY 118,8 × 41,6 × 2,5) | 220 | ST7701S: 3-Draht-SPI zum Einstellen + RGB 18 Bit; Hintergrundlicht 8 LEDs parallel | optional, GT911 | **passt**, Öffnung +1 mm |
| 4,58″ als Smart UART HMI (BuyDisplay) | 960 × 320 | wie oben | wie oben + Steuerplatine | 220 | UART, Oberfläche im UI-Editor des Herstellers | optional | passt |
| 5,2″ Bar als fertiges EVE-Modul (Matrix Orbital EVE4x-52A) | 480 × 128 | 127,2 × 33,9 | 140,4 × 49,9 | 96 | BT817, SPI/QSPI, 3,3 V | optional kapazitiv | nicht lieferbar |
| 5,2″ Bar (Winstar WF52ATLASDNG0 / WF52ATZASDNG0, Raystar RFS520A-…-DNG) | 480 × 128 | 127,2 × 33,9 | 140,4 × 49,9 × 5,0 | 96 | RGB 24 Bit (ST7252) | PCAP | sehr knapp (Höhe), rechts nur 16 mm für Tasten; 350 cd/m²; **EU-Lager** (Unisystem) |
| 3,9″ Bar (Newhaven NHD-3.9-480128AF-ASXP-CTP, Crystalfontz CFAF480128A1-039TC, Raystar RFS390) | 480 × 128 | ≈ 95 × 25 (gerechnet) | | 125 | RGB bzw. EVE | kapazitiv | < 10 cm |
| 3,49″ Bar mit ESP32-S3 (Waveshare ESP32-S3-Touch-LCD-3.49) | 640 × 172 | ≈ 85 × 23 (gerechnet) | | 190 | fertiges Board | kapazitiv | < 10 cm |
| 5,8″ / 6,2″ / 6,5″ Bar (800 × 320, 960 × 360, 1024 × 400) | | ≈ 137–153 × 55–60 (gerechnet) | | | TTL/RGB | teils | zu hoch |
| 6,8″ Bar (Newhaven, DisplayMan) | 1280 × 480 | 160,5 × 60,2 | | 200 | MIPI/LVDS | GT9271 | zu groß |
| 16:9, 4,3″ / 5″ (Riverdi EVE, ESP32-S3-Boards) | 480 × 272 / 800 × 480 | 95 × 54 / 108 × 65 | 105 × 67 / 121 × 76 | | | | zu hoch |

**Favorit 4,58″, 960 × 320:**

- Es ist das einzige Panel, das ≥ 10 cm breit ist und ohne neue Front in die Öffnung passt.
- Die Pixeldichte ist hoch (220 ppi, wie ein Smartphone), Schrift und Ziffern werden glatt.
- IPS-Panel: aus allen Blickwinkeln gleich.
- Es kostet wenig (BuyDisplay ohne Touch \$14,33) und hat mehrere Quellen.
- RJY liefert auf Anfrage ein STEP-Modell.

Das Panel hat aber keine eigene Steuerung: Es braucht einen Baustein, der RGB-Bilddaten liefert (Abschnitt 3).

### 2a Bezug in Europa (Stand 28.10.2026, Lager beim Bestellen prüfen)

| Teil | Quelle | Bemerkung |
|---|---|---|
| 4,58″ 960 × 320 **mit Touch** (ER-TFT4.58-1 + CTP) | BuyDisplay direkt (Versand aus Shenzhen, DHL), AliExpress (Shop von BuyDisplay, mit MwSt.) | kein EU-Lager gefunden; bei eBay war die Touch-Version ausverkauft |
| 4,58″ 960 × 320 ohne Touch (Adafruit 5805 = HD458002C40) | Mouser EU, DigiKey | nur zum Entwickeln der Ansteuerung; ohne Touch für die Pumpe nicht brauchbar |
| 5,2″ 480 × 128 **mit PCAP**, RGB (Winstar WF52ATZASDNG0) | Unisystem (Polen) | EU-Händler; ST7252, 350 cd/m², 140,4 × 49,9 mm |
| 5,2″ 480 × 128 von Raystar (RFS520Q-ELW-DBG u. a.) | TME (Polen) | die Typen „Q“ haben einen 8080-Parallelbus und passen nicht an die Pins; RGB-Typen mit PCAP (RFS520A-…-DNG) nur auf Anfrage |
| Matrix Orbital EVE4x-52A | – | nicht lieferbar („Coming Soon“) |
| BT817Q (EVE-Grafikchip) | DigiKey (Lager vorhanden), LCSC/JLC C3228597 | für die Pultplatine; bei JLC Lagerstand prüfen |
| EVE-Modul zum Entwickeln (Riverdi RVT43HLBNWC00-B, 4,3″, BT817) | Unisystem, DigiKey; Riverdi sitzt in Polen | Firmware auf dem Tisch entwickeln, bevor die Pultplatine fertig ist |

**Fazit Bezug:**

- Wenn Bestellen beim Hersteller in China in Ordnung ist: **4,58″** (bestes Bild, passt gut).
- Wenn es ein EU-Händler sein muss: **Winstar 5,2″ bei Unisystem**. Die Ansteuerung ist dieselbe (Variante D mit
  BT817), aber das Bild ist gröber (96 ppi). Das Modul ist 49,9 mm hoch, deshalb muss die Öffnung auf etwa s 4–54
  wachsen. Rechts bleiben nur 16 mm, Start/Stopp und Ein/Aus müssten über oder unter das Display oder seitlich ans
  Gehäuse.

## 3 Ansteuerung mit der Platine v2

### Was J2 und J8 heute führen (Netzliste vom 28.10.)

| Stecker, Pin | Netz | Anschluss |
|---|---|---|
| J2-1, J2-8 / J2-2 | GND / +3,3 V (zweimal: Logik und Hintergrundlicht) | 3V3-Ausgang des Pico (A1-36), empfohlen höchstens 300 mA Last |
| J2-3 | TFT_SCK | GP10 direkt (SPI1 SCK) |
| J2-4 | TFT_MOSI | GP11 direkt (SPI1 TX) |
| J2-5 | TFT_RES | GP18 direkt |
| J2-6 | TFT_DC | GP19 direkt |
| J2-7 | TFT_CS | GP22 direkt |
| J8-1…3 | KEY_COL0…2_J | TCA9555 P00–P02 über je 1 kΩ |
| J8-4, J8-5 | KEY_ROW0/1 | TCA9555 P03/P04, 10 kΩ nach 3,3 V |
| J8-6…10 | START_STOP_IN, GND, LED rot, LED grün, GND | bleiben, wie heute |

Damit gilt:

- **Schnell** sind nur die 5 GPIOs an J2. Jeder von ihnen kann über PIO auch Eingang, UART oder SPI mit MISO sein.
- Die 5 Matrix-Pins laufen über den I²C-Expander (abgefragt alle 10 ms, ~INT des Expanders nicht angeschlossen).
- **Strom** gibt es nur als 3,3 V vom Regler des Pico. +5 V liegt an keinem der beiden Stecker.
- Davon gehen heute schon etwa 80 mA weg: Pico, HX711, TMC-VIO, Expander und das alte Display. Das alte Display wird
  frei. Für die neue Anzeige bleiben **etwa 250 mA**.
- **Achtung Wägezelle:** Der HX711 hängt am selben 3,3-V-Netz (J11-4). Ein gepulstes Hintergrundlicht kann die
  Kraftmessung stören. Abhilfe: PWM ≥ 10 kHz, Puffer-Elko auf der Pultplatine, mit dem Oszi nachmessen.

### Möglichkeiten im Vergleich

| | Aufbau | Pins an J2 / J8 | Strom an 3,3 V (Schätzung) | Bedienung | Aufwand |
|---|---|---|---|---|---|
| **D: EVE BT817 + 4,58″ (empfohlen)** | Pultplatine mit BT817, Flash für Schriften und Bilder, LED-Treiber, FPC für Panel und Touch | J2: SCK, MOSI, MISO (statt DC), CS, PD_N (statt RES); J8-1…3: Init des Panels; J8-4: INT (optional) | BT817 ≈ 30, Panel + Touch + Flash ≈ 20, Licht 80–160 → **≈ 130–210 mA** | sehr flüssig (BT817 zeichnet, Kanten geglättet), Touch über Tags | eigene Platine; eine Firmware |
| A: ESP32-S3 + 4,58″ | Pultplatine mit ESP32-S3 (8 MB PSRAM), LVGL, Panel über RGB | J2: UART auf GP18/GP19 (`SerialPIO`), GP22 = EN; J8-1 = BOOT (Pico kann den ESP32 neu bespielen) | ESP32-S3 ≈ 100–130, Panel + Touch ≈ 20, Licht 80–160 → **≈ 200–310 mA** | flüssig; Panel ist nativ hochkant, quer zeichnen kostet Rechenzeit | eigene Platine; zweite Firmware mit Protokoll |
| C: Smart UART HMI 4,58″ | fertig, Oberfläche im UI-Editor des Herstellers | J2: UART + Reset | offen (Datenblatt; viele HMI wollen 5 V) | ordentlich, Animationen begrenzt | klein, aber UI außerhalb von Firmware, Tests und Simulator |
| D′: EVE BT817 + Winstar 5,2″ (EU-Lager) | wie D, Panel 480 × 128 RGB 24 Bit (ST7252) | wie D; das Einstellen über J8 entfällt eventuell (Datenblatt) | ähnlich D | flüssig, aber grob (96 ppi) | wie D; Front und Tasten müssen umgeplant werden |
| E: Matrix Orbital EVE4x-52A | | | | | entfällt, nicht lieferbar |
| B: ESP32-P4 + MIPI | | UART | zu viel für 3,3 V vom Pico | | entfällt |
| Pico direkt | | | | | entfällt: RGB braucht über 20 Leitungen |

### Warum D

- **Pins:** J2 wird wie heute als SPI benutzt. Nur DC wird zum Eingang (MISO, über PIO-SPI an GP19), RES zu PD_N.
  - Die ersten drei Matrix-Leitungen schicken einmal beim Start die Einstellbefehle an den ST7701S des Panels, über den
    Expander. Etwa 150 Befehle dauern rund 0,2 s.
  - J8-4 kann den INT des BT817 lesen, den 10-kΩ-Pull-up hat die Platine schon.
  - Nötig ist das nicht: Der Pico fragt Touch und Status ohnehin bei jedem Bild ab.
- **Strom:** D hat den kleinsten Bedarf der Lösungen mit 960 × 320, auch mit hellem Licht unter 250 mA.
- **Bedienung:**
  - Der BT817 zeichnet ein Bild aus einer Liste von Befehlen: Rechtecke mit Rundung, geglättete Schrift aus dem Flash,
    Verläufe, Bilder. Je Bild gehen 2–8 KB über SPI (bei 20–30 MHz 1–3 ms), 60 fps sind möglich.
  - Touch-Flächen bekommen eine Nummer (Tag). Der BT817 meldet, welche gedrückt ist, die Rückmeldung kommt im
    nächsten Bild.
  - Drehen in die Querlage macht `CMD_SETROTATE`.
- **Firmware:**
  - Pumpe, Alarme und Oberfläche bleiben in einer Firmware auf dem Pico.
  - Die Bildschirme zeichnen heute über `Painter` (panel, text, Linien, Punkte). Diese Aufrufe lassen sich auf
    EVE-Befehle abbilden; die Aufteilung der Bildschirme wird für 960 × 320 neu.
  - Die Tastenmatrix entfällt, Start/Stopp (GP13) bleibt.
- **Zu prüfen:**
  - Der BT817 mit 320 × 960: Der Pixeltakt passt, die Zeilenzahl liegt aber über den Beispielen von Bridgetek
    (bis 1280 × 800).
  - Einstellbefehle und FPC-Belegung des Panels (Datenblatt).
  - Strom des Hintergrundlichts.
  - SPI-Takt über das Kabel (20 MHz sicher, 30 MHz probieren).

### Aufgabenteilung bei A (falls doch ESP32)

- Der Pico bleibt Herr über die Pumpe. Der ESP32 zeigt an und schickt Wünsche, der Pico prüft sie und meldet den
  übernommenen Wert zurück.
- Herzschlag etwa alle 100 ms. Bleibt er aus, gibt der Pico Alarm und setzt den ESP32 über EN zurück.
- Start/Stopp und Ein/Aus bleiben in jedem Fall echte Tasten am Pico.

## 4 Pult neu (Entwurf)

![Entwurf Touch-Pult](../skizzen/Touch_Entwurf_Pult.png)

- **Display:** links, Modul X 11,5–129,4 / s 6,3–46,7. Das Touchglas liegt bündig in einer Vertiefung der Pultfront,
  ohne Kante an der Glasfläche (Wischen, Reinigen). Das Flexkabel geht nach links: Dort sind ≥ 20 mm frei für die
  Pultplatine.
- **Tasten:** rechts übereinander. Start/Stopp (X 146, s 31,5) auf Höhe der Anzeige, Ein/Aus darunter in der Mulde
  (s 12,5), die LED darüber (s 43).
- **Eine Pultplatine für alles:** Start/Stopp, Duo-LED und die Steckplätze für J2 und J8 sitzen mit auf der Pultplatine.
  Ein/Aus geht wie heute an J_PWR1.
- **Gehäuse:** Die Öffnung in Unterteil und Deckel wächst von s 7–46,5 auf etwa s 6–47; die Oberkante von D30 wird
  eventuell 1 mm tiefer. D01 und D27 bleiben unverändert.
- **Gewinn:** Das alte 1,69″-Display (rot gepunktet) hatte eine aktive Fläche von 32,6 × 28 mm. Die neue ist
  110,3 × 36,8 mm, also 4,4-mal so groß.

## 5 Bedienung

![Entwurf Hauptbildschirm](../skizzen/Touch_Entwurf_Bildschirm_960x320.png)

**Aufteilung:** 960 × 320 Pixel, ein Pixel ist 0,115 mm.

- Statuszeile: 36 px.
- Drei Felder: Rate groß (11 mm Ziffern, aus etwa 3 m lesbar), Volumen mit Spritze und Restzeit, Druck.
- Darunter vier Touch-Flächen, 26 mm breit. Im Entwurf sind sie 74 px (8,5 mm) hoch, in der Umsetzung sollen es
  ≥ 80 px werden.
- Fingerziele mindestens 9 mm, also etwa 80 px. Damit passen höchstens drei Zeilen übereinander.

**Eingabe von Zahlen:** Die Ziffern 0–9 passen als eine Reihe aus zehn Tasten von je 90 × 80 px, daneben Löschen und
Bestätigen. Alternativ ein Rad oder ein Schieber für die Rate.

**Reaktionszeit:**

- Rückmeldung auf eine Berührung (Taste gedrückt, kurzer Klick des Summers) innerhalb von 50 ms.
- Seitenwechsel 150–200 ms als Animation.
- Bildaufbau mindestens 30 fps.

**Touch an der Pumpe:**

- **Handschuhe:** Die Empfindlichkeit des Touch-Controllers muss auf Nitrilhandschuhe eingestellt werden.
- **Wassertropfen:** Flächige oder mehrfache Berührungen ignorieren.
- **Sperre:** Während der Infusion sperrt sich der Touch nach einiger Zeit selbst.
- **Kritische Eingaben** (Rate, Bolus) mit Bestätigen oder Halten.
- **Start/Stopp** bleibt mechanisch.

**Farben und Aufbau** wie die heutige Firmware (dunkel, Orange für Bolus und Fokus, Grün läuft, Gelb Voralarm, Rot
Alarm).

## 6 Nächste Schritte und Entscheidungen

1. **Bezug entscheiden:** 4,58″ direkt bei BuyDisplay oder über AliExpress (bestes Bild) oder Winstar 5,2″ aus dem
   EU-Lager (Unisystem).
2. **Muster und Datenblatt:**
   - Panel mit Touch bestellen.
   - Aus dem Datenblatt: FPC-Belegung, Einstellbefehle des ST7701S, Strom des Hintergrundlichts, Maße des Touchglases.
   - RJY bietet ein STEP-Modell des 4,58″ an.
3. **Architektur bestätigen:** D (EVE) oder A (ESP32-S3, mit gedrosseltem Licht).
4. **Firmware zuerst auf einem fertigen EVE-Modul entwickeln**, z. B. Riverdi RVT43HLBNWC00-B (4,3″, BT817; Riverdi
   sitzt in Polen, Unisystem/DigiKey). Es läuft auf dem Tisch mit eigener Versorgung an den J2-Signalen. Die Befehle
   sind dieselben, nur die Aufteilung der Bildschirme ändert sich.
5. **Pultplatine (KiCad):** BT817, Quarz 12 MHz, NOR-Flash, LED-Treiber, FPC für Panel und Touch, Start/Stopp, Duo-LED,
   Stecker zu J2 und J8.
6. **CAD:** `D14_Pult` neu (Touchglas, 2 Tasten, LED), Öffnung in Unterteil, Deckel und D30 anpassen.
7. **Messen:** 3,3-V-Netz und HX711 mit dem Oszi bei voller Helligkeit.

## Quellen

- [BuyDisplay ER-TFT4.58-1, 4,58″ 320 × 960, SPI + RGB](https://www.buydisplay.com/bar-type-4-58-inch-320x960-ips-tft-lcd-display-spi-rgb-interface)
- [BuyDisplay 4,58″ 320 × 960 Smart UART HMI](https://www.buydisplay.com/ips-4-58-inch-960x320-bar-type-hmi-display-intelligent-smart-uart-tft-lcd)
- [RJY Display GX046-40RA-A1](https://rjydisplay.com/product/4-58-inch-bar-tft-lcd-display-320x960-spi-rgb/)
- [tw-display 4,58″ Bar, ST7701S, 8 LEDs parallel](https://www.tw-display.com/458-458inch-bar-lcd-display-320x960-ips-type-tft-lcd-display-module-driver-st7701s)
- [Youritech, Bar-Displays 2–7″](https://www.youritech.com/products/2-7-inch-bar-style-displays/)
- [BuyDisplay ER-TFT4.58-1 bei AliExpress](https://www.aliexpress.us/item/3256808103288339.html), [Adafruit 5805 (ohne Touch) bei DigiKey](https://azcus.digikey.com/en/products/detail/adafruit-industries-llc/5805/22165010)
- [Unisystem: Winstar WF52ATZASDNG0](https://unisystem.com/product/displays-lcd-tft/wf52atzasdng0-winstar-5-2-480x128-lcd-tft-display), [Unisystem: Riverdi RVT43HLBNWC00-B](https://unisystem.com/product/ecrans-lcd-tft/rvt43hlbnwc00-b-eve4-riverdi-display)
- [Raystar Bar-TFTs](https://www.raystar-optronics.com/bar-tft-lcd.htm), [TME: Raystar-TFTs](https://www.tme.eu/html/EN/raystar-tft-displays/ramka_10796_EN_pelny.html), [Datenblatt RFS520Q-ELW-DBG](https://macrogroup.ru/upload/iblock/8c4/p7r9eiz5un33470tnlmriipa6s4pxvl4/RFS520Q_ELW_DBG.pdf)
- [BT817Q bei LCSC/JLC (C3228597)](https://jlcpcb.com/partdetail/Bridgetek-BT817QT/C3228597), [BT817 Lager (findchips)](https://www.findchips.com/search/bt817)
- [Matrix Orbital EVE4x-52A](https://www.matrixorbital.com/eve4-ips-bt817-bt818/eve4x-480128a) (nicht lieferbar), [EVE-Library (für alle EVE-Chips)](https://github.com/MatrixOrbital/EVE-Library)
- [Bridgetek BT81X Programming Guide](https://brtchip.com/wp-content/uploads/2023/12/BT81X-Series-Programming-Guide.pdf), [BT815](https://brtchip.com/product/bt815/)
- [Crystalfontz CFA480128E0-039TC (EVE FT811, Touch)](https://www.crystalfontz.com/product/cfa480128e0039tc-eve-wide-format-tft-display), [Datenblatt](https://www.Crystalfontz.com/products/document/4805/CFA480128E0-039TCDatasheet.pdf), [3,9″-Übersicht mit Preisen](https://crystalfontz.com/c/tft-lcd-displays/size/3-9-inch/615)
- [BuyDisplay HMI-Reihe (LT7689, UART), z. B. 3,54″ mit 5 V](https://www.buydisplay.com/3-54-inch-640x960-bar-type-hmi-display-intelligent-smart-uart-tft-lcd), [Datenblatt 4,58″ HMI](https://www.buydisplay.com/download/manual/ER-TFT4.58-1-5982_Datasheet.pdf)
- [Crystalfontz CFAF480128A1-039TC](https://crystalfontz.com/product/cfaf480128a1039tc-480x128-bar-type-tft-display)
- [Winstar WF52ATLASDNG0](https://www.winstar.com.tw/products/tft-lcd/bar-lcd-display/wf52atlasdng0.html), [Datenblatt WF52ATLASDNN0](https://www.texim-europe.com/Cmsfile/Datasheet%20WF52ATLASDNN0_TE.pdf)
- [Newhaven 3,9″ 480 × 128 CTP](https://newhavendisplay.com/3-9-bar-type-tft-480x128px-ips-display-capacitive-touchscreen), [Newhaven 6,8″ 480 × 1280](https://newhavendisplay.com/6-8-inch-480x1280-bar-type-lcd-sunlight-readable-ips-tft-display-mipi-dsi-lvds-interface-capacitive-touchscreen/)
- [Waveshare ESP32-S3-Touch-LCD-3.49](https://hubtronics.in/electronics/development-boards/microcontroller-development-boards/esp32-s3-touch-lcd-3.49)
- [Espressif esp_lcd_st7701](https://components.espressif.com/components/espressif/esp_lcd_st7701/versions/2.0.3/readme), [ESPHome ST7701S](https://esphome.io/components/display/st7701s/)
- Perfusor Space (zum Vergleich: Grafikdisplay mit Pfeiltasten, kein Touch): [Somatechnology](https://somatechnology.com/infusion-pumps/b-braun-perfusor-space); Space plus (2021): [B. Braun, Geschichte](https://www.bbraun.de/de/produkte-und-loesungen/therapien/infusionstherapie/spaceplus-onlinesuiteplus/geschichte-der-iv-pumpen.html)
