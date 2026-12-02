# Prüfbericht Gesamtmodell – 30.09.2026

Grundlage: kompletter Neuaufbau mit `Aufbau_Alles` (34 Makros, Stand 30.09. einschließlich verstellbarem linkem
Endschalter), geprüft auf einer Kopie. Die Hauptdatei `Spritzenpumpe_Aufbau.FCStd` ist noch auf dem alten Layout
(Gehäuse 168) und wurde nicht verändert.

## 1. Ergebnis in Kürze

| Prüfung | Ergebnis |
|---|---|
| Neuaufbau | 34 von 34 Makros, 1215 Objekte, kein Objekt mit Fehlerstatus, `Param_Aufraeumen`: „Alles ok“. Einzige offene Meldung: rechter Endschalter (Stößel-Überstand messen, siehe 3) |
| Gültigkeit | 72 Teile (35 Druckteile, 37 Kaufteile und STEP-Modelle): alle Formen gültig, jedes Druckteil ist genau ein Körper |
| Überschneidungen | alle Teilepaare in 9 Stellungen: nur gewollte (Presssitze, gedrückte Schalter, Wellen in Kaufteil-Modellen) |
| Knappe Stellen | alle wie entworfen; neu aufgefallen: Doppelanschlag rechts (Vorschlag A2) |
| STL-Export | 35 Teile, alle Netze geschlossen, alle passen auf das Bett des P2S (größtes Teil D01, 163 × 94 mm) |
| Überhänge | fast alle Teile ohne Stützen; zu beachten D12_B, D14_Tastentraeger, D04 (2.4) |
| Material | ca. 475 cm³ Vollvolumen, bei üblichen Einstellungen etwa 0,35–0,45 kg Filament |

## 2. Prüfungen im Einzelnen

### 2.1 Stellungen

Anschlag links (Kopf_Pos = −X_Puffer), leer, halb, voll, Anschlag rechts (Hub + X_Puffer), leer mit offenen
Ärmchen, voll mit offenen Ärmchen, Niederhalter offen (31°), Niederhalter leer (−26°, ohne Spritze).
Bewegte Teile (automatisch erkannt): D05 mit Klemmdeckel, D08 (alle drei Teile), D09, D10_Buegel, D22,
Kondensator, Mutter, Feder, Servos, Spritze, Stange, Wagen.

### 2.2 Überschneidungen (alle gewollt)

| Paar | Stellung | Warum in Ordnung |
|---|---|---|
| D05_Mitnehmer – Endschalter links | Anschlag links, leer | Rollenhebel wird von der Fahne gedrückt (im Modell ungedrückt gezeichnet) |
| D05_Mitnehmer – Endschalter rechts | Anschlag rechts | Stößel am Anschlag 0,8 mm gedrückt |
| D09-Ärmchen – Servos | immer | Presssitz auf der Servowelle |
| D10_Buegel – Spritze | Niederhalter leer | Leer-Stellung gibt es nur ohne Spritze |
| D14_Displayhalter – Display | immer | Halter drückt die Platine 0,2 mm an |
| Spindel/Lager/Räder/Stellring/Mutter, Stange/Buchse, Schiene/Wagen, Motor/Rad, Pico/Stecker | immer | Wellen und Führungen in den Kaufteil-Modellen |

### 2.3 Knappe Stellen an bewegten Teilen (unter 0,5 mm)

Alle Berührungen (0,00 mm) sind Anlageflächen montierter Teile (Klemmdeckel, Klappe, Servos, Druckpolster,
Anschläge). Die kleinsten Luftmaße entsprechen dem Entwurf:

| Paar | Luft | Bemerkung |
|---|---|---|
| Flanschschalter – Spritze | 0,05 | Hebel liegt am Flansch an (gewollt) |
| D07 – Spritze | 0,15 | Flansch im Schlitz (FG_Luft) |
| D09-Ärmchen – Spritze | 0,30 | Griff am Kolbenflansch |
| D10_Buegel – Spritze | 0,35 | Kralle über dem Zylinder |
| D12_A/B – Spritze | 0,40 | Mulde (Zylinder + 0,4) |
| D08 – D09 bei offenen Ärmchen | 0,40 | Arm schwenkt nah am Kopf vorbei |
| **Mutterpaket – Loslager und gleichzeitig D05 – D04/Buchse** | 0,00 | **am rechten Anschlag schlagen beide gleichzeitig an** (Vorschlag A2) |

### 2.4 Druck: Überhänge in Drucklage

Gezählt sind Flächen, deren Normale steiler als 45° nach unten zeigt und die nicht auf dem Bett liegen.
„Waagerecht“ sind Brücken und Decken, auch die Oberseiten liegender Löcher. Die Werte sind Hinweise für die
Kontrolle im Slicer.

| Teil | schräg (mm²) | waagerecht (mm²) | Bewertung |
|---|---|---|---|
| D12_B | 174 | 1421 | bekannte Stütze aus D12_Korrektur_1: Support-Enforcer nur dort, Rest im Slicer prüfen |
| D14_Tastentraeger | 0 | 1013 | die 7 Tastertaschen liegen unten und werden zu 12-mm-Brücken: besser umgedreht drucken (B2) |
| D04_Zell_Lagerbock | 36 | 656 | bekannte Brücke der Schachtdecke (14,7 mm) |
| D14_Bedienfeld | 0 | 477 | seitliche und obere Zungen (1,5 mm Überstand), unkritisch |
| D11_A / D11_B / D12_A | 156–244 | 211–381 | Falz, Buchsenfassung, Langlöcher; im Slicer ansehen |
| alle anderen | < 150 | < 300 | Lochoberseiten und kurze Brücken |

### 2.5 Volumen und Material

| Teil | cm³ | Empfehlung |
|---|---|---|
| D01 Grundplatte | 58,9 | PLA (später Alu) |
| D02 Festlagerbock | 9,2 | PETG, 5 Wände, ≥ 40 % Füllung |
| D03 Motorhalter | 9,9 | PETG (Motorwärme) |
| D04 Zell- und Lagerbock | 26,3 | PETG, hohe Füllung (trägt die Zelle) |
| D05 Mitnehmer + Klemmdeckel | 17,5 + 2,5 | PETG |
| D07 Flanschgabel | 6,4 | PETG |
| D08 Kopf, Klappe, Klemmdeckel | 58,9 + 12,0 + 5,3 | PETG |
| D09 Ärmchen (2) | 2 × 1,3 | PETG |
| D10 Bügel, Lagerbock | 13,1 + 19,5 | PETG |
| D11_A/B, D12_A/B | 38,0 + 39,3 + 42,5 + 56,6 | PLA (oder PETG) |
| D14 Bedienfeld, Displayhalter, Tastenträger | 8,0 + 1,5 + 5,7 | PLA |
| D15 Rückblende | 5,0 | PLA |
| D16 Kappen (7) | 7 × 0,5 | PLA |
| D17 Elektronikträger | 16,6 | PETG (neben dem Treiber) |
| D18 Modulhalter | 12,1 | PETG |
| D19 Stopper (2) | 1,3 + 2,1 | PETG |
| D20 Klemmplatte | 0,3 | PETG, 100 % |
| D22 Druckpolster | 0,9 | TPU |

## 3. Vor dem Druck erledigen

1. **Hauptdatei umstellen:** `Aufbau_Alles` in der GUI ausführen, die neue `Spritzenpumpe_Neuaufbau.FCStd` zur
   Hauptdatei machen (alte als Sicherung behalten), dann `STL_Export_2`. Der Ordner `STL/` ist noch auf dem alten Stand.
2. **Messen:**
   - rechter Endschalter: Stößel-Überstand über dem Gehäuse (`ES_Stoessel`, muss mindestens 1,4 mm sein);
   - ~~flache M2 am Flanschschalter~~ gemessen 1,8 × Ø3,5 (30.09. abends, Nuten innen in Deckel und Unterschale);
   - Niederhalter-Feder: Länge des Windungspakets (`NH_Feder_L` 6, bestimmt mit 2 Federn die Federtasche);
   - Endschalter: Lochabstand und Loch-Ø (`ES_Loch_A` 9,5 / `ES_Loch_D` 2,2, Platzhalter);
   - Gummifüße: mindestens 4 mm hoch.
3. **Wägezelle:** Welche ist verbaut, 10 oder 20 kg? Das bestimmt Kraftgrenzen und Überlastschutz (A1).
4. **Toleranzprobe in PETG** drucken, bevor D02, D04, D05 und D07 in PETG entstehen (B1).

## 4. Verbesserungsvorschläge

Priorität: hoch = vor dem ersten Betrieb, mittel = sinnvoll vor dem Druck, niedrig = Feinschliff.

### A. Mechanik und Messung

| Nr. | Prio | Vorschlag | Aufwand |
|---|---|---|---|
| A1 | hoch | **Überlastschutz der Wägezelle.** Der Antrieb schafft rechnerisch 200–400 N (NEMA17 29 mm, 1:2, Tr8×2), mehr als eine 10- oder 20-kg-Zelle aushält. Vorrang hat eine Kraftgrenze in der Firmware und ein begrenzter Motorstrom. Zusätzlich hilft ein mechanischer Anschlag vor dem freien Zellenende (z. B. Madenschraube, 0,2–0,3 mm Luft, nach Messung der Durchbiegung eingestellt). In Zugrichtung wirkt die Stirnwand schon nach 0,4 mm als Anschlag (M2-Köpfe von D07); die Durchbiegung bei Nennlast messen, damit das nicht schon im Betrieb anliegt | mittel |
| A2 | mittel | **Doppelanschlag rechts auflösen:** Bei Hub + X_Puffer schlagen gleichzeitig das Mutterpaket am Loslager und die Stangenhülse von D05 an der Buchsennabe von D04 an (beide Formeln genau X_Puffer). Hülse 0,5 mm kürzer, dann stoppt nur Metall auf Metall | klein |
| A3 | mittel | **Arm von D04 steifer:** PETG gab früher bei > 2 kg millimeterweise nach; D12_Korrektur_1 stützt nur bei aufgesetztem Deckel. Nach dem Druck die Durchbiegung messen, sonst 100 % Füllung oder Alu-Winkel | klein |
| A4 | mittel | **Rechter Endschalter:** Bei 1 mm Überstand und 1 mm Schaltweg gibt es keinen Überweg. Falls die Messung das bestätigt: Schalter mit längerem Stößelweg, federnd gelagerter Schalter oder Referenz nur über StallGuard | je nach Messung |
| A5 | niedrig | **D02-Fußschrauben freilegen:** Sie liegen unter Hebel und Rolle (D02_Korrektur_1 meldet das), mit dem Stellweg noch etwas mehr. `FL_Schraube_Versatz_X` 13,5 → 17, dann lässt sich D02 lösen, ohne den Schalter auszubauen (Fuß 3,5 mm länger, Löcher in D01 wandern mit) | klein |
| A6 | niedrig | **Einführschräge am Flanschschlitz von D07** (ca. 0,8 × 45° oben an beiden Schlitzwänden): Der 3-mm-Flansch findet den 3,3-mm-Schlitz leichter | klein |
| A7 | niedrig | Madenschrauben an Riemenrädern und Stellring mit mittelfester Schraubensicherung, Flachstelle an Welle und Spindel anschleifen | Montage |

### B. Druck und Fertigung

| Nr. | Prio | Vorschlag | Aufwand |
|---|---|---|---|
| B1 | hoch | **Toleranzprobe in PETG:** Presssitze (Lager Ø22 und Buchse Ø16 mit Zugabe 0), Einsätze Ø3,9 sowie `Loch_liegend` und `Tol_Z` (beide ungeprüft) wurden nur mit PLA getestet. `STL_Export_2` exportiert die Probe noch nicht, das lässt sich leicht ergänzen | klein |
| B2 | mittel | **D14_Tastentraeger umgedreht drucken** (Taschen oben): spart 7 Brücken über 12 mm; nur die Drucklage in `STL_Export_2` ändern | klein |
| B3 | mittel | D12_B: Support-Enforcer nur unter der Stütze für D04, den Rest in der Slicer-Vorschau prüfen | Slicer |
| B4 | mittel | Materialwahl nach Tabelle 2.5: PETG für alle tragenden und warmen Teile (D02–D10, D17–D20), PLA für Gehäuse und Bedienteile, TPU für D22 | – |
| B5 | niedrig | Reihenfolge: Proben (PETG-Toleranzprobe, D20_Klemmplatte, D10-Satz, Bedienfeld mit Tastenträger und einer Kappe, D07 mit Schalter), dann Mechanik (D01–D05, D19), Kopf (D08, D09, D22), Elektronik (D17, D18), zuletzt das Gehäuse (D11/D12-Hälften, D14, D15) | – |

### C. Montage und Service

| Nr. | Prio | Vorschlag | Aufwand |
|---|---|---|---|
| C1 | mittel | D07: die flachen M2-Schrauben eindrehen, bevor die Gabel an die Zelle kommt; danach ist von rechts kein Platz mehr | Montage |
| C2 | mittel | Steckverbinder zu allen Teilen im Deckel (Bedienfeld, Rückblende, Hall-Sensor) mit Zugentlastung, damit der Deckel abnehmbar bleibt | Montage |
| C3 | niedrig | Endschalter links: Einstellen nach dem Makrokopf von D20 (Kopf auf die Schaltstellung, die flachen M2 hinten an D02 lösen, schieben, festziehen); seit Stand 8 nur bei herausgehobener Grundplatte | – |
| C4 | niedrig | Riemenspannung über die Langlöcher des Motorhalters (±3 mm) in die Montageanleitung aufnehmen | Doku |

### D. Elektronik und Sicherheit

| Nr. | Prio | Vorschlag | Aufwand |
|---|---|---|---|
| D1 | hoch | **Verpolschutz und Sicherung am 12-V-Eingang** (P-MOSFET oder Schottky in Reihe, Polyfuse ca. 2 A, optional TVS-Diode): schützt TMC2209 und Step-down | Elektronik |
| D2 | mittel | **Netzausfall erkennen:** Den vorgesehenen Teiler 100 k / 22 k an einen ADC legen und in der Firmware alarmieren | Elektronik |
| D3 | mittel | **Summer unterbringen:** Im Modell gibt es noch keinen Halter und keine Schallöffnung. Vorschlag: Halter auf D17 oder hinter der Rückblende mit einigen Löchern | klein |
| D4 | mittel | Temperaturtest nach 1 h Förderung (Motor, TMC2209, Step-down). Bei über 50 °C Lüftungsschlitze in der Rückblende oder weniger Motorstrom (StealthChop/CoolStep) | Test |
| D5 | niedrig | Zellkabel verdrillt oder geschirmt und getrennt von den Motorleitungen führen, HX711 nah an der Zelle | Montage |

### E. Bedienung und Aussehen

| Nr. | Prio | Vorschlag | Aufwand |
|---|---|---|---|
| E1 | niedrig | Einprägungen im Deckel: „50 ml“, Pfeil für die Förderrichtung, Markierung am Flanschschlitz | klein |
| E2 | niedrig | LED: steht 0,35 mm vor der Front und ist gut sichtbar; bei Bedarf matt schleifen (Diffusor) | – |
| E3 | niedrig | Rutschfeste Gummifüße, mindestens 4 mm hoch (unter dem Boden stehen M3-Köpfe 3 mm vor) | Kauf |

### F. Hinweise für die Firmware (aus der Konstruktion)

- Referenzfahrt langsam auf den rechten Endschalter (maximaler sicherer Hub), danach Softlimits; der linke Schalter ist Not-Aus, StallGuard ist Rückfallebene.
- Kraftgrenzen: Okklusionsschwelle und eine absolute Grenze unter der Nennlast der Zelle, bei Überschreiten sofort anhalten.
- Plausibilität beim Einlegen: Flanschschalter, Kontakt über die Zelle und Hall-Winkel (Niederhalter auf der Spritze etwa 0°, leer −26°).
- Tara nach dem Einspannen, Nullpunktdrift im Stillstand nachführen.
- Watchdog, nach Reset Motor aus; Alarm bei Netzausfall (D2).

### G. Modell und Makros

- 16 veraltete Aliase in den Listen von D05, D08 und D18 streichen; sie werden bei jedem Neuaufbau angelegt und von `Param_Aufraeumen` wieder gelöscht (harmlos).
- Doku Abschnitt 7 („Wichtige berechnete Werte“, Stand 25.09., Hub 82) ist veraltet; aus der Tabelle neu erzeugen.
- `kette_pruefen.py` meldet `DK_Lippe_W` in D12_Deckel_4 fälschlich als „PRÜFEN“ (Formel steht in einer Variablen).
