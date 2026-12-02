# Gegenprüfung des Reviews vom 14.10.2026

Stand 14.10.2026. Unabhängige Prüfung von `review_pcb_schematics.md` und `../../anleitungen/Anleitung_SCH_FIXES.md`.
Grundlage: Netzliste aus `kicad-cli` 10 (Stand 14.10.2026, 197 Bauteile), Datenblätter in `../../datasheets/`,
`../../Plan_Carrier_v2.md` und Prüfbericht `../Pruefung_Schaltplan_v2_2026-10-13.md`.

**Ergebnis:** `Anleitung_SCH_FIXES.md` **nicht abarbeiten.** Vier ihrer Änderungen würden funktionierende Teile der
Schaltung beschädigen, die schlimmste legt das BMS dauerhaft still. Die sinnvollen Punkte stehen bereinigt in
`../../anleitungen/Anleitung_12_Review_Korrekturen.md`.

Legende: ❌ nicht umsetzen · ⚠️ sinnvoll, aber anders als vorgeschlagen · ✅ übernehmen · ➖ optional, nicht in Anleitung 12 ·
📝 nur Text, Layout oder Firmware

---

## 1. Übersicht

| # | Review-Punkt | Urteil | Anleitung 12 |
|---|---|---|---|
| 1.1 | R3 auf 220–330 Ω, R4 senken | ❌ | – |
| 1.2 | HX711-Versorgung | ➖ keine Schaltplanänderung | – |
| 1.3 | Display-Hintergrundlicht über MOSFET aus +5 V; 100 nF an J2 | ⚠️ nur der 100-nF-Kondensator | E |
| 1.4 | ADC-Teiler verkleinern (100 k / 22 k) | ❌ | – |
| 1.5 | Pufferkondensator an PICO_VSYS | ➖ nicht nötig | – |
| 1.6 | R_SV1/R_SV2 auf 330 Ω | ❌ nicht nötig | – |
| 1.7 | TMC2209-Sockel: Ausrichtung, 100 nF an VM und VIO | ✅ Kondensatoren; 📝 Ausrichtung im Layout | E |
| 1.8 | J3 gegen Verpolung sichern | 📝 Bestückungsdruck, Teil A | A |
| 1.9 | DIAG (StallGuard) an P05–P07 | ➖ | – |
| 1.10 | ADC-Mittelwertfilter | 📝 Firmware | – |
| 1.11 | Beschriftung der Blattsymbole | 📝 Kosmetik | – |
| 2.1 | Tastenmatrix: Serienwiderstände, Pull-ups, Filter | ⚠️ Spalten 1 k, Zeilen 10 k, ohne Filter | C |
| 2.2 | TVS-Dioden an J4, J5, J6, J8 | ➖ | – |
| 2.3 | Flanschschalter als Öffner | ❌ falsche Richtung, Abschnitt 2.6 | – |
| 2.4 | Platzierung der Eingangsfilter | 📝 Layout | – |
| 3.1 | Kurzschluss in der Tastenmatrix | ✅ (Teil von 2.1) + Firmware | C |
| 3.2 | Pull-ups INA_ALERT, ALM_STATE | ➖ optional | G3 |
| 3.3 | Pull-up und Kondensator an WDT_RST (RUN) | ✅ | B |
| 3.4 | FRAM-Symbol „5-V-Variante“ | ➖ Description ist neutral, keine Gefahr | – |
| 3.5 | ALM_SET-Reihenfolge beim Start | 📝 steht schon im Plan 3.10 | – |
| 3.6 | I²C-Bus-Recovery nach Watchdog-Reset | 📝 Firmware, neu und gut | – |
| 3.7 | FRAM-WP an P07 | ➖ | – |
| 4.1 | C_GS2/C_GD2/R_GS2/R_G1 verkleinern | ❌ | – |
| 4.2 | Kondensator an PWR_KILL | ➖ | – |
| 4.3 | Description Q_SW1 (IRF7404) | ✅ Kosmetik | H |
| 4.4 | JP_AUTOON1 an VIN_F | ✅ | A |
| 4.5 | Serienwiderstand am Power-Taster | ➖ | – |
| 5.1 | Feed-Forward-Kondensator; Spannungsfestigkeit C5/C7 | ⚠️ 75 pF statt 33 pF, andere Begründung | D |
| 5.2 | EN-Teiler am TPS54302 | ⚠️ 330 k / 68 k statt 330 k / 56 k, optional | F |
| 5.3 | 100 nF am +5-V-Ausgang | ✅ | D |
| 5.4 | FB-Leitung im Layout | 📝 Layout | – |
| 6.1 | L_CHG1 auf 2,2 µH | ❌ | – |
| 6.2 | Zweiter C_OUT an VBAT_CHG | ❌ (nur zusammen mit kleinerer Spule) | – |
| 6.3 | Text an OVPSET | ✅ | H |
| 6.4 | Zwei getrennte NTC, Dummy-Widerstand | 📝 Inbetriebnahme | – |
| 6.5 | Descriptions Q_AC1, Q_RB1, Q_BAT1 | ✅ Kosmetik | H |
| 6.6 | AGND/PGND am BQ24133 | 📝 Layout | – |
| 7.1 | PRES auf BAT_NEG | ❌ **legt das BMS still** | – |
| 7.2 | R_SNS1 auf 10–15 mΩ | ❌ | – |
| 7.3 | 100 nF an VC0; BAT54S gegen Steckreihenfolge | ➖ Kondensator; ❌ BAT54S | – |
| 7.4 | Sicherungshalter für F_BAT1 | ➖ (Entscheidung 13.10.: kein Halter lieferbar) | – |
| 7.5 | Descriptions Q_DSG1, Q_CHG1 | ✅ Kosmetik | H |
| 7.6 | Kelvin-Abgriff an den Shunts | 📝 Layout | – |
| 8.1 | Widerstand/Diode parallel zu BZ_ALM1 | ❌ | – |
| 8.2 | Vorwiderstand im Zweig BZ_5V | ⚠️ 0-Ω-Brücke, Wert nach Messung | G2 |
| 8.3 | `lowpass.kicad_sch` → `buzzer.kicad_sch` | ➖ Kosmetik, eigener Schritt | – |
| 9.1 | 2N7002 → AO3400A | ⚠️ unschädlich, Nutzen kleiner als behauptet, optional | G1 |
| 9.2 | Gate von Q_PF1 an PICO_VSYS oder zweite Diode | ❌ | – |
| 9.3 | Alarmdauer in den Kommentaren | ✅ aber ≈ 3 s, nicht 5–6 s | H |
| 9.4 | ALM_STATE beim Scharfschalten prüfen | 📝 Firmware | – |

---

## 2. Nicht umsetzen – Begründungen

### 2.1 PRES (U_BMS1 Pin 22) auf BAT_NEG – würde das BMS stilllegen

- Datenblatt BQ77915, Pin-Tabelle: *„HIBERNATE mode input. Drive high for NORMAL mode operation. Leave the PRES pin
  floating for HIBERNATE mode.“*
- Abschnitt 9.3.5: PRES hat einen internen Pull-down. Ist er low, keine Last da und kein Fehler, geht der Chip nach
  4,5 s in HIBERNATE: **CHG- und DSG-FET aus, alle Schutzfunktionen aus**. Zurück nur, wenn PRES hochgezogen wird.
- Absolute Maximum Ratings: PRES −0,3 … **36 V** gegen VSS. Die Behauptung „3,1-V-Logik, max. 7 V“ stimmt nicht.
- Die TI-Beispielschaltung (Bild 10-9, Tabelle 10-1) zeigt genau unsere Lösung: R_HIB von VDD an PRES.
- Mit PRES an BAT_NEG wäre der Akku nach dem Einstecken nach 4,5 s abgeschaltet, das Gerät liefe nur am Netzteil, und
  das Laden ginge auch nicht (CHG-FET aus).

**Stand bleibt:** R_HIB1 10 kΩ von VDD an PRES (Plan 3.2).

### 2.2 Sanftanlauf von Q_SW1 (C_GS2, C_GD2, R_GS2, R_G1) – Einschaltstrom würde 10- bis 20-mal größer

Aufgabe der Bauteile (Plan 3.7): C_GD2 begrenzt beim Einschalten die Anstiegsgeschwindigkeit von VSYS_SW und damit den
Ladestrom in die ≈ 250 µF dahinter. C_GS2 hält das Gate beim Anstecken des Akkus bei der Source.

**Einschaltstrom.** Auf dem Miller-Plateau (|V_pl| ≈ 3 V) fließt in das Gate
I_G = (V − |V_pl|) / R_G1 − |V_pl| / R_GS2, und VSYS_SW steigt mit dV/dt = I_G / C_GD. Bei 12 V:

| Variante | I_G | dV/dt | Strom in 250 µF |
|---|---|---|---|
| jetzt: 47 nF, R_G1 47 k, R_GS2 100 k | 161 µA | 3,4 V/ms | **≈ 0,9 A** |
| Review: 22 nF, 22 k, 47 k | 345 µA | 15,7 V/ms | ≈ 3,9 A |
| Review: 10 nF, 22 k, 47 k | 345 µA | 34,5 V/ms | ≈ 8,6 A |
| Anleitung: 4,7 nF, 22 k, 47 k | 345 µA | 73 V/ms | **≈ 18 A** |

Plan 3.7 hält fest, warum das stört: Ohne Sanftanlauf fließen > 20 A, in der Nähe des BMS-Kurzschlussschutzes (24 A).

**Anstecken des Akkus.** V_GS ≈ −V · C_GD / (C_GD + C_GS):
- jetzt (47 nF / 1 µF): −0,57 V bei 12,6 V.
- 10 nF / 100 nF (+ C_iss ≈ 2 nF): −1,15 V bei 12,6 V, −1,4 V wenn das Netzteil ohne Akku auf 15 V springt.
- AO4407A: V_GS(th) **min −1,7 V** (typ −2,3 V). Der Abstand schrumpft von 1,1 V auf 0,3 V.

**Ausschalten.** Das Review hat recht, dass es länger dauert als die Notiz „≈ 25 ms“ sagt: τ = (100 k ∥ 947 k) · 1,05 µF
≈ 95 ms, bis zum Plateau ≈ 0,1 s (stand schon im Prüfbericht 13.10., Abschnitt 6, als unkritisch). In dieser Zeit ist
Q_SW1 voll leitend und verheizt nichts. Danach bestimmt C_GD die Geschwindigkeit. Beim normalen Ausschalten hat die Firmware den
Motor schon gestoppt (≈ 0,15 A Restlast). Im schlechtesten Fall (hartes Aus mit laufendem Motor, ≈ 1 A) sind es grob
0,1 J im SO-8, das ist verkraftbar. Wer das weiter entschärfen will: EN-Teiler am TPS54302 (Anleitung 12 Teil F), der
schaltet den Wandler beim Absinken von VSYS_SW früh ab.

**Einschalten bei leerem Akku.** Gate über 47 k ∥ 100 k ≈ 32 k an 1 µF, Schwelle nach ≈ 15 ms erreicht. Unkritisch,
der LTC2955 wartet ohnehin 512 ms (Blanking).

**Stand bleibt.** Nur der Text am Blatt wird korrigiert (Anleitung 12 Teil H).

### 2.3 L_CHG1 2,2 µH und zweiter C_OUT – verlässt das Fenster des Datenblatts

Das Datenblatt BQ24133 nennt **keine** Grenze „1,5–3,3 µH“. Es fordert (10.2.2.3 und 10.2.2.6):
- LC-Resonanz f₀ = 1 / (2π√(LC)) **15–25 kHz** (interne Kompensation).
- Rippelstrom 20–40 % des Ladestroms.
- Tabelle 10-2: **1 A → 6,8 µH / 10 µF**, 2 A → 3,3 µH / 20 µF. Unser Ladestrom ist 0,58 A.

| Variante | f₀ (C nominal … effektiv bei 12,6 V) | Rippel (15 V → 12,6 V) |
|---|---|---|
| jetzt: 10 µH, 1 × 10 µF | 15,9 … 22,5 kHz ✓ | 0,13 A = 22 % ✓ |
| Review: 2,2 µH, 1 × 10 µF | 34 … 48 kHz ✗ | 0,57 A = 99 % ✗ |
| 10 µH, 2 × 10 µF | 11,3 … 15,9 kHz ✗ (zu tief) | 0,13 A |
| 2,2 µH, 2 × 10 µF | 24 … 34 kHz ✗ | 0,57 A |

Rippel nach Gl. 11: ΔI = V_IN · D · (1 − D) / (f_s · L), D = 12,6 / 15 = 0,84. Bei 9 V Akkuspannung (D = 0,6) sind es mit
10 µH 0,23 A (39 %), also noch im Bereich.

Auch „TI schreibt für 3S 2 × 10 µF vor“ steht nicht im Datenblatt. **Stand bleibt** (Plan 3.3 hat das schon so
nachgerechnet). Ein zweiter C_OUT wäre nur zusammen mit 6,8 µH sinnvoll und bringt bei 0,58 A nichts.

### 2.4 R_SNS1 10–15 mΩ – Grundannahme falsch, 15 mΩ würde im Betrieb abschalten

- Das Review rechnet mit OCD1 = −60 mV. Beim **BQ7791501** ist laut Tabelle 6-1 **OCD1 = 35 mV** (180 ms),
  OCD2 = 60 mV, SCD = 120 mV (0,96 ms), OCC = 20 mV (Plan 3.2).
- Mit 5 mΩ: OCD1 **7 A**, OCD2 12 A, SCD 24 A, Ladeüberstrom 4 A (nicht 12 / 24 A).
- Reihenfolge gegen die 5-A-ATM-Sicherung (übliche Kennlinie Kfz-Mini-Sicherung: 135 % ≥ 0,75 s, 200 % ≈ 0,15–5 s):
  - 7–12 A: OCD1 schaltet nach 180 ms, die Sicherung bräuchte ≥ 0,75 s.
  - 12–24 A: OCD2 schaltet nach höchstens 180 ms (mit R_OCD1 100 kΩ eher kürzer), die Sicherung braucht typisch länger.
  - ab 24 A: SCD in < 1 ms.
  Das BMS schaltet also in allen Bereichen zuerst, die Sicherung bleibt die letzte Ebene (Plan 3.6).
- Mit 15 mΩ läge OCD1 bei **2,3 A** (Genauigkeit ±20 % → ab ≈ 1,9 A). Motor bis 12 W + blockiertes Servo bis 8 W +
  Rest 2 W ergeben bei leerem Akku (9,9 V) ≈ 2,2 A. Das BMS würde mitten in einer Infusion den Akku abschalten, und nach
  OCD1 kommt es erst nach Lastentfernung zurück (Prüfbericht 13.10., Abschnitt 5).
- „C2512 Serie“ ist keine LCSC-Nummer.

**Stand bleibt** (5 mΩ). Falls je gewünscht, wäre 10 mΩ (OCD1 3,5 A, OCD2 6 A, SCD 12 A) die Obergrenze.

### 2.5 BAT54S zwischen VC0 und BAT_NEG – stört das Balancing

- Beim Balancing von Zelle 1 fließt der Strom über R_IN3 in VC1, durch den internen Schalter nach VC0 und über R_IN4
  zurück: I ≈ 3,8 V / (2 · 330 Ω) ≈ 5,7 mA. VC0 liegt dann ≈ **1,9 V über VSS** (zulässig bis 3,6 V).
- Eine antiparallele Schottky-Diode zwischen VC0 und VSS würde ab ≈ 0,3 V leiten, den Balancing-Strom umleiten und die
  Messung von Zelle 1 verfälschen.
- Steckt man J15 vor J14, begrenzen die 330-Ω-Widerstände den Strom in die Schutzstrukturen; VSS stellt sich über die
  internen Dioden knapp unter VC0 ein, VC0 − VSS bleibt positiv und klein.
- Das Datenblatt nennt keine Steckreihenfolge. Plan 7 empfiehlt ohnehin: erst Balancer stecken, B1/B2 messen, dann XT30.
- **Korrektur 27.10.2026 (Inbetriebnahme):** Die Steckreihenfolge war falsch, der Hinweis des Reviews auf den Steckfall
  war berechtigt. Mit nur J15 gesteckt versorgt sich der BQ77915 über die Schutzdioden (7 V an BAT_POS gegen BAT_NEG
  gemessen), merkt sich Unterspannung und startet beim Stecken von J14 nicht neu. Die Rückkehr braucht „Load Removal“,
  die Platine ist aber immer Last. Richtig ist J14 zuerst, dann sofort J15 (Plan 3.2). Gegen die Diode spricht weiter
  der Balancing-Pfad oben; eine andere Lösung für eine v3 ist offen.

Ein zusätzlicher Kondensator VC0–VSS (Review 7.3) ist unschädlich und erinnert an die TI-Bilder, wird aber nicht
gebraucht: C_IN2–C_IN4 filtern die Zellen schon differenziell.

### 2.6 Flanschschalter als Öffner – die falsche Richtung

Bei einem Anwesenheitsschalter heißt ausfallsicher: **Kabelbruch muss „Spritze fehlt“ ergeben.**

| Verdrahtung | Spritze sitzt | Spritze fehlt | Kabelbruch | ausfallsicher? |
|---|---|---|---|---|
| Schließer (C–NO), schließt bei sitzender Spritze | LOW | HIGH | HIGH = „fehlt“ | **ja** |
| Öffner (C–NC), öffnet bei sitzender Spritze (Review) | HIGH | LOW | HIGH = „sitzt“ | nein |

Bei den Endschaltern ist es umgekehrt (Auslösen = Stopp), deshalb dort Öffner. Die Firmware weiß das schon:
`firmware/diy_perfusor/src/Config.h` Zeilen 145–149 und Projektdoku („Flanschschalter ist nicht ausfallsicher …
besser so verdrahten, dass er bei eingelegter Spritze nach GND schließt“).

**Keine Schaltplanänderung:** Den WK1-04A an C und NO anschließen, `FLANGE_ACTIVE_HIGH = false`.

### 2.7 Q_PF1-Gate an PICO_VSYS oder zweite Diode zu D_CH1

Erkennung „+5 V weg“: Q_PF1 (AO3401A) leitet, wenn +5 V um |V_th| unter VSC fällt. VSC ≈ 5,18 V − 0,5 V (1N4148W bei
Reststrom) ≈ 4,7 V; V_th = −0,5 … −1,3 V → Alarm ab +5 V < 4,2 … 3,4 V (Plan 3.10: ≈ 4,1 V).

- **Gate an PICO_VSYS:** PICO_VSYS = +5 V − 0,3 V (SS34) ≈ 4,85 V, nur ≈ 0,15 V über VSC. Der Alarm würde schon bei
  +5 V < ≈ 4,5 V auslösen, also *empfindlicher*. Steckt USB am Pico, speist der Pico VSYS aus VBUS, und ein echter
  Stromausfall bliebe stumm.
- **Zweite Diode:** VSC sinkt auf ≈ 4,1 V. Der Summer hört bei ≈ 3,4 V auf, die Alarmdauer halbiert sich ungefähr.
- **Wie wahrscheinlich ist der Einbruch?** Der TPS54302 liefert 3 A, an +5 V hängen 44 µF + 470 µF. Ein blockiertes
  Servo (1,5 A Polyfuse) zieht +5 V nicht um 1 V herunter, solange der Wandler nicht überlastet ist.

**Stand bleibt.** Am Muster mit blockiertem Servo messen. Piept es dann kurz, ein kleines RC am Gate von Q_PF1
nachrüsten (verzögert nur kurze Einbrüche), statt die Speicherspannung zu senken.

### 2.8 Widerstand oder Diode parallel zu BZ_ALM1

- Der GPD14075YB-3V ist ein aktiver Summer mit eigener Treiberschaltung. Er zieht ≈ 2 mA (Plan 3.10), wirkt also selbst
  wie ≈ 2 kΩ und entlädt den Knoten nach dem Abschalten. Nichts ist „eingesperrt“.
- 4,7 kΩ bzw. 1 kΩ ziehen im Alarm 0,8–4 mA zusätzlich aus den Speicher-Elkos: Alarmdauer −30 bis −65 %.
- Die Freilaufdiode ist mit Anleitung 11 bewusst entfallen (D2).

### 2.9 VIN_SENSE-Teiler 100 kΩ / 22 kΩ

Das macht Prüfbericht E3 vom 13.10. rückgängig: Bei ausgeschaltetem Gerät und gestecktem Netzteil flössen wieder
≈ 120 µA über die Schutzdiode von GP27 in die tote 3,3-V-Schiene (jetzt ≈ 12 µA). Der ADC-Leckstrom des RP2350 liegt bei
abgeschaltetem Eingangspuffer (Erratum E9, Prüfbericht 5) weit unter 1 µA; C_VS1/C_VB1 (100 nF) liefern die Ladung für
das Abtasten. Ein Restfehler wird in der Firmware kalibriert, VBAT_SENSE am besten gegen den INA226 (der misst genau).

### 2.10 R3 (rote LED) 330 Ω

- Die rote LED hängt seit Anleitung 9 an P17 des TCA9555, der keine PWM kann. Mit 330 Ω flössen ≈ 4,5 mA ohne
  Dimmmöglichkeit. Laut Entwicklernotiz war die LED schon früher so hell, dass die Firmware stark dimmen musste.
- 22 kΩ ergeben ≈ 70 µA; moderne rote LEDs sind damit in Innenräumen sichtbar. Am Muster mit der echten LED prüfen,
  falls zu dunkel: 10 kΩ.
- R4 (grün, 1 kΩ an GP1) wird per PWM gedimmt und bleibt.

### 2.11 R_SV1/R_SV2 330 Ω

Servo-Eingänge sind hochohmig (typisch ≥ 10 kΩ). Mit 1 kΩ kommen 3,0–3,2 V an, das reicht für die übliche Schwelle.
1 kΩ schützt den GPIO, falls am Servostecker einmal 5 V auf der Signalleitung landen. Kein Grund zur Änderung.

### 2.12 Pufferkondensator an PICO_VSYS

Der Regler des Pico 2 W arbeitet ab 1,8 V an VSYS; kurze Einbrüche von 5 V auf 4 V setzen ihn nicht zurück. Falls doch
gewünscht: 22–47 µF als MLCC in 1206, kein weiterer Elko (Platine zu 87 % belegt, Bericht Platzbedarf vom 14.10.).

---

## 3. Übernommen, aber angepasst

### 3.1 Auto-Ein hinter die Sicherung (Anleitung 12 Teil A)

Richtig erkannt. LTC2955: ON −0,3 … 40 V. Bei verpoltem Netzteil (−15 V an J3) liegen über R_ON1/R_ON2 ≈ −2,3 V an ON.
Hinter F1 klemmt die SMBJ18A in Durchlassrichtung (≈ −1 … −3,5 V, bis die Polyfuse auslöst) → ON ≈ −0,15 … −0,5 V über
100 kΩ, Strom einige µA. Im Normalbetrieb ändert sich nichts.

Abweichung zur Anleitung: Auf `charge_powerpath` gibt es **drei** lokale `VIN_F`-Labels, nicht eines. Alle drei
werden globale Labels, sonst hängt JP_AUTOON1 an einem eigenen Netz. Claude prüft danach die Netzliste.
Gleichwertige Alternative ohne Blattwechsel: 1N4148W in Reihe vor R_ON1 (ON dann ≈ 2,2 V statt 2,3 V).

### 3.2 Feed-Forward-Kondensator am TPS54302 (Teil D)

Datenblatt TPS54302 7.2.3.5.3 und **Tabelle 7-2**: Für 5 V, 10 µH, 44 µF, R2 100 k, R3 13,3 k empfiehlt TI
**C_FF = 75 pF** parallel zum oberen Teilerwiderstand (bei keramischen Ausgangskondensatoren für mehr Phasenreserve).
Die Anleitung nannte 33 pF. Begründung ist das Datenblatt, nicht C1: Der 470-µF-Elko hängt über die Polyfuse
(≈ 0,1–0,2 Ω) mit eigenem ESR am Ausgang und wirkt eher dämpfend. C5/C7 (C12891, 22 µF / 25 V X5R in 1206) behalten
bei 5,2 V grob 60–70 %; zusammen mit C1 reicht das.

### 3.3 Unterspannungsschwelle am EN des TPS54302 (Teil F, optional)

Nutzen: Beim langsamen Ausschalten von Q_SW1 (Abschnitt 2.2) zieht der Wandler mit sinkender Eingangsspannung immer mehr
Strom (konstante Leistung), während Q_SW1 im linearen Bereich ist. Mit einer EN-Schwelle schaltet er vorher ab.
Ein Tiefentladeschutz ist das nicht: Das übernehmen BMS (8,4 V) und Firmware (≈ 9,9 V).

Datenblatt 6.3.2, V_EN steigend 1,23 V, fallend 1,16 V, I_p 0,7 µA, I_h 1,55 µA, EN max 7 V:

| Teiler (oben / unten) | Start | Stopp | Bemerkung |
|---|---|---|---|
| Review: 330 k / 56 k | ≈ 8,2 V | ≈ 7,3 V | Start mit Toleranzen bis ≈ 8,6 V, also über der BMS-Grenze 8,4 V → Gerät startet bei fast leerem, aber zulässigem Akku evtl. nicht |
| **Anleitung 12: 330 k / 68 k** | **≈ 7,0 V** | **≈ 6,0 V** | Abstand zu allen Betriebsspannungen; Hysterese 0,9 V (> 0,5 V gefordert); EN bei 18,5 V ≈ 3,3 V |

### 3.4 2N7002 → AO3400A im Alarm (Teil G1, optional)

Unschädlich, gleiche Pinfolge im SOT-23 (G 1, S 2, D 3), Basic-Teil, schon in der Stückliste (Q1). Eine Bauteilsorte
weniger. Der Nutzen ist aber kleiner als behauptet:
- Die Selbsthaltung braucht nur ≈ 3 µA (R_SCG1 1 MΩ). Mit dem 2N7002 (V_th max 2,5 V) hält sie bis
  VSC ≈ 2,5 / 0,91 ≈ 2,75 V. Der Summer hört schon bei ≈ 3,4 V auf (Plan 3.10). „Halbe Energie verschenkt“ stimmt nicht.
- Q_SET1/Q_CLR1 bekommen 3,3 V vom Expander: Beim 2N7002 reicht das knapp, beim AO3400A sicher.
- Kleiner Nachteil: Der Knoten HOLD (100 k / 1 M, also hochohmig) hat mit V_th min 0,65 V weniger Abstand zu
  Leckströmen. Bei Raumtemperatur liegen die Leckströme im nA-Bereich, das ist unkritisch.

### 3.5 Tastenmatrix (Teil C)

- 1 kΩ in KEY_COL0–2 (am Stecker J8): begrenzt den Strom, falls zwei Spalten gegeneinander treiben, auf 1,65 mA statt
  Kurzschluss, und dämpft Störungen auf dem Kabel zum Bedienfeld.
- 10 kΩ an KEY_ROW0/1 nach +3,3 V: stärker als die internen 100 kΩ. Low-Pegel bei gedrückter Taste
  3,3 V · 1 k / 11 k = 0,3 V, Schwelle V_IL = 0,3 · V_CC ≈ 1,0 V.
- Ohne die Filterkondensatoren aus dem Review (Abfrage alle 10 ms entprellt ohnehin in der Firmware).
- Die eigentliche Maßnahme bleibt in der Firmware: nur die aktive Spalte als Ausgang low, die anderen als Eingang
  (Prüfbericht 13.10., Abschnitt 5).

### 3.6 Reset-Leitung RUN (Teil B)

10 kΩ nach +3,3 V und 100 nF nach GND an WDT_RST. Die Leitung hat einen Jumper und einen Taster, bisher hält sie nur der
interne Pull-up des RP2350. τ = 1 ms gegen den Reset-Puls des STWD100 (140–280 ms) ist unkritisch. Beim Taster entlädt
sich der Kondensator direkt, das schadet nicht.

### 3.7 Kleine Kondensatoren (Teile D, E)

100 nF an J13 VM (Datenblatt Trinamic: keramisch nah an VS), J13 VIO, J2 VCC und am +5-V-Ausgang. Kosten fast nichts,
schaden nicht. C14663 ist 50 V, passt auch an VSYS_SW (bis 18,5 V).

### 3.8 Vorwiderstand im Zweig BZ_5V (Teil G2, optional)

Idee gut (normale Töne leiser als der Alarm), aber vom Summerstrom abhängig, der noch nicht gemessen ist: Plan 3.10
rechnet mit ≈ 2 mA bei 4 V, LCSC nennt 12 mA. Bei 12 mA fielen an 330 Ω ≈ 4 V ab, der Summer bliebe stumm. Deshalb
nur eine **0-Ω-Brücke** vorsehen und den Wert nach der Messung am Muster festlegen.

---

## 4. Optional, nicht in Anleitung 12

| Punkt | Bewertung |
|---|---|
| Kondensator an PWR_KILL | Die Leitung wird vom GPIO aktiv getrieben, Mindestpulsbreite 60 µs (t_KILL(PW), nicht 70 µs). Im Reset hält R_KILL1 sie hoch. Wenn gewünscht ≤ 10 nF. |
| Serienwiderstand am Power-Taster | PB verträgt ±40 V und ±25 kV ESD (HBM). Für lange oder störende Leitungen zeigt das Datenblatt (Fig. 11) 5,1 kΩ + 100 nF, nicht 1 kΩ. |
| TVS an den Steckern | Endschalter und Flansch liegen im Gehäuse, die Taster unter Kunststoffkappen. Die RC-Glieder (1 k / 100 nF) schützen die GPIOs schon. Kostet Platz. |
| HX711 an 3,3 V | Chip läuft ab 2,6 V (Entwicklernotiz richtig). Der Regler des Moduls ist bei 3,3 V im Dropout, aber die Brückenmessung ist ratiometrisch: Störungen auf AVDD wirken auf Erregung und Referenz gleich. Falls die Messung am Muster rauscht: Teiler auf dem Modul auf AVDD ≈ 2,8 V umbauen oder Ferrit/RC vor J11 Pin 4. |
| Hintergrundlicht | BLK schaltet bei den üblichen Modulen nur einen Transistor; der Strom kommt aus VCC (3,3 V), auch mit MOSFET aus 5 V. Sinnvoller ist BLK an P05 (ein/aus, Vorschlag Q8 vom 13.10.), z. B. für den Ladebildschirm. |
| DIAG / StallGuard | StallGuard braucht eine Mindestdrehzahl, die Spritzenpumpe läuft meist weit darunter. Motorfehler (offene Leitung, Kurzschluss, Übertemperatur) liest die Firmware über UART (DRV_STATUS). Lage des DIAG-Pins am BTT-Modul vorher prüfen. |
| FRAM-WP an P07 | FRAM schreibt ohne Verzögerung, Brown-out-Schäden wie beim EEPROM gibt es kaum. Schützt nur gegen Firmwarefehler. |
| FRAM-Symbol | Das Symbol heißt `FM24C64B`, die Description ist neutral („64Kb serial FRAM“), Wert und `LCSC_Hand` C9829 nennen den FM24CL64B. Keine Verwechslungsgefahr. |
| Sicherungshalter F_BAT1 | Am 13.10. entschieden (Anleitung 8): Keystone 3568 bei LCSC nicht lieferbar, das BMS schaltet vorher. |
| `lowpass.kicad_sch` → `buzzer.kicad_sch` | Nur Kosmetik. Wenn, dann als eigener letzter Schritt bei geschlossenem Editor (Claude per `git mv` und Sheetfile-Eintrag), danach Netzliste und Verbindung zur Leiterplatte prüfen. |

---

## 5. Nur Layout, Firmware, Inbetriebnahme

**Layout** (für Anleitung 10 und das Routing):
- TMC2209-Sockel J12/J13: beide Leisten mit Pin 1 auf derselben Seite (EN gegenüber VM), Reihenabstand 12,7 mm, gegen
  das BTT-Modul prüfen.
- Kelvin-Abgriff an R_SNS1, R_INA1, R_SR1, R_AC1.
- BQ24133: Kleinsignal-Massen (C_VREF1, C_TTC1, R_ISET2, R_ACSET2, R_TS2, R_OVP2) am Exposed Pad sammeln.
- TPS54302: FB-Knoten kurz, weg von L1, SW und C6; R6 hinter C5/C7 abgreifen.
- Eingangsfilter: R_PU/R_S nah an den Steckern, C_F nah am Pico. Neue Widerstände aus Teil C nah an J8.
- J3: Polarität im Bestückungsdruck.

**Firmware:**
- I²C-Bus-Recovery beim Start (9 Takte auf SCL, dann STOP), danach Watchdog früh bedienen.
- TCA9555: Ausgangsregister vor Konfigurationsregister (steht im Plan 3.10).
- Beim Scharfschalten ALM_STATE prüfen (low = scharf); die Speicher-Elkos brauchen nach dem Einschalten ≈ 2–4 s.
- Tastenmatrix: inaktive Spalten als Eingang.
- ADC: Mittelwert/Median über mehrere Messungen (GP28 schaltet den Summer direkt neben ADC0/ADC1).

**Inbetriebnahme:**
- Zwei getrennte NTC (J_NTC1 Lader, J_NTC_BMS1 BMS), nicht parallel an einen NTC.
- Tischtest ohne Akku-NTC: 10-kΩ-Widerstand in J_NTC1 (sonst lädt der BQ24133 nicht) und in J_NTC_BMS1.

---

## 6. Sachfehler in Review und Anleitung

| Stelle | Steht dort | Richtig |
|---|---|---|
| Review 7.1 | PRES high = Hibernate; PRES max 7 V | PRES high = Normalbetrieb, low/offen = Hibernate; max 36 V |
| Review 7.2 | OCD1 −60 mV → 12 A | BQ7791501: OCD1 35 mV → 7 A (OCD2 60 mV → 12 A) |
| Review 6.1 | BQ24133 erlaubt nur 1,5–3,3 µH | Datenblatt: LC-Resonanz 15–25 kHz, Tabelle 10-2 1 A → 6,8 µH |
| Review 6.2 | TI schreibt für 3S 2 × 10 µF vor | Tabelle 10-2: 10 µF bei 1 A |
| Review 4.1 | C_GS2 1 µF, Abhilfe verkleinern | Kleinere C_GD erhöht den Einschaltstrom um Faktor 4–20 (Abschnitt 2.2) |
| Review 2.3 | Flanschschalter als Öffner ist ausfallsicher | Umgekehrt (Abschnitt 2.6) |
| Review 9.3 | Alarm 5–6 s bei ≈ 3 mA | 6,6 mF · (4,6 − 3,4 V) / 3 mA ≈ 2,6 s; bei 2 mA ≈ 4 s |
| Review 4.2 | KILL reagiert ab 70 µs | t_KILL(PW) = 60 µs |
| Review 3.4 | Symbol-Description „5V FRAM“ | Description ist neutral, nur der Symbolname lautet FM24C64B |
| Review 4.3 | AO4407A ±20 V V_GS | Datenblatt: ±25 V (AO4406A: ±20 V) |
| Anleitung Phase 1 | C_GD2 4,7 nF | weicht sogar vom Review ab (10–22 nF); beides nicht umsetzen |
| Anleitung Phase 1/2 | LCSC-Felder von Hand mit **E** ändern | Projektregel: nur mit `pcb/tools/lcsc_eintragen.py` (Probelauf, dann `--write`), neue Werte vorher in `Plan_Carrier_v2.md` |
| Anleitung | LCSC C408335, C1664, „C2512 Serie“ | nicht geprüft bzw. keine Bestellnummer |
| Anleitung Phase 3.2 | „den“ lokalen Text VIN_F ersetzen | drei lokale Labels, alle umstellen |
| Anleitung Spickzettel | **C** = Bauteil klonen | sicherer: Strg+C / Strg+V (behält Footprint und Felder, auch über Blätter hinweg) |
| beide | `[cite: …]`-Verweise | Quellen nicht nachvollziehbar; Review Zeile 187 enthält ein fremdes Wort („nhớ“) |

---

## 7. Geprüfte Datenblattstellen

- BQ77915 (SLUSCU0L): Pin-Tabelle (PRES, VC0), 8.1 Absolute Maximum Ratings, Tabelle 6-1/6-2 (BQ7791501), 9.3.2.6
  (OCDP), 9.3.5 (HIBERNATE), 10.2 Bild 10-9 und Tabelle 10-1.
- BQ24133 (SLUSAF7D): 10.2.2.1 Spule, 10.2.2.3 Ausgangskondensator, 10.2.2.6 und Tabelle 10-2.
- LTC2955 (2955fa): Absolute Maximum Ratings (ON, PB, KILL), elektrische Kennwerte t_KILL(PW), t_KILL(ON BLANK),
  Fig. 11 (PB bei störender Leitung).
- TPS54302 (SLVSDG6C): 5.1 Absolute Maximum Ratings (EN 7 V), 6.3.2 EN/UVLO, 7.2.3.5.3 und Tabelle 7-2 (C_FF).
- AO4407A: V_DS −30 V, V_GS ±25 V, V_GS(th) −1,7 … −3 V, C_iss 2060 pF, C_rss 295 pF. AO4406A: V_GS ±20 V.
- TCA9555: V_IL 0,3 · V_CC, interne Pull-ups. STWD100: Reset-Puls 140–280 ms.
