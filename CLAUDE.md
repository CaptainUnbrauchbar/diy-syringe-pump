# Spritzenpumpe (DIY-Perfusor) – Hinweise für Claude Code

Sprache: Deutsch (Antworten, Kommentare, Makro-Ausgaben, Tabellentexte).
Ausnahme Firmware (`firmware/`): Code und Kommentare Englisch, Display-Texte Deutsch (Vorgabe des Nutzers seit 04.10.2026; Umlaute über die Latin-1-Schriften in `firmware/diy_perfusor/src/fonts/`).

## Projekt
Selbstgebaute Labor-Spritzenpumpe, CAD in FreeCAD 1.1 als additive Python-Makros.
Die vollständige Beschreibung steht in `Spritzenpumpe_Projektdoku.md` – vor jeder Arbeit lesen,
besonders **Abschnitt 0 (aktueller Arbeitsstand)**.

## Dokumente (Stand 14.10.2026)

| Datei | Inhalt | Status |
|---|---|---|
| `Spritzenpumpe_Projektdoku.md` | Gesamtbeschreibung: Entscheidungen, Maße, Teile, offene Punkte; Abschnitt 0 = Arbeitsstand, 0.9 = Platine v2 | **aktuell, zuerst lesen** |
| `docs/Vorschlag_Niederhalter_neu.md` | Neuer Niederhalter (27.11.): sechs Konzepte, geprüft als Probekörper auf einer Kopie des Testlaufs. Mit den heutigen Löchern: A1 Rastriegel mit Drucktaste (empfohlen), A2 Drehriegel, A3 Kniehebel-Spanner. Mit neuem Deckel B: B1 Klappbügel mit Magnetraste, B2 Rastriegel im Deckel, B3 Schnappschelle in der Mulde. Bilder `skizzen/Niederhalter_neu_*.png`, Skripte `docs/entwuerfe/Niederhalter_neu/`. Seit 28.11. B3 mit Federbacken (starre Backen auf Stiften Ø4, Schenkelfedern aus D10H, kein Kunststoff federt): `docs/entwuerfe/Niederhalter_neu/Perfusor_Federbacken.html` (https://claude.ai/artifact/PSYKDydUW9FfMMC6xepidk), Bau `fb_bau.py` | **neu**, Nutzer interessiert sich für B3 Federbacken; Drahtstärke der Federn messen, nichts in der Kette |
| `docs/entwuerfe/Entwurf_E/` | Entwurf E (18.11.): Spritze rastet am Flügelende in zwei Klickwangen mit PETG-Lippen ein (Niederhalter D10H entfällt), Flügeltasche im Deckel B geschlossen (kein Fenster, TPU-Membran über dem Flanschschalter an J6), Kraft mit 4 × BF350-3AA auf einem Alu-Messbalken 15 × 3 hinter einem Druckteller im Kopf (an J1; Wägezelle, D07, D31, D22 entfallen, Alu-Stützbalken statt Zelle); Platine v2 unverändert. Bauskript `entwurf_e_bau.py` (FreeCADCmd auf einer Kopie des Testlaufs), `Entwurf_E.FCStd`, HTML (https://claude.ai/artifact/PL3SPHbbkg8XUVyAsu2DVa) | **Konzept**, nicht in der Kette; Druckprobe Lippen und Probebalken offen |
| `docs/Vorschlag_Touchdisplay.md` | Großes Touch-Display statt Tastenmatrix: Platz in der Front gemessen (Öffnung 145 × 39,5, bis ≈ 155 × 47 möglich, Bild `skizzen/Front_freie_Tiefe.png`), Bar-Displays ≥ 10 cm, Ansteuerung nur über J2 + J8 Pin 1–5, Strom am 3,3-V-Regler des Pico, Bezug in Europa; ohne eigene Platine: Crystalfontz CFA480128E0-039TC (3,9″ 480 × 128, EVE FT811, SPI, ≈ 160 mA), mit Pultplatine: 4,58″ 960 × 320 + BT817; HMI 4,58″ (UART, 5 V von J7); einfache SPI-Module mit Stiftleiste (Waveshare 2″ Capacitive Touch, ST7789 + CST816D, nur J2 + J8, Bildschirme bleiben); Marktplatz-Vergleich SPI (2,4″ IPS, 2,8″, 3,5″, OLED; `skizzen/Display_Vergleich_SPI.png`); Favorit 2,4″ ST7789 (Amazon), im CAD als `D14_Pult` Variante 2 umgesetzt: Vorschau `skizzen/Pult_Vorschau_TFT24.png`, Firmware bei 320 × 240 ohne Fehler (`skizzen/Firmware_320x240_Vorschau.png`), Tasten-Verbesserungen (Vorspannung, Führung, Träger, Kappe, B3F-4055); ohne Touch: 2,4″ ILI9341 + bessere Tasten (Metalltaster, Folientastatur, Tastenplatine, `skizzen/Touch_Vergleich_Tasten.png`); alle Vorschläge maßstäblich im Pult `skizzen/Touch_Vergleich_Pult.png` und `skizzen/Touch_Vergleich_einfach.png`, Entwürfe `skizzen/Touch_Entwurf_*.png` (28.10.) | **neu**; gewählt: 2,4″ ST7789, im CAD umgesetzt (`D14_Pult` Variante 2), Bar-Display in `pcb/todo.md` |
| `pcb/anleitungen/Anleitung_14_Tastenmatrix.md` | Bedienfeld an J8/J_PWR1 verdrahten: Matrix 2 × 3 mit Dioden (**Ring zur Spalte**, umgekehrt zum Handbuch v1), Start/Stopp, Duo-LED, Ein/Aus; Schaltbild, Rückansicht des Tastenträgers, Prüfung mit Diodentest und Bring-up `3`; Bilder `pcb/anleitungen/bilder/Anleitung_14_*.png` aus `pcb/tools/bilder_anleitung_14.py` (28.10.); Nachtrag 18.11.: **ohne Dioden** (Durchgang statt Diodentest) und **Tastenmodul** (Teile, Litzenlängen, Schritte, Verdrahtungsplan aus `pcb/tools/bilder_tastenmodul.py`) | neu, Nachtrag 18.11. |
| `docs/portfolio/` | Portfolio für Bewerbungen (Englisch, 3 Seiten A4): LaTeX `main.tex`, PDF `main.pdf`, Bilder per `tools/make_images.py` aus `docs/bilder/` (Fotos des Prototyps); Bau mit `%USERPROFILE%\bin\tectonic.exe -X compile main.tex`; Vorlage war das Claude-Doc „DIY-Perfusor Portfolio“ (https://claude.ai/artifact/LEZoeTFNBfpEKNi8mugicr) (26.10.) | neu |
| `docs/archiv/CAD_Entwicklung/` | Renderbilder der 4 Hauptentwürfe (Laborpumpe Juni, Kastengehäuse 29.09., geneigte Front 13.10., Flachpult 21.10.), Übersicht `00_Uebersicht_Entwicklung.png`, Quellen in `README.md`, Skripte FreeCADCmd → Blender in `skripte/` (21.10.) | neu, Archiv |
| `legacy/examples/dho804_trainer/` | Lern-Sketch für das Oszi Rigol DHO804 mit einem Pico 2 W (12 Lektionen, Ratespiel) und `Anleitung_DHO804_Trainer.md`; nicht Teil der Pumpe (20.10.) | neu, kompiliert, auf Hardware nicht getestet |
| `pcb/berichte/Alternativlayout_ALT_2026-10-18.md` | Alternativ-Layout ALT der Platine v2 (seit 18.10. Hauptdatei `pcb/pump_carrier_pcb/pump_carrier_pcb.kicad_pcb` ohne Stitching; Stand mit Stitching `alt/pump_carrier_pcb_ALT.*`, dein Layout vom 17.10. `alt/pump_carrier_pcb_Nutzer_2026-10-17.*`): Platzierung nach Leistungsfluss, Datenblattregeln je Block, alle Leitungen 0°/45°/90°, Kennzahlen im Vergleich, andere Steckerpositionen fürs Gehäuse, H5 entfällt (Dom per STEP-Import); Bilder `pcb/berichte/ALT_2026-10-18_*.png` (18.10.) | **neu, produktionsreif (DRC 0 Fehler, 0 offen), Vergleich mit dem eigenen Layout offen** |
| `docs/entwuerfe/Entwurf_D/` | Entwurf D (22.10.): Spritze hinten über dem Antriebsrohr, Messrohr, Haube mit Wippe; FreeCAD-Datei, Farbmakro, Bauskript, HTML-Seite (https://claude.ai/artifact/3sMtuBLRjSbWHZdqn9r9aE) | **Reserve**, nicht in der Kette |
| `docs/entwuerfe/Zentrierhaube_D31/` | Zentrierhaube D31 (Niederhalter als Haube mit selbstzentrierender Zange) und Messrohr D08_Messkragen (22.10.): die zwei Makros, am 22.10. auf Wunsch des Nutzers wieder aus der Kette genommen; Bericht als Artifact „Perfusor Zentrierhaube“ (https://claude.ai/artifact/X1TrMNV8D8nMxyDZUMCY1c) | **Reserve**, nicht in der Kette |
| `docs/Vorschlag_Spritzwasser_Gabelfenster.md` | Spritzwasser am Fenster über D07: Tropfwege (Bild `skizzen/Fenster_D07_Tropfwege.png`), Ideen A1–C7, Vorschlag, offene Fragen (19.10.) | **auf später verschoben**, nichts umgesetzt |
| `readme.md` | Kurzvorstellung, Stand, Ordner | aktuell |
| Skill `spritzenpumpe-makros` (privater Plugin-Marktplatz agent-kit, `enabledPlugins` in `.claude/settings.json`) | Arbeitsweise und Testskripte für die Makros | aktuell |
| `docs/Vorschlag_Akku_Platine_Bedienfeld.md` | Akkuplatz, Platinenumriss und Höhenzonen, Bedienfeld mit Ein/Aus (13.10.) | aktuell, umgesetzt |
| `docs/Vorschlag_Gehaeuse_PlanB.md` | Plan B: Gehäuseformen mit mehr Platz für Elektronik (Lasche, Energie-Etage, Rucksack, Pultfront, Sockel), Vergleich mit Klinikpumpen (14.10.) | **Variante 2b Flachpult gewählt und im CAD umgesetzt** (14.10., 2 oder 4 Teile), 3D-Ansichten (Artifacts) aus `docs/entwuerfe/` |
| `docs/Fahrplan.md` | Abarbeitung von `todo.txt` in Phasen (29.09.) | Phase 0–3 umgesetzt, aus Phase 4 die geneigte Front; Rest offen |
| `docs/todo.txt` | Notizen des Nutzers | vom Nutzer gepflegt |
| `docs/berichte/Pruefbericht_2026-09-30.md` | Gesamtcheck CAD mit Verbesserungsvorschlägen | Messungen (Abschnitt 3) offen |
| `docs/berichte/Param_*` | Tabellenexport und Abgleich vom 29.09. | historisch |
| `pcb/Plan_Carrier_v2.md` | Platine v2: Konzept, Rechnungen, FMEA, Stückliste, Checkliste (Abschnitt 7) | **aktuell, maßgeblich für die Platine** |
| `pcb/DESIGN_DECISIONS.md` | Kurzfassung der Platinen-Entscheidungen v2 | aktuell |
| `pcb/Einkaufsliste_Handbestueckung.md` | Teile zum Selbstlöten und Zubehör (LCSC) | aktuell |
| `pcb/anleitungen/Anleitung_10_Layout_Start.md` | Layout neu: Einrichtung (4 Lagen, Regeln, Netzklassen), Umriss, Löcher, Platzierung; 3.2–3.4 seit 14.10. auf Flachpult (DXF aus `Platine_v2_DXF` Stand 2) | Teile 0–5 erledigt (große Teile platziert), Teil 6 ersetzt durch Anleitung 13 |
| `pcb/anleitungen/Anleitung_11_Summer_Speicherelkos.md` | Schaltplan: ein Summer für Alarm und Meldungen (BZ1 entfällt), Speicher-Elkos 3 × 2200 µF | erledigt (Schaltplan 13.10., Leiterplatte F8 15.10.) |
| `pcb/anleitungen/Anleitung_12_Review_Korrekturen.md` | Schaltplan: bereinigte Korrekturen aus dem Review 14.10. (Auto-Ein hinter F1, RUN, Tastenmatrix, C_FF, Entkopplung; optional EN-Teiler, Alarm-FETs, Pull-ups; Texte) | erledigt (Schaltplan geprüft 15.10., 214 Bauteile, ERC ohne Fehler; Leiterplatte F8 15.10.) |
| `pcb/anleitungen/Anleitung_13_Platzierung_Kleinteile.md` | Layout: 187 Kleinteile in 16 Blöcken nach Leistungsfluss und Höhenzonen, Datenblatt-Regeln je IC, Blockplan `bilder/Anleitung_13_Blockplan.png`; vorab H4/F_BAT1, C2, J_PWR1, Modulhöhen, Pico-Courtyard (15.10.) | **in Arbeit, platziert der Nutzer** |
| `pcb/anleitungen/Anleitung_SCH_FIXES.md` | Anleitung zum Review vom 14.10. (fremd erstellt) | **nicht abarbeiten**, ersetzt durch Anleitung 12 (PRES-Schritt würde das BMS stilllegen) |
| `pcb/berichte/review-14-10-26/review_pcb_schematics.md` | Review des Schaltplans (fremd erstellt, 14.10.) | geprüft, mehrere Sachfehler; Bewertung in `review_pcb_explanations.md` |
| `pcb/berichte/review-14-10-26/review_pcb_explanations.md` | Gegenprüfung des Reviews: Urteil je Punkt mit Rechnung und Datenblattstelle | aktuell |
| `pcb/alt/Anleitung_01…09` | erledigte Zeichenschritte der Blätter (9: Feinschliff vor dem Layout) | historisch, Nachschlagen |
| `pcb/berichte/Finalcheck_2026-10-17.md` | Finalcheck Schaltplan + Layout vor dem Upload: Pflichtpunkte A1–A6, Verbesserungen, geprüfte Bereiche | **aktuell, vor der Bestellung abarbeiten** |
| `pcb/berichte/Pruefung_Schaltplan_v2_2026-10-13.md` | unabhängige Schaltplanprüfung | alles umgesetzt (Abschnitt 0) |
| `pcb/berichte/Platzbedarf_Platine_v2_2026-10-14.md` | Platine zu voll (87 %): 14 Optionen zum Platzsparen mit Kosten, Empfehlung | durch Flachpult-Umriss überholt (Anleitung 13 braucht keine Maßnahme), Option 1 als Rückfall |
| `firmware/README.md`, `firmware/docs/DESIGN.md`, `firmware/docs/UX_REVIEW_v1.0.0.md` | Firmware 1.0.0 für Platine v2: Bau, Jumper, erster Start, Bedienung, Bildschirme, Energie, FRAM, Wiederanlauf, Sicherheitsregeln, Fehlercodes sowie UX- & Sicherheits-Review v1.0.0 inkl. aller Nutzerentscheidungen (`UX_REVIEW_v1.0.0.md`, 28.11.) | **aktuell**, v1.0.0 UX-Review umgesetzt |
| `firmware/tools/log_reader/` | Diagnose-Log der Pumpe über USB auslesen: `log_lesen.py` (CSV `messwerte.csv`/`ereignisse.csv` und Diagramm `akku.png` in `logs/`), Befehle und Format in `firmware/docs/DESIGN.md` Abschnitt 10; Firmware braucht Flash Size „4MB (Sketch: 3MB, FS: 1MB)“ (28.10.); `druck_live.py`: Kraft am Kolben live mit Druckstufen (Befehl `druck`, CSV `logs/druck_*.csv`, 29.10.); `motor_pruefen.py`: Motortreiber-Bericht mit Stromempfehlung und Aufzeichnung der StealthChop-Regelung bei Referenzfahrt/Parken (Befehle `motor`, `motor live`, DESIGN 10a, 29.10.) | neu, Log auf Hardware getestet, `druck_live.py` und `motor_pruefen.py` nur offline getestet |
| `firmware/tools/simulator/` | Interaktiver PC-Simulator: echte Firmware gegen die simulierte Platine v2, Bedienung im Browser (Display, Tasten, LEDs, Summer; Netzteil, Akku, Spritze, Fehler, Jumper, Zeitraffer, echte Neustarts); `python simulator.py`, `README.md` (22.10.) | neu, getestet |
| `firmware/tools/board_bringup/board_bringup.ino` | Inbetriebnahme-Programm der Platine v2: serielles Menü, Block für Block, `a` = Tabelle (22.10.) | neu, kompiliert, vor der Firmware auf der ersten Platine benutzen |
| `Handbuch/index.html` | Bauhandbuch | Stand 30.09., Elektronik v1, veraltet |
| `legacy/` | alte Firmware 0.2.0, ersetzte Makros, alte FreeCAD-Stände, Platine v1 | historisch |

## Ordner
- Hauptordner: nur `CLAUDE.md`, `readme.md`, `LICENSE`, `.gitignore`, `Spritzenpumpe_Projektdoku.md`, Hauptdatei
  `Spritzenpumpe_Aufbau.FCStd`, `Spritzenpumpe_Neuaufbau.FCStd` (Ziel von `Aufbau_Alles` in der GUI, muss neben `makros/`
  liegen) und `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` (letzter kompletter Testlauf von Claude).
- `docs/` Planung, `docs/berichte/` Prüfberichte und Tabellenexporte (`Param_Export` schreibt neben die FreeCAD-Datei,
  Ergebnis danach hierher verschieben).
- `makros/`, `STL/` (aktuelle Druckteile, alte in `STL/alt`), `print/` (Slicer-Projekte), `skizzen/` (Bilder), `Handbuch/`.
- `pcb/`: Plan, Entscheidungen, Einkaufsliste, DXF, `anleitungen/` (neue Anleitungen, z. B. Layout), `alt/` (erledigte Anleitungen), `berichte/`, `datasheets/`, `tools/`
  (`lcsc_eintragen.py`, `jlc_teile.py`), KiCad-Projekt `pump_carrier_pcb/`.
- `firmware/`, `legacy/` (`legacy/freecad/` alte FreeCAD-Stände und Sicherungen, `legacy/pcb_v1/` Fertigungsdaten v1).
- Neue Berichte und Anleitungen in den passenden Unterordner legen, nicht in den Hauptordner. Neue Dokumente oben in
  die Tabelle eintragen, veraltete dort kennzeichnen.

## Aktueller Stand
- **CAD:** Tabelle aufgeräumt, `makros/Aufbau_Alles.FCMacro` baut das Modell von Grund auf neu, Messwerte in
  `makros/Messwerte.FCMacro`.
  Seit 31.10.2026 **längerer Hub für den nächsten Aufbau:** `Hub_Reserve` 5 (in `Layout_Flachpult`, 0 = gedruckter
  Stand) → Hub 85,8, Gehäuse 174 mm, weil das Muster nur 48,2 ml messen konnte (Endschalter 80,2 mm hinter der leeren
  Spritze). Platine, Pico, Akku, Wanne, Dome, Pult-Haken und Teilung wandern um `PV2_DX` mit, Pult symmetrisch breiter,
  D19 links mit eigener M3 im Sockel (`SA_Versatz`), 150er-Schiene bleibt; Antriebsrohr 164, Gewindestange 157. Neu zu
  drucken: D01, D27, D11_A/B, D12_A, D14, D30, D19 links (Doku Nachtrag 31.10.).
  Seit 31.10.2026 **neue Netzbuchse** in D26 (`GG_DC_Typ` 2, Maße `DC2_*` in `Messwerte`): von außen mit Flansch Ø12,5,
  Gewinde Ø10,8, Kontermutter SW 14 innen; Buchse und Blende dafür bei Y 69 / Z 51,4 (vorher 76 / 54). Neu zu drucken
  zusätzlich D26. `GG_DC_Typ` 1 = alte Buchse.
  Seit 01.11.2026 Blende D26 lesbarer (Polarität Ø6, Netzteil/Akku Maßstab 1,31, Schrift 4,2, Gravur 0,8 tief über `GG_Bl_Gravur`)
  und Kontermutter in einer Sechskant-Tasche 1,5 tief: dieselbe Blende passt ins neue und ins alte Gehäuse (Außenmaße
  unverändert).
  Seit 27.11.2026 **neuer Akku** 61 × 26,6 × 21,5 (Leitungen längs aus einem Ende, je eine pro Seite): `D18_Akkuwanne`
  Stand 6, nur noch das Akkufach hinter dem Motor über dem TMC2209 (Boden 21 mm über der Platine, Kabelecken links offen,
  Haltenase links auf einem Steg, Rastzunge rechts). Tropfschale über dem Pico und Auffangwannen unter D07 entfallen
  (D31 tropft damit auf die Platine). Motor im Modell 23 mm (`Motor_L`); D05 bleibt über `ZM_Motor_X` wie gedruckt.
  Neu zu drucken nur D18 (Doku Nachtrag 27.11.).
  Seit 14.10.2026 **Gehäuse Flachpult** (Plan B Variante 2b) in der Kette:
  `Layout_Flachpult` (Antrieb, Wägezelle, Spritze 8 mm tiefer, Oberseite Z 70), `D05_Korrektur_3`, `D05_Korrektur_4` (21.10.: Stangenklemme mit
  Prismensitz, 4 TPU-Polstern, 3 × M3 × 10, Spalt 1 mm, ohne Querstift; D05 in PETG), `D20_Endschalter_4`
  (beide Endschalter wie der Flanschschalter), `D01_Korrektur_3` (Grundplatte = Sockel), `Platine_v2_Platzhalter`,
  `D18_Akkuwanne`, `D11_D12_Flachpult` (Unterteil + Deckel, seit 20.10. mit eigener Frontleiste `D30_Frontleiste` unter dem
  Pult, an den Domen v1/v3 verschraubt, und Tasche für die Motorwelle; seit 21.10. Pult hinten abgestützt (Band im
  Deckel entlang der Rundung), Deckel mit 5 × M3 × 8 verschraubt, dafür `D02_Korrektur_2` = Turm mit Einsatz auf D02
  und ein Einsatz hinten in D04; Magnete 6 × 3; D01 und D27 bleiben unverändert), `D11_D12_Gestaltung` (USB-Fassung, Anschlussblende D26 links, ins Unterteil eingeschoben, Kabelkanal D29 auf D03 – Deckel hebt frei ab,
  Leitungsclip D24/D25, Symbole), `D27_Bodenschale` (unter dem Sockel), `D08_Form_Flachpult` (Antriebskopf in der Formsprache des Gehäuses, ersetzt
  `D08_Fasen`, oben Piktogramm Hand im Verbotskreis), `D08_Korrektur_3` (30.10.: Stangenklemme des Kopfs wie D05:
  Prismensitz, 4 TPU-Polster `D08_Polster_*` 17 × 3 × 1, Spalt 1 mm, ohne Querstift), `D28_Magnetkupplung` (Greifarme frei auf einer
  Hülse, Mitnehmer mit Flügel von der Spritze weg, Magnete 6 × 2 und Rastrippe, abschaltbar mit `ZURUECK`; vor der
  Druckfläche nichts Rundes über R 6,5 um die Servowelle, sonst stößt der Kolbenflansch beim Heranfahren; seit 29.10.
  Schalter `KU_Kompakt`: 1 = kompakt (Vorgabe, Nabe R 4,5, Lagernabe R 4,95, Flansch 2,7 statt 0,7 mm Luft, STL mit
  Endung `_kompakt`), 0 = Naben wie gedruckt), `D11_D12_Teilung` (`GH_Teile` 4 = Vorgabe, Hälften mit Magneten 6 × 2, je in zwei Hälften
  mit Lippen und Klemmdomen, ohne Schattenfuge), `D14_Pult` (seit 28.10. mit zwei Varianten, Schalter
  `GH_Pult_Variante`: 1 = 1,69″ + 8 Tasten in 5 Spalten, 2 = 2,4″ ST7789 + dieselben Tasten enger (Taster gedreht) und
  bessere Kappen; seit 29.10. Stand 8: Variante 2 auf das gemessene Modul (`Disp24_*`, Modell
  `makros/kaufteile/TFT24_ST7789_Modul.step`), 4 × M2 × 4 durch die Modulplatine statt Displayhalter, Ein/Aus und
  Start/Stopp 2,5 weiter rechts; Variante 2
  passt die Stützlippe von D30 an, Rohform in `d14_roh_d30`; STL der Variante 2 mit Endung `_24`; seit 18.11. Stand 9:
  Variante 1 wieder Vorgabe (2,4″ ohne IPS), Aussparung über den rechten Displayhalter-Köpfen im Träger (K1),
  `GH_TT_Variante` 2 = Tastenmodul aus `D14_Tastenrahmen` + `D14_Tastenschale` (Taster vorverdrahtet von hinten,
  Matrix ohne Dioden, Ausgänge über J8 und J_PWR1, gleiches Pult; Doku Nachtrag 18.11., Anleitung 14). Umriss und Höhenzonen der Platine für KiCad schreibt
  `Platine_v2_DXF` (Stand 2) aus dem Modell. Auf Kopien getestet,
  nichts gedruckt; der vorige Stand (altes Gehäuse D11/D12/D14/D15/D17/D18) liegt mit beiden FreeCAD-Dateien in
  `makros/alt/Stand_2026-10-14_vor_Flachpult/`. Die Hauptdatei ist noch auf dem alten Layout (vor dem Druck
  `Aufbau_Alles` und die neue Datei zur Hauptdatei machen). Letzter kompletter Testlauf:
  `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` (31.10.2026 mit Hub_Reserve 5, mit FreeCADCmd gebaut, Farben über das Makro `Farben`). Offen: Hebel der Endschalter, Display-Modul, Druckprobe
  der Federzunge, Platinenumriss in KiCad, BOOTSEL (Doku 9, Punkte 26–31), Messungen aus dem Prüfbericht 30.09.,
  Federn der Haube. Einzelheiten in der Projektdoku (Kopf und Abschnitt 8).
- **Platine v2** (KiCad 10, `kicad-cli` in `%USERPROFILE%\bin`): Schaltplan fertig (9 Blätter, 175 Bauteile, ERC ohne
  Fehler), LCSC-Felder eingetragen, unabhängig geprüft. Nächste Schritte: Prüfbericht E2–E4 im Schaltplan (R_OVP2 4,7k,
  R1/R2 1M/220k, R_VB1 an BAT_POS), Q1–Q13 entscheiden, dann Layout und Bestellung (Plan Abschnitt 7).
- **Firmware** 0.4.0 (22.10.2026, Zweig `firmware-v2`, nicht eingecheckt): nur noch Platine v2 (TCA9555, INA226, FRAM,
  LTC2955, STWD100, Stromausfall-Alarm, Akku), Netzanzeige oben rechts, Assistent mit „Überprüfen“, Service hinter
  ▲+▼ 3 s, Wiederanlauf aus dem FRAM. Kompiliert ohne Warnungen, 64 Logiktests grün, Vorschau-Tour fehlerfrei.
  Seit 28.10.2026 auf der ersten Platine in Betrieb, Korrekturen vom Muster: Ausschalten mit Netzteil = 10 s
  Ladeanzeige, dann KILL (kein Neustart); `AUTO_ON_FITTED` in `Config.h` muss zu JP_AUTOON passen (Muster: gesteckt);
  erste Spannungsmessung erst 100 ms nach dem Freigeben der Messpins (Pull-down nach Reset); gehaltene Ein/Aus-Taste
  beim Start zählt erst nach dem Loslassen; Duo-LED-Farben per `LED_COLORS_SWAPPED` (seit 28.11. nur Vorgabe: Service → Tests → LED & Summer → „Rot/Grün tauschen“, gespeichert in `ledWiring`, bleibt bei beiden Resets); HX711-Takt-High mit gesperrten
  Interrupts (sporadisches E10), Offline-Grenze der Wägezelle verdoppelt (80 Hz 600 ms, 10 Hz 800 ms), Ursache von E10
  und Messlücken im Diagnose-Log (`load_cell`, `load_cell_gap`); Motorrad 16 Z statt 20 Z (0,8 mm/U, 16 000 Schritte/mm, `MOTOR_PULLEY_TEETH`; gespeicherte Leerposition wird einmal umgerechnet), Motor und Suche einstellbar bis 10 mm/s (750 U/min, 29.10.; die Suche begrenzt zusätzlich die Messrate der Wägezelle), Treiber leise (StealthChop) bis „Leise bis“ (Service, Vorgabe 4 mm/s), darüber SpreadCycle; Ausschalten mit Ein/Aus ohne Spritze fährt den Kopf
  zuerst an den linken Endschalter (Parkposition, Einstellung „Parken beim Aus“, 29.10.). Leiser Motor (29.10., DESIGN
  10a, auf Hardware noch nicht getestet): StealthChop mit PWM_REG 8 statt 1 (die Bibliothek schrieb bisher die
  langsamste Regelung und PWM_GRAD 0), IHOLDDELAY 8, 300 ms Stillstand nach dem Einschalten des Treibers (AT#1),
  gelernte Spule/Gegen-EMK in den Einstellungen als Startwerte jeder Treiber-Einrichtung, S-Kurve ab 1 mm/s
  (10 mm/s², Ruck 100 mm/s³), darunter die alte lineare Rampe. Motor seit 29.10.: Pancake 23 mm, 1 A, 17 Ncm
  (vermutlich STEPPERONLINE 17HE08-1004S, Spule gemessen 3,7 Ω), Strom 620 mA. Gemessen 29.10.: über 3 mm/s geht
  StealthChop die Spannung aus (Rattern), 7 mm/s startete der Watchdog neu → Suche 2 mm/s, „Leise bis“ 3 mm/s,
  Höchsttempo 5 mm/s, Referenz/Parken 5 mm/s (Wunsch des Nutzers); Display per `DISPLAY_PANEL` in `Config.h` (1 = 1,69″, seit 30.10. wieder eingestellt auf Wunsch des Nutzers; 2 = 2,4″ ST7789 240 × 320, Oberfläche 320 × 240), Farben `DISPLAY_INVERT`/`DISPLAY_BGR`, live testbar mit dem seriellen Befehl `anzeige invert` / `anzeige bgr`; Befehl `motor neu` löscht gelernte Motorwerte. Greifarme schließen seit 30.10. von jenseits: 2° über „geschlossen“, nach 350 ms zurück (Knirschen der Servos beim Halten, `SERVO_SETTLE_DEG`). Seit 30.10.: Easter Egg in Geräteinfo (OK: Arme winken, Melodie, LED), „Nachtmodus“ (Einstellungen und Menü der Infusion: LED dunkel bei normalem Lauf, Bild nach 10 s abgedunkelt per `Display::setDim`, die Hintergrundbeleuchtung ist auf v2 nicht dimmbar). Seit 31.10.: auf „Spritze leer“ **OK Aus** statt OK Menü (Rückfrage „Ausschalten?“, dann normale Entnahme, nach dem Herausnehmen keine Referenzfahrt, sondern Parken und Ausschalten; `Pump::beginUnload(true)`, `OffReason::AfterUnload`, Test `testUnloadThenOff`; Parken nur mit „Parken beim Aus“ an). Seit 31.10. Kolbensuche robust gegen Reibung im Kraftweg (gemessen ±0,6 N je nach Fahrtrichtung, löste „Fehler beim Einlegen (E10)“ aus): Prüfung „falsches Vorzeichen“ fest bei −3 N statt −Anlagekraft, zweites Tarieren nach 2 mm Fahrt und im Stand nach dem Zurücksetzen (`APPROACH_RETARE_MM`, `APPROACH_WRONG_SIGN_N`, DESIGN 4.3); auf Hardware noch nicht getestet. Seit 31.10. Volumen/cm genauer: Abgabemenge 10/15/20 ml wählbar (▲▼), neuer Punkt „Vol./cm aus Füllung“ (gewogene Füllung über den Kolbenweg bis zur Leerposition, nichts fährt), Gramm mit 0,998 g/ml umgerechnet (`WATER_G_PER_ML`); auf Hardware nicht getestet. Seit 31.10. „falsche Richtung“ beim Einspannen behoben (Fehlalarm: der rechte Schalter braucht nach der Referenzfahrt mehr als 1 mm, um frei zu werden): nach einer Fahrt, die den Schalter erreicht hat, gilt beim Wegfahren 5 mm (`WRONG_DIR_RELEASE_PROVEN_MM`), sonst weiter 1 mm; jede Fahrt vom Schalter weg meldet den Weg (Log `switch_release`, seriell, Bericht `motor`). Danach (E22 schlimmer: Schalter wurde frei und flatterte) Schonstrecke: Fahrt vom Schalter weg (gedrückt, bewiesener Ort oder Nullposition) ignoriert den Schalter bis 1 mm bzw. 5 mm, erst dann muss er frei sein; Flattern wird gezählt (`bounces`). Am 31.10. 02:54 auf die Pumpe kopiert, Wirkung noch nicht bestätigt. Seit 31.10. Zähler zurücksetzbar (Service → Zähler → OK, seriell `zaehler loeschen`; Startnummer im Log beginnt dann wieder bei 1, `log_lesen.py` kommt damit klar). Seit 31.10. zählt die Pumpe auch beim Laden im ausgeschalteten Zustand: nach den 10 s Ladeanzeige bleibt sie mit dunklem Bild an, solange der Lader lädt, und schaltet erst bei „voll“ (`OffReason::ChargeDone`), 20 s ohne Laden, 10 h oder gezogenem Netzteil ab; Taste = Anzeige 10 s (ersetzt die Entscheidung vom 28.10. „aus mit Netzteil ist wirklich aus“). Grund: Die LiPo-Tabelle der Spannungsschätzung liegt beim Muster-Akku 30–40 Prozentpunkte zu tief (Log). Am 31.10. 04:31 aufgespielt. Seit 15.11. Akkustand abgesichert (Log des Musters: Netzteil ohne Akku gesteckt → Schätzung machte aus 60 % fälschlich 97 %, später „Akku leer“ bei angezeigten 70 %): Schätzung beim Start am Netzteil nur mit Ladestrom oder ruhendem Lader (STAT dauerhaft high), Obergrenze des Stands aus der Spannung beim Laden mit vollem Strom (`CC_LIMIT`), Kapazität auch aus einer vollen Ladung leer → voll (das Muster nahm 1184 mAh auf, gelernt waren 951); Log-Arten `estimate_not_trusted`, `charge_limit`; Test `testBatteryTrust`. Seit 28.11. zweiter **Bolusmodus „Menge und Zeit“** (Einstellung „Bolusmodus“ über der Bolusrate und im Menü während der Infusion, `bolusMode` im Reserve-Byte): Menge → Abgabezeit (Vorgabe aus der Bolusrate) → „Bolus prüfen“ (OK Starten) → Infusionsbildschirm mit Bolus-Banner, ▶ „Ende“ stoppt nur den Bolus (DESIGN 3.3a, Test `testTimedBolus`); auf Hardware nicht getestet. Seit 28.11. vorgewähltes Volumen = erkannter Inhalt: jedes Einlegen setzt das Programm neu (vorher blieb ein eingestelltes Programm über das Entnehmen erhalten), Vorgabe „Standardvolumen“ = Ganze Spritze, ein Wert ≥ Inhalt gilt als ganze Spritze (Test `testProgramVolumeOnLoad`). Seit 28.11. Kolbensuche mit Fehlkontakt-Erkennung (findet die langsame Phase 2 mm nach dem Zurückfahren keinen Kolben, war es Reibung der Führung: im Stand tarieren, wieder schnell; `APPROACH_FALSE_CONTACT_MM`, Log `approach` je Phasenwechsel) und Druckalarm „Aus“ (Rückfallebene bei falscher Kalibrierung: kein Verschlussalarm, Balken 0 … Kraftgrenze, nur Notstopp an der Kraftgrenze); Hinweis „Vorgabe aus der Bolusrate“ entfernt; auf Hardware nicht getestet. Seit 28.11. Leerposition mit Nachdrücken (Kalibrierung drückt den Kolben nach dem Antippen mit „Kraft Leerpos.“ 5 N an, Service → Spritze, `emptyPressX10`; vorher blieb ~1 ml in der Spritze) und Restvolumen auch bei „Ganze Spritze“ im Infusionsbildschirm. Seit 28.11. **Belastungstest** (Service → Tests → Belastungstest = Energie → Akku entladen, `app/StressTest`, DESIGN 3.8): ohne Spritze pendelt der Kopf zwischen den Endschaltern bis Stopp, Fehler oder Akku leer; „Leise“ StealthChop mit 80 % von „Leise bis“, „Laut“ SpreadCycle mit 5 mm/s und Greifarme zu/auf an jeder rechten Wende; alle 10 Zyklen Schrittverlust am rechten Schalter (Abbruch über 0,5 mm), Abbruch bei Übertemperatur/Kurzschluss/Endschalter zu früh; zählt mAh/Wh aus dem Akku; auf Hardware nicht getestet. Offen 15.11.: Summer am Muster stumm (auch im Tontest), in der Firmware keine Ursache gefunden, Verdacht Hardware.
  Seit 29.10. Fahrstückplanung (1 ms) mit Schrittgenerator `hw/StepGen`: PIO-Variante (`hw/stepgen.pio`,
  `STEPGEN_PIO 1`, **Vorgabe seit 31.10. auf Wunsch des Nutzers**, läuft auf der ersten Platine) oder Timer-Variante (`STEPGEN_PIO 0`, nur Rückfall; ein Build damit ratterte bei der Kolbensuche; DESIGN 10a).
  Beim ersten PIO-Test schien der TMC2209 ausgefallen (3,3 V auf 1,5 V gezogen) –
  Ursache war ein Hänger auf 3,3 V (30.10.: Modul in Ordnung, 3,3 V brachen auch ohne Modul ein, nach völligem Stromlosmachen weg; Auslöser USB-Stecken und schnelles Akku-Ein/Aus). **28./29.11.2026 zweifelsfrei geklärt & endgültig behoben:** Kein Kurzschluss/Latch-up auf der Carrier-Platine, sondern der `RT6154`-3,3-V-Regler auf dem Pico 2 W selbst verhakte sich beim kalten USB-Stecken und beim schnellen Ein-/Ausschalten am Akku (`TPS54302` 5-ms-Soft-Start) durch zu frühes Mit-Hochlaufen von `3V3_EN` (Pin 37) in einem ~50-Ω-Zustand (`+3.3V ≈ 1,73–1,99 V`, alle ICs kalt, Backlight & LED aus, Windows `USB\VID_0000&PID_0002` Fehler 43); wegen `PWR_KILL = 1,79 V > 0,80 V` hielt `LTC2955` zudem `Q_SW1` dauerhaft an (`VSYS_SW = 11,4 V`, Selbsthaltefalle). **Endgültiger Hardware-Fix am v2-Muster (29.11.2026 in langen Stresstests in allen Zuständen verifiziert):** `1 µF` Keramik zwischen Pin 37 (`3V3_EN`) und Pin 38 (`GND`) (ersetzt `100 nF`, ~28 ms Verzögerung sicher hinter `TPS54302`-Soft-Start) + `4,7 kΩ` Bleeder zwischen Pin 39 (`VSYS`) und Pin 38 (`GND`) + `5,6 kΩ` (oder `4,7 kΩ`) Pull-down zwischen Pin 16 (`GP12`/`PWR_KILL`) und Pin 18 (`GND`) als Sicherheitsnetz gegen die `LTC2955`-Selbsthaltefalle (bei 1,8 V `< 0,76 V` → automatisches Aus nach 512 ms; im Watchdog-Reset `> 0,84 V` → reset-fest; optional `1N4148` Pin 37 → Pin 39); Details & Maßnahmen für PCB v1.3 / v3 in `pcb/todo.md`. **Firmware-Fix 28.11.2026:** `SPI1.setRX(NOPIN)` in `src/ui/Display.cpp` ergänzt – vorher übernahm `SPI1.begin()` `GP12` (`PWR_KILL`, Standard-`SPI1`-MISO) als SPI-Eingang mit Pull-down (`PWR_KILL` lag bei 2,72 V statt 3,30 V; nach Fix gemessen 3,30 V). PIO-Variante am 30.10. ohne Treiber geprüft: Impulse 0,8–1 µs, Frequenz und Zähler stimmen, kein Neustart. Akku am Netz: Anzeige nur
  sichere Zustände (lädt / voll / lädt gerade nicht / kein Akku), kein Hinweis oder Alarm zum Laden; E30–E35 nur im
  Service, nach 60 s, bis zum Neustart gehalten (Ladesperre des BMS über 4,05 V je Zelle: Plan 3.2; v3: Fakten statt
  Hinweise, Plan 3.2). Ohne Akku am Netz: „Akku nicht erkannt (E40)“, wenn der Lader blinkt und der INA226 30 s
  ≥ 12,45 V zeigt (der Lader hält den Akkuanschluss ohne Akku auf ≈ 12,5 V; v3: Signal „Akku gesteckt“). Diagnose-Log
  im Flash (1 MB, Flash Size „4MB (Sketch: 3MB, FS: 1MB)“), Auslesen mit `firmware/tools/log_reader/`. 0.3.1 (v1) als Tag `fw-0.3.1` und in `legacy/firmware_0.3.1/`.
  **28./29.11.2026 – UX- & Sicherheits-Überarbeitung v1.0.0** (alle Nutzerentscheidungen dauerhaft dokumentiert in `firmware/docs/UX_REVIEW_v1.0.0.md` und `firmware/docs/DESIGN.md`): Zweistufiger Wiederanlauf nach High-Alarmen (`S1`); sichererer Zeit-Bolus mit konservativen 0,5 ml Startwert, eindeutiger Zeitangabe `3 s` / `1 min 05 s`, ignoriertem `S/S` auf `Bolus prüfen`, Basalrate sichtbar und Softkey `Bolus Aus` (`S2`); Wiederanlauf während Okklusions-Druckabbau blockiert (`S4`); `backPrimary = true` bei kritischen Rückfragen und Zustandsunterscheidung laufend/pausiert bei `Ausschalten?` (`S5`); Bestätigung bei großen Live-Ratensprüngen (≥ 2× / ≤ 0,5×) sowie beim Ausschalten des Druckalarms während laufender Infusion (`S6`); garantierter Laufend/Pausiert-Statusbalken auf jedem Alarmscreen, 2-min-Audio-Pause (`▶ Ton aus` + `Icon::BellOff`), Multi-Alarm-Zähler (`1/N`) und persistente Hinweis-Banner (`S7`); konsistente Softkey-Reihenfolge `◀` links / Bestätigung rechts (`I1`); `ProgramScreen` → `Infusionswerte` mit dezentem `Standard`-Tag (`I2`); intuitiver Abbruch am Off-Stopp (`I3`); `OK Menü` auch bei leerer Spritze (`I4`); durchgängige Umstellung der UI-Druckeinheit von Newton auf **PSI** (interne `SettingsData` v8 bleibt in Newton kompatibel) und alle 4 Druckstufen ohne Scrollen mit PSI-Tag (`I5`); Nachtmodus mit dezentem 5-s-LED-Aufblitzen (`Led::GreenNight`), Mond-Icon und Tastensperre im gedimmten Zustand (erster Druck auf beliebige Taste weckt nur auf, `I6`); Kontrast- und Layout-Feinschliff (`V1`–`V5`, `P1`–`P4`; `S3` und `I7` bewusst unverändert; 29.11.: `Überprüfen` → `Volumen` und `Infusionsdaten` → `Volumen gesamt` zeigen auch bei *Ganze Spritze* direkt den numerischen Wert ohne Textüberlappung).
  Offene Prüfpunkte in `firmware/README.md`.

**Für jede Arbeit an Makros den Skill `spritzenpumpe-makros` benutzen** (aus dem privaten agent-kit; Ordner der Testskripte: `kit skills path spritzenpumpe-makros`):
Konventionen, Vorlage, Testskripte für FreeCADCmd.

## Regeln
- Einzige Quelle für Maße ist die Tabelle `Param` (Spalten A Beschreibung, B Wert mit Alias,
  C Einheit, D Quelle, E Alias als Text). Aliase nur ASCII, Präfixe je Teil (Doku Abschnitt 5).
- Neue Teile und Änderungen als kleine, additive Makros mit `sp_helfer.py`
  (`H.param_ergaenzen`, `H.quader`, `H.zyl_x` …, `H.bauteil`, `H.kaufteil`); in Ausdrücken
  steht `§` für `Param.`. Vorhandene Werte nur über `ueberschreiben` ändern, bewusst und begründet.
- Nur die korrigierte `sp_helfer.py` (Stand 29.09.2026) verwenden: Die alte überschrieb
  Tabellenzeilen ab Zeile 1000.
- Jedes Makro endet mit Prüfungen (ok / ZU KNAPP) und Überschneidungsprüfung bei `Kopf_Pos` 0
  und `Hub`.
- Gedruckte Teile nicht stillschweigend verschieben. Seit 29.09.2026 gilt das neue Layout mit Gehäuse 169 mm
  (Hub_Korrektur_2, Puffer 3,1 mm je Seite); davon ist noch nichts gedruckt.
  Vor Änderungen an Formeln prüfen, welche gedruckten Teile daran hängen.
- Hauptdatei ist `Spritzenpumpe_Aufbau.FCStd` (seit 29.09.2026; `legacy/freecad/Spritzenpumpe.FCStd` ist der alte Stand).
  Die Hauptdatei nie ungefragt ändern. Tests auf einer Kopie mit `FreeCADCmd`
  (headless): Dokument öffnen, Makro per `exec` ausführen, Konsolenausgabe auswerten.
- **Kompletter Testlauf wird gespeichert (Wunsch des Nutzers, 15.10.2026):** Das Ergebnis jedes kompletten Neuaufbaus
  (`aufbau_test.py`) als `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` in den Hauptordner legen (ersetzt den vorigen
  Testlauf), damit der Nutzer ihn in FreeCAD ansehen kann, ohne selbst neu zu bauen. Erst nach einem Lauf ohne
  `AUSNAHME`/`Traceback`; in der Antwort sagen, dass die Datei ersetzt wurde. `Spritzenpumpe_Neuaufbau.FCStd` (GUI-Lauf
  des Nutzers) und die Hauptdatei nicht anfassen. Die Datei ist ohne GUI gespeichert: Sichtbarkeit stimmt
  (`H._sichtbar`), Farben setzt das Makro `Farben` nach dem Öffnen in der GUI.
- Messwerte des Nutzers haben Vorrang vor Datenblatt und Annahme; Quelle in Spalte D pflegen
  (gemessen, Datenblatt, Norm, Annahme, Formel, Platzhalter, Probe ok, bestellt, frei, fest).
- Einen Alias nie mit `setAlias(zelle, "")` entfernen: FreeCAD schreibt dann alle Ausdrücke auf Zelladressen um.
  Die Tabelle umbauen nur über `clearAll()` + Neuschreiben (siehe `Param_Aufraeumen`).

## Regeln Platine (KiCad)
- Schaltplanänderungen zeichnet der Nutzer selbst nach einer Anleitung in `pcb/anleitungen/`; Claude prüft danach über
  `kicad-cli` (Netzliste, ERC) und schreibt Dateien nur, wenn der Schaltplan-Editor geschlossen ist (keine `~*.kicad_sch.lck`).
- Bestellnummern: `LCSC` = bestückt JLC, `LCSC_Hand` = lötet der Nutzer selbst. Eintragen nur mit
  `pcb/tools/lcsc_eintragen.py` (erst Probelauf, dann `--write`). In die JLC-Stückliste nur die Spalte `LCSC`.
- Neue Werte erst gegen das Datenblatt in `pcb/datasheets/` prüfen und in `pcb/Plan_Carrier_v2.md` eintragen.
- In Markdown Dollarbeträge als `\$` schreiben (die VS-Code-Vorschau liest `$…$` als Formel).
