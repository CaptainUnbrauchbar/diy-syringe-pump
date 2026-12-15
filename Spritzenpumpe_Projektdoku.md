# Spritzenpumpe (DIY-Perfusor) – Projektdoku

Stand: 29.09.2026, Übergabe von claude.ai an Claude Code (VS Code). Diese Datei fasst alle Entscheidungen, Maße und Regeln zusammen, damit das Projekt ohne Vorgeschichte weitergeführt werden kann. Maßgeblich für Zahlen ist immer die Tabelle `Param` im FreeCAD-Dokument; die Werte hier sind der Stand beim Schreiben.

> **Nachtrag 29.11. (Claude Code): Magnet hält die Leitungsclips (`D11_D12_Gestaltung`).** Wunsch des Nutzers: Die
> Einsätze D24/D25 in der Schwalbenschwanznut der linken Stirnwand sollen nicht herausfallen und auch um 180° gedreht
> (Stauposition) halten. Im Deckel eine Tasche für einen Magneten 6 × 2 von innen hinter dem Nutgrund (0,6 Wand, runder
> Buckel Ø8,6 auf der Verstärkung, X 2,0–4,0), in beiden Clips eine geschlossene Tasche vor der Anlagefläche (0,6 Wand,
> X −2,7 … −0,7), eingeschoben von unten durch einen Schlitz und eingeklebt. Beide Magnete auf der Mitte der Zunge
> (Y 28,5 / Z 50,85): um 180° um die Wandnormale gedreht liegt der Clipmagnet wieder vor dem Deckelmagneten, dieselbe
> Polseite zeigt zur Wand. Luftspalt 2,7 mm. D24 dafür 0,4 tiefer (8,5, Ring weiter außen, 0,8 Wand zur Tasche). Werte
> `LC_Mag_*`, Kaufteil `K_Magnete_Clip`. Prüfungen ok, auch beide Clips gedreht einschiebbar und frei (D25 hängt bis
> Z 20,4 an der Stirnwand). Bild `skizzen/Leitungsclip_Magnet.png`. Neu exportiert: `STL/D12_Deckel_Full.stl`,
> `D24_Leitungsclip.stl`, `D25_Leitungsclip.stl` (Hälften D12_A/B ändern sich ebenfalls, nicht exportiert).
> **Neu zu drucken: Deckel (Full oder A), D24, D25; 3 Magnete 6 × 2.**
>
> **Nachtrag 28.11. (Claude Code): Fugenschrauben vorn im Deckel (`D11_D12_Teilung` Stand 3).** Am gedruckten
> Gehäuse bog sich der Deckel in der Mitte über dem Pult nach oben (sichtbarer Spalt an der Teilung): Vorn halten ihn
> nur die Schrauben in den Pultsäulen außen, an der Teilung nahm der Ring keine Biegung auf, die Magnete waren zu
> schwach. Jetzt verbinden zwei M2 × 10 Flachkopf (Vorrat) die Deckelhälften quer über die Fuge im vorderen Band:
> oben in der Rundung (Y 3 / Z 64, neben dem Magnetdom „Decke vorn“) und unten am Pultanschlag hinter der oberen
> Pultlippe (Y −0,3 / Z 55,5), 8,5 mm Abstand in Z, dadurch biegesteif. Dom Ø7 in A (5 lang, Loch Ø2,4, Kopf auf der
> linken Stirn) und in B (7 lang, Kernloch `GP_M2_Kern` 1,8 × 5,5, Gewinde 5), je mit Steg an Wand bzw. Decke; Ring
> von B dort ausgespart. Werte `GH_FS_*`, Kaufteil `K_Schrauben_Teilung`. Montage: Hälften zusammenstecken, Deckel
> umdrehen, beide Schrauben von links durch A in B drehen (Achse knapp 2 mm vor der Innenwand: Winkelschlüssel oder
> Werkzeug bis Ø3,5, kein 1/4"-Bit). Der Deckel bleibt ein Teil zum Abnehmen. Prüfungen ok (Wand ringsum ≥ 1,2,
> Dome 1,4 mm vom Pult, keine Überschneidungen); auf einer Kopie des Testlaufs gebaut, nur `D12_Deckel_A/B` ändern
> sich. Bild `skizzen/Deckel_Fugenschrauben.png`. **Neu zu drucken: D12_Deckel_A und D12_Deckel_B.**
>
> **Deckel aus einem Stück (28.11., Wunsch des Nutzers):** `STL/D12_Deckel_Full.stl` aus `D12_Deckel` (Gruppe
> `02_Druckteile_Ganz`, Stand Testlauf: Gehäuse 174, `Hub_Reserve` 5). Geprüft: ein gültiger Körper, außerhalb der Teilung
> gleich A + B, keine Überschneidung mit 95 Teilen in 4 Kopfstellungen, 174 × 115,2 × 40 passt in den P2S (256³).
> Drucklage **stehend auf der rechten Stirnseite** (174 hoch): Überhang fast nur die Innenseite der linken Stirnwand
> oben (≈ 2800 mm², Stützen nur innen, durch die offene Unterseite erreichbar), Auflage 3740 mm² (Rand/Brim empfohlen);
> auf der linken Stirnseite wären es 3750 mm² Überhang und 3050 mm² Auflage, kopfüber Stützen in der Mulde. Ohne
> Teilung entfallen Ring, Magnete und Fugenschrauben im Deckel; die Unterteil-Hälften bleiben. `STL_Export_2` lässt
> Dateien auf `_Full.stl` stehen (`BEHALTEN_ENDUNG`).
>
> **Nachtrag 27.11. (Claude Code): Vorschläge für einen neuen Niederhalter** (`docs/Vorschlag_Niederhalter_neu.md`,
> Bilder `skizzen/Niederhalter_neu_*.png`, Skripte `docs/entwuerfe/Niederhalter_neu/`). Wunsch des Nutzers: intuitiv,
> kleines Profil, Gehäuse unverändert, gleiche Löcher, Spritze fixiert; zusätzlich Vorschläge mit neuem Deckel B.
> Sechs Konzepte als Probekörper auf einer Kopie des Testlaufs gebaut und geprüft: A1 Rastriegel mit Drucktaste
> (empfohlen, unter der Spritzenoberkante, formschlüssig ohne Vorspannung), A2 Drehriegel, A3 Kniehebel-Spanner;
> B1 Klappbügel mit Magnetraste, B2 Rastriegel im Deckel, B3 Schnappschelle in der Mulde. Nichts in der Kette,
> Auswahl durch den Nutzer offen (Abschnitt 9, Punkt 37).

> **Nachtrag 27.11. (Claude Code): Neuer Akku 61 × 26,6 × 21,5 in der Akkuwanne D18 Stand 6 (Haltenase und
> Rastzunge), Motor im Modell 23 mm.**
>
> Wunsch des Nutzers: Der neue Akku (61 × 26,6 × 21,5, Leitungen längs aus einem Ende, je eine an jeder Seite) soll weiter
> über dem TMC2209 hinter dem Motor sitzen. Der Motor ist seit 29.10. nur 23 mm lang. Gesucht war eine möglichst
> einfache Befestigung.
> - **Lage** (`Layout_Flachpult`): X 59,1–120,1, Y 7–33,6, Z 34–55,5. Das Kabelende liegt links zum Motor, weil XT30
>   (J14) und Balancer (J15) vorn links auf der Platine sitzen.
>   - Der Boden des Akkufachs liegt 21,1 mm über der Platine. Darunter haben der TMC2209 (auch mit Kühlkörper, etwa
>     20 mm) und die Stecker der vorderen und hinteren Reihe samt Litzen Platz.
>   - Über dem Akku bleiben 2,0 mm bis zum Deckel (Lippe von D12_B) und 3,75 mm bis zur Mulde.
>   - Abstände: Stirnseite des Akkus 12,1 mm vom Motor (Platz, damit die Leitungen um die Ecke gehen), Steg der
>     Haltenase 9,1 mm vom Motor, Kabelecke vorn 2,8 mm rechts vom XT30, Wanne 2,4 mm hinter dem Tastenträger und 8 mm
>     vor dem Mitnehmer (Servokabel).
> - **Kabelecken:** Die Leitungen kommen längs aus der Stirnseite des Akkus, je eine an jeder Seite. An beiden Ecken
>   des Kabelendes fehlen deshalb Stirnwand und Bodenstreifen davor (9,8 mm breit neben dem Steg), dazu sind die
>   Seitenwände dort auf 14 mm offen. Die Leitungen gehen um die Ecke zur Seite oder gerade nach links zum Motor und
>   dann nach unten zu J14/J15.
> - **Befestigung** ohne Werkzeug und Zusatzteile:
>   - Links hält eine feste Haltenase den Akku (2 mm über dem Akku, Fase an der Spitze). Sie sitzt mittig zwischen den
>     Kabelecken auf einem Steg, 8 mm breit und 3 mm dick, weil er frei steht.
>   - Rechts sitzt eine Rastzunge in der Stirnwand (12 × 1,8, bis auf den Boden freigeschlitzt). Ihr Haken greift 1,2 mm
>     über den Akku, darüber eine 45°-Rampe. Mit 0,3 mm Vorspannung drückt sie den Akku gegen den Steg. Beim
>     Einrasten dehnt sich die Zunge um 0,8 %.
>   - Einsetzen: Kabelende schräg unter die Nase schieben, rechts eindrücken, bis es klickt.
>   - Herausnehmen: Zunge oben nach rechts drücken, Akku etwas nach rechts schieben, rechts anheben.
>   - Seitenwände 8 mm hoch.
>   - Unter dem Akku bleiben 0,5 mm für Schaumstoff oder ein Klettpad (nicht nötig).
>   - Der Deckel 2 mm darüber hält den Akku zusätzlich.
> - **Tropfschale über dem Pico und beide Auffangwannen unter dem D07-Fenster entfallen** (Wunsch des Nutzers, nicht
>   mehr nötig). Die Wanne endet an der Rastzunge (X 121,6), Pico und BOOTSEL sind von oben frei.
>   - Folge für `D31_Tropfkragen`, falls er bleibt: Seine Rinnen leiten das Wasser nicht mehr in eine Wanne, sondern
>     lassen es bei X ≈ 154 vorn (Y ≈ 5) und hinten (Y ≈ 48) auf die Platine tropfen.
> - **Füße** in den vorhandenen Löchern der Platine v2. `AK_Bein*` sind jetzt fest; bisher wurden sie aus der Akkulage
>   berechnet. Schrauben wie bisher 2 × M2 × 12 von unten, Sockel D01 unverändert.
> - **Motor** im Modell 23 mm (`Motor_L` in `Messwerte`). Der Mitnehmer D05 bleibt wie gedruckt: `ZM_Motor_X` rechnet in
>   `Hub_Korrektur_2` weiter mit 29 mm. Links hat er jetzt 9,6 mm Luft statt 3,6.
> - **Geprüft** auf einer Kopie des Testlaufs:
>   - alle Prüfungen ok, keine Überschneidungen (leer und voll), auch nicht mit der bestückten Platine aus KiCad (STEP);
>   - ein gültiger Körper, STL geschlossen (65,5 × 30,8 × 51,4 mm), `Param_Aufraeumen` ok (14 veraltete Aliase der
>     Tropfschale, der USB-Tasche und der alten Kabelöffnung gelöscht);
>   - geändert haben sich nur D18, K_Akku und K_Motor.
> - **Neu zu drucken:** nur `STL/D18_Akkuwanne.stl` (PETG, in Einbaulage auf den Füßen, Stützen unter dem Boden).
>   - Der Stand für den 105er-Akku liegt in `STL/alt/Stand_2026-11-27_D18_Akkuwanne_Akku_105/`.
>   - Das Makro Stand 5 liegt in `legacy/makros_ersetzt/D18_Akkuwanne_5.FCMacro`.
> - **Bilder:** `skizzen/D18_Akkuwanne_Stand6_Einbau.png`, `_Wanne.png`, `_Schnitt_Laengs.png`, `_Schnitte_Quer.png`.
> - **Offen:**
>   - Kapazität des neuen Akkus für die Firmware (`DEF_BATTERY_MAH` 1100 in `Config.h`; gelernt wird ab der ersten
>     vollen Ladung).
>   - Die NTC passen nicht mehr unter den Akku (0,5 mm): oben aufkleben (2 mm bis zum Deckel) oder seitlich in die
>     Kabelöffnungen.
>   - Am Druck prüfen: Klick der Zunge (zu stramm: `AK_Rast_U` 1,2 → 1,0; Akku wackelt: `AK_Rast_V` 0,3 → 0,5) und ob
>     die Leitungen durch die Öffnungen passen (`AK_Kabel_L`).

> **Nachtrag 18.11. (Claude Code): Pult Variante 1 wieder Vorgabe, Aussparung über den Displayhalter-Köpfen (K1),
> Tastenmodul als zweite Trägervariante (`D14_Pult` Stand 9).**
>
> Rückmeldung des Nutzers beim Aufbau der neuen Version: Die rechten Köpfe des Displayhalters stoßen an den
> Tastenträger (im Modell 0,7 mm, mit den 2-mm-Köpfen 0,9 mm). Die Taster lassen sich erst nach dem Einsetzen
> verlöten, dabei schmilzt der Kunststoff und die Enden sind schwer zu isolieren.
>
> - **Variante 1 (1,69″) ist wieder Vorgabe** (`GH_Pult_Variante` 1; Dateien mit Stand ≤ 8 werden einmal umgestellt).
>   Grund: Das 2,4″-Modul hatte kein IPS-Panel. Firmware `DISPLAY_PANEL` 1 passt dazu.
> - **K1:** Der einteilige Tastenträger hat über den beiden rechten Köpfen je eine Aussparung Ø4,7, an der Kante offen
>   (`GH_TT_Kopf_Luft` 0,6, wie Variante 2). Kopf bis Träger jetzt 0,6 mm, der Schlüssel kommt durch. Neu zu drucken
>   nur `STL/D14_Tastentraeger.stl` (Stand vorher in `STL/alt/D14_Tastentraeger_Koepfe_bis_2026-11-18.stl`).
> - **Matrix ohne Dioden:** Die Firmware verwirft mehr als zwei gleichzeitige Tasten; ▲ + ▼ geht weiter, die Zeile
>   liegt gedrückt bei 0,3 statt 0,8 V. Anleitung 14, Abschnitt „Ohne Dioden“.
> - **Tastenmodul** (`GH_TT_Variante` 2, nur Pult-Variante 1; Vorgabe bleibt 1 = einteiliger Träger). Das Pult ist für
>   beide Trägervarianten gleich.
>   - Zweck: Die Taster werden am Tisch verdrahtet und dann eingelegt. Lötstellen und Litzen liegen in einem
>     geschlossenen Kasten, von außen sieht man nur glatte Flächen, versenkte Schrauben und zwei beschriftete Ausgänge.
>   - **`D14_Tastenrahmen`** (4,1 mm, Lippe 0,8 vor den Tastern mit Öffnung Ø9 für den Hals der Kappe): Taschen
>     durchgehend, die Taster kommen von hinten. Kerben für den Knick der Beinchen. Senkungen 0,8 tief um die Dome des
>     Pults, die Dome enden wie bisher bei h −6,7. Zwei Stege über und unter dem Ausgang J8 und einer vor dem Ausgang
>     J_PWR1 drücken die Litzen auf den Boden (Zugentlastung, Spalt = Litze). Ecken frei um Ohren und Köpfe des
>     Displayhalters (R 3,4).
>   - **`D14_Tastenschale`** (7,9 mm): Kasten mit Wand 1,2 und Boden 2,4, Innenraum 5,5 hinter der Sitzfläche. Vier
>     Stützfüße 2,4 × 2,4 unter den Ecken jedes Tasters, 0,1 Luft. Die Füße stehen neben den Lötstellen, darunter
>     bleibt Platz für Litzen auch hinter den Tastern.
>   - **Ausgänge:** J8 hinten im Boden (6 × 2,4, zwei Lagen zu fünf Litzen, Kante gefast) direkt über dem Stecker J8
>     (X 98,4); J_PWR1 als Fenster in der rechten Wand (2,4 × 1,4) zum Stecker daneben (X 162,4).
>   - **Form:** Fase 1 hinten rundum, Gravur „J8“ und „PWR“ (Arial Black 4 mm, 0,6 tief, von hinten lesbar). Unterseite
>     parallel zur Platine v2: Darunter bleiben 1,6 mm für Bauteile (geprüft gegen ≥ 1,5). Oben rechts eine Kerbe hinter
>     `D31_Tropfkragen`, aus dessen Lage berechnet, 0,5 mm Luft; von oben verdeckt sie D31.
>   - **Schrauben:** Rahmen an Schale mit 3 × M2 × 6 von vorn (Köpfe versenkt, 4 mm Gewinde). Das Modul hält dadurch
>     allein und lässt sich vor dem Einbau prüfen. Eingebaut wird es mit 4 × M2 × 12 von hinten, die Köpfe 0,3 unter
>     der Fläche, 2,9 mm Gewinde im Dom.
>   - Das Modul ist unten 0,85 mm länger als der Träger (s 8,15): Die Wand unter den Taschen wäre sonst nur 0,35 mm.
>     Links reicht es bis X 69,05 (Platz für die Lötstelle am Beinchen von ◀).
> - **Geprüft** auf Kopien des Testlaufs, beide Trägervarianten: alle Prüfungen ok, keine Überschneidung,
>   `Param_Aufraeumen` ok. Im Modul je ein gültiger Körper, STL geschlossen.
> - **Neu zu drucken:**
>   - einteilig: `STL/D14_Tastentraeger.stl`;
>   - Modul: `STL/D14_Tastenrahmen.stl` (Lippe unten) und `STL/D14_Tastenschale.stl` (Rückseite mit Schrift unten).
>   - Pult, Kappen und Displayhalter bleiben (Stand 31.10.).
> - **Bilder:** `skizzen/D14_Tastenmodul_Ansichten.png`, `skizzen/D14_Tastenmodul_Schnitte.png`,
>   `pcb/anleitungen/bilder/Anleitung_14_Tastenmodul.png` (Verdrahtungsplan, Skript `pcb/tools/bilder_tastenmodul.py`).
> - **Offen:** Litze messen (`GH_TM_Draht_D`, angenommen Ø1,0). Am Druck prüfen: Lippe (0,8) und Sitz der Taster,
>   Klemmung unter den Stegen.

> **Nachtrag 01.11. (Claude Code): Blende D26 lesbarer, Mutter in einer Tasche, passt in beide Gehäuse.**
>
> Wunsch des Nutzers: + und Akku waren für die 0,4-Düse zu klein (mit der tieferen Buchse rückte alles nach unten, Netzteil
> und Akku schrumpften auf Maßstab 0,8). Außenmaße der Blende bleiben, sie soll auch ins alte Gehäuse passen.
> - Polarität: Ringe Ø6,0 statt 4,8, Striche 0,9 statt 0,8, + und − mit 0,8 Luft zum Ring, Mittelstift Ø1,9.
>   Schrift 4,2 statt 5,0 hoch, Netzteil und Akku Maßstab 1,31 statt 0,8. Abstände etwas enger, unten 1,5 Rand.
> - Gravur der Blende 0,8 tief (`GG_Bl_Gravur`, doppelt `GG_Gravur`; die übrigen Gravuren bleiben 0,4). Dahinter 1,7.
> - Kontermutter in einer **Sechskant-Tasche** innen in der Blende (1,5 tief, `GG_DC2_Tasche_T`, Flächen oben und
>   unten): dreht beim Einschrauben nicht mit und liegt axial neben dem Bord des Riemenrads (Bord R 13,75 bei X 3,5–4,5,
>   1 mm vor der Wand). Vor der Tasche bleibt 1,0 mm Blende, auf die der Flansch klemmt. Buchse dafür Z 52,2.
> - **Dieselbe Blende passt in beide Gehäuse** (Außenmaße 29 × 51 × 2,5 mit Kragen unverändert): im neuen Gehäuse
>   bei Y 69 (2,8 mm zum Riemenrad), im alten bei Y 76 (0,5 mm axial zwischen Mutter und Bord, keine Berührung;
>   das Rad nicht näher an die Wand schieben). Beide geprüft, Überschneidungen wie vorher.
> - Montage: Mutter in die Tasche legen, Buchse von außen einschrauben (Körper drehen, Mutter hält), dann löten.
> - `STL/D26_DC_Blende.stl` neu; der Stand vom 31.10. liegt in `STL/alt/Stand_2026-10-31_DC_Blende_kleine_Symbole/`.

> **Nachtrag 31.10. später (Claude Code): Neue Netzbuchse in der Anschlussblende D26 (`GG_DC_Typ` 2).**
>
> Der Nutzer hat eine bessere DC-Buchse gefunden (Maße gemessen, `DC2_*` in `Messwerte`): von außen eingeschoben,
> Außenflansch Ø12,5 × 2, Gewinde Ø10,8 × 9, dahinter Körper Ø9,2 × 4 und zwei Lötbeinchen 10 mm; innen Kontermutter
> SW 14 × 2. Umgekehrt zur alten Buchse (von innen, Mutter außen).
> - Loch in der Blende Ø11,2. Der Flansch liegt außen auf (0,65 mm Rand), das Gewinde reicht 4,5 mm über Blende und Mutter.
> - Die Kontermutter (über Eck Ø16,2) sitzt innen in der Rahmenleiste des Deckels. Damit sie oben 0,5 mm unter der Leiste
>   bleibt und 2 mm vom großen Riemenrad, liegt die Buchse 2,6 mm tiefer (Z 51,4) und Buchse samt Blende 7 mm weiter
>   vorn (`GG_DC_Y` 69 statt 76). Schrift und Symbole der Blende rücken mit.
> - Innen reicht die Buchse jetzt bis X 23 (vorher 18): Leitung im Modell angepasst, nichts stößt an.
> - `GG_DC_Typ` 1 = alte Buchse und alte Lage (so gedruckt).
> - Neu zu drucken: D26_DC_Blende, D11_Unterteil_A und D12_Deckel_A (Ausschnitt und Rahmen an der neuen Stelle); beides
>   kommt mit dem längeren Gehäuse ohnehin neu. Überschneidungen gleich wie vorher (keine neuen). Montage: Buchse von
>   außen durch die Blende, Mutter innen mit SW 14 anziehen, bevor die Blende ins Unterteil geschoben wird (oder bei
>   abgenommenem Deckel).

> **Nachtrag 31.10. (Claude Code): Längerer Hub für den nächsten Aufbau (`Hub_Reserve` 5, Gehäuse 174 mm).**
>
> Anlass: Am Muster schaltet der rechte Endschalter (Startposition der Firmware) nur 80,2 mm hinter der leeren Spritze.
> Die Leerpositions-Kalibrierung zeigte „Inhalt messbar bis 48,2 ml“, eine gefüllte 50-ml-Spritze ließ sich nur knapp
> einlegen. Mit der Kalibrierung 6,04 ml/cm sind 50 ml = 82,8 mm (Skala 0–50 = 81 mm). Laut CAD hätte er bei ≈ 82,6 mm
> schalten sollen; ≈ 2,4 mm gehen vermutlich am Schalthebel verloren (Hebelmaße Platzhalter, Punkt 26).
> Entscheidung des Nutzers: Gehäuse verlängern.
> - **Hub** = `Spritze_Hub_50ml` + `Hub_Reserve` = 85,8 mm (`Hub_Korrektur_2`), Gehäuse 169 → 174 mm. Erwartet: Schaltpunkt
>   ≈ 85 mm hinter der leeren Spritze, ≈ 51,5 ml messbar, ≈ 2,4 mm Luft über 50 ml beim Einlegen.
> - `Hub_Reserve` steht in `Layout_Flachpult`; **0 ergibt wieder den gedruckten Stand** (geprüft: Referenz-Neuaufbau).
> - **Mit der Stirnwand wandern** (`PV2_DX` = `Hub_Reserve`): Platine v2, Pico (Micro-USB bleibt 0,5 vor der Wand), Akku
>   und Akkuwanne D18 (Füße in den Platinenlöchern), die Dome im Sockel (die Löcherdatei bleibt im gedruckten Stand,
>   `D01_Korrektur_3` addiert `PV2_DX`, `Platine_v2_STEP_Import` zieht ihn beim Schreiben ab), die Haken des Pults und ihre
>   Aussparungen in D30, die Teilung der Gehäusehälften (`GH_Teil_X` = 84,5 + `PV2_DX`; die rechten Hälften bleiben gleich
>   lang), der Tropfschutz von D18 (`AK_Schild_*` an `Gehaeuse_L`). Die Platine selbst ändert sich nicht; die DXF-Exporte
>   für KiCad stehen in Modellkoordinaten (Hinweis im Makro).
> - **Pult** symmetrisch breiter (`GH_Pult_X1` = `Gehaeuse_L` − 6,5), Display und Tasten um `GH_Inhalt_DX` = 2,5 nach rechts.
> - **Schiene:** die vorhandene 150er bleibt und rückt 5 mm nach rechts. Ihr erstes Loch liegt dann unter dem Wagen am
>   linken Anschlag, deshalb ist der **linke Stopper D19 (Stand 3)** nicht mehr durch das Schienenloch verschraubt: Die
>   Stirnwand wird zum 7 mm langen Block vor dem Schienenende, M3 × 16 durch Block und Sockel, Mutter von unten
>   (`SA_Versatz`). Lage und Anschlag wie gedruckt (0,6 mm vor dem Wagen). Montage: erst die Schienenschrauben, dann den
>   Stopper. Eine längere, symmetrisch gelochte Schiene (155/160) passt nicht (Loch wandert mit, links stößt sie an die
>   Wand).
> - **Kaufteile:** Antriebsrohr Ø12 × 1 **164 mm** (das vorhandene 159er ist zu kurz, Meldung ZU KNAPP), Gewindestange
>   **157 mm** aus der 200er. Riemen, Schiene, Platine, Akku unverändert.
> - **Neu zu drucken** (Form geändert): D01, D27, D11_Unterteil_A und _B, D12_Deckel_A, D14_Pult, D30_Frontleiste,
>   D19_Stopper_links. Gleich geblieben (nur verschoben): D12_Deckel_B, D04, D05, D07, D08, D09, D18, D19 rechts, D28,
>   D31, Tastenträger und Kappen.
> - Geprüft mit vier kompletten Neuaufbauten und einem Referenzlauf mit `Hub_Reserve` 0: Überschneidungen aller Teile an
>   vier Stellungen identisch, Prüfwerte nur an gewollten Stellen anders, bestückte Platine (STEP, 225 Bauteile) gegen
>   alle Teile wie im gedruckten Stand. Testlauf `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` (31.10.).
> - In der GUI auf der Hauptdatei: `Aufbau_Alles` (die Kette ändert sich an vielen Stellen; einzeln wären es Layout_Flachpult,
>   Hub_Korrektur_2 und alle späteren Makros). Firmware: nichts zu ändern; nach dem Aufbau die Leerposition kalibrieren.

> **Nachtrag 30.10. (Claude Code): Stangenklemme des Antriebskopfs fest gegen Verdrehen (`D08_Korrektur_3`).**
>
> Wunsch des Nutzers: die Klemme zwischen Kopf D08 und Klemmdeckel wie die des Mitnehmers D05 (Korrektur 4), so fest
> wie möglich gegen Verdrehen. Bisher runde Bohrung, Spalt 0,5, 4 × M3 × 12, Querstift (Rohr hätte angebohrt werden
> müssen). Neu, Rohr bleibt unbearbeitet:
> - **Prismensitz:** Sechskant SW 12 in beiden Hälften, das Rohr liegt nur an vier Schrägen 60° an (Keilwirkung
>   2-fach statt 1,27-fach), oben und unten 0,2 Luft.
> - **TPU-Polster:** vier Streifen TPU 95A 17 × 3 × 1 (`D08_Polster_vo/ho/vu/hu`) in Taschen der Schrägen, 0,3
>   Überstand, fast die ganze Klemmlänge (21 mm). Mehr Reibung und Federweg gegen das Setzen.
> - **Spalt 1,0** statt 0,5 (je 0,25 von Kopf und Deckel), damit die Schraubenkraft ins Rohr geht und nicht in die
>   Fuge. Die Löcher der Einsätze im Kopf sind 0,55 tiefer (Einsatz bündig mit der neuen Unterseite).
> - **Querstift entfällt** (`FK_Querstift` = 1 schaltet ihn wieder ein, dann Rohr anbohren).
> - Haltemoment grob 1,6-fach ohne, etwa 4- bis 5-fach mit Polstern. Die 4 × M3 × 12 bleiben (für mehr Schrauben ist
>   zwischen den Köpfen kein Platz); im Einsatz 4,7 mm Gewinde, beim Ansetzen mit Polstern 3,5.
>
> Alle Prüfungen ok (Wände Einsatz–Sitz 1,05, Einsatz–Tasche 0,92), keine Überschneidungen an Anschlägen, leer und
> voll; nur Kopf und Klemmdeckel ändern sich. **Neu zu drucken:** `STL/D08_Antriebskopf.stl`, `D08_Klemmdeckel.stl`
> (am besten PETG) und `D08_Polster_vo/ho/vu/hu.stl` (TPU 95A, 100 % Füllung, Ersatz mitdrucken); die alten zwei in
> `STL/alt/` (`_vor_Korrektur3_2026-10-22`). Montage: Einsätze bündig einschmelzen, Polster eindrücken, Deckel liegt
> beim Ansetzen ≈ 2,2 mm unter dem Kopf, gleichmäßig über Kreuz anziehen bis etwa 1 mm Spalt, nach einem Tag
> nachziehen. Bild `skizzen/D08_Korrektur_3_Klemme.png`.

> **Nachtrag 29.10. abends (Claude Code): Pult Variante 2 auf das gemessene 2,4″-Modul (`D14_Pult` Stand 8).**
>
> Der Nutzer hat das Modul gemessen (keine Normmaße, Werte in `Messwerte` und `Disp24_*`, Quelle „gemessen“):
> - Platine 70,35 × 43 × 1,2; Glas 60,2 × 43 (so breit wie die Platine); gesamt 4,2 dick;
> - Bild 48,8 × 36,7, ab 6,85 vom linken Platinenrand, oben und unten gleich;
> - 4 Löcher M2 in 65 × 37; Stiftleiste links hinten.
>
> **Umsetzung:**
> - **Befestigung:** Der Displayhalter entfällt. 4 × M2 × 4 mit flachem Kopf gehen von hinten durch die Löcher der
>   Modulplatine in Dome des Pults (Gewinde 2,7, 0,1 Luft Dom – Platine: die Schraube zieht das Glas an die Haut).
> - **Glas:** Tasche für das Glas; vorn ein Freistich für Stiftenden und Lötstellen (2 mm angenommen).
> - **Fenster:** über dem Bild (X 22,55–71,35). Es liegt jetzt 8,8 mm weiter links als bisher, weil das Bild beim
>   echten Modul links sitzt; bis zur Taste ◀ bleiben 16,6 mm schwarz.
> - **Lage:** Modul bei s 4,5 (0,3 über der Platine v2, oben 0,8 Wand der Glastasche).
> - **Tasten:** Ein/Aus und Start/Stopp 2,5 mm weiter rechts (`GH24_Taste_Ein_dX`), Rand rechts dann genau 6 mm.
>
> **Geprüft auf Kopien:** Variante 2 ohne ZU KNAPP und ohne Überschneidung. Zurück auf Variante 1 ist jedes Teil
> gleich Stand 7. Variante 1 meldet weiter die bekannten Schraubenköpfe unter dem Tastenträger.
>
> **Neu zu drucken (Variante 2):** `STL/D14_Pult_24.stl`, `D14_Tastentraeger_24.stl`, `D16_Kappe_1…8_*_24.stl`,
> `D30_Frontleiste_24.stl`. `D14_Displayhalter_24.stl` entfällt (nach `STL/alt/`).
>
> **Modell:** `makros/kaufteile/TFT24_ST7789_Modul.step` (Modulsystem: x längs ab linker Kante, z = 0 Platine
> hinten; Bild als dünner Körper). Bild: `skizzen/D14_Pult_Stand8_Display24.png`.
>
> **Offen (messen):**
> - Lage des Glases auf der Platine; angenommen: mittig zwischen den Löchern, 5,075 vom linken Rand
>   (`Disp24_Glas_Links`).
> - Bildlage: links 6,85 + 48,8 + rechts 13,7 = 69,35, die Platine ist aber 70,35. Das Modell nimmt links 6,85.
> - Lochdurchmesser (angenommen 2,5).
> - Stiftleiste: Abstand der Stiftreihe vom linken Rand (angenommen 2,5), Lage längs und Anzahl der Stifte (8
>   angenommen), wie weit die Stiftenden vorn überstehen (2).

> **Nachtrag 29.10. (Claude Code): Greifarme mit kleineren Naben, Variante „kompakt“ (`D28_Magnetkupplung`).**
>
> Am echten Aufbau stieß der Kolbenflansch beim Heranfahren früh an die Arme, wenn die Spritze etwas schief lag.
> Engste Stelle sind die runden Naben um die Servowelle, nicht der Öffnungswinkel (70–110° geben dieselbe Luft):
> - Mitnehmer und Arm vorn R 6,5: 22,2 − 6,5 − 15 = **0,7 mm** je Seite, 2–8 mm vor der Druckfläche;
> - Lagernabe hinten am Arm R 5,45: **1,75 mm** an der Druckfläche.
>
> Der Schalter `KU_Kompakt` (Param) wählt die Variante:
> - **1** = kompakt (neue Vorgabe): Nabe `KU_Nabe_R_kompakt` 4,5, Lagerwand `KU_Nabe_Wand_kompakt` 1,1 (Lagernabe
>   R 4,95). Luft **2,7 mm** beim Heranfahren, **2,25 mm** an der Druckfläche (Abtastung mit versetztem Flansch).
>   Wände: um den Schraubenkopf 1,75, um die Ecken des Sechskantlochs 1,79, um die Hülse 1,1. Magnete, Flügel, Rippe,
>   Hülse, Schraube und Haltemoment bleiben gleich.
> - **0** = wie gedruckt (R 6,5, Lagerwand 1,6).
>
> Wechsel: Wert ändern, `D28_Magnetkupplung` ausführen, dann `Param_Aufraeumen`. Geprüft auf Kopien des Testlaufs:
> beide Varianten ohne ZU KNAPP und ohne Überschneidung, Heranfahren und Herausheben frei; zurück auf 0 ist jedes Teil
> gleich dem alten Stand.
>
> **Neu zu drucken (PETG):** `STL/D09_Arm_vorn_kompakt.stl`, `D09_Arm_hinten_kompakt.stl`,
> `D28_Mitnehmer_vorn_kompakt.stl`, `D28_Mitnehmer_hinten_kompakt.stl`. Die Hülsen bleiben (`D28_Huelse_*.stl`), die
> Magnete können umziehen. Die STL ohne Endung sind die alte Variante. Bild: `skizzen/D28_Naben_kompakt_Vergleich.png`.
>
> **Offen:** Am Druck prüfen, ob die dünnere Lagernabe (Wand 1,1) beim Aufziehen steif genug ist; sonst
> `KU_Nabe_Wand_kompakt` 1,3 (Luft an der Druckfläche dann 2,05).

> **Nachtrag 28.10. spät (Claude Code): Pult in zwei Varianten (`D14_Pult` Stand 6, Tasten seit Stand 7 wie Variante 1).**
>
> Der Schalter `GH_Pult_Variante` (Param) wählt die Variante:
> - **1** = 1,69″ mit 8 Tasten in 5 Spalten, genau Stand 5;
> - **2** = 2,4″ ST7789 (Amazon, 240 × 320, Modul 42,72 × 70,3 × 3,85 mm) mit denselben Tasten enger, neue Vorgabe
>   (Stand 7).
>
> Wechsel: Wert ändern, `D14_Pult` ausführen, dann `Param_Aufraeumen`. Geprüft auf Kopien des Testlaufs:
> - Variante 2 ohne ZU KNAPP und ohne Überschneidung.
> - Zurück auf Variante 1 ist jedes Teil gleich Stand 5, auch D30.
>
> **Display (Variante 2):**
> - **Einbau:** Das Glas liegt in einer Tasche im Pult (1 mm Haut davor), die Modulplatine reicht 1,85 mm hinter die
>   Pultrückseite. Fenster 49 × 36,7 mm über der aktiven Fläche, R1, Fase 0,6.
> - **Halter:** `D14_Displayhalter` ist ein U-Rahmen wie Stand 4 mit 4 × M2 × 6, links offen für die Stiftleiste.
>   Seine Stege bleiben in den Modulkanten: unten liegt die Platine v2 dicht dahinter, links unten der Dom v1, oben das
>   Stützband im Deckel.
> - **Aussparungen:** Über dem Modul sind Lippe und Steg oben am Pult ausgespart. Die Frontleiste D30 verliert unter
>   dem Modul ihre Stützlippe (204 mm³, X 15–86). Das macht `D14_Pult` an der Form von D30 und merkt sich deren Rohform
>   (`d14_roh_d30`). Unterteil und Deckel bleiben, D01 und D27 sowieso.
>
> **Tasten (Variante 2, seit Stand 7):**
> - **Anordnung:** wie Variante 1 (Wunsch des Nutzers, das Steuerkreuz aus Stand 6 ist verworfen): fünf Spalten und
>   drei Reihen, ◀ | ▲ ▼ | ▶ | Spritze, OK | Ein/Aus, Start/Stopp, LED über ◀. Rechts vom 2,4″-Display ist nur
>   X 93–148 frei, deshalb liegen die Spalten 13,75 statt 17,5 auseinander; die Reihen wie bisher bei s 15,5 / 25,5 /
>   35,5.
> - **Taster um 90° gedreht:** Die Beinchen zeigen nach oben und unten. Im engen Raster stießen die Beinchenschlitze
>   sonst an die Taschen der versetzten Nachbarn.
> - **Tastenträger:** Er endet oben bei s 42,5, dort liegt der Tropfkragen D31 dicht dahinter. 5 Dome auf den freien
>   Plätzen des Rasters, 5 × M2 × 10.
> - **Schraubenköpfe des Displayhalters:** Über den zwei rechten Köpfen hat der Tastenträger je eine Aussparung Ø4,7,
>   an der Kante offen. Kopf bis Träger 0,6 mm, ein Ø3-Schlüsselweg nach hinten ist frei. Bis dahin lag der Träger auf
>   diesen Köpfen; in Variante 1 ragen sie 0,7 mm in den Träger, wie am Druck bemerkt.
> - **Schrauben im Modell:** Alle M2-Schrauben des Pults (Kopf Ø3,5 × 1,8, Kern) stehen als `K_Schrauben_Pult` im
>   Modell und laufen in der Überschneidungsprüfung mit. Neue Prüfungen: Kopf bis Tastenträger, Schlüsselweg.
> - **Übernahme:** In Dateien mit Stand 6 überschreibt `D14_Pult` die Werte `GH24_Taste_*`. `GH24_Taste_X2` entfällt,
>   `Param_Aufraeumen` löscht es.
> - **Kappen:** Ø10 und 1,8 mm über dem Pult (vorher Ø10,5 und 0,8), Kante gefast, Oberseite 0,35 mm vertieft.
>   0,4 mm Luft am Bund (vorher 0,1: Taster in Ruhe vorgespannt), 0,35 mm im Loch (Führung nur über den Stößel).
> - **Tastenträger:** 3 mm hinter den Tastern (vorher 1,5).
> - **Verdrahtung:** wie bisher (Matrix an J8).
>
> **Neu zu drucken für Variante 2:** `STL/D14_Pult_24.stl`, `D14_Tastentraeger_24.stl`, `D14_Displayhalter_24.stl`,
> `D16_Kappe_1…8_*_24.stl`, `D30_Frontleiste_24.stl`. Statt D30 neu zu drucken, kann man an der gedruckten Leiste die
> Stützlippe von X 15 bis X 86 bis 0,3 mm unter die Unterkante des Moduls (s ≈ 4,4, gut 2 mm unter der Oberkante)
> wegschneiden. Die STL von Variante 1 bleiben ohne Endung.
>
> **Bilder:** `skizzen/D14_Pult_Variante24_Ansicht.png`, `skizzen/D14_Pult_Variante24_Schnitte.png`.
>
> **Offen:**
> - Modul nachmessen und die Werte in Param eintragen (Quelle „gemessen“): Glaslänge und -dicke (`Disp24_Glas_*`), Lage
>   der Stiftleiste (`Disp24_Stift_A`, `_N`, `_L`), aktive Fläche zum Glas (`Disp24_AA_Versatz`).
> - Hinter der Stiftleiste sind nur 15,6 mm bis D29 frei. Ein gerader Dupont-Stecker passt nicht (4,6 mm Platz):
>   gewinkelte Stiftleiste oder Litzen anlöten.
> - Firmware für 320 × 240 (Vorschau-Tour im Scratchpad ohne Fehler, `docs/Vorschlag_Touchdisplay.md`) ist noch nicht
>   umgestellt.
> - Bar-Display für die nächste Platine: `pcb/todo.md`.
>
> **Nachtrag 28.10. abends (Claude Code): Display 0,7 mm von den Tasten weg (`D14_Pult` Stand 5).** Am Druck von
> Stand 4 war links im Fenster ein schwarzer Rand zu sehen, das Display saß etwa 0,7 mm zu nah an den Tasten. Beim
> echten Modul liegt die Mitte der Pixel 0,7 mm weiter zum Flexkabel als die Mitte des Deckglases im STEP. Neuer
> Messwert `Disp_AA_Versatz` 0,7 (gemessen, in `Messwerte` und `D14_Pult`): Glastasche, Freistich, Zapfen, Dome und
> Displayhalter liegen 0,7 mm weiter links (Platine X 19,3–67,0, Dome X 16,8 / 69,5), das Fenster bleibt bei X 42.
> Platine bis Bund der Taste ◀ jetzt 2,2 mm (vorher 1,5); hinter der Stiftleiste 16,0 mm frei (7,9 mm für einen
> Stecker). Alle Prüfungen ok, keine Überschneidung. Neu zu drucken nur `STL/D14_Pult.stl` (Stand 4 in
> `STL/alt/D14_Pult_Stand4_2026-10-28.stl`); Displayhalter, Tastenträger und Kappen bleiben.
>
> **Nachtrag 28.10. (Claude Code): Displaysitz im Pult neu, Displayhalter verschraubt (`D14_Pult` Stand 4).**
> Rückmeldung nach dem Druck: Die Schraublöcher im Pult waren viel zu klein und das Display rastete nirgends ein.
> Ursachen:
> - Die Kernlöcher der drei Dome für den Displayhalter waren nur **0,4 mm tief** (Tiefe ab der Rückseite statt ab der
>   Vorderseite des Pults gerechnet). Die 4 Löcher für den Tastenträger sind in Ordnung (Ø1,8 × 4,5 wie überall).
> - Das Display war nach Datenblatt angenommen (Glas 1 mm vom rechten Platinenrand, Platine 1,6 dick). Laut STEP
>   (`makros/kaufteile/ST7789V2.stp`) sitzt der Displaykörper fast mittig (5,1 / 4,7 mm Rand), die Platine ist 1,0 dick,
>   die Stiftenden stehen vorn 2 mm über. Der rechte Dom stand im Weg der Platine, die Stiftenden stießen ans Pult, es
>   gab keine Zapfen in den Befestigungslöchern.
>
> Neu: Das Makro vermisst das STEP selbst (Werte `Disp_*` „STEP gemessen“). Glastasche für den ganzen Displaykörper
> (38,3 × 30,4, 2 mm tief; das Glas hat 0,3 mm Luft zur Haut, die Platine liegt mit den Lötaugen an der Pultrückseite),
> Freistich 3,3 × 21,1 × 2,1 für die Stiftenden (0,9 mm Haut bleibt), **4 Zapfen Ø1,8** durch die Löcher Ø2,1 zum
> Zentrieren (wie in der alten Frontblende; enden 0,2 mm vor der Platinenrückseite, Spitze gefast). Fenster unverändert
> an derselben Stelle (Mitte der aktiven Fläche = Mitte des Deckglases). Gehalten wird das Display (Wunsch des Nutzers,
> zuerst war Verstemmen geplant) vom **Displayhalter D14_Displayhalter**: U-Rahmen 3 mm, nach links offen (Stiftleiste
> und Stecker), liegt nur auf freien Randstreifen der Displayplatine (oben und unten je 4 mm, rechts ein Quersteg 4,5 mm
> hinter dem Flexkabel; zu Bauteilen und Flexkabel laut STEP ≥ 0,36 mm), **4 × M2 × 6 mit flachem Kopf** in Dome R2
> neben den Platinenecken (rechts über und unter der Taste ◀, dort ist neben der Platine nur 1,5 mm Platz). Kernloch
> Ø1,8 bis 0,8 mm vor die Sichtfläche, 2,9 mm Gewinde, 0,4 mm Luft am Grund; zwischen Ohr und Dom 0,1 mm Luft, die
> Schraube zieht den Rahmen an die Platine. Alle Prüfungen ok, keine Überschneidung (auch mit dem echten Display aus
> dem STEP). Hinter der Stiftleiste sind 16,5 mm frei bis zur DC-Leitung (8,4 mm für einen Stecker). Bild
> `skizzen/D14_Pult_Displayhalter.png`. Neu zu drucken: `STL/D14_Pult.stl` und `STL/D14_Displayhalter.stl` (alte
> Stände in `STL/alt/`: `D14_Pult_gedruckt_bis_2026-10-28.stl`, `D14_Displayhalter_bis_2026-10-28.stl`, Zwischenstand
> ohne Halter `D14_Pult_verstemmt_2026-10-28.stl`). Tastenträger und Kappen bleiben.
>
> **Nachtrag 27.10.: Inbetriebnahme der ersten Platine v2 begonnen.** Netzteilbetrieb (15 V an J3, Ein/Aus über J_PWR1)
> und Akkubetrieb laufen. Befunde:
> - **Akku: XT30 zuerst, dann sofort den Balancer.** „Balancer zuerst“ (alter Plan 7) ließ das BMS in Unterspannung
>   hängen: Es versorgt sich über die Balancer-Leitungen und startet beim Stecken des XT30 nicht neu. Zurücksetzen:
>   beide Stecker ≥ 30 s ziehen. Lagern: beide Stecker ziehen. Details `pcb/Plan_Carrier_v2.md` 3.2.
> - Das BMS kommt nach Unterspannung oder Überstrom nicht von selbst zurück (die Platine gilt immer als Last), nur durch
>   Abstecken oder (Unterspannung) Laden.
> - Mit gestecktem Netzteil schaltet der Ein/Aus-Taster in Firmware 0.4.0 nicht aus, sondern startet in die
>   Ladeanzeige neu (so gewollt, `firmware/docs/DESIGN.md` 3.9).
>
> **Nachtrag 26.10.: Pico auf 2,5-mm-Stiftleisten (Micro-USB-Öffnung in `D11_Unterteil_B` tiefer) und Verstärkung der Schraubsäulen an `D18_Akkuwanne`.**
> - **Pico 2,5 mm über der Platine (`Messwerte.FCMacro`, `Platine_v2_Platzhalter.FCMacro`, `D11_D12_Gestaltung.FCMacro`, `D11_D12_Teilung.FCMacro`):** Der Raspberry Pi Pico sitzt ohne hohe Buchsenleisten direkt auf normalen 2,5-mm-Stiftleisten (`Pico_Buchse_H = 0 mm`, `Pico_Stift_K = 2,5 mm`, `Pico_Z0 = 13,3 mm` über `PV2_Z0 + PV2_T = 10,8 mm`). Die Micro-USB-Fassung, Außenmulde (`13 × 8 × 1,3 mm`) und USB-Gravur im rechten Unterteil (`D11_Unterteil_B`) rücken per Formel (`GG_USB_Z = Pico_Z0 + Pico_H = 14,3 mm`, Mulde `Z = 11,53..19,53 mm`, 5,53 mm über dem Sockel und 9,47 mm unter der Teilung) exakt auf die neue Höhe. Exportiert als `STL/D11_Unterteil_B.stl`.
> - **Schraubsäulen-Übergänge an `D18_Akkuwanne` verstärkt (`makros/D18_Akkuwanne.FCMacro`):** Beide Schraubsäulen (`d18w_bein_1/2`, Ø 7,0 mm bei `X = 62,9` und `108,89 mm`, `Y = 23,0 mm`) erhalten am Übergang unter dem Wannenboden (`ZB = 24,9 mm`) je einen **6,0 mm hohen Kegelkragen (`AK_Bein_Kegel_H = 6 mm`, Ø 7,0 → Ø 15,0 mm ab `Z = 18,9 mm`)** sowie **4,5 mm dicke, 45°-abgeschrägte Kreuzrippen (`d18w_stuetze_1/2`)** in Querrichtung (`Y = 10,9..35,1 mm`, durchgehend an Vorder- und Rückwand der Wanne angebunden) und Längsrichtung (`X = 56,8..70,4 mm` an die linke Wannenwand bei Säule 1 bzw. `X = 104,59..118,39 mm` bei Säule 2, mit ≥ 1,85 mm Luft zu allen Bauteilen auf `platine_v2.step`). Da der Pico jetzt 8,0 mm unter dem Wannenboden liegt, läuft der Wannenboden mit voller Stärke (`1,6 mm`) ohne Ausdünnung über dem Pico durch. Exportiert als `STL/D18_Akkuwanne.stl` (vorherige Stände in `STL/alt/`).
>
> **Nachtrag 25.10. spät: Zweistufiger Tropfschutz unter dem Deckelfenster von `D07_Flanschgabel` (`D18_Akkuwanne` Stand 5 + `D31_Tropfkragen` PETG/TPU 95A).** Das Deckelfenster (`DK_FF_*`, X 156,15–166,5, Y 2,5–54,5) und die unten offene Schaltertasche von D07 liegen direkt über dem Raspberry Pi Pico und dem rechten Teil der Trägerplatine v2. Neu:
> - **`D18_Akkuwanne` als Tropfschild erweitert (`makros/D18_Akkuwanne.FCMacro`):** (1) Das bisher durchgehende Fenster `d18w_usb` über der Micro-USB-Buchse des Pico ist jetzt als Sacktasche von unten ausgeführt und lässt oben eine **0,85 mm geschlossene Decke** (`AK_USB_Boden`, 0,85 mm Luft über der USB-Buchse) stehen, sodass kein Tropfen aus dem Akkufach auf den Pico gelangt. (2) Rechts unter dem D07-Deckelfenster (ab `AK_Schild_X0` = 152,5 bis X 165,8) sind vorn (`Y = 2,1..12,5`) und hinten (`Y = 33,5..47,0`, rechts ab X 156,1 mit stützenfrei druckbarer 45°-Schürze über dem vorderen Fuß von D04) zwei vom Akkufach getrennte Auffangwannen angeformt (`STL/D18_Akkuwanne.stl`, alter Stand in `STL/alt/D18_Akkuwanne_vor_Tropfschutz.stl`).
> - **`D31_Tropfkragen` (PETG + TPU 95A, `makros/D31_Tropfkragen.FCMacro`):** Wird an der freien linken Seite (`X = 143,2 mm`) der beiden vorderen M5-Gewindelöcher der Wägezelle (`Y = 11,0` und `26,0 mm`, `Z = 52,35 mm`) mit **2 × M5 × 8** befestigt (4,0 mm Platte `KR_Platte_T`, 4,0 mm Einschraubtiefe, 0,8 mm Luft zu den M5×12-Schrauben von D07). Liegt ausschließlich am starren vorderen Einspannblock (`Y = 6..30 mm`) an und hält rings um den Biegebalken der Wägezelle (`Y > 30 mm`: 1,5 mm Luft links, 1,1 mm oben, 1,25 mm rechts) sowie zum Deckel `D12_Deckel_B` (≥ 0,7 mm Luft) berührungsfreien Abstand, sodass keinerlei Zusatzreibung an der Wägezelle entsteht. **Druck mit einfachem Schicht-Materialwechsel bei 14,7 mm Druckhöhe (`Z = 61,2 mm`):** Unten (`Z = 46,5..61,2 mm`) steifes PETG für Anschraubplatte, Längssteg (`Z <= 58,3 mm`, ohne TPU) und Stützbrücken; oben (`Z = 61,2..66,6 mm`) flexibles TPU 95A nur für den vorderen und hinteren Dichtkragen mit Tropfrinnen unter dem Deckelfenster, die Wasser in die beiden Auffangwannen von D18 leiten. Exportiert als `STL/D31_Tropfkragen.stl` (sowie getrennt `STL/D31_Tropfkragen_PETG.stl` und `STL/D31_Tropfkragen_TPU.stl`). Schnittbild `skizzen/D18_D31_Tropfschutz.png`.
>
> **Nachtrag 25.10.: Kopfsenkung für die M2×8-Schrauben in `D07_Flanschgabel` (`D07_Flanschgabel_4`).** Die beiden M2×8-Schrauben (Sechskant-/Innensechskantkopf) rechts an D07 saßen ohne Senkung außen auf der Gabel (`FG_Kopf_Ueberstand` = `FG_Kopf_T` = 1,8) und drückten gegen die rechte Stirnwand des Deckels (`D12_Deckel_B`). Neu:
> - **Kopfsenkung 1,0 mm tief, Ø 4,8 mm** (`FG_Kopf_Senk_D` = 4,6 + `Loch_liegend` 0,2; `FG_Kopf_Ueberstand` = `FG_Kopf_T - 1` = 0,8 mm) in der rechten Fläche von D07 (`d07_schalterkopf_1/2`): Sowohl M2-Zylinder-/Flachköpfe mit Innensechskant (Ø 3,5–3,8) als auch M2-Sechskantköpfe (SW 4, Eckenmaß 4,62 mm) tauchen 1,0 mm tief in D07 ein.
> - **Abstände:** Der Kopf steht nur noch 0,8 mm über D07 hinaus (endet bei X 166,3, also 0,2 mm vor der Innenwand der Stirnwand X 166,5 und 1,2 mm vor dem Grund der vorhandenen Deckelnut `DK_FS_Nut_T` = 1,0 mm bei X 167,5). Das M2-Gewinde nutzt die volle linke Wandstärke (1,05 mm, zusammen mit dem 0,1-mm-Steg rechts 1,15 mm), die Schraubenspitze endet bei X 156,5 (0,6 mm Luft vor der Wägezelle X 155,9).
> - Nur `D07_Flanschgabel` geändert (STL `STL/D07_Flanschgabel.stl` neu exportiert, alter Stand in `STL/alt/D07_Flanschgabel_vor_Kopfsenkung.stl`); Gehäuse `D12_Deckel_B` bleibt unverändert. Schnittbild `skizzen/D07_Schalterschrauben.png`.
>
> **Nachtrag 21.10. (Claude Code): Stangenklemme des Mitnehmers fester (`D05_Korrektur_4`).** Dreht man den Kopf mit
> etwas Kraft von Hand, verdrehte sich das Rohr in der Klemme (nur Reibung Edelstahl/Kunststoff, 2 × M3, Spalt nach dem
> Anziehen fast zu). Das Rohr bleibt unbearbeitet, der Querstift war nie eingebaut. Neu:
> - **Spalt 1,0 mm** (`ZM_Spalt`, vorher 0,5): Der Deckel sitzt 0,5 höher, die Oberkante des Mitnehmers bleibt.
>   `ZM_Deckel_Spalt` legt nur noch die Lage der Fuge fest.
> - **Prismensitz:** Sechskant mit Schlüsselweite 12, das Rohr liegt je Hälfte an zwei Schrägen 60° gegen die
>   Klemmrichtung (Keilwirkung 2-fach statt 1,27-fach); außen auf R 6,5 begrenzt (`ZM_Prisma_R`), am Scheitel 0,2 Luft.
> - **TPU-Polster** (`ZM_Polster` = 1): vier Streifen TPU 95A 9,5 × 3 × 1 (`D05_Polster_vo/ho/vu/hu`) in Taschen der
>   Schrägen, 0,3 Überstand, Tasche 0,1 schmaler (hält den Streifen). Mehr Reibung und Federweg gegen das Kriechen.
>   `ZM_Polster` = 0 gibt den reinen Prismensitz (Makro danach erneut ausführen).
> - **Drei Klemmschrauben M3 × 10** (vorher 2 × M3 × 12): vorn eine in der Mitte (X 66,2), hinten zwei (X 60,1 / 67,5);
>   dafür reicht der Deckel hinter dem Kabelraum bis X 55,8. Die 12er stieße mit dem höheren Deckel am Lochgrund an.
> - Querstift entfällt (Kernloch und Senkung). Haltemoment grob 2,3-fach ohne, etwa 6-fach mit Polstern.
> - Druck: D05_Mitnehmer und D05_Klemmdeckel neu, in **PETG** (Wärme vom Motor, PLA kriecht ab ≈ 40 °C), Polster TPU
>   flach. Montage: Einsätze zuerst, dann Polster eindrücken; mit Polstern liegt der Deckel beim Aufsetzen ≈ 2,2 mm
>   hoch, gleichmäßig anziehen, Spalt nicht unter 1 mm; Köpfe markieren, nach einem Tag nachziehen.
> - Alle Prüfungen ok (Wände Einsatz–Sitz/Tasche ≥ 1,0 mm, Schraube 4,95 mm im Einsatz); in allen vier Stellungen
>   keine neuen Überschneidungen (wie bisher Schaltfahne am Endschalter an den harten Anschlägen). Bild
>   `skizzen/D05_Korrektur_4_Klemme.png`. Nur D05 geändert, kein anderes Teil.
>
> **Nachtrag 21.10. nachts: Beschriftung der DC-Blende D26 (Stand 4, `D11_D12_Gestaltung`).** Beim Druck war die
> Schrift kaum lesbar (2,5 mm Arial Bold, die 5 sah mit der 0,4-Düse wie eine 3 aus). Jetzt über die ganze Blende
> verteilt wie am Netzanschluss eines Geräts: unter der Buchse das Polaritätszeichen (Mitte +), darunter „15 V ⎓“ und
> „2.4 A“ in zwei Zeilen in Arial Black (Ziffern etwa 4,6 mm), unten Netzteil und Akku mit Blitz etwas größer; alle
> Striche mindestens 0,8 mm. Bild `skizzen/DC_Blende_Stand4.png`, STL `D26_DC_Blende` neu (nur dieses Teil geändert).
>
> **Nachtrag 21.10. nachts: Polster an den hinteren Deckelschrauben.** Zwischen Rückwand und D02-Turm bzw. D04 waren
> 0,5 mm Luft; die Schraube hätte die Rückwand nach innen gezogen (Delle, Senkkopf nicht bündig). Jetzt innen an der
> Rückwand je ein Polster R4, es bleiben 0,2 mm wie an der seitlichen D04-Schraube (vorn 0,15). Nur `D12_Deckel_A/B`
> geändert, STL neu; der Deckel hebt weiter frei ab.
>
> **Stand 21.10. nachts (Claude Code): rechtes Magnetpaar entfernt, finaler Check vor dem Druck.**
> - **Magnetpaar rechts entfällt** (Wunsch des Nutzers): Sein Polster lag unter der Flanschgabel D07 und stieß beim
>   senkrechten Abheben des Deckels nach 8 mm von unten an sie. Prüfung im Makro: Der Deckel hebt bis 50 mm frei über D07 ab.
>   Jetzt 10 Magnete 6 × 3 im Gehäuse (Deckel 1 Paar links, Teilung 4 Paare).
> - **Montagereihenfolge korrigiert:** Die Doku sagte „Mechanik auf den Sockel, dann Unterteil darüber“. Das geht
>   nicht: Die rechte Stirnwand trägt den Bund der Bronzebuchse von unten (Teilung 2 mm unter der Achse), dazu stießen
>   der Blendenblock unter dem großen Riemenrad, die hinteren Dome unter der Spindelmutter und die Lippe unter D07.
>   Richtig: Platine, D30, **Unterteil**, dann die Mechanik von oben (Antrieb als vormontierte Einheit). Damit das
>   geht, drei kleine Änderungen am Unterteil: Lippe hinten erst ab X 67 und Federzunge bei X 60 entfernt (der Fuß von
>   D02 reicht bis an die Wand und streifte beides beim Einsetzen), Nut für die Köpfe des linken Endschalters über die
>   ganze Höhe offen (vorher nur nach unten), linker Magnetturm 2 mm weiter vorn (Y 7,5, der Fuß von D03 streifte ihn).
> - **Finaler Check am kompletten Neuaufbau:** alle Prüfungen der Makros ok; keine Überschneidung zwischen
>   Druckteilen in vier Stellungen (gemeldet nur Kaufteile ineinander, die zwei Leitungsclip-Varianten, Display im Pult,
>   Schaltfahne am Endschalter in den Endstellungen, D28-Hülsen auf den Servowellen – alles gewollt); alle Montagewege
>   frei (D30, Hälften zusammenstecken, Unterteil, 33 Mechanikteile und Antriebseinheit von oben, Blende, Pult, Deckel;
>   beim Deckel nur das gewollte Einrasten der Federzungen); alle 47 Druckteile gültig, einteilig, STL geschlossen
>   (Abweichung < 0,5 %), keines größer als 169 mm. `STL/` stimmt mit dem Modell überein (D11/D12 neu exportiert).
>   Bekannt und nicht von dieser Runde: Federschlitz der Haube D10H (Federmaße messen). `D10_Buegel`/`D10_Lagerbock` in
>   `STL/` sind der alte Niederhalter, nicht drucken, wenn die Haube D10H verwendet wird.
>
> **Stand 21.10. abends (Claude Code): Gehäuse finalisiert (`D11_D12_Flachpult` Stand 3, `D11_D12_Teilung`).** Bilder
> `skizzen/Gehaeuse_final_2026-10-21.png` (Präsentationsansichten). D01 und D27 unverändert.
> - **Magnete 6 × 3** statt 6 × 2 überall im Gehäuse (`GH_Mag_T` 3, Taschen 3,1 tief): Türme/Polster Unterteil→Deckel
>   und die Dome an der Teilung (Boden hinter der Tasche 1,9). Die Magnetkupplung D28 bleibt 6 × 2.
> - **Ringreste an der Teilung entfernt:** Ring und Lippe von B waren an den Magnetdomen nur über die Domlänge
>   ausgespart; vor jedem Dom blieb ein 0,7 mm dünnes Stück (das „Gitter“), das beim Zusammenstecken störte.
> - **Dritte Schraube an Deckel B:** hinten durch die Rückwand bei X 141 / Z 51,5, gespiegelt zur Schraube an D02, in
>   einen neuen Einsatz im 6 mm tiefen Steg hinten an D04 (Wand ringsum voll, D04 neu drucken). Jetzt 5 × M3 × 8.
> - **Pultanschlag neu (Band statt Rippe):** Der Deckel ist hinter der oberen Pultlippe zu einem Band verdickt, das der
>   vorderen Rundung folgt: Rückseite als Bézierkurve, unten in der Neigung der Front, oben tangential in die Decke
>   (`GH_DR_Q`); vorn eine senkrechte Anlage hinter der Lippe und eine Abdeckung über ihr (je 0,1 Luft), so sitzt die
>   Lippe in einer Nut. Der Ring der Teilung folgt der Kontur des Bandes. Der Deckel hebt weiter frei vom Pult ab.
> - **Halterungen überarbeitet:** Säulen vorn mit einer Verdickung (Querschnitt mit 45°-Flanken) statt des quer
>   abstehenden Zylinders; rechter Magnetturm und Polster wie links an der Wand statt zweier Quader; alle Polster und
>   Türme mit 1-mm-Fasen (`GH_Kante_Fase`); Stütze auf D04 mit gefasten Unterkanten.
> - Geändert: `D11_Unterteil_A/B`, `D12_Deckel_A/B`, `D04_Zell_Lagerbock` (STL neu; gedruckter D04 in
>   `STL/alt/D04_Zell_Lagerbock_gedruckt_2026-10-20.stl`). D30 und D02 wie am Mittag.
> - **Kompletter Neuaufbau** (`Aufbau_Alles`, 39 Schritte, 588 s) ohne Ausnahme, Ergebnis Teil für Teil gleich der
>   geprüften Kopie; neu als `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` (der vorige Testlauf liegt in
>   `legacy/freecad/Spritzenpumpe_Neuaufbau_Testlauf_bis_2026-10-20.FCStd`). Dabei gefunden und behoben: `GH_Lippe_T` und
>   `GH_Lippe_Luft` legte erst `D14_Pult` an, der Pultanschlag braucht sie schon in `D11_D12_Flachpult`.
>
> **Stand 21.10. (Claude Code): Pult abgestützt, Deckel verschraubt (nach dem ersten Druck des Gehäuses).** Bild
> `skizzen/Pult_Stuetzen_Deckelschrauben.png`. D01 und D27 unverändert (Vorgabe des Nutzers).
> - **Pult nach hinten gestützt:** Es ließ sich in der Mitte eindrücken. Unten steigt an `D30_Frontleiste` hinter der
>   Unterkante des Pults eine Lippe auf (1,3 dick, bis Weg 7 unter dem Tastenträger, X 26–134 und 146–156,5, an den
>   Haken ausgespart, 0,4 vor der Platinenkante). Oben hängt im Deckel eine Rippe 2 mm hinter der oberen Pultlippe
>   (X 9,5–159,5). Ihre Vorderfläche steht senkrecht und berührt die Lippe an der Oberkante; parallel zur 12°-Front
>   würde sie beim senkrechten Abheben in die Lippe laufen. Luft je 0,1 (`GH_Stuetz_Luft`, `GH_VL_Stuetz_*`, `GH_DR_*`).
> - **Deckelschrauben:** 4 × M3 × 8 Senkkopf (ISO 10642) in Gewindeeinsätze M3, je Deckelhälfte zwei (`GH_DS_*`):
>   vorn links/rechts durch die Stirnwände in Dome an den Pultsäulen (Achse Z 38, 8,1 hinter der Front), hinten links
>   durch die Rückwand in einen neuen Turm auf D02 (`D02_Korrektur_2`, X 28 / Z 51,5), hinten rechts durch die
>   Stirnwand in den alten Einsatz von D04 (Y 92 / Z 57,7, innen ein Polster R4 bis 0,2 vor D04). Gewinde im Einsatz
>   4,5–5,4 mm. Optik: keine Schraube oben oder an der Front; die Köpfe sitzen bündig in den Stirnseiten und hinten.
> - **Federzungen links und rechts vorn entfallen:** Zwischen Zunge, Säule und dem Kernloch der Pultschraube war kein
>   Platz für einen Einsatz Ø4 mit Wand; die Schrauben übernehmen ihre Aufgabe. Die 4 Zungen hinten bleiben.
> - Geändert: `D11_Unterteil_A/B`, `D12_Deckel_A/B`, `D30_Frontleiste`, `D02_Festlagerbock`; STL neu (der gedruckte
>   Stand liegt in `STL/alt/*_gedruckt_2026-10-20.stl`). Auf einer Kopie von `Spritzenpumpe_Neuaufbau_v2.FCStd` mit
>   D02_Korrektur_2, Flachpult, Gestaltung, Bodenschale, Teilung, Pult und Param_Aufraeumen geprüft: alles ok, keine
>   Überschneidungen; der Deckel hebt frei vom Pult ab. Schon vorher vorhanden: Beim senkrechten Abheben mit
>   montierter Flanschgabel D07 stößt der rechte Magnetpolster nach 8 mm von unten an D07.
>
> **Stand 20.10. abends (Claude Code): USB-Wand und Aufdruck der DC-Blende (`D11_D12_Gestaltung`).** Die Wand unter der
> Mulde um die Micro-USB-Fassung war nur 0,7 mm stark (Wand 2,5 − Mulde 1,8) und wurde beim Druck auf der Stirnseite
> als Brücke über die Mulde gedruckt. Mulde jetzt 1,3 tief (`GG_USB_Mulde_T`), Restwand 1,2 (Wunsch des Nutzers: lieber
> nach außen verstärken). Die Buchsenmündung liegt damit 1,71 mm hinter dem Muldenboden (vorher 1,21), dicke
> Steckerkörper sitzen 0,5 mm weiter außen. Einlaufrundung bleibt 0,3 (`GG_USB_R`), Rand um die Fassung 2 mm. Auf der
> Blende D26 „15 V ⎓ 2.4 A“ mit Punkt statt Komma. STL `D11_Unterteil_B`, `D26_DC_Blende` neu (die Blende mit Komma liegt
> in `STL/alt/D26_DC_Blende_2026-10-20_mit_Komma.stl`).
>
> **Stand 20.10. nachmittags (Claude Code): Frontleiste D30, Einsatzlöcher v1/v3 frei, Tasche für die Motorwelle
> (`D11_D12_Flachpult`).** Bild `skizzen/Frontleiste_D30.png`.
> - **Frontleiste `D30_Frontleiste` (neues Druckteil, Farbe wie das Unterteil):** Der Streifen der Front unter dem Pult
>   war nur 2,5 × 3,5 mm stark, hing je Hälfte 78 mm frei an der Ecke und stand beim Druck der Hälften (Stirnseite
>   unten) als dünner Turm. Er ist jetzt ein eigenes Teil über die ganze Länge (X 9,15–159,85, Fugen 0,15 dort, wo die
>   Rundungen der Pultöffnung beginnen), liegend gedruckt (161 × 12,3 × 3,6). Außen bündig wie die Wand, dahinter
>   ein Block bis Y −16,2 (vor der Platinenkante) und ein Flansch 1,2 mm auf dem Sockel bis Y −15,4 (0,6 unter die
>   Platinenkante, 2 mm unter der Platine): unten 4,9 mm tief statt 2,5. An den Haken des Pults (X 20, 140) bleibt
>   nur die Wand. **Befestigung ohne Kleber, Sockel und Deckel unverändert:** An beiden Enden liegt eine Lasche unter
>   dem Dom v1 bzw. v3, die Sockelschraube M3 × 12 geht durch die Lasche in den Einsatz (Gewinde 4,8 mm im Einsatz).
>   Die Laschen sitzen in Taschen des Unterteils (0,15 Luft), richten die Leiste bündig aus und verbinden die Hälften
>   A und B vorn. Dome v1/v3 dafür 1,2 mm höher. Werte `GH_VL_*`. Mit der bestückten Platine (STEP) geprüft:
>   keine Bauteile oder Lötstellen in der Nähe.
> - **Einsatzlöcher v1/v3:** Die Pultsäulen wurden nach den Löchern angefügt und füllten sie halb wieder auf. Jetzt
>   schneidet das Makro die Löcher danach; Prüfung „Loch für den Einsatz frei“ für alle 8 Dome.
> - **Motorwelle:** `Motor_Welle_L` 22 statt 21 (Messwerte, Angabe des Nutzers). Die Welle reicht bis X 2,0, also
>   0,5 mm in die linke Wand. Tasche Ø7 innen in der Wand, Restwand 1,2 (`GH_Welle_Luft`, `GH_Welle_Rest`), 0,8 mm Luft
>   vor dem Wellenende. Sie geht über die Teilung Z 30: im Deckel A als Tasche, im Unterteil A als Nut nach unten
>   offen (das Unterteil wird von oben über die Mechanik gesetzt).
> - Geändert: `D11_Unterteil_A/B`, `D12_Deckel_A`, neu `D30_Frontleiste`; STL neu (vorige in `STL/alt/*_bis_2026-10-19`).
>   Auf einer Kopie des Testlaufs mit Flachpult, Gestaltung, Bodenschale, Teilung, Pult, Haube und Param_Aufraeumen
>   geprüft: alles ok, keine Überschneidungen.
>
> **Stand 20.10. (Claude Code): Beinchenschlitze im Tastenträger (`D14_Pult`).** Die Taster ließen sich nur schwer
> einsetzen: Die Tasche war so groß wie das Gehäuse (12,3), die Löcher nur 1,2 × 1,2 auf 12,5 × 5, die Beinchen treten
> aber am Fuß seitlich aus dem Gehäuse (Knick) und stießen an die Taschenwand. Neu: je Beinchen ein Schlitz 1,85 (quer,
> 0,6 unter das Gehäuse bis 1,0 über die Beinchenmitte, `GH_TT_Bein_Innen/_Aussen`) × 1,8 (längs, `GH_TT_Bein_B`) durch
> die ganze Trägerdicke, auch durch die Taschenwand; Luft ums Beinchen 0,5–0,65 je Seite. Die Tasche bleibt 12,3 und
> zentriert den Taster, an der Kante vorn (liegt beim Druck auf dem Bett) eine Fase 0,4 gegen den Elefantenfuß
> (`GH_TT_Einfuehr`). Der Träger ist rechts 0,45 länger (Wand 1,2 hinter dem Schlitz von Ein/Aus); links bei ◀ sind die
> Schlitze zur Kante offen (Displayhalter daneben). `K_Tasten` hat wieder Beinchen (`TA_Bein_Breite/_Dicke` 0,7 × 0,5,
> Annahme – bitte messen). Bild `skizzen/Tastentraeger_Beinchenschlitze.png`. Auf einer Kopie des Testlaufs geprüft,
> alles ok, keine Überschneidungen. Ändert nur das Druckteil `D14_Tastentraeger`; `STL/D14_Tastentraeger.stl` neu
> (Drucklage, geschlossen), der vorige Stand liegt in `STL/alt/D14_Tastentraeger_bis_2026-10-19.stl`.
>
> **Stand 19.10. (Claude Code): Stütze von D02 verschraubt (`D02_Korrektur_1` Stand 3).** Das Bein zwischen Motor und
> Schiene stand nur lose auf dem Sockel und wanderte unter dem Riemenzug zum Motor.
> - **Verschraubung:** Das Bein ist 1 mm länger zum Motor hin (5,3 × 7,46 mm). Von unten geht M3 × 12 Senkkopf
>   (ISO 10642) durch ein Senkkopfloch im Sockel D01 direkt in ein Kernloch Ø2,5 im Bein (X 25,15 / Y 61,57). Die
>   Schraube greift 6 mm, die Wand um das Gewinde ist 1,15 mm in X und 2,2 mm in Y: nicht überdrehen.
> - **Motorweg:** Motor und Motorhalter haben zum Auflegen des Riemens 1,2 mm Luft, wenn sie 2 mm nach hinten stehen
>   (`FL_Motor_Weg_Hinten`). Ganz hinten im Langloch (3 mm) bleiben 0,2 mm.
> - **Form neu geordnet:** Das Bein reicht vom Sockel bis ins Dach (vorher endete es 2 mm darunter), der Keil sitzt auf
>   dem Dach und steigt 45° zum Lagergehäuse. Vorher lag seine Unterseite unter dem Dach, die Wagenbahn schnitt daraus
>   ein 0,5-mm-Blatt neben dem Bein, eine Lasche über der Schiene und einen Splitter. Neue Prüfung: keine Teilflächen
>   unter 1 mm² an der Stütze.
> - **Drucklage:** Alles ist bündig mit der linken Fläche, D02 wird weiter auf der linken Fläche gedruckt (Lagersitze
>   senkrecht).
> - **Verworfen:** Ein Zwischenstand vom selben Tag mit Gewindeeinsatz, nach links verbreitertem Bein und Druck auf der
>   Unterseite. Das Makro räumt seine Objekte ab, `Param_Aufraeumen` seine Aliase.
>
> Auf einer Kopie des Testlaufs geprüft (mit `D01_Korrektur_3`, `D27_Bodenschale`, `Param_Aufraeumen`): alles ok,
> keine Überschneidungen. Bild: `skizzen/D02_Stuetze_Stand3.png`. Testlauf ersetzt. Neu zu drucken: D02 und der Sockel D01.

> **Stand 19.10. (Claude Code): Löcher und Endschalter geprüft, nichts zu ändern.** STEP der aktuellen Leiterplatte
> (`pump_carrier_pcb.kicad_pcb`, Layout ALT) neu exportiert (Geometrie gleich dem Export von 00:39) und mit
> `Platine_v2_STEP_Import` auf einer Kopie des Testlaufs eingesetzt: Die vier Löcher H1–H4 liegen genau auf den vier
> Domen (Abweichung unter 0,001 mm), der Sockel D01 bleibt. In KiCad ist die Platine hinten kleiner als der Platzhalter
> `K_Platine_v2` (Stufe X 54,5–97 bis Y 44,9/49,7, Rest bis 57,35 mit 45°-Fasen statt Rechteck bis 57,5); vorn und an den
> Seiten gleich, deshalb stimmen die Löcher. Bekannte Befunde des Imports: Pins der Pico-Leisten und des Summers unter der
> Platine kürzen, USB-Buchse des Pico berührt die Fassung in D11_B (0,02 mm³). Endschalter: links (D02 + D20_Klemmplatte)
> und rechts (D04) sind derselbe Schalter wie in D07 (Gehäuse und Lochbild gemessen), alle Prüfungen von D20 ok, keine
> Reste des Rollenschalters; offen bleiben die Hebelmaße (Punkt 26). Nebenbefund D07: Die Nut für die M2-Köpfe am
> Flanschschalter lässt 0,2 mm Luft (`DK_FS_Nut_T`), die Prüfung in D07 verlangt 0,3 (meldet sich nur, wenn D07 nach dem
> Deckel läuft). Wasserwege am Fenster über D07: `skizzen/Fenster_D07_Tropfwege.png`.

> **Stand 17.10. (Claude Code): Dome folgen den Löchern der Platine automatisch.** `Platine_v2_STEP_Import` liest die
> M2-Löcher aus dem STEP der bestückten Platine, schreibt sie nach `pcb/models/platine_v2_loecher.json` und setzt die
> Dome neu, wenn sie abweichen; `D01_Korrektur_3` baut so viele Dome, wie die Datei Löcher nennt (`GP_Loecher_N`,
> vorher fest fünf). STEP vom 17.10. 01:47 exportiert, auf Kopien von `Spritzenpumpe_Neuaufbau_v2` (alte vier Dome:
> versetzt und fünfter ergänzt) und dem Testlauf geprüft, Tabelle „Alles ok“. Testlauf ersetzt (Teilläufe).

> **Stand 16.10. (Claude Code): Dome der Platine v2 an die Löcher aus KiCad angepasst.** Der Nutzer hat beim
> Platzieren fünf Befestigungslöcher H1–H5 dorthin gesetzt, wo auf der Platine Platz blieb (vorher vier Dome, H1 und
> H4 als Annahme). `D01_Korrektur_3` übernimmt die Lagen einmalig (`GP_H1_X` … `GP_H5_Y`) und legt den fünften Dom an;
> `Platine_v2_Platzhalter` und `Platine_v2_DXF` kennen H5. Lage und Montagereihenfolge in Abschnitt 8 (Sockel D01).
> Geprüft auf dem Testlauf: Dome frei von anderen Löchern und Teilen, 3D-Prüfung der bestückten Platine
> (`pcb/models/platine_v2.step`, Stand 16.10. 21:25) ohne neue Befunde. Bekannt bleibt: Pins der Pico-Leisten und des
> Summers unter der Platine auf ≤ 2,5 mm kürzen (Grundplatte 3,2 mm darunter). `Spritzenpumpe_Neuaufbau_Testlauf.FCStd`
> ersetzt (nur die betroffenen Makros ausgeführt), DXF neu geschrieben.

> **Stand 15.10. (Claude Code): Kupplung auf M2,5 umgestellt.** Die Welle des MG90S hat ein Gewinde M2,5 (gemessen 2,45,
> mitgelieferte Hornschraube 5,1 lang mit Kopf, zu kurz). `D28_Magnetkupplung`: Durchgang Ø2,7, Senkung für Köpfe bis
> Ø5 × 2,5, Sechskantstift SW 4,5 statt 4. Kaufen: 2 × M2,5 × 10 (ISO 4762 Zylinderkopf oder ISO 7380 Linsenkopf),
> 2,6 mm Eingriff in die Welle. Nur die betroffenen Makros auf dem letzten Testlauf ausgeführt, alles ok.

> **Stand 15.10. (Claude Code): Fase am Fenster über D07 entfernt.** Sie lief an der Stirnwand nicht ringsum (zu
> wenig Rand); `DK_FF_Fase` gelöscht, der Pfeil sitzt wieder 1,5 mm hinter dem Fenster. Der Einlauftrichter an der
> Gabel D07 bleibt die Einführhilfe für den Flansch.

> **Stand 15.10. (Claude Code): Tasten mittig im Pult, Akkuwanne mit zwei Füßen und Kabelöffnung vorn.**
> - **Tasten:** vertikal mittig im Pult, oben und unten je 7,75 mm Rand (vorher 3,75 / 7,75). Die untere Reihe bleibt
>   bei s 15,5: Schon 2 mm tiefer säße das Gehäuse des unteren Tasters nur noch etwa 1,8 mm über der Platine, die
>   2,5-mm-Zone unter dem Tastenträger fiele weg. Deshalb ist der Reihenabstand jetzt 10 statt 12
>   (`GH_Taste_dS`, Reihen s 15,5 / 25,5 / 35,5); übereinander in einer Spalte liegen die Bunde 8,4 mm auseinander.
> - **Akkuwanne:** Der dritte Fuß hinter dem Pico entfällt samt Steg und Loch in der Platine (`AK_Bein3_*` gelöscht).
>   Die Kabelöffnung sitzt jetzt an der vorderen Ecke zum Motor: Die linke Wand ist von der Ecke an 12 mm offen, die
>   vordere 8 mm (`AK_Kabel_B`, `AK_Kabel_Vorn`). Die Leitungen kommen am Motorende seitlich Richtung Pult aus dem Akku.
> - Umriss und Höhenzonen für KiCad neu exportiert (`Platine_v2_DXF`): nur noch zwei Löcher für die Füße der Akkuwanne
>   (X 62,9 und 108,9). Neu in den Zonen: Fallrohr des Kabelkanals D29 und Netzleitung bei X 18–26 / Y 5–12 (dort J3).

> **Stand 15.10. (Claude Code): Anschlussblende im Unterteil eingebettet (Stand 3).** Der Halter am Motorhalter
> (Stand 2) gefiel nicht und entfällt.
> - `D26_DC_Blende` reicht jetzt von Z 12 bis 60 (26 × 48), also 18 mm unter die Teilung ins Unterteil.
> - Sie wird von oben in eine Nut von D11_A geschoben. Ringsum hat sie einen Falz: Die Lippen von Deckel und Unterteil
>   liegen außen vor dem Kragen und halten gegen Zug.
> - Gegen Druck von außen stützen innen ein Rahmen im Deckel (Leisten neben und über der Buchse, ab Z 47 über dem
>   Riemenrad) und ein Block im Unterteil (bis Z 17, unter dem Riemenrad).
> - Der Deckel hebt frei ab, die Blende bleibt im Unterteil stehen.
> - `D29_Kabelkanal` bleibt und reicht jetzt bis ans Ende von D03. In D03 sind nur noch 2 Kernlöcher M2 (für den Kanal).

> **Stand 15.10. (Claude Code): Netzbuchse am Unterteil, Deckel hebt frei ab (Option B, Stand 2, ersetzt).**
> - `D26_DC_Blende` ist jetzt eine Anschlussblende 26 × 30 (Z 30–60) in einem nach unten offenen Ausschnitt der linken
>   Deckelwand. Sie steht auf der Stirnwand des Unterteils und hat an Seiten und oben einen Falz hinter den Lippen
>   des Deckels (Fuge 0,15, bündig).
> - Am selben Teil sitzt ein Halter: eine Rippe über dem Riemenrad und ein Fuß auf der Oberkante des Motorhalters D03
>   (M2 × 8 im Langloch 6, weil D03 beim Riemenspannen wandert). Einbau mit aufgesetztem Deckel ausrichten.
> - Neu `D29_Kabelkanal` auf D03 (2 × M2 × 6): führt die Leitung über Riemen und Motor nach vorn, vor dem Motor ein
>   Fallrohr bis Z 33, von dort frei zu J3. `K_DC_Leitung` zeigt den Weg.
> - D03 bekommt 3 Kernlöcher M2 in der Oberkante (ist D03 schon gedruckt: Ø 1,6, 6 tief, nachbohren).
> - Prüfungen: Der Deckel hebt frei ab, ohne Überschneidung, und der Kanal hat 2,95 mm Luft zur Spritzenmulde.

> **Stand 15.10. (Claude Code): Piktogramm ohne Text, keine Fingermulden, DC-Blende vom Rand weg.**
> - Piktogramm nur noch das Verbotszeichen mit Hand, mittig oben auf dem Kopf (`PIKTO_TEXT = ()` in
>   `D08_Form_Flachpult`, Text bei Bedarf wieder einschaltbar).
> - Fingermulden wieder entfernt (Wunsch des Nutzers), `GG_FM_*` in `Param_Aufraeumen` LOESCHEN.
> - DC-Blende D26 vom Rand weg: Mitte Y 76 / Z 50 (vorher 83 / 55), Buchse Y 76 / Z 54; rundum 8,6–10 mm Rand
>   (Hinterkante, obere Fase, Teilung). Innen 3,8 mm über K_Rad_gross, 8 mm unter der Decke, frei vom Motor.
>   Bestehende Dateien stellt `D11_D12_Gestaltung` einmal um (`GG_Bl_Lage` 2).
> - Deckel links abnehmen trotz Netzbuchse: Optionen in Abschnitt 9, Punkt 34 (entschieden: B, siehe oben).

> **Stand 15.10. spät nachts (Claude Code): Rückmeldung zu Piktogramm, Mulden und Kupplung.**
> - **Piktogramm Stand 2:** statt der Bögen das bekannte Verbotszeichen mit Hand (wie „Nicht berühren“), darunter
>   „NICHT ZIEHEN“ (Arial Black, Versal 3,6, Strich etwa 0,9), Block mittig oben auf dem Kopf.
> - **Fingermulden Stand 2** in der Formsprache des Gehäuses: flacher Boden 4,5 tief, Wände 45° wie eine große Fase,
>   in der Draufsicht runde Ecken (unten R1,5, oben R6), oben 24 breit und 9 vor die Kante, Boden 15 breit, zur
>   Spritzenmulde offen. Links X 62,5, rechts X 141,2.
> - **Magnetkupplung Stand 2:** Die runde Scheibe Ø 20 reichte bis 12 mm an die Spritzenachse, der Kolbenflansch (R 15)
>   wäre beim Heranfahren an sie gestoßen. Jetzt: runde Nabe R 6,5 (für jede Drehlage frei) und ein Flügel mit den
>   zwei Magneten, der von der Spritze weg zeigt (vorn nach vorn oben, hinten nach hinten unten) und beim Öffnen
>   weiter wegdreht; dazwischen eine radiale V-Rippe statt der Kegel. Neue Prüfungen: Weg des Flanschs beim
>   Heranfahren und beim Herausheben (offen), Überschneidungen auch halb offen. Ein neuer Kopf ist dafür nicht nötig,
>   die Servos bleiben, wo sie sind (Abschnitt 8, D09).

> **Stand 15.10. nachts (Claude Code): Bedienung der Spritze und Magnetkupplung der Greifarme.**
> - **Fingermulden** (`D11_D12_Gestaltung`): zwei sanfte Mulden 22 × 18, 5 mm tief, in der vorderen Kante der
>   Spritzenmulde, links (X 64,5, 3 mm vor Lippen und Magnetdom der Teilung) und rechts (X 142,2, 2 mm vor dem Fenster
>   über D07) neben der Haube. Das Profil läuft fast tangential in die Oberseite aus. Innen wächst die Wand mit (Schale
>   mindestens etwa 1,9 mm).
> - **Einführhilfe für den Flansch:** D07 hat wieder einen Einlauftrichter (`FG_Einlauf` 1,4 breit × `FG_Einlauf_H` 2,8
>   hoch, 63° steil, oben 6,1 mm statt 3,3) und Fase 0,5 außen. Das Fenster über D07 hat wieder eine Einlauffase 1,0
>   (`DK_FF_Fase`), vorn, hinten, links und als U durch die Mulde. Beides war mit `Gehaeuse_Gestaltung` am 14.10.
>   verloren gegangen. Die Gabel ist grün und hebt sich vom weißen Deckel ab.
> - **Piktogramm „Greifarme nicht aufreißen“** oben auf dem Antriebskopf direkt hinter den Armen (`D08_Form_Flachpult`,
>   Ø 18,8, 0,6 tief): Verbotskreis mit Balken über Flansch, beiden Armen und Pfeilen nach außen.
> - **Magnetkupplung D28** (`D28_Magnetkupplung`, abschaltbar mit `ZURUECK = True`): Die Arme drehen frei auf einer
>   Hülse auf der Servowelle. Eine Mitnehmerscheibe Ø 20,2 außen vor dem Arm nimmt sie über zwei Magnetpaare 6 × 2 und
>   zwei flache Kegel (30°) mit. Wer am Arm reißt, bringt die Kegel aus den Mulden; die Kupplung rutscht ab etwa
>   0,07 Nm durch (etwa 3 N am Band, Servo hält 0,18–0,22 Nm). Beim Loslassen schnappt der Arm zurück. Abschnitt 8 (D09).
> - Testlauf ohne Ausnahme, ersetzt `Spritzenpumpe_Neuaufbau_Testlauf.FCStd`. Bilder in `skizzen/`: `D28_Magnetkupplung_*`,
>   `D08_Piktogramm`, `D07_Einlauftrichter_Schnitt` (die Bilder der Fingermulden sind gelöscht).

> **Stand 15.10. abends (Claude Code): Feinarbeiten Pult und Platine.** Displayfenster wieder mit Eckradius R4 und Fase
> 0,6 vorn (wie im alten Bedienfeld, `GH_Disp_Fenster_*`); Displayhalter mit drittem Schraubpunkt oben links (3 × M2 × 5,
> Aussparung für die Anschlüsse bleibt 7 × 23). Platine v2 tiefer: `Traeger_Hoehe` 3,2 (Messwerte, vom Nutzer
> festgelegt), Unterseite Z 9,2, Oberseite 10,8; dadurch 1,8 mm mehr Bauhöhe überall (unter dem Tastenträger 2,5 statt
> 1 mm). Vorn zwei Kerben 11 × 1,3 in der Platine für die Haken unten am Pult. DXF neu exportiert.

> **Stand 15.10., später (Claude Code): Bronzebuchse wieder im Gehäuse gefasst.** Der Bund von `K_Buchse` sitzt wie im
> alten Gehäuse in einer Tasche der rechten Stirnwand (1,2-mm-Wand davor, Öffnung Ø16 mit Fase), die Buchse kann nicht
> mehr zum Antriebskopf herausrutschen (`D11_D12_Flachpult`, Abschnitt 8). Neu zu drucken: Unterteil und Deckel rechts.

> **Stand 15.10. (Claude Code): Antriebskopf in der Formsprache des Gehäuses.** `D08_Form_Flachpult` ersetzt
> `D08_Fasen`: Front 12° in der Ebene der Gehäusefront (auch der Hals), Bézierbögen oben vorn und hinten wie am Gehäuse,
> Hohlkehlen zum Hals, Fase 1,4 an den Stirnseiten. Innen unverändert (Servos, Kondensatoren, Schrauben), die neue Form
> umschließt die alte, die Klappe hat mehr Platz. Abschnitt 8 (D08). Testlauf: `Spritzenpumpe_Neuaufbau_Testlauf.FCStd`.

> **Stand 14.10. nachts, später (Claude Code): Magnete statt Klemmschrauben.** Auf Kopien getestet.
> - `D11_D12_Teilung` Stand 2: Die Viertel halten mit Magneten 6 × 2 in Ø9-Domen an der Teilung (Unterteil 1 Paar,
>   Deckel 3 Paare) statt mit M2-Klemmschrauben. Der kleine vordere Dom im Unterteil entfällt (kein Platz für Ø6).
> - `D11_D12_Flachpult`: 2 Magnetpaare zwischen Unterteil und Deckel (Türme vorn links/rechts, Polster im Deckel),
>   zusätzlich zu den Federzungen. 12 Magnete 6 × 2 insgesamt.

> **Stand 14.10. nachts (Claude Code): Bodenschale D27, Viertel als Vorgabe, Dom v2 entfällt.** Auf Kopien getestet.
> - `GH_Teile` Vorgabe 4: `Aufbau_Alles` baut Unterteil und Deckel als Viertel (die ganzen Teile liegen ausgeblendet in
>   `02_Druckteile_Ganz`).
> - Dom v2 unter dem Display entfällt (Unterteil, Sockel, Platine): 8 Schrauben zum Unterteil, Platine ohne Kerbe.
> - Neues Druckteil `D27_Bodenschale` (Makro nach `D11_D12_Gestaltung`): dünne Schale unter dem Sockel, Rand bündig mit
>   dem Unterteil (keine Lücke mehr), 4 × M3 × 6 Senkkopf von unten genau unter den Gummifüßen (verdeckt), Ringe als
>   Markierung der Füße. Die Fußmulden in D01 entfallen, die untere Stirnkante des Unterteils hat keine Fase mehr.

> **Stand 14.10. spät (Claude Code): Displayhalter, USB-Fassung, DC-Blende links, Leitungsclip und Symbole.**
> Auf Kopien getestet, Hauptdatei unverändert. Einzelheiten in Abschnitt 8 („Gehäuse Flachpult“, D14).
> - `D14_Pult`: Displayhalter neu (gerundet, runde Ohren, Aussparung für die Anschlüsse schneidet das Ohr nicht mehr).
> - Neues Makro `D11_D12_Gestaltung` (nach `D11_D12_Flachpult`, vor `D11_D12_Teilung`): Micro-USB wieder als Fassung
>   nach der Kontur des Buchsenkragens in einer Mulde (statt Rechteck), DC-Buchse in der neuen Blende `D26_DC_Blende`
>   auf der linken Stirnseite mittig über `K_Rad_gross` (Netzteil- und Ladesymbol, „15 V ⎓ 2,4 A“), Schwalbenschwanz-
>   Schiene mit `D24_Leitungsclip`/`D25_Leitungsclip` wie bis 13.10., Symbole USB, Spritze (Mulde) und Pfeil zur Gabel.
>   Die Rückwand hat kein Loch mehr; `GH_DC_X/Z` und `GH_USB_*` entfallen (Param_Aufraeumen).

> **Stand 14.10. abends (Claude Code): Rückmeldung zum Flachpult umgesetzt, Gehäuse in 4 Teilen, Platinen-DXF neu.**
> Auf Kopien getestet, Hauptdatei unverändert, nichts gedruckt. Einzelheiten in Abschnitt 8 („Gehäuse Flachpult“).
> - `Platine_v2_DXF` Stand 2: Umriss aus dem Platzhalter `K_Platine_v2` (mit Kerbe für Dom v2 und Löchern der
>   Akkuwanne), Höhenzonen aus dem Modell berechnet (alle Teile über der Platine, bewegte über den ganzen Weg, Stufen
>   0–25 mm). `pcb/Platine_v2_Umriss.dxf`, `pcb/Platine_v2_Zonen.dxf`, Bild `skizzen/Platine_v2_Hoehenzonen.png`.
>   Anleitung 10 (3.2–3.4) angepasst. `Pruefung_Platine_v2` (alter Umriss) ins Archiv.
> - Keine Lücke mehr zwischen Sockel und Gehäuse: Die Wände reichen bis auf den Sockel (`GH_Wand_Z0` = Z 6), die
>   9 Auflagen entfallen. Die Senkschrauben sitzen 5 mm hinter der Sockelkante (`GH_S_Innen`), Senkung 1,75 mm vom Rand.
> - Bedienfeld: Kappen Ø10,5 (`TK_D`, Flansch 11,6), Reihen s 15,5 / 27,5 / 39,5, Display-Mitte auf der mittleren Reihe.
> - Niederhalter: Das Podest gehört zu `D10H_Fuss` und reicht hinten über die beiden M3-Löcher (M3 × 10 von unten);
>   der Deckel hat dort nur die Löcher.
> - Akku ganz nach rechts (`AK_X0` 56,5 → 58,9, Wanne 0,5 vor der Stirnwand innen): Akku 5,9 mm, Wanne 3,8 mm vom Motor.
> - Keine Schattenfuge an den Teilungen (`GH_Fuge` 0). Neues Makro `D11_D12_Teilung` (nach `D11_D12_Flachpult`) teilt
>   bei `GH_Teile` = 4 Unterteil und Deckel bei X 84,5: B-Hälften greifen mit Lippen 6 mm in A, Klemmdome mit
>   M2 × 10 flachem Kopf ziehen die Hälften zusammen (Unterteil 2, Deckel 3). `GH_Teile` steht noch auf 2.
> - `D05_Korrektur_2`: Die Prüfung der Bauhöhe unter dem Mitnehmer verlangt jetzt 9 statt 15 mm (Antrieb 8 mm tiefer;
>   hohe Bauteile gehören in die Streifen vor der Akkuwanne, Zonen-DXF).
> - Vollständiger Neuaufbau getestet (460 s, Tabelle „Alles ok“): ab D01_Korrektur_3 alles ok und ohne Überschneidungen,
>   offen bleibt nur der bekannte Federschlitz der Haube (−0,12 mm, Federn nicht gemessen, Punkt 21). 3D-Ansicht
>   (Link unten) mit beiden Varianten neu exportiert.

> **Stand 14.10. (Claude Code): Gehäuse „Flachpult“ (Plan B, Variante 2b) im CAD umgesetzt, auf Kopien getestet.**
> Vorher archiviert: alle Makros und beide FreeCAD-Dateien in `makros/alt/Stand_2026-10-14_vor_Flachpult/`. Die
> Hauptdatei ist unverändert (altes Layout). Neue Kette in `Aufbau_Alles`, Einzelheiten in Abschnitt 8 („Gehäuse Flachpult“):
> - `Layout_Flachpult` (nach Messwerte): Front 12° bis Y −20, Oberseite Z 70, Sockel, Pult, Tasten, Display, Akku;
>   Spindel und Stange Z 32, Wägezelle Z 46, Spritzenachse Z 78 (alles 8 mm tiefer, der Motor bleibt; sein Y folgt
>   über den Achsabstand des Riemens, 1,1 mm weiter vorn).
> - `D05_Korrektur_3`: Freischnitte am Mitnehmer für Mutterflansch und Feder, Wagenbahn in D02 und D04.
> - `D20_Endschalter_4` (Stand 10): Der große Schalter mit Rolle passte unter dem tieferen Antrieb nicht mehr. Beide
>   Endschalter sind jetzt der kleine Hebelschalter wie in D07 (Hinweis des Nutzers). Links vor einer Wand an D02 mit
>   Klemmplatte, Stellweg 2 mm nach links; rechts höher in D04. Hebelmaße messen (Abschnitt 9, Punkt 26).
> - `D02_Korrektur_1` Stand 2 (ohne die Schalterteile, Dach der Stütze mindestens 3 mm), Fußschrauben jetzt M3 × 10 Senkkopf.
> - `D01_Korrektur_3`: Grundplatte = dunkler Sockel (6 mm, 3 mm eingezogen), 9 Auflagen und 9 × M3 × 12 von unten
>   in das Unterteil, Dome der Platine v2. `Platine_v2_Platzhalter`, `D18_Akkuwanne`, `Kaufteile_Flachpult`.
> - `D11_D12_Flachpult`: Unterteil (hellgrau) und Deckel (weiß), `GH_Teile` 2 oder 4. `D14_Pult`: Pult mit Display
>   quer, 8 Tasten in fünf gleich breiten Spalten, LED, Displayhalter, Tastenträger, Kappen. Haube D10H auf 2-mm-Sockel.
> - Entfernt (im Archiv): D11/D12-Makros, `D14_D16_Bedienfeld_5`, `D15_Rueckwand`, `D17_Elektroniktraeger`,
>   `D18_Akkuhalter`, `D18_Modulhalter`, `Gehaeuse_Gestaltung`, `Pico_Versatz_1`, `Kaufteile_Elektronik`, `D20_Endschalter_3`.
> 3D-Ansicht beider Varianten mit Explosion: https://claude.ai/artifact/K1Bn1Ck5aTUFZthGauP5Tw (Entwurf weiterhin unter
> https://claude.ai/artifact/DAXGibEsexSRL46bk2vjbY). Exporter `docs/entwuerfe/gehaeuse_export.py`, Vorlage `gehaeuse_vorlage.html`.

> **Stand 13.10. nachts (Claude Code): Mehr Platz über der Platine, ein Summer, kleinere Speicher-Elkos.**
> `D05_Korrektur_2` (neu in der Kette nach `D05_Korrektur_1`): Der vordere Teil des Mitnehmers (Klemmbacke und Hülse vor
> dem Wagen, Y 44–58) reichte bis Z 19 hinunter und ließ über Zone C der Platine v2 nur 5,4 mm. Er endet jetzt unten bei
> `ZM_Unten_Z` = Z 31 (3 mm Wand unter der Stange, 1,25 mm unter dem Einsatz der vorderen Klemmschraube). Zone C ist
> damit 17,4 mm hoch (X 154–158: 16 mm wegen D04 und Buchse). Neu zu drucken: `D05_Mitnehmer` (Stützen unter dem
> vorderen Block). Zonen-DXF und `Pruefung_Platine_v2` angepasst, Bild `skizzen/D05_Korrektur_2_Schnitt_X64.png`.
> Platine: Anleitung 11 (`pcb/anleitungen/`): Der Piezo BZ_ALM1 piept auch für normale Meldungen (Q_BZ1 + BAT54C),
> der Stecker BZ1 für einen externen Summer entfällt; Speicher-Elkos 3 × 2200 µF / 10 V (Ø 10 × 16) statt 2 × 6800 µF
> (Alarm ≈ 3–4 s). Plan 3.10.

> **Stand 13.10. spät (Claude Code): Platine v2 Schaltplan fertig, Projektordner aufgeräumt.** Alle Blätter nach
> `pcb/alt/` 1–8 gezeichnet, LCSC-Nummern eingetragen (`LCSC` für JLC, `LCSC_Hand` für Handlöt-Teile), unabhängig
> geprüft (`pcb/berichte/Pruefung_Schaltplan_v2_2026-10-13.md`): Freilaufdiode D2 war verpolt (behoben), Superkondensator
> durch 2 × 6800 µF ersetzt (Alarm ≈ 7–9 s), Akkusicherung eingelötet, LTC2955 und BQ7791501 je 3 × bei JLC vorbestellt
> (5 Leiterplatten, 3 bestückt). VIN_SENSE 1M/220k, R_VB1 an BAT_POS, INA_ALERT → P16, OVP 4,7 kΩ (17,6 V), rote LED an P17 statt
> Tiefpass, Testpunkte, Jumper (Alarm, Auto-Ein, Watchdog) und Reset-Taster umgesetzt (Anleitung 9). Schaltplan fertig,
> nächster Schritt Layout. Abschnitt 0.9.
> Ordner neu sortiert (`docs/`, `docs/berichte/`, `pcb/anleitungen/`, `pcb/berichte/`, `legacy/freecad/`), Übersicht in `CLAUDE.md`.

> **Stand 13.10. abends (Claude Code): Federaufnahme der Haube, Version 2.** Im gedruckten `D10H_Buegel` verrutschten die Federn, weil beide langen Schenkel in einem durchgehenden Schlitz des Stegs lagen (ebenso die kurzen im Turm) und die Windungen auf dem Stift 1 mm Spiel haben. Jetzt hat jeder Schenkel einen eigenen Einzelschlitz (Draht + 2 × `NHH_Schenkel_Spiel` 0,2), dazwischen bleibt Material stehen (3,4 mm), und vor jedem Schlitz führt ein Einlauftrichter 45° (`NHH_Trichter` 0,8) den Schenkel hinein; am Turm sitzt der Trichter unten am Austritt aus der Federtasche. Abschnitt 8, Bild `skizzen/Haube_Federaufnahme.png`. Getestet auf einer Kopie: alle Prüfungen ok, Turm und Fuß senkrecht montierbar, Netze geschlossen. Die Schlitze sitzen an den Schenkeln des Modells, deshalb vor dem Druck die eingebauten Federn messen (Punkt 21 in Abschnitt 9). Neu zu drucken: `D10H_Buegel` und `D10H_Turm`. Hauptdatei unverändert.

> **Stand 13.10. (Claude Code): Akku, Ein/Aus-Taste, Stütze ohne Werkzeug, Rückblende ohne Schalter.** Entscheidungen und Begründung in `docs/Vorschlag_Akku_Platine_Bedienfeld.md` (Abschnitte 6–8). Neu: `D18_Akkuhalter` (D18 Stand 4, ersetzt `D18_Modulhalter_3`): Wanne aus PETG für den LiPo 3S 1100 mAh (105 × 20 × 17, `K_Akku`, Maße in `Messwerte`) in der Bucht über Motor, D02 und Mitnehmer (X 14–119, Y 46–66, Z 56–73), Arm auf dem vorhandenen Turm von D03 (2 × M3 × 10); Step-down-Modul und sein Halter entfallen. `D12_Korrektur_1` Stand 2 (F2): Die Stütze in D12_B ist ein reiner Anschlag, die Zellschrauben sind wieder M5 × 12 nur durch den Arm, ihre Köpfe sitzen in nach unten offenen Taschen der Stütze – D12_B lässt sich ohne Werkzeug abnehmen, kein Nachtarieren (der Akku liegt im alten Werkzeugweg). `D14_D16_Bedienfeld_5` (Entwurf B, ersetzt Stand 4): Ein/Aus-Taste (LTC2955) oben rechts über Start/Stopp, Kappe 8 in einer Mulde Ø12 × 1 versenkt, Symbol ⏻ mit 1 mm Strich für die 0,4-mm-Düse; LED oben links im Kreuz; Tastenträger mit 8 Domen am Rand (M2 × 10 flacher Kopf) und Längsrippe – er biegt sich bei Start/Stopp nicht mehr nach hinten. `D15_Rueckwand` Stand 4 ohne Wippschalter, Typenschild „15 V ⎓ 2,4 A“ (`Gehaeuse_Gestaltung`). Platine v2: Umriss bis 111 × 53,5 mm und Höhenzonen (`pcb/Platine_v2_*.dxf`). Pico gesteckt: USB-Fassung (D11) und BOOTSEL-Finger (D12_B) folgen nach dem Platinenlayout. Auf einer Kopie von `Spritzenpumpe_Neuaufbau.FCStd` getestet. Bilder `skizzen/Bedienfeld_Stand5_*.png`, `Akkuhalter_D18.png`, `Stuetze_F2_Kopftaschen.png`, `Platine_v2_Umriss.png`, `Akku_*.png`.
>
> **Stand 06.10. abends (Claude Code): Gestaltung Teil 3, Greifarme Stand 5, Farben, Firmware 0.3.1.** `Gehaeuse_Gestaltung`: Die Fase läuft an beiden Stirnseiten jetzt lückenlos rundum – über die Längsrundungen R8 vorn und hinten als Kegelring (vorher endete sie dort, die senkrechten Ecken schnitten oben einen Keil in die Rundung) und an der Kante zur Spritzenmulde; geprüft an jedem Punkt der Kontur beider Stirnseiten (`skizzen/Gehaeuse_Gestaltung_3.png`). Die nutzlose Raute an der vorderen Oberkante entfällt. Abtropfkante an den Enden 45° abgeschrägt wie an der Schattenfuge. Fase 0,6 am Rand der Micro-USB-Mulde. Zweiter Leitungsclip **D25** (PETG grün): gleicher Zapfen in derselben Nut, Platte vor der linken Stirnseite mit Ring Ø3,4 auf Höhe der Spritzenachse (`LC2_Z`), Öffnung oben – für eine gerade weggeführte Leitung; `CLIP_ZEIGEN` wählt, welcher Clip sichtbar ist. Die Trennkästen der Hälften setzt das Makro selbst auf 5 mm über Front/Rückwand (in `Spritzenpumpe_Neuaufbau.FCStd` hatten D12_A/D12_B deshalb zwei Körper: ein Splitter der Abtropfkante lag außerhalb der Hälften). Neues Makro **`D09_Arme_5`** (abschaltbar): Greifarme als ein Umriss (Hülle aus Nabe und Band statt Nabe + Steg + Bogen), geschlossen oben bündig mit dem Kopf (`FA_Oben` = `FK_Z1`), Bogen 100° statt 120° (`FA_Bogen`), Fase 0,6 rundum, Einlauf an der Stangenöffnung; beide Arme gleich. Offen ragt der vordere Arm 12,2 statt 17,7 mm über den Kopf, frei ab 48° (vorher 56–60°). Bild `skizzen/D09_Stand5.png`. Neues Makro **`Farben`** (nur GUI, Schemata „wunsch“, „anthrazit“, „gruen“): matte Oberflächen, Tastensymbole flächenweise blau. Firmware 0.3.1: Menüpunkt „Firmware-Update“ (Service, letzter Punkt) startet den USB-Bootloader per Software. Alles auf Kopien getestet, Rückbau beider Makros exakt. Nachtrag: Die Fase am Fenster über D07 (D12_B) folgt jetzt der echten Kante – über die Rundung vorn und als U durch die Spritzenmulde an beiden Fensterwänden (vorher vier gerade Rauten auf Höhe der Oberseite, die dort ausliefen; Bild `skizzen/Gehaeuse_Fenster_D07.png`). Neues Makro `Baum_Aufraeumen` (nach `Param_Aufraeumen`): legt lose Hilfsobjekte (von späteren Makros aus ihren Listen genommen, für die Rückbauten noch nötig) in die ausgeblendete Gruppe `99_Abgelegt`, ändert keine Form (nur Part-Hilfskörper, Zeichnungen bleiben). D08_Klappe ohne Stützklötze (`D08_Korrektur_1`, Abschnitt 8). Neues Makro `D08_Fasen` (nach `D22_Druckpolster`): Fase `FK_Fase` 0,6 am äußeren Umriss vorn (Druckfläche, Kopf und Klemmdeckel) und hinten (Klappe), an der Teilung Kopf/Klappe keine Fase (gehören ohne Schattenfuge zusammen); Wert 0 blendet sofort aus (Werkzeug wird weggeschoben), andere Werte: Makro erneut ausführen. Rundum geprüft, Bohrungen unberührt.

> **Stand 06.10. (Claude Code): Gehäuse-Gestaltung.** Ein Makro `Gehaeuse_Gestaltung` (am Ende der Kette, mit `ZURUECK = True` vollständig entfernbar, getestet: danach ist jedes Teil wieder exakt wie vorher, nur die Tabellenwerte bleiben): Fase 0,6 an den Außenkanten von Unterschale und Deckel (senkrechte Ecken, Oberkanten links/rechts/vorn, Kante Deckel/Mulde hinten), V-Nut 0,6 an der Trennfuge Z 28 rundum (auch Unterkante Rückblende und um die Zunge an der Buchse) wie die Schattenfuge der Hälften; eingeprägt 0,4 tief: USB-Symbol neben der USB-Mulde, Chip auf der BOOTSEL-Taste (0,3), Spritzensymbol im Muldengrund vorn links, Dreieck hinter dem Fenster über D07 zeigt auf den Schlitz, Typenschild auf D15 (`JPerf-v1.0.0` im Rahmen, „12 V ⎓ 2 A“ unter der Buchse, Ein/Aus-Zeichen unter dem Schalter; Texte oben im Makro); Fenster über D07 mit 1,0-Einlaufschräge, D07 mit Einlaufschräge 1,2 oben am Schlitz und Fase 0,6 außen. Schlitz, Schaltertasche, Hebelgasse und Schalterhöhe (`FG_Schalter_dZ` 0 wie in `Spritzenpumpe_Neuaufbau`) bleiben. Ändert D07, D11, D12, D15 und die Hälften. Bild: `skizzen/Gehaeuse_Gestaltung.png`. **Teil 2 (gleiches Makro, gleicher Rückbau):** Displayfenster in D14 abgerundet (aktive Fläche 32,63 × 27,97, R4, Fase 0,6; ersetzt das eingeschriebene Rechteck `d14_fenster`, Glas bleibt rundum gut 1 mm hinter der Blende), Abtropfkante über der Fuge zur Rückblende (1,6 vor, Nase 0,4, oben 45°), Kantenschutz **D23** (4 Stück, TPU 65A schwarz) an den unteren Ecken in 1,2 tiefen Taschen der Unterschale, steht 0,8 vor, Haltenoppen; Mulden 1,0 für die Gummifüße; Leitungsclip **D24** (PETG grün) in einer von oben offenen Schwalbenschwanznut an der linken Stirnseite unter der Mulde, Ring Ø3,4 mit 2,4-Öffnung für die Leitung, innen eine Verstärkung hinter der Nut. Dafür reichen die Trennkästen in `D11_D12_Halbe_3` jetzt 5 mm über Front und Rückwand (sonst Splitter der Abtropfkante). Bild: `skizzen/Gehaeuse_Gestaltung_2.png`.
>
> **Stand 06.10. (Claude Code): Zweiter Niederhalter „Haube“.** Der Niederhalter D10 gefiel optisch nicht mehr. Vier Entwürfe (`skizzen/Niederhalter_Entwuerfe.png`, Stifte: `skizzen/Niederhalter_Entwuerfe_Achse.png`), gewählt: D „Haube“ mit der geteilten Kralle aus C. Neues Makro `D10_Niederhalter_Haube` (in `KETTE` am Ende vor `Param_Aufraeumen`, weil es `BV_Winkel` braucht): Der alte Niederhalter bleibt unverändert im Modell, die neuen Teile liegen in eigenen Gruppen (`02_Druckteile_Haube`, `01_Kaufteile_Haube`), damit die Prüfungen der anderen Makros alt und neu nicht als Überschneidung melden; `ZEIGEN` im Makro schaltet in der GUI um. Gleiche Achse, Federn, Stifte, Anschlagwinkel und Schraubenlöcher im Deckel, ohne Hall-Sensor und Magnet. Drei Druckteile: `D10H_Buegel` (zwei Seitenwände 8 mm = Finger, Stirn 25° wie das Bedienfeld mit Griffrille, Gelenkscheiben R 11,65, Steg dazwischen), `D10H_Turm` (Lagerbock in der Mitte, hinten außen Rückenblöcke), `D10H_Fuss` (von unten, trägt die Stifte, füllt unter den Scheiben). Keine Löcher außen, Federn umgedreht eingebaut (langer Schenkel beweglich). Abschnitt 8, Bild `skizzen/D10_Haube_Stand1.png`. Getestet auf einer Kopie (Stand 05.10. abends): alle Prüfungen ok, Turm und Fuß senkrecht montierbar. Hauptdatei unverändert.

> **Stand 06.10. (Claude Code): Rastzungen, BOOTSEL-Taste.** Druckprobe vom 05.10.: Schwalbenschwänze und Schattenfuge gut, die Rastnasen (0,45 tief) druckten mit der 0,4-Düse nicht und hielten kaum. Neu in `D11_D12_Ecken_Rastnase`: an der Rückwand zwei **Rastzungen** nach dem Prinzip der Schwalbenschwänze (Federzunge 1,6 mm innen am Deckel, reicht 12 mm unter die Trennfuge, Haken 1,0 in eine Tasche innen in der Rückwand der Unterschale, Überdeckung 0,9, Dehnung 1,3 %): D12_A hinten links (X 2,6–21,8, zwischen linker Stirnwand und D02), D12_B hinten rechts (X 113–141). An der linken Stirnwand zwei Rastnasen 0,8 tief und 12 lang, die Feder dort innen mit Sockel (0,9). Neues Makro `D12_Bootsel_Taste`: **BOOTSEL-Taste** in der rechten Stirnwand von D12_B (Tastenfeld 9 × 12 mit U-Schlitz, Biegegelenk unten, Griffmulde außen, innen ein schräger Finger bis 0,6 mm über den Taster; 0,5 mm Feldweg drücken den Taster). Die enge Micro-USB-Fassung (D11_Korrektur_2) bleibt (Spritzwasser), sitzt jetzt aber im Boden einer flachen Mulde 13 × 9 × 1,8 außen in der Stirnwand: Dicke Steckerkörper kommen 1,8 mm näher an die Buchse, kein zusätzlicher Durchbruch (eine große Öffnung 14 × 10 war kurz im Modell und ist verworfen). Lage des Tasters aus dem STEP (`Pico_Boot_X/Y/Z`). Druckproben: `Druckprobe_Rast` (Probe_D12_Rastzunge, Probe_D11_Rasttasche, Probe_D12_Nut_Rast, Probe_D11_Feder_Rast, Probe_D12_Bootsel, Probe_D11_USB mit der Fassung). Getestet auf einer Kopie von `Spritzenpumpe_Neuaufbau.FCStd`.
>
> **Stand 05.10. (Claude Code): Gehäusefuge Stand 3.** Nach dem Druck klaffte die Deckelfuge oben (an der Mulde) in X, die Verbindungen der Hälften waren zu klein (am 03.10. waren Stege und Rastzungen durch drei Dübel 2 × 2 × 0,6 und die Rastnase durch 14 Nasen 4 × 0,4 ersetzt worden), der linke Deckel hatte nur eine Schraube. Neu: (1) `D11_D12_Halbe_3` statt `_2`: Überlappung 6 statt 3 mm links der Fuge (X 78,5–84,5, sichtbare Fuge bei X 84,5), außen Haut von A 1,2, Luft 0,1, innen Lippe von B 1,2 + 1,3 Verstärkung = 2,5 mm (vorher zwei Streifen 1,1 mit 0,3 Luft); die Überlappung folgt jetzt auch der Mulde (bisher stumpfer Stoß) und der Rundung hinten oben; außen eine Schattenfuge (V-Nut 0,6 × 45°). (2) `D12_Fuge_Schwalbe` statt `D12_Fuge_Rast`: zwei Schwalbenschwänze unter der Decke (Y 79 und 89), Zapfen an D12_B, je zwei Federzungen 1,2 mm an D12_A, Flanken 25°, Luft 0,05: Die Fuge kann höchstens 0,12 mm aufgehen; Rasthaken unter dem Kopf (Überdeckung 0,29, Dehnung 0,8 %, Rückzugsflanke 35°, lösbar). (3) Rastnasen Deckel/Unterschale: 7 statt 14, 10 statt 4 mm lang, 0,45 tief, Spitze 1,2 (hinten links 2, Stirnwand links 3, hinten rechts 2). Die Deckelhälften bleiben einzeln abnehmbar (Zellschrauben durch die Stütze, D12_Korrektur_1), keine neuen Schrauben, keine Löcher außen, Druck weiter ohne Stützen. Vor dem Druck der Hälften: `Druckprobe_Rast` (STL/Probe_*.stl). Bild: `skizzen/Gehaeuse_Fuge_Stand3.png`. Getestet auf einer Kopie von `Spritzenpumpe_Neuaufbau.FCStd` (alle Prüfungen ok, nur D11/D12 und die vier Hälften ändern sich). Ersetzte Makros: `legacy/makros_ersetzt/`.
>
> **Stand 01.10. (Claude Code): Deckelfuge in X verriegelt.** Die Rastung der Deckelfuge hielt D12_A nur in Z (Haken) und Y (Zungen); in X hing der linke Deckel allein an der einen Schraube vorn links und am Falz, die Fuge klaffte. Jede der sechs Rastzungen hat jetzt an ihrer Innenfläche eine Riegelrippe, die in Z läuft (`Halb_Rast_X_T` 0,8 tief, `Halb_Rast_X_B` 3 breit, Flanken 45°), jede Stegflanke die passende Nut (0,05 Luft je Seite). Beim Aufsetzen fahren sie ineinander, die 45°-Flanken fangen Versatz in X bis 0,75 mm und zentrieren D12_A; die Nut liegt `Halb_Rast_X_Vor` = 0,1 näher an der Fuge, dadurch ziehen die sechs Riegel D12_A gegen D12_B, bis die Stufe bei X = `Halb_X` + `Halb_Stufe` anliegt (dort stoßen die Hälften ohne Spiel aneinander). Keine neuen Teile und keine Schrauben, Druck weiter ohne Stützen. Bild: `skizzen/Deckelfuge_Riegel.png`. Geändert: `D12_Fuge_Rast` (gedruckt ist davon noch nichts).
>
> **Stand 01.10. (Claude Code): Hall-Sensor entfällt vorerst.** Der A3144 hat nicht funktioniert (braucht mindestens 4,5 V und ca. 25–45 mT Südpol, hier sind 3,3 V und ca. 5–10 mT diametral vorhanden). Der DRV5055A1 ist in kleiner Stückzahl schwer zu bekommen, ein MC-38-Reedkontakt passt nicht in den Lagerbock (unter der Nabe nur 6,1 mm Höhe, Gegenmagnet zu groß) und wäre zu ungenau. Die Lage des Niederhalters wird deshalb nicht gemessen; „Spritze eingelegt“ erkennt die Firmware über Flanschschalter und Wägezelle. Magnet, Hall-Tasche in D10 und Beinchenschlitz in D12 bleiben vorerst im Modell (verdeckt, stören nicht); GP26 ist frei. Firmware begonnen: `firmware/diy_perfusor/` (Abschnitt 4.1).
>
> **Stand 30.09. (Claude Code), Feinschliff vor dem Druck:** Niederhalter mit zwei Federn (Stifte bleiben 4 × 20 / 4 × 12), Deckel mit 1,2 mm Luft um die Wägezelle, D07 mit flachen M2-Köpfen, Messwerte für Taster, LED und Hall-Sensor (Bedienfeld, Kappen und Hall-Tasche angepasst), neues Korrekturmakro `D11_D12_Ecken_Rastnase` (Rastnase hinten links; die Rundung R4 der senkrechten Kanten wurde am Abend wieder verworfen, `DK_Ecke_V` = 0), Fase an der Muldenlippe, Stückliste in Abschnitt 3 ergänzt, linker Endschalter um ±1,5 mm verstellbar (D20 Stand 9, Klemmplatte D20_Klemmplatte, M2 mit flachem Kopf, keine Löcher in der Unterschale). Abends auf die vorhandenen Flachkopfschrauben umgestellt (M2, Kopf 1,8 × Ø3,5 gemessen): An D07 und am linken Endschalter stehen die Köpfe über und reichen in die Gehäusewand; dort je eine verdeckte Nut innen (Deckel-Stirnwand `DK_FS_Nut_T`, Rückwand der Unterschale `ES_L_Nut_T`, je 1,2 tief, 1,3 Wand bleiben), Rastnase dafür kürzer (X 8–28). Deckelfuge D12_A/D12_B oben stabiler: neues Korrekturmakro `D12_Fuge_Rast` (drei Stege an D12_B reichen unter D12_A, sechs federnde Rastzungen an D12_A schnappen darunter, Bild `skizzen/Deckelfuge_Rastung.png`). Gesamtcheck mit Verbesserungsvorschlägen: `docs/berichte/Pruefbericht_2026-09-30.md`. Bilder: `skizzen/Gehaeuse_Ecken_Rastnase.png` (Rastnase; die gezeigte Kantenrundung ist verworfen), `skizzen/Bedienfeld_Taster_LED.png`, `skizzen/D07_Schalterschrauben.png`, `skizzen/Endschalter_links_Langloch.png`, `skizzen/Endschalter_links_Nut.png`. Alles auf Kopien und im kompletten Neuaufbau getestet. **Die Hauptdatei ist noch auf dem alten Layout (Gehäuse 168):** vor dem Druck `Aufbau_Alles` ausführen, die neue Datei zur Hauptdatei machen und damit `STL_Export_2` laufen lassen.
>
> **Stand 29.09. abends (Claude Code):** Fahrplan Phase 0–3 umgesetzt, aus Phase 4 die neue Front: Bedienfeld um 25° geneigt, Tasten nach Perfusor Space, Deckel Stand 4, Band an der Unterschale (Abschnitte 2, 8 und `docs/Fahrplan.md`, Bilder in `skizzen/Gehaeuse_Stand4_*.png`). Alles auf Kopien getestet, die Hauptdatei ist noch nicht umgestellt.
>
> **Stand 29.09. (Claude Code):** Tabellenabgleich ausgewertet (`docs/berichte/Param_Abgleich.md`), Aufräum-Makro `Param_Aufraeumen.FCMacro` geschrieben und auf einer Kopie geprüft, ersetzte Makros nach `makros/archiv/` verschoben. Offen: Makro in der GUI auf dem Original ausführen und speichern, danach die Abschnitte 3, 7, 8 dieser Doku mit der Tabelle abgleichen (0.4, Schritt 6). Zahlen in dieser Doku gelten bis dahin nur als Anhaltspunkt, maßgeblich ist die Tabelle.

## 0. Aktueller Arbeitsstand: Abgleich und Aufräumen der Tabelle `Param`

### 0.1 Anlass

- Die Tabelle `Param` hat rund 1006 Zeilen, viele davon vermutlich veraltet (alte Stände von D08, D10, D18 usw.).
- Durch viele Korrekturmakros weichen FreeCAD-Dokument, Tabelle, Makros im Makroordner und diese Doku voneinander ab. Die Projektdateien im claude.ai-Projekt waren außerdem nicht vollständig (es fehlen z. B. `D11_Unterschale`, `D11_Korrektur_1`, `D21` Festlagerstütze, auf die andere Makros verweisen).
- Offenes Mechanikproblem, das den Abgleich ausgelöst hat: Der Kopf erreicht die leere Spritze nicht, es fehlen knapp 3 mm Weg (Abschnitt 0.5).

### 0.2 Gefundener Fehler in `sp_helfer.py` (behoben)

`param_ergaenzen` suchte das Tabellenende nur bis Zeile 999 (`for r in range(1, 1000)`). Sobald die Tabelle über Zeile 1000 hinausgewachsen war, schrieb jedes weitere Makro seine neuen Parameter ab Zeile 1001, also immer wieder in dieselben Zeilen, und überschrieb dabei Beschreibung, Wert **und Alias** des vorherigen Makros. Folgen können sein: fehlende Aliase (Ausdrücke im Modell zeigen ins Leere), `H.wert()` liefert `nan`, Parameter mit dem Wert eines anderen.

Korrigierte `sp_helfer.py` (Stand 29.09.2026): neue Funktionen `_zeile_leer(r)` und `_letzte_zeile()` (ohne Obergrenze, nutzt `sh.getUsedCells()`, sonst Suche bis 300 Leerzeilen), und `param_ergaenzen` schreibt nie in eine belegte Zeile. **Diese Version muss im Makroordner liegen, bevor weitere Makros laufen.** Sie liegt jetzt in `makros/`.

Ergebnis der Auswertung (29.09.): **Es ist kein Schaden entstanden.** Nur D18 Stand 3 hat über Zeile 999 hinaus geschrieben (Zeilen 1000–1006, zusammenhängend und stimmig), danach lief kein Makro mehr mit dem alten Helfer.

### 0.3 Export: `Param_Export.FCMacro` (ändert nichts am Dokument)

Schreibt neben die `.FCStd` (bzw. in den Makroordner):

| Datei | Inhalt |
|---|---|
| `docs/berichte/Param_Export.md` | Zusammenfassung, Problemliste (Alias ≠ Spalte E = überschriebene Zeile, doppelte Aliase/Namen, Zeilen ab 1000, Formeln mit Fehler oder `nan`, Ausdrücke im Modell mit fehlendem Alias, Formeln mit unbekannten Namen, Objekte mit Fehlerstatus), Liste der Makros im Makroordner mit Änderungsdatum, Abschnitte der Tabelle |
| `docs/berichte/Param_Tabelle.csv` | jede belegte Zeile: Zeile, Typ, Abschnitt, Alias, Inhalt (Formel), Wert, Einheit, Quelle, Beschreibung, Spalte E, Anzahl Ausdrücke, Anzahl Formeln, Makros, **Klasse** |
| `docs/berichte/Param_Teile.csv` | alle Teile aus `01_Kaufteile` und `02_Druckteile` mit Typ, Gültigkeit, Volumen und Bounding Box (Ist-Lage im Modell) |

Klassen je Alias: **Geometrie** (in einem Objekt-Ausdruck, lebende Geometrie), **Formel** (nur von anderen Zellen benutzt), **nur Makro** (nur im Quelltext eines Makros; wird beim nächsten Lauf gelesen – z. B. alle Werte von D10, D11_Korrektur_2 und Prüfungen), **unbenutzt**, **kaputt** (Wert ohne Alias). Die Makro-Suche liest alle `*.FCMacro`/`*.py` im Makroordner; die Klasse „nur Makro“ ist nur so gut wie die dort liegenden Dateien (alte Makrostände dort beeinflussen das Ergebnis, sie zählen als „benutzt“).

In FreeCAD 1.1.1 gelaufen. Fehler behoben (29.09.): FreeCAD liefert Textzellen mit führendem `'`, der Vergleich Alias ↔ Spalte E meldete deshalb jede Zeile als überschrieben (1731 Fehlalarme statt 9 echter Hinweise).

### 0.4 Plan für den Abgleich (nächste Schritte, in Claude Code)

1. Sicherung der `.FCStd` anlegen. Korrigierte `sp_helfer.py` in den Makroordner.
2. Dokument öffnen, Strg+R, `Param_Export.FCMacro` ausführen. Die drei Dateien ins Arbeitsverzeichnis legen.
3. Auswertung:
   - Überschriebene Zeilen (ab ca. Zeile 1000) rekonstruieren: Für jede betroffene Zeile aus den Makro-Quelltexten (`param_ergaenzen`-Listen und `ueberschreiben`) ermitteln, welcher Alias mit welchem Wert dort stehen sollte. Welche Makros zuletzt liefen, zeigt die Reihenfolge der Abschnitte.
   - Ausdrücke mit fehlendem Alias reparieren (Alias neu anlegen, Wert aus dem Makro).
   - Veraltete Aliase benennen: Stand 2/3 von D10 (`NH_Feder_Hand`, `NH_Feder_Phi`, Mitnehmer-/Anschlagstift, Schale …), D18 Stand 2 (`SD_Rand`, `SD_Steg_*`, `SD_Binder_*` – Achtung: `SD_Y0`, `SD_Luft`, `SD_Rand`, `SD_Schraube_Y2` bestimmen weiterhin den Turm an D03 und müssen bleiben), D08 Stand 1, D05 alte Klemme (`ZM_Klemm_*`, `ZM_Kabel_D/H`), D08 Klappe alte Kanäle (`FK_Kabel_Band`, `FK_Pfad_B`).
   - Werte gegen die gedruckten Teile und die Messungen aus Abschnitt 0.6 prüfen.
   - Ergebnis als Liste (behalten / löschen / Wert prüfen) zur Freigabe vorlegen.
4. Aufräum-Makro schreiben (`Param_Aufraeumen.FCMacro`): baut die Tabelle neu auf – nach Baugruppen sortiert, nur benötigte Parameter, **mit denselben Aliasnamen**, damit alle Objekt-Ausdrücke weiter stimmen. Vorgehen im Makro: alle Inhalte (A–E) und Aliase einlesen, Tabelle leeren, Abschnitte in fester Reihenfolge neu schreiben, erst Zahlen, dann Formeln (Formeln erst eintragen, wenn alle Aliase existieren), danach `recompute` und prüfen, dass kein Objekt Fehlerstatus hat und alle Teile gleiche Bounding Boxes wie vorher haben (Vergleich mit `docs/berichte/Param_Teile.csv`).
5. Makrokette (Abschnitt 5) bereinigen: Welche Makros noch gebraucht werden, welche durch neuere Stände ersetzt sind; veraltete Makros aus dem Makroordner entfernen (archivieren), damit der Export sie nicht mehr mitzählt.
6. Diese Doku mit Tabelle und Modell abgleichen (Abschnitte 3, 5, 7, 8, 9).

**Stand 29.09.:** Schritte 1–5 erledigt, Schritt 4 wartet nur noch auf den Lauf in der GUI.
- Auswertung und Entscheidungen: `docs/berichte/Param_Abgleich.md`.
- Das Dokument ist sauber: kein Objekt mit Fehlerstatus, nur drei verwaiste Hilfsobjekte `d21_*`.
- Von 861 Aliasen werden 759 gebraucht. 102 sind veraltet: alte Stände von D05, D07, D08, D10, D14, D18 und D21 sowie alte Elektronik-Platzhalter.

`Param_Aufraeumen.FCMacro` löscht diese 102 Aliase und die `d21_*`-Objekte. Danach schreibt es die Tabelle in 35 Abschnitten neu:
- **Zeilen 3–5: `Kopf_Pos`, `Greifer_Winkel`, `Niederhalter_Winkel`**;
- dann Gehäuse, Spritze, Toleranzen/Normteile, Kaufteile, Anordnung in X und D01 … D20.

Zuordnung und Quellen:
- Die Aliase werden über ihr Präfix zugeordnet, sonst über ihren bisherigen Abschnitt; Korrekturen stehen beim Teil.
- Spalte D ist vereinheitlicht (erlaubt jetzt auch `fest` für die Versionszähler `FK_/NH_/SD_/ES_Version`).
- Aliasnamen, Werte und Formeln bleiben gleich.

Geprüft auf einer Kopie mit FreeCADCmd:
- Ausdrücke, Werte und Bounding Boxes aller 73 Teile sind unverändert, bei `Kopf_Pos` 0 und `Hub`.
- Ein zweiter Lauf ergibt eine identische Tabelle.
- Danach lief die Makrokette D02_K1, D05 + K1, D07_4, D08_2 + K1 + K2, D09_2, D10 + K1, D12_K1, D18 + D18_3, D20_3. Die Geometrie ist dabei identisch zu derselben Kette auf der unaufgeräumten Kopie.

Wichtig beim Arbeiten mit der Tabelle:
- **Einen Alias nie mit `setAlias(zelle, "")` entfernen.** FreeCAD schreibt dann alle Ausdrücke im Dokument auf die Zelladresse um (`Param.B211`). Zum Umbauen die Tabelle mit `clearAll()` leeren und neu schreiben; das lässt die Ausdrücke unverändert.
- Neue Makros hängen ihre Parameter weiter unten an. `Param_Aufraeumen` kann jederzeit erneut laufen und sortiert sie ein.
- Die Grundmakros `D05_Mitnehmer`, `D08_Antriebskopf_3` und `D18_Modulhalter` legen bei einem erneuten Lauf 16 ihrer alten Werte wieder an. Das ist harmlos; der nächste Lauf von `Param_Aufraeumen` entfernt sie wieder.

Befunde:
- **D08 Stand 3 ist seit 29.09. aktuell.** Der Nutzer hat bestätigt, dass die Servos in Stand 3 sehr gut passen. Die Servomaße stammen jetzt aus dem STEP M90S_ali (u. a. Dom 5,7 statt 2,8, Laschen 1,8 unter der Oberseite, Welle 4,2).
  - Kette: `D08_Antriebskopf_3` → `D08_Korrektur_1` (große Tasche, seit 06.10. ohne Stützklötze) → `D22_Druckpolster` → `D09_Greiferaermchen_4` (seit 29.09. gebogene Arme, siehe Abschnitt 8).
  - `D08_Korrektur_2` ist überholt und archiviert. Sie glich nur das zu kurze Servomodell von Stand 2 aus (Modell 2,3 mm Überstand, gemessen 5); Stand 3 rechnet mit 5,3 mm. Ihre Werte `FK_Servo_Ueber`, `FK_Servo_Luft_X`, `FK_Mulde_Luft` und `FK_Kabel_Austritt_H` löscht `Param_Aufraeumen`.
  - Folgen gegenüber dem Druckstand:
    - Hauptteil D08: Servotaschen 2,9 mm tiefer, Schlüsselloch-Dom, Laschenstufe und Lochabstand 28. Außenmaße gleich.
    - Klappe: 8,5 statt 6 mm dick (`FK_Kabel_T` 6,5), Tasche 6,9 tief, Boden 1,6. Der Kopf wird hinten 2,5 mm länger.
    - Ärmchen D09: Nabenbohrung 1,2 mm tiefer.
    - Alle anderen Teile bleiben unverändert (geprüft).
- D21 ist durch die Stütze in `D02_Korrektur_1` ersetzt. Beide Stand-3-Makros und D21 liegen in `makros/archiv/`.
- Seit längerem gemeldete Überschneidungen (unabhängig vom Aufräumen): D05 mit K_Buchse bei vollem Hub (86 mm³), D05 mit K_Endschalter_links bei leerer Spritze (87 mm³).

### 0.5 Fehlender Weg zur leeren Spritze – gelöst durch das neue Layout (29.09.)

**Lösung (Fahrplan Phase 1, `Hub_Korrektur_2`):** Hub = Spritzenweg 80,8 mm, an beiden Enden 3,1 mm Puffer
(`X_Puffer`) bis zum harten Anschlag. Gehäuse 169 mm, Gewindestange 152 mm aus der 200er (beginnt in der Nabe
des großen Rads), Antriebsrohr 159 mm passt ohne Kürzung (steckt im Kopf 22,5 und im Mitnehmer 1 mm weniger
tief), Mutter 28 mm, Mitnehmerplatte 8 mm, Spritze so nah an der Stirnwand, wie D07 erlaubt. Bronzebuchse mit
dem Bund in einer Tasche der Stirnwand (nicht geklebt), die Nabe von D04 trägt den ganzen Körper, die Hülse
des Mitnehmers endet davor. Endschalter (D20 Stand 6): links 1 mm nach „leer“, rechts kurz vor dem harten
Anschlag. Anschläge im Modell: links Mutter am Stellring und Mitnehmer am Motor, rechts Mutterpaket am
Loslager, Mitnehmerplatte vor D04 und Hülse vor der Buchsennabe – alle bei 3,1 mm. Klemmlängen des Rohrs:
Mitnehmer 11,2 mm, Kopf 21 mm. Beim Fördern steht das Rohr unter Zug; seit Phase 2 hält es an beiden Enden
zusätzlich ein Querstift (M3-Senkkopf in ein Loch Ø3,2 in einer Rohrwand, Abschnitt 8 D05/D08).

Der alte Befund darunter bezieht sich auf das gedruckte 168-mm-Layout.


Symptom: Wagen am linken Anschlag (Mutter am Stellring), die Spritze wird nicht ganz leer, es fehlen knapp 3 mm.

Bekannt:
- Tabelle steht auf dem **168-mm-Layout** (so ist gedruckt): `Mutter_Paket_L` = 30 als Layoutwert (gemessen 27,4 außen zu außen; mit 27,4 würde das Modell auf 165,4 mm schrumpfen und der Mitnehmer bei vollem Hub 1,7 mm in D04 fahren).
- Antriebsrohr: zuerst auf 160,8 mm geschnitten (damals aus dem 165,4-Layout gerechnet), jetzt gemessen **159 mm**. Für das 168-Layout mit `Kolben_Abstand_leer` 35,7 wären 163,4 mm geplant gewesen. Eine kürzere Stange schiebt den Kopf nach links und hilft beim Leerdrücken – sie erklärt den Fehler also nicht.
- Kein Distanzring im Kopf eingebaut (war einmal vorgeschlagen, nicht gedruckt). Stellring: Stahl 8 mm (DIN 705, Ø16).
- Spritze neu gemessen: Zylinderflansch 3,0 dick, Kolbenflansch 2,0 dick, über beide Flansche (leer) 37,1 mm, zugewandte Flächen gemessen ca. 32,6 (schwer zu messen; aus 37,1 − 3 − 2 = 32,1). **Seit 29.09. in `Messwerte`: `Kolben_Abstand_leer` 32,3 (zugewandte Flächen, gemessen), `Flansch_T` 3,0** (vorher 35,7 / 3,2). Folgen im Modell: Kopf, Ärmchen und Stange rücken 3,6 mm nach links, das Modell rechnet die Stange jetzt mit 159,8 mm (eingebaut 159). Der Schlitz von D07 wird 0,2 mm schmaler (gewollt, D07 hatte zu viel Spiel; gedruckt ist er mit 3,2).
- Kopf-Druckfläche im Modell: `Kopf_Flaeche_X`; das Druckteil D08 beginnt 1,5 mm weiter rechts (`FK_X0 = Kopf_Flaeche_X + 1,5`, Platz für ein Polster/Folie). Ohne Polster fehlen dort also 1,5 mm – laut Nutzer fehlt aber sicher mehr.
- Messung am Gerät (Wagen am harten Anschlag): gedruckte Druckfläche des Kopfes 28,6 mm außerhalb der rechten Außenseite des Gehäuses. Erwartet (Modellkette, Stange 159): 26,5 mm. Kolbenflansch der leeren Spritze (Soll aus Messung 37,1): 26,6 mm außerhalb – noch nicht direkt gemessen (Deckel fehlt als Bezug).
- Die Vermutung „Stange ist in einer Klemme gerutscht“ hat der Nutzer geprüft und verworfen.

Nächster Schritt: nach dem Tabellenabgleich die Kette mit den echten Tabellenwerten neu durchrechnen (Festlagerbock → Flansch → Passscheibe → Stellring → Luft → Mutterflansch → Mitnehmer → Schulter → Stange → Kopf; und Gehäuseende → D07 → Zylinderflansch → Kolbenflansch) und gezielt Teilstrecken am Gerät messen (D02 rechte Fläche bis Mitnehmerplatte links, Soll 13,5 am Anschlag; Mitnehmerplatte links bis Kopffläche). Alternativen, falls Weg gebraucht wird: Stellring auf 6 mm schleifen (2 mm), gedruckter Gewinde-Stellring 4 mm in PETG (Tr8×2 innen, M2-Klemmschlitz, als Entwurf vorgeschlagen, nicht gebaut), Polster auf dem Kopf.

Designhinweis (unabhängig vom Problem): Beim Fördern steht die Stange unter **Zug** (Mitnehmer zieht nach links, Kopf drückt den Kolben). Beide Schultern (D05 links vom Stangenende, D08 rechts davon) tragen nur Druck (Aufziehen); die Förderkraft halten allein die Klemmen per Reibung. Die Kommentare in D05/D08 („Beim Fördern drückt das Stangenende auf die Schulter“) sind in dieser Richtung falsch. Umgesetzt 29.09.: Querstift an beiden Enden (Fahrplan Phase 2).

### 0.6 In den claude.ai-Chats seit dem 25.09. entstanden (Ausführung in FreeCAD teils unbestätigt)

| Makro | Inhalt | Status |
|---|---|---|
| `D08_Korrektur_1` | Klappe: eine große Tasche (Rand 1,6, Boden 1,6, Tiefe 4,4) statt Kabelkanälen, Dome um die Schrauben, Stützklötze hinter den Servowellen | gelaufen, gedruckt; Stützklötze kollidierten (siehe Korrektur 2) |
| `D08_Korrektur_2` | Servos stehen eingebaut **5 mm** über die Rückseite des Hauptteils (gemessen, `FK_Servo_Ueber`; Modell rechnete 2,3). Stützklötze entfernt, Servomulden 5,3 tief (Boden 0,7), 5 mm unter das Servoende verlängert (Kabelaustritt) | archiviert 29.09.: durch D08 Stand 3 überholt |
| `D05_Korrektur_1` | Mitnehmer: separater `D05_Klemmdeckel` oben auf der Stange (Trennung auf Stangenachse, Spalt 0,5, beide Hälften genau Stange_D), je 1 × M3 × 12 links/rechts in Einsätze (Klemmlänge nur 12,9 mm im 165,4-Layout bzw. 15,5 im 168-Layout). Kabelweg oben offen: Schulterloch = Stange_Di, Kabelausgang nach vorn 5 mm breit, Kabelraum hinter dem Motor. Hülse hinten bis `ZM_Deckel_Y1` verbreitert (1,2 mm zur Mutterfeder) | geliefert |
| `D10_Korrektur_1` | Gekaufte Schenkelfeder ist **linksgewickelt**: ganzer Niederhalter an `NH_X_Mitte` gespiegelt (Federtasche und Federschlitz links, langer Stift 4 × 20 links, kurzer rechts). Bügel auf der rechten Stirnfläche drucken. Erkennt, ob schon gespiegelt | gelaufen, gedruckt, Feder passt |
| (Niederhalter) | Feder 0,8 mm war zu schwach (ca. 19 Nmm auf der Spritze, 0,7 N). Nutzer: Feder funktioniert jetzt gut – **welche Feder eingebaut ist, in der Tabelle nachtragen** (`NH_Feder_d`, `_Di`, `_n`, `_Max`, `_L`), danach D10 + D10_Korrektur_1 laufen lassen. Bügel lief auf den Stiften schwer: Bügelbohrung Ø4,1 ggf. auf 4,2 aufreiben; Stifte gehören fest in die Wangen, der Bügel dreht auf ihnen | teilweise erledigt |
| `D12_Korrektur_1` | Deckel stützt den Arm von D04 (PETG gab bei > 2 kg auf der Gabel mm-weise nach): Stützblock links am Arm (0,3 Luft), **die beiden M5-Zellschrauben gehen durch die Stütze** (M5 × 20 statt × 12, Senkung so tief, dass die Einschraubtiefe gleich bleibt; alte Länge `DK_ZS_Schraube_L_alt` messen), Deckenverstärkung über D04 bis zur Stirnwand, Rippe an der Rückwand. Nur D12_B ändert sich. Montage: D12_B aufsetzen, Zellschrauben einzeln tauschen, von links durch die offene Hälfte anziehen, dann D12_A. Deckel abnehmen heißt Zellschrauben lösen (danach tarieren/kalibrieren prüfen). Anlagefläche braucht beim Druck Stützmaterial | geliefert |
| `D18_Modulhalter_3` | Neuer Halter für das Step-down-Modul XY-3606, gemessen **63,6 × 27,3 × 1,65**, keine Bohrungen, Lötstellen bis 2,8 mm nur in den äußeren 16 mm. U-Wanne (Boden 3, Wände 2, 1 mm über Platine), Sockel nur in der Mitte, 4 Rastzungen (0,5 mm Übergriff, Dehnung 2,1 %), Platine 1 mm weiter hinten (Wand hinter dem Motorstecker). Turm an D03 unverändert, Schrauben M3 × 10. PETG. Altes `D18_Modulhalter` danach nicht mehr ausführen | geliefert |
| `sp_helfer.py` | Zeilen-Fehler behoben (0.2) | geliefert, im Makroordner ersetzen |
| `Param_Export` | Export für den Abgleich (0.3) | gelaufen, Fehlalarm behoben |

Weitere Entscheidungen und Messungen aus diesen Chats:
- Tabelle bleibt auf dem gedruckten 168-mm-Layout; `Mutter_Paket_L` = 30 als Layoutmaß (gemessen 27,4).
- Die D04-Stütze (D12_Korrektur_1) liegt im 168-Layout bei X 122,6–134,6; die D10-Schrauben (X 118) bleiben von unten zugänglich.
- Stellring vorläufig Stahl 8 mm; `Stellring_B` in der Tabelle **nicht** ändern (verschiebt `Paket_X0` und damit das Layout).

### 0.8 Entscheidungen vom 13.10.2026: Akku, Trägerplatine v2, Bedienfeld mit Ein/Aus

Herleitung, Varianten und Bilder: `docs/Vorschlag_Akku_Platine_Bedienfeld.md`. Umgesetzt und auf einer Kopie von
`Spritzenpumpe_Neuaufbau.FCStd` sowie im kompletten Neuaufbau getestet (alle Prüfungen ok, keine Überschneidungen).
Die Hauptdatei ist unverändert. Der Nutzer kann alle betroffenen Teile neu drucken.

| Thema | Entscheidung | Grund | Umgesetzt in |
|---|---|---|---|
| Platz des Akkus | LiPo 3S 1100 mAh (105 × 20 × 17, 73 g) längs in X in der Bucht über Motor, D02 und Mitnehmer, wo vorher das Step-down-Modul lag: X 14–119, Y 46–66, Z 56–73 | Größter freier Raum im Gehäuse (lichte Höhe 22–26 mm). Unter der Mulde rollt die Servo-Kabelschlaufe, über der Platine wäre er bei jeder Arbeit an der Elektronik im Weg | `D18_Akkuhalter`, `Messwerte` (`AK_L/B/H`) |
| Akkuhalter | Wanne aus PETG auf dem vorhandenen Turm von D03 (2 × M3 × 10), Klettpad und 0,5 mm Schaumstoff unter dem Akku, Schlitz links für die Leitungen | D03 bleibt unverändert; der Halter wandert beim Riemenspannen mit dem Motor | `D18_Akkuhalter` (D18 Stand 4, ersetzt `D18_Modulhalter_3`) |
| Step-down-Modul | entfällt, 5 V kommen vom TPS54302 auf der Platine | Platine v2 | `D18_Akkuhalter` entfernt Halter und `K_StepDown` |
| Zellschrauben und Deckel (F2) | Die Stütze in D12_B ist ein reiner Anschlag (0,3 Luft zum Arm). Die Zellschrauben sind wieder M5 × 12 nur durch den Arm, ihre Köpfe sitzen in nach unten offenen Taschen der Stütze | Der Akku liegt im Werkzeugweg, über den die M5 × 20 bisher durch die Stütze angezogen wurden. Gewinn: D12_B lässt sich ohne Werkzeug abnehmen, kein Nachtarieren. Die Stütze fängt den Arm beim Fördern weiter ab; die Verspannung beim Aufziehen (kleine Kräfte) entfällt | `D12_Korrektur_1` Stand 2, Kaufteil `K_Zellschrauben` |
| Ein/Aus | Taste im Bedienfeld für den Taster-Controller LTC2955 (kurzer Druck: Abfrage durch die Firmware, 5,3 s: aus ohne Firmware). Entwurf B: großer Taster 12 × 12 oben rechts über Start/Stopp, Kappe in einer Mulde Ø12 × 1 versenkt (Symbol 0,4 mm hinter der Front) | Nicht versehentlich drückbar; bei zwei gleich großen Tasten übereinander unterscheidet die Mulde Ein/Aus von Start/Stopp | `D14_D16_Bedienfeld_5`, `D16_Kappe_8_ein` |
| Ein/Aus-Symbol | ⏻ mit 1 mm Strichbreite (zwei Linien der 0,4-mm-Düse), Lücken 0,9 mm, 0,6 mm erhaben (Mehrfarbdruck) | Der Slicer darf nichts weglassen (wie beim Spritzensymbol geschehen) | `D14_D16_Bedienfeld_5` (`TK_Ein_Sym_*`), `Farben` |
| LED | in die freie Ecke oben links im Steuerkreuz (X 75,5, W 29,6) | Ihr bisheriger Platz ist jetzt Ein/Aus | `D14_D16_Bedienfeld_5` |
| Tastenträger | größer, 8 Dome am Rand (je 4 oben und unten, auch neben Start/Stopp und Ein/Aus) mit M2 × 10 Flachkopf, Längsrippe hinten | Der Träger hing rechts frei und bog sich bei Start/Stopp nach hinten (docs/todo.txt) | `D14_D16_Bedienfeld_5` |
| Wippschalter | entfällt; die Rückblende hat keinen Schalterausschnitt mehr, Typenschild „15 V ⎓ 2,4 A“ | Ein und aus schaltet der LTC2955; Netzteil Mean Well GSM36E15 | `D15_Rueckwand` Stand 4, `Gehaeuse_Gestaltung`, `Kaufteile_Elektronik` |
| Platine v2: Umriss | (Stand 13.10., überholt seit dem Flachpult: Abschnitt 8 und Anleitung 10, 3.3) bis 111 × 53,5 mm (5688 mm², seit 14.10. mit der Ecke hinten links; vorher 5471 mm²) auf den 4 vorhandenen Domen von D01 (M3). Höhenzonen über der Platine: vorn bis 19 mm, Mitte bis 40 mm, Streifen 103,5 × 14 mm unter dem Mitnehmer bis 17,4 mm (seit `D05_Korrektur_2`, vorher 5,4 mm nur SMD). Gasse Y 38,5–43,5 für die Servoschlaufe flach halten | Mehr Platz zum Routen, D01 bleibt | `pcb/Platine_v2_Umriss.dxf`, `pcb/Platine_v2_Zonen.dxf` (noch kein Platzhalter im CAD, D17 bleibt bis zum Layout im Modell) |
| Pico | seit 26.10.2026 direkt auf normalen 2,5-mm-Stiftleisten gelötet (`Pico_Buchse_H = 0`, `Pico_Stift_K = 2,5 mm`, `Pico_Z0 = 13,3 mm`; vorher 8,4-mm-Buchsenleisten). USB-Fassung im rechten Unterteil (`D11_Unterteil_B`) folgt per Formel (`GG_USB_Z = 14,3 mm`), der 1,6-mm-Wannenboden von D18 läuft mit 8,0 mm Luft geschlossen über der USB-Buchse durch | Flachere Bauhöhe, volle Bodenstärke der Akkuwanne über dem Pico | umgesetzt 26.10.2026 |
| Kabelschutz zwischen Platine und Mitnehmer | erst Ideen, nicht unbedingt gedruckt. Empfehlung: Trennwand aus 0,5-mm-Folie bei Y ≈ 43, Servoschlaufe auf einem Folien- oder Federstahlrücken, feste Bündel sichern (Kabel auf Länge, Stecker mit Abgang nach vorn) | Kein Kabel darf unter den Mitnehmer (seit `D05_Korrektur_2` 18,4 mm über der Platine, die Servoschlaufe könnte darunter wandern: Trennwand wird wichtiger) oder in seinen Weg geraten | offen, Ideen im Vorschlag (Abschnitt 8) |

### 0.9 Trägerplatine v2: Stand 13.10.2026

| Was | Stand | Datei |
|---|---|---|
| Konzept, Rechnungen, Stückliste, Checkliste | aktuell, maßgeblich | `pcb/Plan_Carrier_v2.md` |
| Kurzfassung der Entscheidungen | aktuell | `pcb/DESIGN_DECISIONS.md` |
| Schaltplan (9 Blätter, 214 Bauteile mit Testpunkten) | fertig, ERC ohne Fehler; Anleitung 11 (ein Summer, 3 × 2200 µF) umgesetzt und geprüft 13.10.; Anleitung 12 (Review-Korrekturen) umgesetzt und geprüft 15.10., F8 in der Leiterplatte offen | `pcb/pump_carrier_pcb/` |
| Zeichenschritte | 1–9, 11 und 12 erledigt | `pcb/alt/`, `pcb/anleitungen/` |
| Schalter Endschalter / Flansch | Endschalter an C–NC, Flanschschalter an C–NO (ausfallsicher, festgelegt 15.10.); Flansch noch von NC auf NO umlöten, dann Firmware `FLANGE_ACTIVE_HIGH = false` | `pcb/Plan_Carrier_v2.md` 3.12 |
| Unabhängige Prüfung | alles umgesetzt | `pcb/berichte/Pruefung_Schaltplan_v2_2026-10-13.md` |
| Teile zum Selbstlöten und Zubehör | aktuell | `pcb/Einkaufsliste_Handbestueckung.md` |
| LCSC-Felder, JLC-Abfrage | Skripte | `pcb/tools/lcsc_eintragen.py`, `pcb/tools/jlc_teile.py` |
| Layout | Neustart nach `pcb/anleitungen/Anleitung_10_Layout_Start.md`, **4 Lagen** (Economic PCBA möglich); Umriss und Höhenzonen als DXF | `pcb/Platine_v2_Umriss.dxf`, `pcb/Platine_v2_Zonen.dxf` |

Nächste Schritte: Layout (Anleitung folgt), Bestellung. Firmware auf v2
umstellen (TCA9555, INA226, FRAM, LTC2955, Watchdog, BTT TMC2209): Plan Abschnitt 4. Die Pinbelegung in Abschnitt 4
unten ist der Stand v1; für v2 gilt Plan 3.12.

### 0.7 Arbeitsweise in Claude Code

- Arbeitsordner = FreeCAD-Makroordner (oder ein Repo, das dorthin verlinkt ist): alle Makros, `sp_helfer.py`, diese Doku, die Export-Dateien.
- Makros testen: **auf einer Kopie** der `.FCStd` mit `FreeCADCmd` (headless) ausführen, z. B. ein kleines Python-Skript, das `App.openDocument(kopie)` macht und das Makro per `exec` startet; Konsolenausgabe (ok / ZU KNAPP / ÜBERSCHNEIDUNG) auswerten. Das Original nie ungefragt verändern.
- In claude.ai wurde ohne FreeCAD mit einer Nachbildung getestet (Mock-Modul `FreeCAD` mit Ausdrucksauswertung + cadquery/OCP für die Geometrie). Das reichte für Box/Zylinder/Kegel/Prisma-Makros, nicht für D10 (Part-Formen im Makro). Mit FreeCADCmd ist das nicht mehr nötig.
- Sprache: Deutsch. Stil der Makros beibehalten (Kopfkommentar mit Zweck, Montage, Druck, Reihenfolge; Prüfungen am Ende).
- **Testlauf zum Ansehen (seit 15.10.2026):** Nach jedem kompletten Neuaufbau mit `FreeCADCmd` (`aufbau_test.py`) legt
  Claude das Ergebnis als `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` in den Hauptordner (ersetzt den vorigen Testlauf;
  `Spritzenpumpe_Neuaufbau.FCStd` bleibt der Lauf von `Aufbau_Alles` in der GUI). So lässt sich der Stand in FreeCAD
  öffnen, ohne ihn selbst neu zu bauen. Die Datei ist ohne GUI gespeichert: Die Sichtbarkeit stimmt
  (Makros setzen sie über `H._sichtbar`), Farben und matte Oberflächen setzt nach dem Öffnen das Makro `Farben`.
  Die Hauptdatei `Spritzenpumpe_Aufbau.FCStd` bleibt unberührt.

## 1. Ziel und Stand

Eine vorhandene, offene Labor-Spritzenpumpe (NEMA17, Gewindestange, Rundstangen, gedruckter Schlitten, LCD) wird neu aufgebaut: kompaktes Gehäuse wie bei kommerziellen Perfusoren und automatisches Einspannen der Spritze. Die Erkennung über das Motorsignal (StallGuard, Gegen-EMK) war unzuverlässig; stattdessen misst eine Wägezelle die Kraft am Zylinderflansch.

- Spritze: B. Braun Original Perfusor 50 ml, alle Werte gemessen (`Messwerte.FCMacro`): Zylinder Ø30,7, Zylinderflansch 3,0 × 50 × 35, Kolbenflansch Ø30 × 2,0, Flansche leer 32,3 auseinander (zugewandte Flächen), Kolbenstange 26,15 breit (Kreuzrippen), ab dem Kolbenflansch 9 mm lang höchstens 22 (dort greifen die Ärmchen, Finger 0,5–4 mm hinter dem Flansch), Zylinderflansch bis Konusschulter 124. 50 ml = 80,8 mm Hub, daraus Zylinder innen 28,07.
- Erster Prototyp: PLA und PETG (tragende Teile) auf Bambu Lab P2S (0,4-mm-Düse, Bauraum 256 × 256 × 256 mm).
- CAD: FreeCAD 1.1.x, ein Dokument für alle Teile, bewegliche Teile sind beweglich.
- Im Dokument: D01–D05, D07–D12 (D11/D12 zusätzlich als Hälften A/B für den Seitendruck), D14–D21 (D21 Festlagerstütze: Makro nicht im claude.ai-Projekt), Kaufteile (STEP-Modelle Elektronik), Toleranzprobe (gedruckt, ausgewertet).
- Viele Teile sind gedruckt und montiert (u. a. D02, D04 in PETG, D05, D07, D08, D10). Stand der Korrekturen: Abschnitt 0.6.
- D06 Stirnwand-Einsatz entfällt: Die Bronzebuchse sitzt in D04.

Artefakte (claude.ai):
- 3D-Entwurf 2 verfeinert (Konzeptstand, Maße überholt): https://claude.ai/artifact/KHQQ9yFaz78gYsmiDNZKFj
- **Bauhandbuch (30.09.2026)**: Teileliste, Verkabelung mit Pinbelegung, Zusammenbau, Inbetriebnahme: https://claude.ai/artifact/XVEAKDGejYUx25MLCA4RVF, lokal `Handbuch/index.html` (Bilder aus dem Modell gerendert)
- Teile-Checkliste mit Bestellstatus und Pinbelegung (älterer Stand, Pico statt Pico 2 W): https://claude.ai/artifact/GpXUknjtmouik6yjGbYn4k
- Älterer Entwurf 1 (3D): https://claude.ai/artifact/E1GRtdK9UiyWqzeowY4nov
- Zeichnungsblatt Frontmodul Entwurf 1: https://claude.ai/artifact/1C9fCM3Vmrc9jdNrKnFBuN

## 2. Konzept

**Gehäuse:** 169 × 100 × 80 mm (L × T × H). Unterschale D11 und Deckel D12, Trennfuge bei Z = 28 (abgesenkt von 40, damit Front- und Rückblende 42 mm Höhe bekommen) mit Falz (Feder innen an der Unterschale). In der rechten Stirnwand hat die Unterschale eine Zunge bis zur Stangenachse: Die Buchse sitzt weiter in einer geteilten Durchführung. Befestigung des Deckels an drei Punkten: vorn links M3 × 16 von unten durch die Säule der Unterschale in einen Gewindeeinsatz im Eckblock des Deckels; vorn rechts M3 × 8 Senkkopf waagerecht durch die Stirnwand in eine hohe Säule der Unterschale (bis 1 mm unter D07; ein Dom im Deckel unter D07 wäre nicht montierbar); hinten rechts M3 × 8 Senkkopf waagerecht durch die Stirnwand und ein Distanzpolster in D04. Hinten halten zwei Rastzungen (D12_A hinten links, D12_B hinten rechts), an der linken Stirnwand zwei Rastnasen in Nut und Feder (`D11_D12_Ecken_Rastnase`, Stand 06.10.). In der rechten Stirnwand sitzen die BOOTSEL-Taste (im Deckel, `D12_Bootsel_Taste`) und die enge Micro-USB-Fassung (in der Unterschale, `D11_Korrektur_2`, Spritzwasserschutz). Gedruckt wird das Gehäuse in Hälften (Fuge X 84,5, Überlappung 6 mm, `D11_D12_Halbe_3`); die Deckelhälften sind über zwei Schwalbenschwänze mit Rasthaken verbunden (`D12_Fuge_Schwalbe`) und einzeln abnehmbar. Seit 13.10. geht das ohne Werkzeug: Die Stütze für D04 in D12_B liegt nur noch am Arm an, die Zellschrauben bleiben drin (0.8).

**Front seit Stand 4 (29.09.):** Zwischen einer schmalen linken Wange (X 0–12) und dem Turm über Wägezelle und Flanschgabel (ab X 140) ist die Front geneigt: Das Band der Unterschale steht senkrecht bis zum Knick Z 39, darüber liegt das Bedienfeld D14 um 25° nach hinten gekippt bis unter die Muldenschale, die oben die Lippe der Mulde bildet (vorn 11 mm unter der Spritzenachse). Auf dem Bedienfeld: links das 1,69"-Display, daneben ein 2-zeiliges Steuerkreuz wie beim Perfusor Space (▲ oben, ▼ unten, ◀ ▶ auf halber Höhe), rechts unten OK und Start/Stopp, oben Spritze und (seit 13.10.) die versenkte Ein/Aus-Taste; die Duo-LED sitzt seitdem oben links im Kreuz. Alle 8 Taster 12 × 12 mit Kappen D16 und erhabenen Symbolen; der Tastenträger ist am Rand 8-fach verschraubt. Das Bedienfeld steht mit einer Nut auf der Feder des Bands und bleibt beim Abheben des Deckels mit seinen Kabeln bei der Unterschale; der Deckel fängt es beim Aufsetzen (Wangen vor den seitlichen Zungen, Muldenschale über der Oberkante). Die Rückblende D15 (Hohlbuchse; der Wippschalter entfällt seit 13.10.) bleibt ein Einschub wie bisher: Sie fährt von unten in eine Nut im Deckel und steht auf der Unterschale. Das Gehäuse steht auf vier Gummifüßen.

**Energie seit 13.10. (Trägerplatine v2, `pcb/Plan_Carrier_v2.md`):** Netzteil 15 V / 2,4 A an der Hohlbuchse der Rückblende, LiPo 3S 1100 mAh im Akkuhalter D18 oben hinten über Motor und Mitnehmer, Laden, BMS und Ein/Aus (LTC2955 mit der Taste im Bedienfeld) auf der Trägerplatine. Sie ersetzt D17 und liegt wie dieser auf den Domen der Grundplatte, ist aber größer (bis 111 × 53,5 mm, ein flacher Streifen reicht unter den Mitnehmer). Akku- und Netzteilkabel kommen rechts neben dem Motor vor dem Mitnehmer zur Platine herunter.

**Spritze:** liegt oben in einer Mulde, Nadel links. Der Zylinderflansch fällt in einen Schlitz und wird innen von der Flanschgabel D07 gefasst. Der Antriebskopf fährt rechts aus dem Gehäuse, wie bei handelsüblichen Perfusoren.

**Kraftmessung:** Die Flanschgabel D07 fasst den Zylinderflansch von beiden Seiten und sitzt nur am freien (vorderen) Ende einer quer liegenden Biegebalken-Wägezelle (80 × 12,7 × 12,7, 10 oder 20 kg). Das feste (hintere) Ende sitzt in D04. Gemessen werden Druck (Fördern, Okklusion) und Zug (Aufziehen). Die Gabel berührt nur Zelle und Flansch (kein Kraftnebenschluss), das Gewicht der Spritze trägt die Mulde.

**Antrieb:** NEMA17 (29 mm) → GT2 20 Z auf 40 Z (1:2), Riemen 160 mm → Trapezspindel Tr8×2 (selbsthemmend) mit Anti-Backlash-Mutter → Mitnehmer D05 auf Linearschiene MGN12H → hohles Edelstahlrohr Ø12 × 1 → durch eine Bronze-Flanschbuchse in D04 und die Stirnwand → Antriebskopf außen. Festlager links (zwei F608ZZ, Flansche außen, Stellring), Loslager rechts (ein F608ZZ in D04, Flansch rechts in Senkung). Alle Kraft- und Führungsteile sitzen auf der Grundplatte D01 (jetzt PLA 4 mm, später Alu 4 mm mit gleichen Bohrungen). Die Grundplatte lässt sich mit der ganzen Mechanik aus der Unterschale heben.

**Antriebskopf D08 (Stand 3 + Korrektur 1):** Hauptteil mit Druckfläche (1,5 mm Platz für ein Polster), zwei Micro-Servos MG90S verdeckt hinter der Kopfwand, abnehmbare Klappe hinten mit einer großen Tasche als Kabelraum (Kondensator 470 µF lose darin), Klemmdeckel unter der Stange. Die Greiferärmchen D09 sitzen direkt auf den Servowellen; seit Stand 4 sind es lange, gebogene Arme wie beim Perfusor Space, die den Kolbenflansch am Rand umfassen (je 120°, diagonal: vorn über die Oberseite, hinten unter der Unterseite). Servokabel (5 V, GND, 2 Signale) laufen durch das Rohr in den Mitnehmer und von dort in einer rollenden Kabelschlaufe zur Trägerplatine.

**Niederhalter D10 (Version 4 + Korrektur 1):** Bügel mit Kralle, die nur oben auf dem Zylinder liegt (ohne Spritze fällt sie in die Mulde bis zum Leer-Anschlag), Grifflippe vorn, verdeckte Anschläge (Nut in der Nabe, Zahn in der Wiege). Drehachse 27,5 mm hinter und 10 mm über der Spritzenachse auf zwei Stiften Ø4, fest in den Wangen des Lagerbocks eingeklebt, der Bügel dreht darauf. Schenkelfeder koaxial auf dem langen Stift in einer Tasche im Bügel; seit `D10_Korrektur_1` ist alles gespiegelt: **Feder linksgewickelt, Federseite links** (langer Stift 4 × 20 links, kurzer 4 × 12 rechts). Die Feder drückt den Bügel immer nach unten. Lagerbock als geschlossener Block auf der Deckeloberfläche (Z 80), 2 × M3 × 8 von unten durch den Deckel. Die Stellung des Bügels wird seit 01.10.2026 nicht gemessen (Hall-Sensor entfällt vorerst, siehe Abschnitt 4); Magnettasche in der Nabe und Hall-Tasche im Lagerbock bleiben im Modell, Magnet und Sensor werden nicht eingebaut.

**Ablauf Einspannen (Taste „Spritze“):** Ärmchen öffnen → Kopf fährt an den Kolben, bis die Wägezelle Kontakt meldet (erst schnell, dann langsam) → Ärmchen schließen → Vorspannung aufbauen. Lösen: Ärmchen öffnen, Kopf fährt ein Stück zurück. Tarieren nach dem Einlegen und Schließen des Niederhalters. Weitere Sensoren: Flanschschalter in der Gabel, Endschalter links und rechts (rechts = Referenz).

## 3. Kaufteile und Maße

| Teil | Maße (Quelle) |
|---|---|
| Flanschlager F608ZZ (3×, vorhanden) | 8 × 22 × 7, Flansch Ø25 × 1,5 (gemessen 24,97 × 1,47) |
| Linearführung MGN12H | Schiene 150 mm, 12 × 8, Lochraster 25, Loch 3,5 / Senkung 6 × 4,5, erstes Loch 12,5 vom Ende; Wagen 45,4 × 27, Höhe gesamt 13, Luft unten 3, Löcher M3 × 3,5 im Raster 20 × 20 (Datenblatt). Reicht auch für Hub 82 (Wagen 1,3 mm vor dem Schienenende) |
| Gewindestange Tr8×2 | eingängig, Steigung 2. Neues Layout: **152 mm aus der 200er** schneiden (`Spindel_L`), links beginnt sie in der Nabe des großen Rads (Madenschraube 3,5 mm vom Festlager, 3 mm überdeckt). Schnittende anfasen |
| Anti-Backlash-Mutter | Mutter 1: Flansch Ø22, Lochkreis 16, 4 × Ø3,5, Länge 15; Mutter 2: Bund Ø14, Länge 15; Feder Ø12 × 34 (Datenblatt). **Paket eingebaut auf der Spindel 28 mm**, Flansch Mutter 1 und Mutter 2 je 4 mm (gemessen). Körper-Ø: Platzhalter. Flanschlöcher mit 90°-Senker auf ca. Ø6,5 ansenken, **Senkkopfschrauben** (links nur 1 mm Luft zum Stellring) |
| Riemenrad 40 Z | Bohrung 8, Bord Ø27,5, Verzahnung Ø25 × 7, Nabe Ø16, gesamt 17, 2 × M4 (Datenblatt) |
| Riemenrad 20 Z | Bohrung 5, bestellt; Maße Platzhalter (typisch 16 breit, Verzahnung 7, Bord Ø16, Nabe Ø13) |
| Riemen GT2 | 160 mm geschlossen, 6 mm breit |
| Motor NEMA17 (vorhanden) | 42,3 × 42,3 × 29 (gemessen 42,25 / 28,92), Bund Ø22 (21,95), Welle Ø5 × 20, Lochabstand 31, Stecker oben 16 × 9. **Seit 29.10.2026 eingebaut:** Pancake 23 mm, 1 A, 17 Ncm (STEPPERONLINE, vermutlich 17HE08-1004S); im CAD seit 27.11. `Motor_L` 23 (`Messwerte`), der Mitnehmer rechnet weiter mit 29 (`ZM_Motor_X`, wie gedruckt) |
| Wägezelle | 80 × 12,7 × 12,7 (gemessen), Gewinde M5; Löcher 5 und 20 mm vom Ende (Probe ok, 30.09.). Zellschrauben M5 × 12 ISO 4762 nur durch den Arm von D04 (seit 13.10.; vorher M5 × 20 durch die Deckelstütze) |
| Bronze-Flanschbuchse | innen 12, außen 16, Bund Ø20 × 2, Länge 12 (gemessen). Bund in einer Tasche der Stirnwand (hält axial), nicht geklebt |
| Antriebsrohr | Ø12 × 1 Edelstahl, **159 mm** (gemessen). Passt im neuen Layout genau (`Stange_L` 159) |
| Stellring 8 mm | Stahl DIN 705, gemessen Ø16,5 × 8 (eingebaut) |
| Passscheiben 8 mm | 2 ×, z. B. 8 × 14 × 0,5 |
| Servos | 2 × MG90S, Maße aus dem STEP M90S_ali (D08 Stand 3): Gehäuse 22,7 × 12,2 × 22,8, Schlüsselloch-Dom Ø12 × 5,7, Laschen 1,8 unter der Oberseite, Lochabstand 28, Welle 4,2 lang, Kabel an der Stirnseite. Im Kopf stehen sie 5,3 mm in die Klappe (mit Stand 2 gemessen 5, damals blockiert durch die zu flache Domtasche). Stecker abschneiden |
| Kondensator | 470 µF, Ø10 × 16 (Probe ok, 30.09.), im Antriebskopf |
| Flanschschalter | Mikroschalter WK1-04A, gemessen 12,85 × 5,8 × 6,05, Hebel 3,65 breit, Lochabstand 6,5. In D07 mit 2 × M2 × 8 mit flachem Kopf (siehe Schrauben) |
| Niederhalter-Stifte | Bleiben Ø4 × 20 und Ø4 × 12 (Vorgabe). Mit zwei Federn führt der lange Stift nur noch ca. 3,4 mm im Bügel (Axialluft Federseite 0,5, Stift 0,4 mm tiefer in der Wange, 3,6 mm eingeklebt). Zylinderstift Edelstahl Ø4 × 20 (links, trägt die Feder) und Ø4 × 12 (rechts), in den Wangen eingeklebt (nach D10_Korrektur_1) |
| Niederhalter-Magnet | Ø6 × 3, **diametral** magnetisiert. Seit 01.10.2026 nicht eingebaut (Hall-Sensor entfällt vorerst) |
| Niederhalter-Feder | seit 30.09. **zwei gleiche linksgewickelte Federn** hintereinander in der Federtasche (`NH_Feder_Anzahl` 2). Daten der eingebauten Feder (Draht, Innen-Ø, Windungen) noch nachtragen, in der Tabelle stehen die der ersten. Erste Feder: Draht 0,8, innen 6, 5 Windungen, 90°, **linksgewickelt**, zu schwach. Jetzt stärkere Feder eingebaut, Daten in der Tabelle nachtragen (Empfehlung war 1,2 × Di 6, 5 Windungen, linksgewickelt, ca. 3 N auf dem Zylinder) |
| Hall-Sensor | **Entfällt vorerst (01.10.2026):** A3144 ging nicht (mind. 4,5 V, 25–45 mT), DRV5055A1 schwer erhältlich, MC-38 passt nicht und wäre zu ungenau. Frühere Planung: DRV5055A1, flaches TO-92, gemessen 4 breit × 1,5 dick × 3 hoch, 3 Beinchen 14,5 lang (werden gekürzt). Tasche in D10 seit 30.09. danach (4,1 × 1,6) |
| Gummifüße | 4 × selbstklebend, Platzhalter Ø12 × 5; müssen höher sein als die M3-Köpfe unter dem Boden (3 mm), also mindestens 4 mm hoch |
| Gewindeeinsätze M3 | Bohrung Ø3,9, Tiefe 6,5 |
| Taster (8×, seit 13.10. mit Ein/Aus) | 12 × 12, Gehäuse 3,3 hoch, Vierkant-Stößel 3,8 × 3,8 steht 4 mm über (gemessen 30.09., zusammen 7,3), Beinchen 12,5 × 5, 3,5 lang (Datenblatt); Kappen D16 gedruckt (Ø9), Sitz 2,5 tief auf dem Stößel |
| Dioden (6×, optional) | 1N4148 in der Tastenmatrix |
| Duo-LED 3 mm rot/grün | Kopf Ø3 × 5,5 ohne Kragen (gemessen 30.09.), 3 Beinchen zusammen ca. 6 breit (Abstand 2,54), 27 lang, auf ca. 5 mm kürzen. Sitzt mit der Kuppe am engen Loch vorn (Ø2,6) im Bedienfeld, hinten mit einem Tropfen Kleber sichern |
| Display 1,69" ST7789V2 | STEP `ST7789V2.stp` (Solid Edge): Platine 31 × 47,7 × 1,0, 4 Löcher Ø2,1 (Lötaugen Ø3,1) bei 2,5/28,5 × 2,35/45,35; Displaykörper 37,3 × 30 × 1,8 mit Ecken R5, Sichtfläche 33,8 × 30 (R5 / R1,5), dahinter abgesetzter Rand und Flexkabel; Stiftleiste 8-polig, kurze Enden 2 mm vor der Platine (0,2 mm vor dem Glas). Um 180° gedreht eingebaut (Stiftleiste rechts) |
| Wippschalter | **entfällt seit 13.10.2026**: Ein/Aus über die Taste im Bedienfeld und den LTC2955 auf der Trägerplatine v2 |
| Akku | seit 27.11.2026 LiPo 3S **61 × 26,6 × 21,5** (Angabe des Nutzers, `Messwerte`), Leitungen längs aus einem Ende, je eine an jeder Seite; eingerastet in der Akkuwanne D18 Stand 6 (Haltenase links, Rastzunge rechts). Kapazität noch nachtragen. 2 NTC mit Kapton aufkleben (oben oder seitlich, unter dem Akku sind nur 0,5 mm). Bis 27.11.: Gens ace 3S 1100 mAh 25C, 105 × 20 × 17, 73 g |
| Netzteil | Mean Well GSM36E15-P1J, 15 V / 2,4 A, Hohlstecker 5,5/2,1 an der DC-Buchse in D15 (Trägerplatine v2, `pcb/Plan_Carrier_v2.md`) |
| DC-Buchse 5,5 × 2,1 | gemessen: Gewinde Ø7,75 × 5,5 bis ganz vorn, Körper Ø11 (dickste Stelle direkt hinter dem Gewinde), Länge 15,4 ohne / 21,2 mit Lötkontakten, Kontakte 8,5 breit, Mutter 9,7 (Kante zu Kante) × 2. Von innen eingesetzt, Mutter außen; Bohrung Ø8,15, Gewinde steht 1 mm über die Mutter (D15 Stand 3). Das STEP-Modell ist ungenau und wird nicht mehr verwendet |
| Step-down XY-3606 (**entfällt mit Platine v2**, 5 V aus dem TPS54302) | DC-DC 9–36 V → 5 V, Platine **63,6 × 27,3 × 1,65** (gemessen), keine Bohrungen, Lötstellen unten bis 2,8 mm in den äußeren 16 mm, Höhe ab Lötstellen 13; gehalten von D18 Stand 3 (Rastzungen) |
| Endschalter | Mikroschalter 20 × 6,5 × 9,5 mit Rollenhebel (links), rechts ohne Hebel als Stößelschalter (D20). Nur Not-Aus: Das Förderende der Spritze erkennt die Wägezelle. Auslösepunkte im Modell passen (Nutzer 30.09.); Lochabstand 9,5 und Loch Ø2,2 sind noch Platzhalter |

Schrauben (M3, wenn nicht anders angegeben):

| Wo | Schrauben |
|---|---|
| Grundplatte in Unterschale | 6 × M3 × 6 Zylinderkopf von unten, Muttern oben in der Grundplatte |
| Deckel an Unterschale vorn links | 1 × M3 × 16 ISO 4762 von unten, Einsatz im Deckel |
| Schiene, D04, D03 auf Grundplatte | von oben, Muttern unten in der Grundplatte; Freilöcher im Boden, Länge unkritisch |
| D02 Festlagerbock auf Grundplatte | 2 × M3 × 10 Senkkopf ISO 10642 von oben im Fuß (seit 14.10.), dazu seit 19.10. 1 × M3 × 12 Senkkopf von unten durch den Sockel direkt ins Bein der Stütze (Kernloch Ø2,5) |
| Schienenstopper D19 links | 1 × M3 × 14 statt der ersten kurzen Schienenschraube (Kopf auf der Deckplatte) |
| D05 auf Wagen | 3 × M3 × 6 Zylinderkopf (viertes Wagenloch frei) |
| Mutterflansch an D05 | 4 × M3 × 8 Senkkopf ISO 10642 in Einsätze |
| Stangenklemme D05 | Stand 1: 2 × M3 × 20, Muttern von vorn. Mit D05_Korrektur_1: Klemmdeckel, 2 × M3 × 12 von oben in Einsätze. Seit D05_Korrektur_4: 3 × M3 × 10 Zylinderkopf (ISO 4762) in Einsätze, 4 TPU-Polster |
| Querstift D05 / D08 | D05 entfällt seit D05_Korrektur_4 (nie eingebaut); D08 entfällt seit D08_Korrektur_3 (`FK_Querstift` 1 schaltet ihn wieder ein): M3 × 5 Senkkopf ISO 10642, selbstschneidend (Kernloch 2,5), Rohrloch Ø3,2 nur in einer Wand |
| D08 Klappe / Klemmdeckel | 5 × M3 × 10 / 4 × M3 × 12 Zylinderkopf in Einsätze (seit D08_Korrektur_3 Einsatz bündig mit der um 0,25 höheren Unterseite des Kopfs) |
| D07 an Zelle | 2 × M5 × 12, von rechts, versenkt |
| Flanschschalter in D07 | 2 × M2 × 8 mit **flachem Kopf** (vorhanden, gemessen 1,8 hoch, Ø3,5) von rechts, gewindeformend. Kopf liegt außen auf der Gabel (keine Senkung, rechts ist nur 1,1 mm Wand) und reicht 0,8 mm in die Stirnwand: Nut innen im Deckel, nach unten offen |
| Endschalter links (in D02) | 2 × M2 × 10 mit flachem Kopf (dieselben wie am Flanschschalter, 1,8 × Ø3,5) von hinten durch die Langlöcher und den Schalter in die Klemmplatte D20_Klemmplatte (gewindeformend, 1,85 mm Gewinde); verstellbar ±1,5 mm. Kopf 0,3 in D02 versenkt, 1,5 über: Nut innen in der Rückwand der Unterschale, nach oben offen |
| Endschalter rechts (in D04) | 2 × M2 × 8 Linsenkopf von vorn (Tunnelseite), gewindeformend |
| Wägezelle an D04 | 2 × M5 × 12 ISO 4762 von links durch den Arm (seit 13.10. wieder ohne Deckelstütze, Köpfe in Taschen der Stütze) |
| D18 Akkuwanne (Flachpult) | 2 × M2 × 12 mit flachem Kopf (1,8 × Ø3,5) von unten durch den Sockel in die Füße (Kernloch Ø1,8); der Akku rastet ohne Schrauben ein (bis 13.10.: Akkuhalter mit 2 × M3 × 10 am Turm von D03) |
| D10 Lagerbock | 2 × M3 × 8 von unten durch den Deckel |
| Deckel (seit 21.10.2026, Flachpult) | 5 × M3 × 8 ISO 10642 (Senkkopf) waagerecht in Gewindeeinsätze M3: vorn links/rechts durch die Stirnwände in die Verdickungen der Pultsäulen (Unterteil A/B), hinten links durch die Rückwand in den Turm auf D02, hinten Mitte rechts (X 141, gespiegelt dazu) durch die Rückwand in einen Einsatz im Steg von D04, hinten rechts durch die Stirnwand in den Einsatz von D04 (`ZB_Deckel_Y/Z`). Gewinde im Einsatz 4,5–5,4 mm; nicht länger als 8 (hinten rechts sonst zu tief) |
| Tastenträger D14 | 8 × M2 × 10 mit flachem Kopf (1,8 × Ø3,5) von hinten, direkt ins Plastik (Dome am Rand, Stand 5) |
| Display an D14 | seit 28.10.2026: 4 Zapfen Ø1,8 des Pults zentrieren die Displayplatine, der Displayhalter (U-Rahmen) hält sie mit 4 × M2 × 6 flachem Kopf (1,8 × Ø3,5) in Domen neben den Platinenecken, direkt ins Plastik (Kernloch Ø1,8, 2,9 mm Gewinde) |
| Platinen auf D17 (TMC2209, HX711, Pico) | M2 × 6 direkt ins Plastik, Kernloch 1,8, keine Muttern |
| Servos, Ärmchen | Servoschrauben; Welle des MG90S mit Gewinde M2,5 (gemessen 15.10.: 2,45). Mit der Magnetkupplung D28: 1 × M2,5 × 10 je Arm (Kopf bis Ø5 × 2,5, z. B. ISO 4762 oder ISO 7380) durch Mitnehmer und Hülse; die mitgelieferte Hornschraube (M2,5, 5,1 lang mit Kopf) ist zu kurz |
| LED im Bedienfeld | keine Schraube: Kuppe liegt vorn am engen Loch an, hinten ein Tropfen Kleber |

Kurzliste M2 und M5 (Stand 13.10.2026): M2 × 5: keine mehr. M2 × 6 flacher Kopf 1,8 × Ø3,5: 4 (Displayhalter, seit 28.10.). M2 × 6: 7 (TMC2209 3, HX711 2, Pico 2; entfällt mit Platine v2). M2 × 8 flacher Kopf 1,8 × Ø3,5: 2 (Flanschschalter). M2 × 8 Linsenkopf: 2 (Endschalter rechts). M2 × 10 flacher Kopf 1,8 × Ø3,5: 10 (Endschalter links 2, Tastenträger 8). M5 × 12: 4 (D07 2, Wägezelle an D04 2). Alle M2 schneiden ihr Gewinde selbst im Kunststoff.

## 4. Elektronik

- Logik: **Raspberry Pi Pico 2 W** (RP2350, ersetzt den Pico wegen mehr Speicher; WLAN/BT optional für eine Handy-Anbindung, keine eigene App geplant, Bedienung über die Tasten), alle Signale 3,3 V. Gleiche Bauform wie der Pico: Platine 51 × 21 × 1,0 (das STEP-Modell `Pico_Pi.step` ist 1,6 dick), Micro-USB steht 1,1 mm über die Platinenkante. Pinbelegung unten gilt weiter (beim Pico 2 W sind GP23–GP25/GP29 intern für das Funkmodul belegt, wie beim Pico W).
- Motortreiber: Adafruit TMC2209 Breakout (Adafruit 6121): VDD 3,3 V, Motorspannung 12 V an der Schraubklemme, UART einadrig (TX über 1 kΩ, RX direkt), MS1/MS2 offen = Adresse 0, SPRD-Jumper offen (StealthChop), 100 µF / 35 V an der Motorspannung. **Mit der Platine v2: BTT TMC2209 v1.3** gesteckt auf der Platine, UART an Pin 4 (`pcb/DESIGN_DECISIONS.md` 4); die Firmware nennt noch den Adafruit-Treiber.
- Wägezelle an HX711, betrieben mit 3,3 V (Pico nicht 5-V-tolerant); für 80 Hz den RATE-Pin von GND auf VCC umlegen.
- ~~Hall-Sensor~~ **entfällt vorerst (01.10.2026)**, GP26 frei; Niederhalter-Stellung wird nicht gemessen, Plausibilität beim Einlegen über Flanschschalter und Wägezelle. Frühere Planung: DRV5055A1 (TO-92), Magnet Ø6 × 3 diametral, 12 mm unter der Niederhalter-Achse (ca. 10 mT, A1 misst bis 21 mT). Magnet beim Einkleben so ausrichten, dass der Sensor bei etwa 45° Öffnung 1,65 V zeigt.
- Display 1,69" IPS-TFT 240 × 280, ST7789, SPI; BL an 3,3 V; Adafruit-ST7789-Bibliothek mit `init(240, 280)`, quer eingebaut.
- Versorgung (v1, wird durch die Trägerplatine v2 ersetzt: Netzteil 15 V, LiPo 3S, Ein/Aus über LTC2955, `pcb/Plan_Carrier_v2.md`): Netzteil 12 V ≥ 2 A, Step-down 12 → 5 V: **XY-3606** (gekauft, Halter D18), Schottky 1N5819 zu VSYS, 2 × 470 µF für die Servos (Platine und Kopf), optional Teiler 100 k / 22 k zur 12-V-Überwachung.
- Bedienung: 7 Taster (Steuerkreuz ▲ ▼ ◀ ▶ OK, Spritze, Start/Stopp), aktiver Summer 5 V über BC337, Duo-LED rot/grün. Seit 13.10. (Platine v2) ein achter Taster Ein/Aus im Bedienfeld oben rechts: zwei Adern direkt an PB des LTC2955 (Stecker J_PWR1), nicht in der Tastenmatrix.
- Alle 26 herausgeführten GPIOs waren belegt. Für die 3 zusätzlichen Taster: Display-CS fest an GND (einziges SPI-Gerät), Display-RST an RUN des Pico (Reset gemeinsam, sonst Software-Reset) -> GP17 und GP20 frei. Start/Stopp bleibt direkt an einem Pin (sicherheitsrelevant, per Interrupt), die übrigen 6 Taster als Matrix 2 × 3 (Dioden 1N4148 empfohlen).
- Display im Code: `Adafruit_ST7789 tft(&SPI, -1, 16, -1)` (CS und RST nicht belegt) und die Rotation um 2 gegenüber vorher weiterdrehen (Display liegt um 180° gedreht).
- Kabel zu Frontblende und Rückwand (im Deckel) steckbar ausführen.

Pinbelegung Pico (Stand v1; mit der Platine v2 gilt `pcb/Plan_Carrier_v2.md` 3.12: Tastenmatrix am TCA9555, GP12 KILL, GP16/17 I²C, GP20 Watchdog, GP26 VBAT_SENSE):

| Pin | Funktion |
|---|---|
| GP2 / GP3 / GP4 | STEP / DIR / EN (Low = an) TMC2209 |
| GP8 / GP9 | UART1 TX (über 1 kΩ) / RX zum TMC2209 |
| GP6 / GP7 | HX711 SCK / DOUT |
| GP10 / GP11 / GP12 | Tastenmatrix Spalten (Eingang, interner Pull-up) |
| GP17 / GP20 | Tastenmatrix Zeilen (Ausgang, abwechselnd Low): GP17 ▲ ▼ ◀, GP20 ▶ OK Spritze |
| GP13 | Start/Stopp direkt (gegen GND, Pull-up, Interrupt) |
| GP14 | Flanschschalter |
| GP15 / GP21 | Endschalter hinten (Referenz) / vorne |
| GP26 (ADC0) | frei (früher Hall-Sensor, entfällt vorerst) |
| GP27 (ADC1) | 12-V-Überwachung |
| GP16 / GP18 / GP19 | Display DC, SCK, MOSI (SPI0); CS an GND, RST an RUN |
| GP5 / GP0 | Servo vorne / hinten |
| GP22 | Summer |
| GP28 / GP1 | LED grün / rot |

Software: Arduino IDE mit dem RP2040/RP2350-Core von Earle Philhower (Board „Raspberry Pi Pico 2W“); Bibliotheken TMCStepper, Adafruit ST7735 and ST7789 Library, Adafruit GFX (+ BusIO). HX711-Leser und Tastenentprellung sind in der Firmware selbst, Servo/EEPROM/SPI kommen mit dem Core (HX711- und Bounce2-Bibliothek werden nicht gebraucht).

Kennwerte (20 Z auf 40 Z, Tr8×2): 1 mm Vorschub pro Motorumdrehung, 3200 Schritte/mm bei 1/16 Mikroschritt. Hub 82 mm = 262 400 Schritte. Volumen pro Schritt: 0,19 µl, wenn 81 mm Hub genau 50 ml sind (Innendurchmesser dann 28,0 mm); mit dem Tabellenwert 29 mm wären es 0,21 µl. Für die Firmware kalibrieren. Refill 5 mm/s = 300 U/min. Kraftreserve groß; in der Firmware über die Wägezelle auf etwa 100 N begrenzen.

> **Muster (29.10.2026):** Geliefert wurde ein Motorrad mit **16 Z** statt 20 Z (gefunden, weil 40 ml Programm nur 31,8 ml abgaben, Faktor 0,8; Skala der Spritze 0–50 ml = 81 mm, also 6,17 ml/cm wie angenommen). Damit 0,8 mm Vorschub pro Motorumdrehung, 16 000 Schritte/mm bei 1/64 Mikroschritt. Firmware angepasst (`MOTOR_PULLEY_TEETH` in `firmware/diy_perfusor/src/Config.h`, die gespeicherte Leerposition wird einmal umgerechnet). Mit dem kleineren Rad ist der 160-mm-Riemen etwa 4 mm zu lang: Spannung prüfen. Das CAD zeigt weiter 20 Z.

### 4.1 Firmware

Ordner `firmware/` mit eigener `README.md` (Bau, Jumper, erster Start, Bedienung, Codeaufbau) und `docs/DESIGN.md` (verbindliche Beschreibung: Bedienkonzept, Bildschirme, Zustandsautomat, Alarme, Energie, FRAM, Einstellungen, Sicherheitsregeln, Fehlercodes). **Code und Kommentare Englisch, Display-Texte Deutsch** (Vorgabe des Nutzers, 04.10.2026). Umlaute über die Latin-1-Schriften in `src/fonts/` (erzeugt mit `tools/fontconvert/fontconvert.py` aus GNU FreeFont).

- **Stand 0.4.0 (22.10.2026), Platine v2** (Zweig `firmware-v2`, noch nicht eingecheckt; 0.3.1 bleibt als Tag `fw-0.3.1` und in `legacy/firmware_0.3.1/`). Nur noch Platine v2. Plan: Phasen 0–8 (alle umgesetzt).
  - **Hardware-Schicht:** I²C-Bus (GP16/17, 400 kHz), TCA9555 (Tastenmatrix, Ladestatus, Ein/Aus-Taste, Watchdog-Freigabe, Stromausfall-Alarm, rote LED), INA226, FRAM, LTC2955 (KILL, Ein/Aus-Taste), STWD100 (GP20), Stromausfall-Alarm, ADC VBAT/VIN ohne `pinMode` (Erratum E9), Summer allein an GP28, Selbsttest-Ton.
  - **Energie:** Ladezustand aus Ruhespannung und Ladungszählung, Kapazität lernt mit, Restlaufzeit; Stufen „Akku schwach“ (≤ 30 min oder 20 %), „Akku fast leer“ (≤ 5 min, 7 % oder < 10,3 V), „Akku leer“ (< 9,9 V: Infusion pausiert, danach geordnet aus); Netzteil ziehen während der Infusion: weiter aus dem Akku, Hinweis „Akkubetrieb“; Startwarnung, wenn der Akku nicht reicht; Plausibilitätsfehler E30–E35, E40.
  - **FRAM:** Einstellungen v8, Akku, Zähler, Journal (Zustand bei Änderungen, Fortschritt alle 250 ms), Ereignisprotokoll; je zwei Fächer mit CRC.
  - **Neustart während der Infusion:** Greifer bleiben zu, keine Referenzfahrt; Fortsetzen nach Bestätigung nur bei Warmstart, Treiber ohne Reset, gleichen Einstellungen und ≤ 0,1 ml Unsicherheit (ungünstigste Annahme), sonst sicher anhalten („Neustart“ / „Stromausfall“, Spritze neu einlegen). Drei Watchdog-Resets in Folge: sicherer Modus (E50).
  - **Ein/Aus:** Ladebildschirm nach kaltem Start mit Netzteil (nur Ein/Aus startet die Pumpe, Netzteil ziehen schaltet aus, nach 10 s nur noch Akku mit %; Ausschalten am Netzteil führt wieder in den Ladebildschirm); Ein/Aus-Taste mit Rückfrage während einer Infusion; geordnetes Ausschalten (Journal, Alarm entschärfen, Watchdog aus, KILL), am USB „Ausgeschaltet“; Stromausfall-Alarm scharf während jeder Infusion.
  - **Oberfläche:** Netzanzeige oben rechts auf jedem Bildschirm (Akku mit %, Stecker, beim Laden Stecker + Akku mit Blitz + %, voll nur Stecker); Titel gekürzt, damit sie daneben passen (die Vorschau prüft das); Assistent mit drei Punkten Einlegen → Hauptmenü (Rate, Volumen, Zeit) → **„Überprüfen“ vor jedem Start**; Leitung füllen nur über das Menü (22.10.); Nutzertexte ohne Technik mit Service-Code („Bitte Service informieren (E10).“); Startbildschirm mit Fortschrittsbalken; Menüpunkt „Akku“, Akkuzeile in den Infusionsdaten, gelber Streifen „Akku reicht nur …“; Hinweis „Tasten gestört (E60)“.
  - **Service versteckt:** im Menü ▲ + ▼ 3 s halten. Neu: Energie (Messwerte, Nennkapazität, ADC-Abgleich mit Multimeter), Protokoll, Zähler, Tests > Geräte, Watchdog-Test, Stromausfall-Alarm-Test.
  - **Inbetriebnahme-Programm** `firmware/tools/board_bringup/board_bringup.ino`: eigenständig, serielles Menü, prüft die Platine Block für Block (I²C, Expander, Tasten in beiden Abfragerichtungen, INA226, ADC, Ladestatus, Summer/LEDs, Watchdog mit Zeitmessung ins FRAM, Stromausfall-Alarm, KILL/INT, Servos auch beim Reset, TMC2209, Schalter, HX711, FRAM), `a` = Tabelle.
  - **Simulator am PC** `firmware/tools/simulator/` (`python simulator.py`, öffnet den Browser): die echte Firmware gegen die simulierte Platine v2 in Echtzeit oder im Zeitraffer, mit Display, Tasten (Maus oder Tastatur), LEDs, Summer und Reglern für Netzteil, Akku, Spritze, Fehler (Kraftsensor, Treiber, I²C, Firmware hängt), Jumper und Neustarts; der Speicher der Pumpe bleibt in `out/memory.bin`. Zum Testen aller Funktionen, bis die Platine da ist.
  - Kompiliert ohne Warnungen (533 kB Flash, 111 kB RAM), 58 Logiktests grün (auch mit 30-ms-Schleife), Vorschau-Tour ohne Fehler (230 Bilder). **Auf der Hardware noch nicht getestet**; offene Prüfungen am Gerät in `firmware/README.md` („To check and note“).

- **Stand 0.3.0 (05.10.2026), komplette Überarbeitung** nach dem Vorbild B. Braun Perfusor Space: dunkle Oberfläche mit Statusleiste (laufende grüne Pfeile) und Softkey-Leiste; Hauptschirm mit großer Rate, Spritzenbild mit Füllstand, Restzeit/Restvolumen und Druckanzeige; geführtes Einlegen (Spritze einsetzen → Flanschschalter erkennt sie → nach 1 s Kolbensuche und Greifen automatisch), Leitung füllen, Programm Volumen/Dauer/Rate (zwei eingeben, das dritte wird berechnet, „Ganze Spritze“ möglich), Bolus und Füllen nur bei gedrückter ▶-Taste, Alarme mit Klartext (Druckalarm, Spritze leer, Spritze nicht in der Halterung, Sensorfehler, Antriebsfehler, Antrieb gestört, Falsche Richtung, Netzteil fehlt, Neustart, Infusion fast beendet, Pumpe pausiert, Infusion beendet). Menü vom Hauptschirm mit OK; Einstellungen (Druckalarm Niedrig/Mittel/Hoch, Hinweis vor Ende Ein/Aus + Zeit, Bolusrate, Max. je Bolus, Standardrate/-volumen, Töne) getrennt von „Service & Kalibrierung“ (Kraftsensor, Volumen pro cm, Leerposition, Greifarme, Kraftsensor-Rate 10/80 Hz, Druckstufen, Motor, Tests, Rücksetzen).
- Spritzentaste während einer Bewegung: Motor sofort aus, dann Rückfrage „Spritze freigeben?“ (Entscheidung des Nutzers 04.10.2026). Start/Stopp hält per Interrupt jede Bewegung an.
- Aufbau: `src/hw/` Treiber (Motor mit Schritt-Timer, Wägezelle, Tasten, Schalter, Servos, LED/Summer, 12 V, Neustartgrund), `src/ui/` Framework, `src/app/` Pumpenlogik ohne UI (Zustandsautomat `Pump`, `Alarms`, `Program`, `Settings` v7 mit Übernahme der Kalibrierung aus 0.2.0), `src/screens/` Bildschirme. Einstellungen werden sofort gespeichert, aber nur bei stehendem Motor.
- Kraftsensor-Rate 10 Hz (Standard) oder 80 Hz wählbar (Jumper der neuen HX711-Platine, Einstellung muss passen; die Pumpe warnt bei Abweichung). Zeitkonstanten und Suchgeschwindigkeit passen sich an; bei 10 Hz dauert die Kolbensuche länger.
- PC-Werkzeuge `firmware/tools/ui_preview/`: `python build.py --test` (36 Logiktests mit simulierter Hardware, echter Motor- und Wägezellen-Code), `python build.py` (ganze Firmware mit simulierten Tasten, rund 190 Bildschirmbilder, Übersicht `firmware/docs/ui_preview.png`). Compiler: MSVC wird automatisch gefunden.
- **0.3.1 (06.10.2026):** Service & Kalibrierung > **Firmware-Update** (letzter Punkt, Rückfrage „Starten“/„Zurück“): Motor aus, Treiber und Servos ab, Einstellungen sichern, Hinweis „USB-Laufwerk RP2350 erscheint …“, nach 0,8 s `rp2040.rebootToBootloader()`. Die Pumpe erscheint als USB-Laufwerk wie mit BOOTSEL; die neue .uf2 darauf kopieren oder aus der Arduino IDE hochladen. Die BOOTSEL-Taste im Deckel bleibt die Rückfallebene. Kompiliert ohne Warnungen (503 kB Flash), 36 Logiktests und Vorschau ohne Fehler.
- Kompiliert am 05.10.2026 mit arduino-cli für `rp2040:rp2040:rpipico2w` ohne Warnungen (502 kB Flash, 107 kB RAM). **Auf der Hardware noch nicht getestet.** Der alte Stand 0.2.0 liegt in `legacy/firmware_0.2.0/`.
- **Hardware-Hinweise zu 0.3 (Elektronik v1, überholt durch die Platine v2)**: Flanschschalter ist nicht ausfallsicher (Kabelbruch = „Spritze eingelegt“; besser so verdrahten, dass er bei eingelegter Spritze nach GND schließt, dann `FLANGE_ACTIVE_HIGH = false`); rote LED und Summer liegen beide an GP28; Summer hängt am 12-V→5-V-Wandler (bei Netzausfall stumm, besser aus VSYS); Pinbelegung in `Pins.h` weicht in 6 Zeilen von Abschnitt 4 ab (Display SPI1 GP10/11, Tastenspalten, LEDs, Summer) – Verdrahtung gegen die Tabelle im README prüfen; Servos laufen nur mit 12 V.

## 5. CAD-Regeln

**Dateien:** Hauptdatei `Spritzenpumpe_Aufbau.FCStd` (seit 29.09.2026 mit `Aufbau_Alles` erzeugt; `legacy/freecad/Spritzenpumpe.FCStd` ist der alte Stand). Die Makros finden das Dokument über `H.start()` (aktives Dokument mit `Param`), der Dateiname ist egal. Makros im FreeCAD-Makroordner (oder `sp_helfer.py` neben dem Makro):
- `Spritzenpumpe_Makro_5.FCMacro`: Basis-Makro mit Tabelle, Toleranzprobe, Kaufteilen, D01–D03. Nur für ein neues Dokument oder zum Wiederherstellen: Es überschreibt alle seine Tabellenwerte und setzt damit auch die Korrekturen der späteren Makros zurück (Hub, Zelle_X, Stange_X0, Flanschmaße, Schraubenlagen). Danach die ganze Kette erneut ausführen.
- `sp_helfer.py`: gemeinsame Hilfsfunktionen für alle weiteren Makros (Stand 29.09.2026 mit behobenem Zeilen-Fehler, Abschnitt 0.2).
- **Neuaufbau:** `Aufbau_Alles.FCMacro` legt ein neues Dokument an, führt alle Makros in der richtigen Reihenfolge aus und speichert `Spritzenpumpe_Neuaufbau.FCStd` (15–30 min), die Hauptdatei bleibt unberührt. **Nicht bei jeder Änderung ausführen**, nur auf ausdrücklichen Wunsch oder nach größeren Umbauten der Kette. Für einzelne Änderungen reicht: geänderte Makros auf einer Kopie ausführen, mit `vergleich.py` vergleichen und die Kette statisch mit `kette_pruefen.py` prüfen (Skill `spritzenpumpe-makros`). Die Liste `KETTE` darin ist die verbindliche Reihenfolge; ein Dokument namens `Spritzenpumpe` darf dabei nicht offen sein. Getestet am 29.09.: Der Neuaufbau stimmt mit dem Dokument überein (Werte und Teile), bis auf die veraltete D10-Form im Dokument (vor der Spritzenmessung berechnet) und `Greifer_Winkel`.
- **Messwerte:** `Messwerte.FCMacro` enthält alle gemessenen und bewusst gesetzten Werte (Spritze, Anti-Backlash-Feder, Niederhalter-Feder, Endschalter-Versatz, Wippschalter). Es läuft im Neuaufbau direkt nach dem Basis-Makro und darf auf dem Dokument jederzeit laufen. Neue Messwerte nur dort eintragen.
- **Kaufteile als STEP:** liegen in `makros/kaufteile/` (TMC2209, Pico, Display, HX711, DC-Buchse der Elektronik v1). Seit 14.10.2026 nicht mehr in der Kette: Pico und Platine v2 setzt `Platine_v2_Platzhalter`, Display, Taster und LED `D14_Pult`, die DC-Buchse `D11_D12_Flachpult` als einfache Platzhalter; `Kaufteile_Flachpult` legt Flanschschalter und Kondensator an. Ausnahme seit 28.10.2026: `D14_Pult` liest `ST7789V2.stp` direkt, vermisst es (`Disp_*`) und setzt es als `K_Display` (ohne die Datei: Quader nach Param).
- **Platine v2:** `Platine_v2_DXF` (Stand 2, 14.10.2026, nicht in der Kette) schreibt `pcb/Platine_v2_Umriss.dxf` (Umriss des Platzhalters `K_Platine_v2` mit Bögen und Aussparungen) und `pcb/Platine_v2_Zonen.dxf` (Höhenzonen aus dem Modell: Raster 0,5 mm, tiefster Punkt aller Teile über der Platine, bewegte Teile über den ganzen Weg, Luft 0,5/1 mm, Stufen 0–25 mm; Löcher H1–H4, Pico) sowie `skizzen/Platine_v2_Hoehenzonen.png`. Auf einem vollständig aufgebauten Modell ausführen, ändert das Modell nicht. `Pruefung_Platine_v2` (alter Umriss) liegt im Archiv.
- **Platine aus KiCad prüfen:** `Platine_v2_STEP_Import` (15.10.2026, nicht in der Kette) lädt `pcb/models/platine_v2.step` (Export aus KiCad, Befehl im Kopf des Makros), setzt die bestückte Platine genau auf den Platzhalter `K_Platine_v2`, blendet Platzhalter und `K_Pico` aus und meldet Überschneidungen der Bauteile mit Gehäuse und Mechanik (leer und voll). Auf dem Testlauf oder einer Kopie ausführen, nicht in der Hauptdatei speichern. Seit 17.10.2026 setzt es auch die **Dome der Platine**: Es sucht die M2-Löcher (Ø2,2) in der Leiterplatte, schreibt sie nach `pcb/models/platine_v2_loecher.json` und lässt bei Änderungen `D01_Korrektur_3` und `Platine_v2_Platzhalter` laufen (je Loch ein Dom, Zahl in `GP_Loecher_N`). `D01_Korrektur_3` liest die Datei bei jedem Lauf, also auch im Neuaufbau. Ablauf nach dem Verschieben eines Lochs in KiCad: speichern, STEP exportieren, `Platine_v2_STEP_Import` ausführen.
- **Werkzeuge:** `Param_Aufraeumen` (Tabelle sortieren, veraltete Aliase löschen, prüfen), `Param_Export` (Abgleichbericht), `STL_Export_2` (Druckteile als STL), `Kinematik_Controller` (Schieberegler).
- **Skill für Claude Code:** `spritzenpumpe-makros` (privater Plugin-Marktplatz agent-kit) mit Konventionen, Vorlage und Testskripten (Lauf auf Kopie, Vergleich, Syntax, Kettenprüfung; Neuaufbau nur auf Wunsch).

Reihenfolge (aus `KETTE`, seit 14.10.2026 Gehäuse Flachpult): Spritzenpumpe_Makro_5 → Messwerte → Layout_Flachpult → D04_Zell_Lagerbock → D01_Korrektur_1 → D01_Korrektur_2 → D05_Mitnehmer → D07_Flanschgabel_4 → Hub_Korrektur_2 → D05_Korrektur_1 → D05_Korrektur_2 → D05_Korrektur_3 → D05_Korrektur_4 → D08_Antriebskopf_3 → D08_Korrektur_1 → D22_Druckpolster → D08_Form_Flachpult → D08_Korrektur_3 → D09_Greiferaermchen_4 → D09_Arme_5 → D28_Magnetkupplung → D10_Niederhalter → D10_Korrektur_1 → Kaufteile_Flachpult → D03_Korrektur_1 → D19_Schienenstopper → D20_Endschalter_4 → D02_Korrektur_1 → D02_Korrektur_2 → D01_Korrektur_3 → Platine_v2_Platzhalter → D18_Akkuwanne → D11_D12_Flachpult → D11_D12_Gestaltung → D27_Bodenschale → D11_D12_Teilung → D14_Pult → D10_Niederhalter_Haube → Param_Aufraeumen → Baum_Aufraeumen → Farben. (Bis 13.10. altes Gehäuse mit D11/D12/D14/D15/D17/D18, Makros im Archiv `makros/alt/Stand_2026-10-14_vor_Flachpult/`.)

Korrekturmakros bauen Objekte ihres Grundmakros um: Nach einem erneuten Lauf des Grundmakros (D05, D08, D10, D11, D12) die zugehörige Korrektur wiederholen. Ersetzte Stände wurden am 29.09. gelöscht (Hub_Korrektur_1, D07 1–3, D08_2, D08_Korrektur_2, D09_2, D09_3, D09_Greifer_Kinematik, D11_D12_Halbe, D20 1–2, D21, D04_Korrektur_1, STL_Export, Fix_Fehlende_Parameter). Am 05.10. ersetzt und nach `legacy/makros_ersetzt/` verschoben: D11_D12_Halbe_2 (durch Stand 3), D12_Fuge_Rast (durch D12_Fuge_Schwalbe). Am 13.10.: D14_D16_Bedienfeld_4 (durch Stand 5), D18_Modulhalter_3 (durch D18_Akkuhalter). Am 27.11.: `D18_Akkuwanne` Stand 5 (105er-Akku) als `D18_Akkuwanne_5.FCMacro` (durch Stand 6 im selben Makro).

**Koordinaten:** X entlang der Pumpe, 0 = linkes Gehäuseende (Nadelseite), nach rechts zur Antriebsseite. Y von der Front (0) nach hinten. Z vom Boden (0) nach oben. Alle Teile werden an ihrer Einbauposition im gemeinsamen System gebaut.

**Tabelle `Param`:** einzige Quelle für Maße. Spalten: A Beschreibung, B Wert (mit Alias), C Einheit, D Quelle, E Alias als Text. Quelle ist eine von gemessen, Datenblatt, Norm, Annahme, Formel, Platzhalter (muss gemessen werden), Probe ok, bestellt, frei, fest (Versionszähler der Makros). Ganz oben (Zeilen 3–5) stehen die oft verstellten Werte `Kopf_Pos`, `Greifer_Winkel`, `Niederhalter_Winkel`; danach Abschnitte je Baugruppe (`Param_Aufraeumen`). Aliase nur ASCII (ae, oe, ue). Formeln verweisen direkt auf Aliase. Die Zellen sind einheitenlos (mm bzw. Grad).

**Präfixe der Aliase:** GH (Gehäuse Flachpult: Layout, Sockel, Unterteil, Deckel, Pult, Schrauben GH_S_*), GG (Gestaltung:
USB-Fassung, DC-Blende, Gravur), LC/LC2 (Leitungsclip D24/D25), BS (Bodenschale D27), PV2 (Platine v2 als Platzhalter), FL (D02), MH (D03), ZB und LB (D04), ZM (D05), FG (D07), FK (D08), FA (D09), NH (D10), NHH (D10 Haube), US (D11 alt), GP (D01), DK (D12), BV (D14), BH (D15), TK (D16), ET (D17), SD (D18, Turm an D03), AK (Akku und Akkuhalter D18), SA (D19), ES (D20), DP (D22), Halb (D11/D12-Hälften), TA (Taster), LED, Disp (Display). Gemeinsam genutzt: Falz_T, Falz_H, BL_… (Blenden-Einschub, D12/D14/D15), BV_Winkel, BV_Knick_Z, BV_W1 (Lage des geneigten Bedienfelds, von D11_Korrektur_3, D12_Deckel_4 und D14 benutzt).

**Geneigtes Bedienfeld:** Teile darauf werden senkrecht gebaut (Y = Tiefe hinter der Front, Z = BV_Knick_Z + Weg entlang der Schräge) und als Ganzes um die Knicklinie gekippt: `H.kippen(obj)` setzt das Placement eines booleschen Ergebnisses (Cut, MultiFuse, Common) mit Ausdrücken auf BV_Winkel, `H.quader_schraeg(...)` legt einzelne Quader direkt in die schräge Lage. Grundkörper selbst nie mit `kippen` drehen, ihr Placement ist ihre Lage.

**Gruppen (Labels):** `00_Parameter`, `00_Toleranzprobe`, `01_Kaufteile`, `02_Druckteile`, `03_Baugruppe`. Dazu `02_Druckteile_Halbe` (D11/D12-Hälften) und der zweite Niederhalter in `01_Kaufteile_Haube` / `02_Druckteile_Haube` (die Prüfungen der anderen Makros sehen diese Gruppe nicht; `STL_Export_2` exportiert sie mit).

**Namen:** Druckteile `D01_…`, Kaufteile `K_…`, Hilfsobjekte kleingeschrieben mit Präfix (`d04_…`, `k_…`).

**Modellierweise:** Part-Grundkörper (Box, Cylinder, Cone, Prism) mit Ausdrücken auf `Param`. Je Druckteil: Vereinigung der Grundkörper minus Vereinigung der Werkzeuge = `Part::Cut` mit dem Teilnamen. Ausnahme D10 (auch die Haube D10H): Form im Makro berechnet (`Part::Feature`), nur die Lage hängt über Ausdrücke an `Param`.

**Bewegung:** `Kopf_Pos` (0 = leere Spritze … `Hub`) verschiebt Wagen, Mutter, Mitnehmer, Stange, Kolben, Antriebskopf und Ärmchen über ihre Placement-Ausdrücke. `Kopf_Pos` nie über `Hub` stellen: Der Hub bestimmt die Lage von Loslager und D04, darüber hinaus kollidiert der Mitnehmer. `Niederhalter_Winkel` (0 = zu, positiv = offen) dreht den Bügel D10. `Greifer_Winkel` (0 = geschlossen, `FA_Offen` = 70 = offen) dreht beide Ärmchen um ihre Servowelle, beide in dieselbe Richtung (Y → Z).

**Winkel in Formeln:** FreeCAD-Winkelfunktionen nehmen einheitenlose Zahlen als Grad. Umkehrfunktionen (acos, atan2) liefern Werte mit Einheit ° und passen dann nicht mehr zu einheitenlosen Zellen – deshalb Winkel als Annahme vorgeben und Längen daraus berechnen, nicht umgekehrt.

**Prüfungen:** Jedes Makro gibt am Ende Abstände (ok / ZU KNAPP) und Überschneidungen mit allen Kauf- und Druckteilen bei leerer und voller Spritze aus. Die Kaufteil-Platzhalter sind volle Körper ohne Bohrung; ineinander steckende Kaufteile (Spindel in Rad und Lagern, Wagen auf Schiene usw.) gelten als erlaubt.

**Fallstricke (aus Fehlern gelernt):**
- Objektnamen dürfen nicht mit einer Ziffer beginnen; Gruppen deshalb über ihr Label suchen.
- `Part::MultiFuse` braucht mindestens zwei Körper; einzelne Körper direkt verwenden.
- Formeln erst eintragen, wenn alle darin verwendeten Aliase existieren. Sonst deutet FreeCAD den Namen als Objekt und die Zelle bleibt fehlerhaft, auch nach späteren Läufen mit gleichem Text.
- Das Basis-Makro überschreibt die Tabelle; eigene Werte nur über die kleinen Makros (`ueberschreiben`) oder direkt in der Tabelle pflegen.
- Teile als `Part::Feature` (D10) ändern ihre Form erst, wenn ihr Makro erneut läuft.
- In Tabellenformeln kein `§` verwenden: Das Kürzel ersetzt `ausdruck()` nur in Objekt-Ausdrücken, in `param_ergaenzen` stehen Aliase direkt (Fehler in Schalter_Snap_Z0, behoben).
- Teile im Deckel dürfen nicht unter einem Teil der Mechanik liegen (Deckel wird von oben abgesenkt). Die Nachbildung prüft das mit einer Absenk-Simulation.
- `param_ergaenzen` suchte bis 29.09.2026 nur bis Zeile 999 und überschrieb danach Zeilen (Abschnitt 0.2). Nur die korrigierte `sp_helfer.py` verwenden.
- **Makroänderungen nicht mit Rückgängig (Strg+Z) zurücknehmen:** FreeCAD kann dabei Zellen der Tabelle nicht wiederherstellen (`Transactions.cpp … Bad dynamic_cast`, `Param` danach ungültig, erst nach Speichern und neu Öffnen wieder in Ordnung). `H.fertig()` leert deshalb seit 30.09. in der GUI die Rückgängig-Liste. Zurück zu einem Stand: Datei ohne Speichern schließen und neu öffnen, oder den Rückweg des Makros nutzen.
- Korrekturmakros, die Objekte eines anderen Makros umbauen, gehen verloren, wenn das Grundmakro erneut läuft: nach D05, D08, D10, D12 jeweils die zugehörigen Korrekturen wiederholen (nach D08 auch `D22_Druckpolster`, es schneidet die Noppenlöcher in D08).
- Richtung der Kräfte: Beim Fördern steht die Stange unter Zug (Abschnitt 0.5); Schultern tragen nur beim Aufziehen.

## 6. Druck und Toleranzen (PLA, P2S, geprüft mit der Toleranzprobe)

| Parameter | Wert | Bedeutung |
|---|---|---|
| Tol_Lager | 0 | Presssitz F608ZZ Ø22,0 |
| Tol_Buchse | 0 | Presssitz Bronzebuchse Ø16,0 |
| Tol_Gleit | 0,1 | Spiel je Seite, gleitende Druckteile |
| Tol_Fest | 0,05 | Spiel je Seite, Stifte und gesteckte Teile |
| Tol_Welle | 0,1 | Zugabe auf Durchmesser, drehende Achse |
| Tol_Stange | 0,4 | Zugabe auf Durchmesser, Stange gleitet durch Druckteil |
| Einsatz_D / Einsatz_T | 3,9 / 6,5 | Bohrung M3-Gewindeeinsatz |
| M3_D, M3_Kopf_D, M3_Kopf_T | 3,4 / 6,2 / 3,2 | Durchgang, Kopfsenkung |
| Loch_liegend | 0,2 | Zugabe für Löcher, die im Druck waagerecht liegen (ungeprüft) |
| Fase_Fuss | 0,4 | Fase an Passungen auf der Bettseite |
| Tol_Z | 0,1 | Zugabe in Druckrichtung (ungeprüft) |

Regeln: kritische Sitze so ausrichten, dass sie im Druck senkrecht stehen; liegende Löcher mit `Loch_liegend`; Muttern M3 in Sechskanttaschen (SW 5,5 + 2 × Tol_Fest, Tiefe `Tasche_T`). Flache Decken über Kopfsenkungen, die von unten gedruckt werden, bekommen eine Opferschicht von 0,2 mm, die nach dem Druck durchstochen wird. PLA kriecht unter Dauerlast und wird ab etwa 55 °C weich: Motorstrom so wählen, dass der Motor handwarm bleibt; tragende Teile später in PETG oder Alu.

## 7. Wichtige berechnete Werte (Stand 25.09., Hub 82 – beim Abgleich prüfen)

Anordnung in X von links: Wand 2,5 → 40er-Rad ab 3,5 (Riemenebene X = 8) → Passscheibe → Festlager-Flansch 21,0 → Festlagerbock 22,5–33,5 → Flansch → Passscheibe → Stellring 35,5–43,5 → Mutterpaket ab 44,5 → Hub 82 → Loslager-Flansch 157,5 → D04 bis 164,5 → Luft 1 → Gehäuseende 168,0.

| Wert | mm |
|---|---|
| Gehaeuse_L | 168,0 |
| Hub (gemessen 81 + 1 Reserve) | 82,0 |
| Spindel_L = Schnittmaß Gewindestange | 156,0 (Spindel ab X 7,5) |
| Stange_L = Schnittmaß Antriebsrohr | Tabelle 163,4 mit `Kolben_Abstand_leer` 35,7 (Stange ab X 59,0 bei leerer Spritze); eingebaut 159 |
| Achsabstand Riemen | 49,6 |
| Spindelachse (Y, Z) | 83, 40 |
| Stangenachse (Y, Z) | 61, 40 |
| Schiene | Mitte Y 72, X 9,0–159,0 |
| Motorflansch X / Achse Y / Z | 24 / 34,6 / 29,15 |
| Grundplatte | X 3–165, Y 3–97, Oberkante Z 6 (liegt auf dem Boden, 2 mm) |
| Trägerplatine | 90 × 30 ab X 58, Y 6, auf Domen 5 mm |
| Mitnehmer linke Fläche / Wagen links bei leerer Spritze | 48 / 30,3 |
| Mitnehmer bei vollem Hub bis D04 | 0,8 |
| Zylinderflansch links X | 157,5 |
| Druckfläche Kopf bei leerer Spritze X | 198,4 (Kopf-Druckteil ab 199,9); die alte Angabe 174,7 galt vor der Spritzenmessung |
| Wägezelle linke Fläche X, Y, Z | 140,8, 6–86, 54–66,7 |
| Flanschgabel X | 154,75–164,5 |
| Spritzenachse (Y, Z) | 28,5, 86 |
| Niederhalter-Drehachse (Y, Z) | 55,5, 96 |
| Niederhalter X | Bügel 92–128, Lagerbock 87–133 (symmetrisch zu X 110, auch nach der Spiegelung) |
| D04-Stütze im Deckel (D12_Korrektur_1) | X 122,6–134,6, Y 58–97,5, Z 52–77,5 |
| Akku (D18 Stand 6, seit 27.11., Hub_Reserve 5) | X 59,1–120,1, Y 7–33,6, Z 34–55,5; Boden des Akkufachs ab Z 31,9 (Stand 4 vom 13.10.: X 14–119, Y 46,1–66,1, Z 56–73) |
| Trennfuge Teilung_Z | 28 |
| Gehäuseschraube vorn links (X, Y), von unten | 7, 7 |
| Deckelschraube vorn rechts (Y, Z), waagerecht in D11-Säule | 7, 41,25 |
| Deckelschraube hinten rechts (Y, Z), waagerecht in D04 | 92, 65,7 |
| Zunge D11 an der Buchse | Y 49–73, bis Z 40 |
| Bedienfeld D14 / Rückblende D15 | X 12–140, 25° geneigt ab Knick Z 39, 36,4 mm entlang der Schräge / X 58–110, Z 28–70 |
| Displayplatine links / Glas Mitte Z | X 16 / Z 49 (Glas-X aus dem STEP) |
| Steuerkreuz Mitte (X, Z), Raster | 100, 50, 14 |
| Tasten rechts (X) | OK/Spritze 117,5, Start/Stopp (unten) und Ein/Aus (oben, versenkt) 132 |
| LED (X, W entlang der Schräge) | 75,5 / 29,6 (Ecke oben links im Kreuz, seit 13.10.) |
| DC-Buchse Mitte (X, Z) | 70, 62 (Wippschalter entfällt seit 13.10.) |

## 8. Stand der Teile

**Gehäuse Flachpult (14.10.2026, Plan B Variante 2b, `D11_D12_Flachpult` + `D14_Pult`, nichts gedruckt).** Form wie im
Entwurf: Profil mit Front 12°, Rundung in die Oberseite, Mulde (`GH_Mulde_R` = Mulde_R + 0,5), hinten Rundung Ecke_R 14,
Fase 1,4 an allen Kanten der Stirnseiten, Unterteil hellgrau bis Z 30, Deckel weiß, die Teile stoßen bündig ohne
Schattenfuge (`GH_Fuge` 0, seit 14.10. abends), Sockel 3 mm eingezogen und seit 14.10. spät von der Bodenschale D27
abgedeckt (ihr Rand schließt bündig an die Wände an, keine Lücke mehr). Niederhalter auf einem 2 mm hohen Podest
(`NHH_Sockel_*`), das zu `D10H_Fuss` gehört und hinten über die zwei M3-Löcher reicht (M3 × 10 von unten durch den Deckel).
- **Sockel D01** (`D01_Korrektur_3`): 6 mm, Unterseite Z 0, Oberseite Z 6, liegt in der Bodenschale D27. Die Wände des
  Unterteils reichen bis Z 6. 8 × M3 × 12 Senkkopf von unten in Gewindeeinsätze M3 (Ø4 × 6) des Unterteils, Lage
  `GH_S_v1, v3, h1…h4, l1, l2`, 5 mm hinter der Sockelkante (`GH_S_Innen`, Senkung 1,75 mm vom Rand); vorn hinter dem
  Pult. Der Dom v2 unter dem Display entfällt seit 14.10. spät (nahm Platz auf der Platine), ebenso die Fußmulden.
  Dome, die von der Wand abrücken, hängen über Stege an ihr.
  Dome der Platine v2 (seit 16.10.2026 fünf, an den Löchern H1–H5 aus KiCad, `GP_H1_X` … `GP_H5_Y`): Ø6, 3,2 hoch,
  Kernloch M2 Ø1,8 × 6, Schrauben M2 flacher Kopf. H1 (57,3 | 27,3) unter der Akkuwanne, H2 (155,3 | 45,7) unter der
  Wägezelle, H3 (162,8 | 7,9) an der rechten Wand, H4 (127,4 | −11,9) und H5 (75,5 | −11,5) unter dem Tastenträger.
  **Montage:** Die Platine zuerst festschrauben, erst danach Akkuwanne, Pult und Mechanik darüber; an keinem der
  fünf Löcher kommt man später mit dem Schraubendreher senkrecht von oben hin.
- **Bodenschale D27** (`D27_Bodenschale`, seit 14.10. spät): 169 × 122 × 8 mm aus einem Stück, Boden 2 mm unter dem
  Sockel (Unterseite Z −2), Rand ringsum bis Z 6 im Einzug des Sockels (2,8 mm breit, 0,2 Luft), außen bündig mit den
  Wänden des Unterteils (Front 12° weitergeführt), oben trägt er die Wand. Fase 1,4 an den Kanten der Stirnseiten: Die
  Eckfasen des Unterteils laufen im Rand weiter, die Unterkante ist gefast (das Unterteil hat unten keine Fase mehr).
  4 × M3 × 6 Senkkopf von unten in Kernlöcher Ø2,5 × 5 der Grundplatte, genau unter den 4 Gummifüßen (Ø12, je 12 mm
  von den Sockelkanten links/rechts und 11 mm vorn/hinten): Die Füße decken die Köpfe ab, außen ist keine Schraube zu
  sehen. Ringe 0,8 × 0,3 mm im Boden zeigen, wo die Füße hinkommen. Die Schale deckt alle Schrauben und Muttern im
  Sockel ab; zum Abnehmen des Unterteils erst die Füße abziehen und die Schale abschrauben. Druck: Boden unten,
  dunkel wie der Sockel (oder in der Gehäusefarbe, dann nahtlos).
- **Unterteil D11** (Z 6–30): Wände 2,5, innen eine Lippe 1,6 × 6 mm über die Fuge (an die Wand angeformt ab Z 24),
  nur wo keine Mechanik an der Wand liegt (hinten X 67–120 hinter dem Fuß von D02, links und rechts vorn). 3 Federzungen
  8 × 1,6 mm hinten bei X 72, 96, 110 (bis 21.10. auch bei X 60 und je eine links und rechts vorn), frei von
  Z 18 bis 36,5 (Dehnung 0,67 %), Haken 0,9 mm mit 45°-Rampen in verdeckte Taschen der Deckelwand (Wand außen 1,4).
  **Deckelschrauben** (seit 21.10.): an jeder Pultsäule hinter der Säule ein Dom R3,2 mit Einsatz M3 quer (Achse
  Z 38, 8,1 hinter der Front, `GH_DS_V_*`), dazu hinten links der Turm auf D02 und hinten rechts der Einsatz in D04.
  Vorn unter dem Pult seit 20.10. die eigene **Frontleiste `D30_Frontleiste`** (X 9,15–159,85, hinten verstärkt,
  Laschen unter den Domen v1/v3, mit deren Sockelschrauben befestigt; Dome v1/v3 dafür 1,2 höher), in den Ecken nur
  die Frontstreifen bis X 9 und zwei Pultsäulen bis Z 50 (Kernloch M2 oben, führen den Deckel). Linke Wand: Tasche
  Ø7 für die Motorwelle (Unterteil: Nut nach unten offen, Deckel: Tasche), Restwand 1,2.
  Nut für die Köpfe des linken Endschalters (unten offen).
  **Fassung der Bronzebuchse** (`K_Buchse`, seit 15.10. wieder wie im alten Gehäuse, `BU_*`): Der Bund Ø20 × 2 liegt in
  einer Tasche der rechten Stirnwand (`BU_X0` 165,7) zwischen einer 1,2-mm-Wand davor (hält die Buchse zum Antriebskopf
  hin) und der rechten Fläche von D04 (0,2 Luft); die Nabe von D04 trägt den Buchsenkörper. Außen nur die Öffnung Ø16
  mit Fase 0,6, durch die man die Stirnfläche der Buchse sieht; innen ein Kragen 1,5 um den Bund. Die Teilung Z 30
  geht durch die Fassung (Unterteil und Deckel fassen je eine Hälfte). Bis 14.10. saß der Bund außen vor der Wand.
  Micro-USB (`D11_D12_Gestaltung`): Fassung nach der Kontur des Buchsenkragens (Achteck 8,0 × 2,93, `GG_USB_Spiel` 0,2,
  außen Rundung R0,3) im Boden einer Mulde 13 × 8 × 1,3 mit Fase 0,6 (Restwand 1,2, seit 20.10.; vorher 1,8 tief mit
  0,7 Restwand), daneben das USB-Symbol (wie bis 13.10.).
- **Deckel D12** (Z 30–70): Fenster für die Flanschgabel D07 (`DK_FF_*`, Luft 1), Nut für die Köpfe am Flanschschalter
  (`DK_FS_Nut_T`), Taschen der Federzungen, Stütze auf D04, 2 Löcher M3 für den Niederhalter. D04 wird hinten oben an
  die Rundung des Deckels angepasst (Werkzeug `d04_gh_rundung`, 1,4 × 3 mm).
  Gestaltung (`D11_D12_Gestaltung`, seit 14.10. spät):
  - **Anschlussblende `D26_DC_Blende`** (Stand 3 seit 15.10.): Sie sitzt auf der linken Stirnseite über `K_Rad_gross`,
    Buchse bei Y 76 / Z 54. Die Blende misst 26 × 48 (Z 12–60, `GG_Bl_Z0`, Ecken R3) und reicht über die Teilung 18 mm
    ins Unterteil. Sie wird von oben in eine Nut von D11_A geschoben und steht im Ausschnitt der Deckelwand.
  - **Falz ringsum:** Außen ist die Blende halb so dick wie die Wand. Innen hat sie einen Kragen, der 1,5 mm breiter ist
    (`GG_Bl_Falz`); die Lippen von Deckel und Unterteil liegen davor (hält gegen Zug). Fuge 0,15, bündig.
  - **Gegen Druck von außen:** Innen stützt oben ein Rahmen im Deckel (Leisten neben und über der Buchse,
    `GG_Bl_Rahmen_*`, ab Z 47 über dem Riemenrad) und unten ein Block im Unterteil (`GG_Bl_Stuetze_*`, bis Z 17,
    unter dem Riemenrad, zwischen den Schraubenpunkten l2 und h1). Dazwischen läuft innen der Riemen.
  - **Abnehmen:** Der Deckel hebt frei nach oben ab, die Blende bleibt im Unterteil stehen (Prüfung). Zum Ausbau die
    Blende nach oben herausziehen.
  - **Buchse und Aufdruck:** Das Gewinde geht durch die volle Wanddicke 2,5, die Mutter außen klemmt (Stand 2 vom
    15.10. mit Halter auf D03 ist ersetzt). Eingeprägt
    (0,4): Steckernetzteil links, Akku mit Blitz rechts, darunter „15 V ⎓ 2.4 A“ (Punkt, seit 20.10.). Druck mit der Sichtseite unten
    (Mehrfarbdruck möglich), dunkelgrau wie das Pult.
  - **`D29_Kabelkanal`** (dunkelgrau, PETG, liegend auf einer Seitenwand ohne Stützen druckbar): Kanal innen
    4,5 × 4,5 mit Rastlippen auf der Oberkante von D03 (2 × M2 × 6, Köpfe innen auf dem Boden). Vorn geht ein
    Fallrohr vor dem Motor bis Z 33, von dort läuft die Leitung frei zum Eingang J3 links hinten auf der Platine.
    Der Kanal reicht hinten bis ans Ende von D03, dort kommt die Leitung über das Riemenrad von der Buchse.
    `K_DC_Leitung` (Ø 3,5) zeigt den Weg im Modell. **Leitungsclip** wie bis 13.10.: Schwalbenschwanz-
  Schiene `LC_Nut_*` in der linken Stirnwand unter der Mulde (Y = Achse_Y, Z 43,8 bis in die Mulde, von oben offen),
  innen 1,5 mm Verstärkung; `D24_Leitungsclip` (Ring senkrecht, Leitung nach unten) oder `D25_Leitungsclip` (Ring auf
  der Spritzenachse, Leitung gerade weg) von oben einschieben. **Symbole:** Spritze im Grund der Mulde links, Pfeil
  hinter dem Fenster über D07 (zeigt auf den Schlitz der Flanschgabel). Die Einlauffase 1,0 am Fenster (15.10. nachts) ist wieder entfernt: An der Stirnwand war zu wenig Rand, sie lief nicht ringsum.
  (Fingermulden an der Spritzenmulde waren am 15.10. kurz drin und sind wieder entfernt.)
- **Pult D14, zwei Varianten** (seit 28.10. Stand 6, Schalter `GH_Pult_Variante`):
  - **Variante 2** (2,4″ ST7789, Tasten wie Variante 1, nur enger; Stand 7): siehe Nachtrag oben, STL mit der Endung
    `_24`.
  - **Variante 1:** Die folgende Beschreibung gilt für sie.
- **Pult D14, Variante 1** (`D14_Pult`, 156 × 46 × 3, 1,6 vor der Front): Display quer, Stiftleiste links (seit 28.10. Stand 5,
  Maße aus dem STEP, das das Makro selbst vermisst; Bild `skizzen/D14_Pult_Displayhalter.png`): Fenster über der aktiven
  Fläche (Mitte X 42 / s 27,5; die Pixel liegen 0,7 mm hinter der Mitte des Deckglases zum Flexkabel, `Disp_AA_Versatz`
  gemessen am Druck von Stand 4) mit Eckradius R4 und Fase 0,6 vorn, Glastasche für den ganzen
  Displaykörper von hinten (+0,2 je Seite, 2 mm tief, Glas 0,3 hinter der Haut), Freistich für die Stiftenden
  (0,9 mm Haut), 4 Zapfen Ø1,8 durch die Löcher Ø2,1 zum Zentrieren (enden 0,2 vor der Platinenrückseite). Die Platine
  (X 19,3–67,0) liegt mit den Lötaugen an der Pultrückseite. `D14_Displayhalter`: U-Rahmen 3 mm, links offen, auf den
  Randstreifen der Platine (oben/unten je 4 mm, Quersteg rechts 4,5 mm), 4 × M2 × 6 flacher Kopf in Dome R2 neben den
  Ecken (X 16,8 / 69,5, s 13,5 / 41,5), Druck flach. Stand 4 (28.10.) saß das Display 0,7 mm weiter rechts
  (schwarzer Rand links im Fenster). Stand 3 (28.10., kurz) war ohne Halter mit verstemmten Zapfen;
  bis Stand 2 (27.10.) ein Halter mit 3 × M2 × 5 und zu flachen Kernlöchern. Tasten ◀ | ▲▼ | ▶ | Spritze, OK | Ein/Aus,
  Start/Stopp in Spalten X 75 … 145 (Abstand 17,5) und Reihen s 15,5/25,5/35,5 (seit 15.10. Reihenabstand 10, vertikal
  mittig im Pult: oben und unten je 7,75 mm Rand),
  Kappen Ø10,5 (`TK_D`, Flansch 11,6), Ein/Aus in einer Mulde, LED über ◀. Tiefer geht es nicht: Unter dem
  Tastenträger bleiben über der Platine 1,7 mm (Bauteile bis 1 mm, Zonen-DXF). `D14_Tastentraeger` mit 4 × M2 × 8 von hinten (seit 20.10. Beinchenschlitze 1,85 × 1,8 durch die ganze
  Trägerdicke samt Taschenwand, Einführfase 0,4 an der Taschenkante, X 67,5–153,45), Kappen `D16_Kappe_1…8` mit Symbolen wie Stand 5. Befestigung:
  Seitenlippen hinter den Frontstreifen, Laschen auf den Pultsäulen (2 × M2 × 8), 2 Haken unten (hinter D30), Lippe oben hinter der
  Haut des Deckels. Seit 21.10. nach hinten abgestützt: unten eine Lippe an D30 hinter der Unterkante, oben der
  Pultanschlag im Deckel (Band entlang der vorderen Rundung, senkrechte Anlage hinter der Lippe, Abdeckung über ihr; je
  0,1 Luft). Das Pult gehört zum Unterteil; der Deckel trägt
  keine Elektronik außer der DC-Buchse.
- **Magnete Unterteil → Deckel** (seit 14.10. nachts, `D11_D12_Flachpult`, `GH_Mag_*`, `GH_MagD_*`): Der Deckel rastet
  mit 3 Federzungen, ist seit 21.10. mit 5 Schrauben M3 × 8 befestigt und wird zusätzlich von einem Magnetpaar 6 × 3 gehalten.
  Platz gibt es nur vorn an den Stirnwänden (hinten fährt der Mitnehmer bis 3 mm an die Wand, daneben Riemen, Akku, D07):
  Turm am Unterteil links (Y 7,5, 0,5 vor dem Motorhalter D03, dessen Fuß sonst beim Einsetzen streift), direkt an
  der Wand. Das Paar rechts ist am 21.10. nachts entfallen (sein Polster lag unter D07 und stieß beim Abheben des
  Deckels von unten an D07; daneben sitzt die vordere rechte Deckelschraube). Tasche oben auf Z 37 (über der Lippe), Unterseite 45° (druckbar ohne Stützen), freie Kanten 1 mm gefast, über der Teilung 0,15 von der
  Deckelwand weg; darüber ein Polster am Deckel (Z 37,2–41,8, gefast) mit dem Gegenmagneten. Spalt zwischen den Magneten 0,4 mm, der Deckel sitzt auf der Wand.
  Platzhalter `K_Magnete_Deckel` und `K_Magnete_Teilung`. Insgesamt 10 Magnete 6 × 3 (4 Teile) bzw. 2 (2 Teile).
  Einkleben mit Sekundenkleber, Pole beachten: jedes Paar vorher zusammenhalten und die Außenseiten markieren.
- **Varianten** (`GH_Teile`, seit 14.10. spät Vorgabe 4, `Aufbau_Alles` baut die Viertel): 2 = `D11_Unterteil` + `D12_Deckel` (Unterteil auf der Unterseite drucken, Deckel stehend
  auf der linken Stirnseite 169 mm hoch oder liegend mit Stützen). 4 = `D11_Unterteil_A/B` + `D12_Deckel_A/B`, Teilung
  `GH_Teil_X` 84,5 (Makro `D11_D12_Teilung`), bündig ohne Fuge. Zusammenhalt: Die B-Hälften greifen mit Lippen
  6 mm (`GH_Ueberlapp`) innen in A (Unterteil an der Rückwand über die ganze Höhe, Deckel als Ring an Rückwand, Decke
  und Mulde), dazu seit 14.10. nachts Magnetdome quer zur Fuge statt Klemmschrauben (an die kam man schlecht heran):
  Ø9 × 5 je Seite (`GH_KD_*`), mit Steg an Wand bzw. Decke, in beiden Stirnflächen an der Teilung eine Tasche Ø6,2 × 3,1
  für einen Magneten 6 × 3 (`GH_Mag_*`, eingeklebt, 0,1 versenkt). Ring und Lippe von B sind an den Domen über die
  ganze Überlappung ausgespart (bis 21.10. blieben 0,7 mm dünne Reste vor den Domen, die beim Zusammenstecken störten). Unterteil 1 Paar (Rückwand Z 14, unter dem
  Mitnehmer; vorn unter der Platine ist kein Platz für Ø6, dort halten Sockelschrauben und Pult), Deckel 3 Paare
  (Rückwand, Decke hinten und vorn). Die Unterteil-Hälften sind außerdem mit dem Sockel verschraubt, der Deckel wird
  als ein Teil aufgesetzt. Seit 28.11. (Stand 3) zusätzlich vorn im Deckel 2 Fugenschrauben M2 × 10 quer über die
  Teilung (`GH_FS_*`, oben in der Rundung und unten am Pultanschlag), damit sich das vordere Band über dem Pult nicht
  aufbiegt. Jede Hälfte auf ihrer äußeren Stirnseite drucken (A 84,5, B 90,5 mm hoch, Federzungen in der
  Schichtebene). Größen: Unterteil A/B 84,5/90,5 × 120,3 × 44, Deckel A/B 84,5/90,5 × 115,2 × 40. Die ganzen Teile
  liegen dann ausgeblendet in `02_Druckteile_Ganz`.
- **Zusammenbau** (seit dem finalen Check 21.10. in dieser Reihenfolge; „Mechanik zuerst, Unterteil darüber“ geht nicht,
  weil die rechte Stirnwand den Bund der Bronzebuchse von unten trägt): Platine v2 auf den Sockel schrauben →
  Frontleiste D30 vorn auflegen und mit dem Flansch unter die Platinenkante schieben (Laschen über den Löchern v1/v3)
  → Unterteil (A und B zusammengesteckt) aufsetzen, 8 Schrauben von unten → Mechanik von oben einsetzen: Schiene mit
  Wagen und D19, Antrieb als vormontierte Einheit (D02 mit Spindel, Riemenrad, Mutter und linkem Endschalter, D05,
  D04 mit Loslager, Buchse und Wägezelle), D03 mit Motor und Riemen, D29, D07, Akkuwanne; Schrauben von oben bzw. die
  Stütze von D02 von unten → Anschlussblende D26 von oben in die Nut → Stange von rechts durch die Buchse → Pult von
  oben einschieben, 2 Schrauben auf den Säulen → Deckel aufrasten, 5 × M3 × 8 Senkkopf (vorn links/rechts in die
  Stirnwände, hinten links und Mitte rechts in die Rückwand, hinten rechts in die Stirnwand) → Bodenschale unter den
  Sockel (4 Schrauben), Füße auf die Ringe kleben. Öffnen: 5 Deckelschrauben heraus, Deckel gerade nach oben ziehen.
- **Akkuwanne D18** (`D18_Akkuwanne`, Stand 6 seit 27.11., Bilder `skizzen/D18_Akkuwanne_Stand6_*.png`):
  - Akkufach für den Akku 61 × 26,6 × 21,5 hinter dem Motor über dem TMC2209: X 59,1–120,1, Y 7–33,6, Z 34–55,5
    (bei `Hub_Reserve` 5). Boden 1,6 mm, 21,1 mm über der Platine.
  - Wände 1,6 mm, 8 mm über dem Akkuboden, Luft je Seite 0,5. Am Kabelende (links) sind beide Seitenwände auf 14 mm
    offen (`AK_Kabel_L`). An beiden Ecken fehlen Stirnwand und Bodenstreifen (9,8 mm neben dem Steg): Die Leitungen
    kommen längs aus dem Akku und gehen um die Ecke.
  - Links eine feste Haltenase (8 breit, 2 mm über dem Akku, Fase 0,6) auf einem Steg 3 mm dick, mittig zwischen den
    Kabelecken. Rechts eine Rastzunge 12 × 1,8 in der Stirnwand, Schlitze 1 mm bis auf den Boden. Ihr Haken greift
    1,2 mm über den Akku (Rampe 45°, Oberkante Z 57,4), 0,3 mm Vorspannung gegen den Steg. Werte `AK_Nase_*`,
    `AK_Zunge_*`, `AK_Rast_*`.
  - Die Wanne endet an der Rastzunge (X 121,6). Tropfschale über dem Pico und Auffangwannen unter D07 (Stand 5) sind
    am 27.11. entfallen; der Pico ist von oben frei.
  - 2 Füße in den Löchern der Platine (X 67,9 und 113,9, Y 23), je M2 × 12 von unten, Kegelkragen und Kreuzrippen unter
    dem Boden des Akkufachs.
  - Stand 5 (15.–31.10.) trug den 105er-Akku unter Spritze und Wägezelle (X 63,9–168,9, Y 13–33, Z 27–44), Kabelöffnung
    vorn links.
  **Platine v2** als Platzhalter (`Platine_v2_Platzhalter`, einzige Quelle für den Umriss), seit 15.10. Unterseite Z 9,2
  (`Traeger_Hoehe` 3,2 über dem Sockel), vorn zwei Kerben für die Haken des Pults: vorn bis Y −16, Lasche vor
  dem Motor bis Y 11,5, Ecke vorn rechts frei bis Y −7,3 (seit 14.10. spät ohne Kerbe, Dom v2 entfällt). `Platine_v2_DXF` (Stand 2) schreibt daraus
  Umriss und Höhenzonen für KiCad; Zonen in `pcb/anleitungen/Anleitung_10_Layout_Start.md` 3.3.
- **Endschalter D20 Stand 10** (`D20_Endschalter_4`): siehe Makrokopf. Gehäuse ES_Spalt hinter dem harten Anschlag,
  Schaltpunkt 1,3 mm davor (Platzhalter für den Hebel), links Stellweg 2 mm nach links (später schalten).

Die Einträge D11 Unterschale, D17, D12, D14 Bedienfeld, D18 Akkuhalter/Modulhalter und D15 weiter unten beschreiben das
alte Gehäuse (Makros im Archiv `makros/alt/Stand_2026-10-14_vor_Flachpult/`).

**Toleranzprobe:** gedruckt, alle Passungen passen in der kleinsten Stufe (Werte in Abschnitt 6).

**Kaufteil-Platzhalter (`01_Kaufteile`, neu: `Kaufteile_Elektronik.FCMacro`):** K_Schiene, K_Wagen, K_Spindel, K_Rad_gross, K_Rad_klein, K_Festlager_links, K_Festlager_rechts, K_Loslager, K_Stellring, K_Mutter, K_Stange, K_Buchse, K_Motor, K_Waegezelle, K_Spritze, K_Servo_vorn, K_Servo_hinten, K_NH_Stift_links, K_NH_Stift_rechts, K_NH_Magnet, K_NH_Hall, K_NH_Feder, K_Fuesse, K_Traegerplatine, K_Pico, K_Pico_Sockel, K_TMC2209, K_TMC_Sockel, K_HX711, K_Klemmen, K_Flanschschalter, K_Kondensator, K_Endschalter_Min, K_Endschalter_Max, K_Display, K_Tasten, K_DC_Buchse, K_Netzschalter.

**D01 Grundplatte:** Platte zwischen den Gehäusewänden (0,5 mm Luft), 4 mm, Ecken ausgeklinkt (9 mm, hinten rechts nicht: dort steht D04). Löcher mit Muttertaschen unten für Schiene (6), D02 (2), D04 (3; Schrauben von oben). 6 Befestigungen in der Unterschale mit Muttertaschen oben (M3 × 6 von unten). 2 Langlöcher für den Motorhalter mit Mutterkanal unten (6 mm Verstellweg in Y). 4 Dome Ø7 × 5 mit Gewindeeinsätzen für die Trägerplatine. `D01_Korrektur_1` hat Befestigungen und Muttertaschen gegeneinander verlegt und gedreht. `D01_Korrektur_2` (13.10.2026) versetzt die zwei rechten Dome für die Platine v2 nach Y 7,5 und Y 22,5 (`GP_Dom_VR_Y`, `GP_Dom_HR_Y`); bei Y 9,5/32,5 lagen sie unter den Buchsenleisten des gesteckten Pico. Flach drucken, Unterseite unten.

**D02 Festlagerbock:** Lagergehäuse 11 mm dick (X 22,5–33,5), Y 69–97, Z 26–54, zwei Sitze Ø22 von beiden Seiten mit Fasen. Säule hinter dem Wagen (ab Y 86,5) bis zur Grundplatte. Fuß nach rechts mit 2 × M3. Seit 21.10. (`D02_Korrektur_2`) ein Turm 11 × 7,5 auf dem Lagergehäuse hinten bis Z 57 mit Gewindeeinsatz M3 von hinten (Achse X 28 / Z 51,5) für die Deckelschraube hinten links. Stütze vorn (`D02_Korrektur_1`) als Portal:
Bein vor der Schiene vom Sockel bis ins Dach, Dach über dem Wagen bis in die Säule, Keil 45° auf dem Dach zum
Lagergehäuse. Seit 19.10. (Stand 3) ist das Bein mit M3 × 12 Senkkopf von unten durch den Sockel direkt ins Plastik
verschraubt (Kernloch Ø2,5; erst die Fußschrauben, dann diese, Bodenschale vorher ab). Druck auf der linken Fläche
(Lagersitze senkrecht). Montage: Lager einpressen, Spindel, links Passscheibe + Radnabe, rechts Passscheibe + Stellring, spielfrei klemmen.

**D03 Motorhalter:** Platte 4 mm (X 20–24) mit Zentrierloch und 4 × M3 im Raster 31. Fuß nach links mit 2 × M3 in den Langlöchern. Druck auf der rechten Fläche. Riemen spannen: Fußschrauben lösen, Halter nach vorn schieben, festziehen. Seit 15.10. 2 Kernlöcher M2 (Ø 1,6, 6 tief) in der Oberkante bei Y 25 und 40 für den Kabelkanal D29 (setzt `D11_D12_Gestaltung` als Werkzeuge in D03; ist D03 schon gedruckt, nachbohren).

**D04 Zell- und Lagerbock:** Portal rechts im Gehäuse (vorderes Bein vor dem Wagen, hintere Säule und Steg hinter Wagen und Mutter). Trägt das Loslager (Presssitz, Flansch rechts in Senkung), die Bronzebuchse (Sitz mit 0,3 Spiel, mit ausgerichteter Stange eingeklebt, Bund außen an der Stirnwand) und das feste Ende der Wägezelle (Schacht mit 1 mm Luft oben und unten, eingespannt auf den hinteren 25 mm, Schrauben von links durch den Arm). 3 × M3 von oben in die Grundplatte. Gewindeeinsätze für die Deckelschrauben: in der rechten Fläche (Y 92 / Z 57,7) und seit 21.10. hinten im Steg (X 141 / Z 51,5, von hinten, Werkzeug `d04_ds_einsatz_hinten` aus `D11_D12_Flachpult`). Druck auf der rechten Fläche liegend, ohne Stützen.

**D05 Mitnehmer:** Grundplatte auf dem Wagen (3 × M3 × 6), Platte 10 mm mit Mutterflansch links (4 × M3 × 8 Senkkopf in Einsätze), Stangenhülse mit Schulter rechts neben dem Motor. Hinterer Teil dient als Schaltfahne für die Endschalter. Folgt `Kopf_Pos`. Druck auf der Unterseite.
- Stand 1: Schlitzklemme (2 × M3 × 20 nur vor der Stange) hielt die Stange nicht; Kabelweg Ø8 + 3-mm-Kanal zu fummelig.
- `D05_Korrektur_1`: separater `D05_Klemmdeckel` oben (auf der Trennfläche drucken), 2 × M3 × 12 in Einsätze links und rechts der Stange, Spalt 0,5. Kabelausgang und Kabelraum oben offen (Kabel von oben einlegen), Schulterloch = Rohr innen, vordere Schulterhälfte entfällt.
  Seit 29.09. (Phase 2): Klemmschrauben 3,5 mm hinter dem Rohrende (`ZM_Deckel_Schraube_X`), rechts daneben der Querstift
  M3 × 12 Senkkopf waagerecht von vorn (`ZM_Querstift_…`, 2 mm unter der Rohrachse, Kopf 0,3 versenkt), greift 1 mm in die
  vordere Rohrwand und ragt nicht ins Rohr. Montage: durch das Kernloch mit 2,4 anbohren, Rohr ausbauen, auf 3,2 aufbohren.
- `D05_Korrektur_2` (13.10.2026): Freiraum vor dem Wagen (Y bis `ZM_Frei_Y1` 58,0, 0,5 vor dem Wagen) von unten bis
  `ZM_Unten_Z` = Stangenunterkante − `ZM_Wand` = Z 31. Platz für Zone C der Platine v2 (17,4 mm statt 5,4 mm). Unter
  dem Kabelausgang bleiben 2 mm, unter dem Einsatz der vorderen Klemmschraube 1,25 mm, zur vorderen Wagensenkung 0,9 mm.
  Druck weiter auf der Unterseite, der vordere Block braucht jetzt Stützen (12 mm über dem Bett).
  Bild `skizzen/D05_Korrektur_2_Schnitt_X64.png`.
- `D05_Korrektur_4` (21.10.2026): Stangenklemme fester gegen Verdrehen, Rohr unbearbeitet. Spalt `ZM_Spalt` 1,0 (Deckel
  0,5 höher, Mitnehmer-Oberkante bleibt), Prismensitz (Sechskant SW 12, Anlage an je zwei Schrägen 60° gegen die
  Klemmrichtung, außen R `ZM_Prisma_R` 6,5, Scheitelluft 0,2 × 4 mm), vier TPU-Polster `D05_Polster_*` (9,5 × 3 × 1,
  0,3 Überstand, Taschen 0,1 schmaler; abschaltbar mit `ZM_Polster` 0), drei Klemmschrauben M3 × 10 (vorn X
  `ZM_Schraube_Xv`, hinten `ZM_Schraube_Xh1`/`Xh2`), Deckel hinter dem Kabelraum bis `ZM_Deckel_Xh0` verlängert,
  Querstift entfällt. Mit Polstern liegt der Deckel beim Aufsetzen ≈ 2,2 mm über dem Mitnehmer, im Modell (Polster
  0,3 zusammengedrückt) 1,0. Mitnehmer und Deckel in PETG drucken, Polster TPU 95A flach, 100 % Füllung. Nach jedem
  Lauf von `D05_Mitnehmer` oder `D05_Korrektur_1` wiederholen (die Prüfungen von K1–K3 melden dazwischen Polster im
  alten Deckel, das ist ein Zwischenstand). Bild `skizzen/D05_Korrektur_4_Klemme.png`.

**D07 Flanschgabel:** (Seit 15.10. nachts in `D07_Flanschgabel_4` selbst: Einlauftrichter `FG_Einlauf` 1,4 × `FG_Einlauf_H` 2,8 an den oberen Innenkanten des Schlitzes (63°, oben 6,1 mm breit, der Flansch findet den Schlitz mit bis zu 1,5 mm Versatz), Fase `FG_Fase` 0,5 an den übrigen Oberkanten; Schlitz, Schalter und Schrauben unverändert, Führung des Flanschs unter dem Trichter 9,2 mm. Bild `skizzen/D07_Einlauftrichter_Schnitt.png`.) Am freien Ende der Zelle, Anlage nur auf den vorderen 25 mm. Zwei Wände mit Schlitz Flansch_T + 2 × 0,25, Freischnitt für Zylinder und Kolbenstange. Flansch liegt 1 mm über dem Gabelboden. 2 Schrauben von rechts in die Zelle, versenkt. Tasche für den Flanschschalter unter dem Schlitz. Luft zu Frontwand, Stirnwand und Deckel je 1 mm. Druck auf der Unterseite. Seit 25.10. sind die 2 × M2 × 8 am Flanschschalter (`FG_Kopf_T` 1,8, `FG_Kopf_D` 3,5) in einer 1,0 mm tiefen Kopfsenkung Ø 4,8 mm (`FG_Kopf_Senk_D` 4,6 + `Loch_liegend` 0,2, passend für Innensechskant- und Sechskantköpfe) in der rechten Wand von D07 versenkt (`FG_Kopf_Ueberstand` = `FG_Kopf_T - 1` = 0,8 mm): Der Kopf endet 0,2 mm vor der Innenfläche der Stirnwand und 1,2 mm vor dem Grund der Deckelnut (`DK_FS_Nut_T` 1,0 mm), das Gewinde greift über die volle linke Wand (1,05 mm, Steg rechts 0,1 mm), die Spitze bleibt 0,6 mm vor der Wägezelle (`skizzen/D07_Schalterschrauben.png`).

**D08 Antriebskopf (drei Teile, Stand 3):** Hauptteil mit Druckfläche und zwei verdeckten Servotaschen (von hinten, mit Schlüsselloch-Dom), Stangenbohrung mit Schulter, Kondensatortasche; Klappe hinten (5 × M3 × 10, 8,5 mm dick; die fünfte Schraube mittig unter den Servos seit 29.09.); Klemmdeckel unter der Stange (4 × M3 × 12, Spalt 0,5) mit Querstift M3 × 5 Senkkopf von unten (`FK_Stift_…`, Loch Ø3,2 in der unteren Rohrwand). Beim Fördern halten Klemme und Querstift den Zug, die Schulter trägt nur beim Aufziehen (0.5). Hauptteil auf der Druckfläche drucken, Klappe auf der Außenseite, Klemmdeckel auf der Unterseite.
- Seit 30.09. ist die Tasche für Kondensator und Servokabel zwischen den Servos größer: Radius 9,5 statt 5,25 (`FK_Kond_R`, vom Nutzer festgelegt, steht in `Messwerte`), 19,5 statt 16,5 mm tief (`FK_Kond_Tiefe` = Kond_L + 3,5). Es bleiben 6,5 mm zu den Servotaschen, 5 mm zur Druckfläche und 4 mm zum Einsatz unter den Servos.
- `D08_Form_Flachpult` (15.10., ersetzt `D08_Fasen`): Außenform in der Formsprache des Gehäuses. Profil (Y-Z, in X
- `D08_Korrektur_3` (30.10.2026): Stangenklemme des Kopfs wie D05_Korrektur_4, so fest wie möglich gegen Verdrehen, Rohr unbearbeitet. Spalt `FK_Spalt` 1,0 (Streifen um die Fuge aus Kopf und Deckel, je 0,25; Einsatzlöcher 0,55 tiefer), Prismensitz (Sechskant SW 12, Anlage an je zwei Schrägen 60°, außen R `FK_Prisma_R` 6,4, Scheitelluft 0,2 × 4), vier TPU-Polster `D08_Polster_*` 17 × 3 × 1 (`FK_KP_*`, 0,3 Überstand, abschaltbar mit `FK_KP` 0), Querstift entfällt (`FK_Querstift` 0), weiter 4 × M3 × 12. Kopf und Deckel in PETG, Polster TPU 95A flach. Nach jedem Lauf von `D08_Antriebskopf_3`, `D08_Korrektur_1`, `D22_Druckpolster` oder `D08_Form_Flachpult` wiederholen. Bild `skizzen/D08_Korrektur_3_Klemme.png`.
  gezogen): Front in der Ebene der Gehäusefront (12°), Hals vorn parallel dazu, oben vorn ein Bézierbogen 10 × 7 wie
  oben an der Gehäusefront, oben hinten R10 wie Ecke_R am Gehäuse, unten vorn ein Bogen 10 × 12, Hohlkehlen 8 zum
  Hals, Hals hinten 6, unten 2 (`FK_F_*`). Fase 1,4 (= `GH_Fase`) an allen Kanten der Stirnseiten (Druckfläche,
  Klappe hinten), keine an den Teilungen. Dafür ist der Kopf oben und hinten 2 mm größer; die neue Form umschließt
  die alte ganz (Prüfung), Servotaschen, Schlüsselloch, Kondensator, Einsätze und Schrauben sind unverändert, die
  Wände nur dicker (Servotaschen mind. 2,46 statt 2,0). Die Tasche der Klappe folgt dem neuen Umriss mit 2 mm Wand
  (nur größer). Kopf 33 × 86 × 75 mm. Neu zu drucken: alle drei Teile. Seit 15.10. nachts oben ein eingeprägtes
  Piktogramm (Stand 2): Verbotszeichen mit Hand Ø 18,8 (`FK_F_Pikto_D`), mittig, 0,6 tief (`FK_F_Pikto_T`; Werkzeug
  `d08g_piktogramm`). Text darunter möglich (`PIKTO_TEXT`, Arial Black), seit 15.10. auf Wunsch aus.
- `D08_Korrektur_1`: Klappe mit einer großen Tasche statt Kanälen. Die Stützklötze hinter den Servowellen (0,3 mm hinter den Servoböden im Modell) sind seit 06.10. entfernt: Am Druck standen sie wieder gegen die Servos, die Klappe lag nicht bündig, der Nutzer hat sie abgetragen (wie schon bei Korrektur 2). Hinter den Servos bleiben jetzt 1,2 mm frei bis zum Taschenboden; `FK_Stuetze_*` gelöscht. Seit 29.09. Wand und Boden 2 statt 1,6 mm (`FK_Klappe_Rand`, `FK_Klappe_Boden`), damit sich die Klappe nicht mehr an den Ecken wegbiegt.
- `D22_Druckpolster` (neu 29.09.): TPU-Scheibe Ø28 × 1,5 (`DP_D`, `FK_Polster_T`) auf der Druckfläche, drei Noppen Ø2 × 1,5 auf R 9 in Löchern der Druckfläche (Makro schneidet sie in D08), zusätzlich geklebt. Kleiner als der Kolbenflansch, damit das Band der Ärmchen frei bleibt. Druck flach auf der Vorderseite, Noppen oben.
- `D08_Korrektur_2` (tiefe Servomulden für den mit Stand 2 gemessenen Überstand) ist mit Stand 3 überholt und archiviert.

**D09 Greiferärmchen (zwei, Stand 4, `D09_Greiferaermchen_4`, Bild `skizzen/D09_Stand4.png`):** direkt auf die Servowellen gepresst (Bohrung etwas unter Wellen-Ø) plus Hornschraube M2.
- **Stand 5 (06.10., `D09_Arme_5`, auf Stand 4 aufgesetzt, `ZURUECK = True` stellt Stand 4 her, Bild `skizzen/D09_Stand5.png`):** ein Umriss je Arm: von der Nabe eine gerade Tangente zum Band, unten die Kante des alten Stegs – keine Stufe mehr zwischen Nabe und Steg. Geschlossen oben flach auf `FA_Oben` (= Kopfoberseite `FK_Z1`, Band dort noch 1,7, Lippe 4,5), der hintere Arm ist derselbe um 180° gedreht (unten flach) – zwei gleiche Teile. Bogen `FA_Bogen` 100° (vorn 80–180°, hinten 260–360°), die Lücken (80°, Sehne 19,7) bleiben 10 mm schmaler als der Flansch. Fase `FA_Fase` 0,6 an allen Kanten der Außen- und Kopfseite und an den Ecken des Umrisses, Einlaufschräge an der Stangenöffnung. Frei zum Herausheben ab 48° (Öffnung 70°: 22° Reserve); offen 12,2 mm über dem Kopf (Stand 4: 17,7) und 2,0 mm vor der Kopfvorderkante. Nabe, Bohrung, Lippe, Tasche und Kinematik unverändert. Nach jedem Lauf von `D09_Greiferaermchen_4` erneut ausführen.
- **Magnetkupplung D28 (`D28_Magnetkupplung`, nach `D09_Arme_5`, `ZURUECK = True` stellt Stand 5 her, Bilder
  `skizzen/D28_Magnetkupplung_*.png`):** Je Arm drei Teile.
  - **`D28_Huelse`** (weiß, versteckt): wird statt der Nabe auf die Keilwelle gepresst (Wand 1,4) und reicht durch
    das Loch der Kopfwand bis 0,3 vor den Servodom. Vorn hat sie einen Sechskantstift SW 4.
  - **`D28_Mitnehmer`** (weiß, außen vor dem Arm, Stand 2 seit 15.10. spät nachts): runde Nabe R 6,5 (`KU_Nabe_R`)
    und ein Flügel, Umriss = Hülle aus Nabe und den beiden Magnetsitzen. Der Flügel zeigt von der Spritze weg
    (`KU_Fluegel_W` 115°: vorn nach vorn oben, hinten nach hinten unten). Darin zwei Magnete 6 × 2 (6,6 mm von der
    Welle, 85° auseinander) und dazwischen eine radiale V-Rippe (0,4 hoch, Flanke 30°). Er sitzt auf dem Sechskant;
    eine Schraube M2,5 × 10 hält Mitnehmer und Hülse auf der Welle (2,6 mm Eingriff; die Welle des MG90S hat M2,5,
    gemessen 15.10.; Kopf bis Ø 5 × 2,5 in der Senkung, `KU_Schraube_D`, `KU_Kopf_*`; Sechskant dafür SW 4,5).
  - **Arm D09:** dreht frei auf der Hülse (Lager 3,6 lang, 0,15 Luft). Vorn hat er denselben Umriss wie der
    Mitnehmer (bündig) mit Gegenmagneten und Rastkerbe 0,5 tief. Die alte Nabe in der Kopfwand entfällt.
  - **Variante kompakt (seit 29.10., `KU_Kompakt` = 1, Vorgabe):** Nabe R 4,5 statt 6,5 und Lagernabe hinten R 4,95
    statt 5,45. Der Kolbenflansch hat beim Heranfahren 2,7 statt 0,7 mm Luft je Seite, an der Druckfläche 2,25 statt
    1,75. STL mit Endung `_kompakt` (Arme und Mitnehmer), Hülsen unverändert. `KU_Kompakt` = 0 baut die gedruckte
    Form.

  Platz: Vor der Druckfläche darf alles, was sich um die Servowelle dreht, nur Radius 22,2 − 15 − 0,7 = 6,5 rund sein,
  sonst stößt der Kolbenflansch beim Heranfahren daran (Stand 1 vom 15.10. nachts hatte eine runde Scheibe Ø 20,2
  und hätte gestoßen). Der Flügel ist geschlossen von der Spritze weg gerichtet und dreht beim Öffnen weiter weg.
  Hinter dem Arm ist kein Platz (Servodom 1,3 mm hinter der Druckfläche). Eine Kupplung im Kopf würde beim Aufziehen
  ausrasten, weil der Flansch den Arm vom Kopf wegzieht. Deshalb sitzt der Mitnehmer außen und ist ein eigenes Teil.
  Rippe und Kerbe sind gegenüber dem Vorschlag des Nutzers (Kegel am Mitnehmer innen) so verteilt, dass jedes Teil
  beim Druck mit einer glatten Fläche auf dem Bett liegt.

  Beim Aufziehen drückt der Flansch den Arm gegen den Mitnehmer, die Kraft geht wie bisher über Schraube und Welle.
  Reißt jemand am Arm, läuft die Rippe aus der Kerbe; der Arm weicht dabei 0,4 zum Kopf aus (Platz 0,5 an der
  Schulter und am Band). Die Kupplung rutscht ab etwa 0,06 Nm (grob geschätzt, am Band etwa 3 N); beim Loslassen
  ziehen die Magnete den Arm zurück. Prüfungen: Weg des Flanschs beim Heranfahren und beim Herausheben bei 70° offen
  frei, keine Überschneidungen geschlossen, halb und ganz offen.

  Montage: Magnete mit Sekundenkleber einkleben (Pole so, dass Mitnehmer und Arm sich anziehen). Arm auf den Stift der
  Hülse stecken, Hülse in Geschlossen-Stellung auf die Welle pressen, Mitnehmer aufsetzen (Flügel deckungsgleich mit
  dem Arm), Schraube eindrehen. Druck PETG: Hülse stehend, Mitnehmer auf der Außenseite (Rippe oben), Arm wie bisher.
  Ungetestet: Haltemoment und Rückstellung brauchen eine Druckprobe. Wird `KU_Mag_T` 3 (6 × 3), wird das Lager
  kürzer (Prüfung meldet es).
- Jeder Arm: Nabe, Steg, Bogen um den Kolbenflansch. Das Band liegt mit 0,3 mm Luft außen um 120° des Flanschrands (2,5 dick, reicht bis 0,5 mm vor die Druckfläche); die Lippe hinter dem Flansch reicht von Radius 12,5 bis zum Band (Stange dort 22 breit, 1,5 Luft), 3,5 dick, 0,5 hinter dem Flansch. Der Flansch sitzt zwischen Druckfläche und Lippe und wird am Umfang zentriert.
- Diagonal: vorderer Arm über die Oberseite (60–180°), hinterer unter der Unterseite (240–360°).
- Öffnen: beide Servos in dieselbe Richtung, 70° (`FA_Offen`); ab 60° lässt sich die Spritze nach oben herausheben (Prüfung im Makro). Der vordere Arm steht offen bis 1,3 mm vor die Kopfvorderkante und bis Z 120.
- Montage: Servos auf „geschlossen“ fahren, Ärmchen in geschlossener Stellung aufpressen. Ein Polster auf der Druckfläche darf nicht größer als der Kolbenflansch (Ø30) sein.
- Druck auf der Außenseite (Rückseite der Lippe), ohne Stützen, PETG. Erst ein Ärmchen drucken und Sitz auf der Welle sowie den Griff am Flansch testen.

**D10 Niederhalter, Version 4** (`D10_Niederhalter.FCMacro`) **+ `D10_Korrektur_1`** (Spiegelung): zwei Druckteile (Formen im Makro berechnet), fünf Kaufteile (Stifte, Magnet, Hall-Sensor, Feder).
- D10_Lagerbock: geschlossener Block auf dem Deckel (Z 80), zwei Wangen mit eingeklebten Stiften (Bohrung −0,1), Bahn und Wiege für den Bügel, hinterer Block mit 2 Einsätzen von unten (X 102/118), Hall-Tasche unter der Nabe (seit 30.09. nach dem gemessenen Sensor 4 × 1,5 × 3: Tasche 4,1 × 1,6; seit 01.10. unbenutzt, Hall-Sensor entfällt vorerst), Schlitz für den festen Federschenkel (nach der Spiegelung links). Seit 01.10.2026 ohne die halb abgesenkte Einführschräge davor (über diese Stufe rutschten die Schenkel heraus): Die Vorderwand steht jetzt 4,8 mm hoch gerade bis unter die Bahn des Bügels, der Boden liegt 0,5 mm tiefer (`NH_Schlitz_Unter` 1,0 unter dem Schenkelende, 3 mm Boden bleiben). Schnitt: `skizzen/Niederhalter_Schenkelschlitz.png`. Druck auf der Unterseite.
- D10_Buegel: Kralle, Nabe mit Achsbohrung Ø4,1 (bei Schwergängigkeit auf 4,2 aufreiben), Federtasche (nach der Spiegelung links), Anschlagnut (nach der Spiegelung rechts), Magnet in der Mitte. Druck nach der Spiegelung auf der **rechten** Stirnfläche.
- Axialspiel Bügel zu den Wangen je 1 mm. Feder: siehe Kaufteile.
- Seit 30.09.: **zwei Federn** hintereinander in der tieferen Federtasche (`NH_Feder_Anzahl`, Tasche `NH_Tasche_T` = 2 × Windungspaket + 0,2 (`NH_Feder_Abstand`) + 0,3 (`NH_Tasche_Luft`)), gleich herum eingebaut: beide beweglichen Schenkel im selben Schlitz der Nabe, beide festen Schenkel durch dasselbe Fenster in denselben Schlitz im Lagerbock. Doppelte Haltekraft bei gleichem Federweg. Bügel gleich breit. Stifte bleiben 4 × 20 / 4 × 12: Axialluft auf der Federseite 0,5 (`NH_Spalt_Feder`), Abstand der Pakete 0,2, Tasche 0,3 Luft, langer Stift 0,4 mm tiefer in der Wange (`NH_Stift_Versatz`, bis kurz vor den Magneten); Führung im Bügel ca. 3,4 mm (Prüfung mindestens 3). Achsschnitt: `skizzen/Niederhalter_Achsschnitt.png`.
- Tragegriff am verlängerten Lagerbock (30.09. entworfen, `D10_Korrektur_2`) auf Wunsch des Nutzers verworfen; das Makro liegt in `legacy/makros_verworfen/`.

**D10 Niederhalter „Haube“** (`D10_Niederhalter_Haube.FCMacro`, 06.10.2026, Version 2 vom 13.10.2026 mit Einzelschlitzen für die Federschenkel, `skizzen/Haube_Federaufnahme.png`): zweiter Niederhalter neben Version 4 (beide bleiben im Modell, `ZEIGEN` = "Haube" oder "Alt" schaltet die Sichtbarkeit). Entwurf D mit der geteilten Kralle aus C (`skizzen/Niederhalter_Entwuerfe.png`), Ergebnis `skizzen/D10_Haube_Stand1.png`. Gleiche Drehachse (`NH_Y`, `NH_Z`), `Niederhalter_Winkel`, Anschläge (−26° leer, 31° offen), Federn und Stifte wie Version 4; Werte mit Präfix `NHH`, alles andere aus den `NH`-Werten. Breite 45 mm (X 87,5–132,5), Tiefe wie bisher bis Y 74, oben bündig auf Z 104,7. Ohne Hall-Sensor und Magnet. Zum Einlegen nötig 28,5° (Anschlag 31°).
- D10H_Buegel (einteilig): zwei Seitenwände 8 mm (`NHH_Wand`), vorn als Finger über dem Zylinder (Kralle wie bisher, 0,35 Luft), Stirn um `BV_Winkel` geneigt wie das Bedienfeld, Griffrille 1,4 × 0,8. Hinten an jeder Wand eine Gelenkscheibe R 11,65 um die Achse (`NHH_Scheibe_R`: 0,5 mm vor dem senkrechten Einlegeweg der Spritze), oben abgeschnitten. Zwischen den Wänden ein Steg (Y 44,3–52,05) mit je einem Einzelschlitz für jeden langen Federschenkel (seit Version 2; vorher ein durchgehender Schlitz, in dem die Federn seitlich wanderten): Schlitzbreite Draht + 2 × `NHH_Schenkel_Spiel` (0,2), zwischen den Schlitzen 3,4 mm Material, rechter Schlitz 0,5 mm vor der Wand, an der Öffnung ein Einlauftrichter 45° (`NHH_Trichter` 0,8 je Seite, in X und quer). Stifte in Sacklöchern innen eingeklebt (außen 2,2 bzw. 4,2 mm Haut). Anschlagnocken an der Innenseite der linken Wand (R 5–10,5, 24°, 2,5 hoch). Druck kopfüber auf der ebenen Oberseite, ohne Stützen.
- D10H_Turm: Lagerbock zwischen den Wänden (X 96–124, 0,5 Luft), vorn bei Y 52,55 (hinter dem Steg, damit er senkrecht aufgesetzt werden kann; die Federtasche ist vorn offen), dazu hinten außen die Rückenblöcke (bündig mit den Wänden, Gegenkontur R 12,05 um die Scheiben). Stiftlager, Federtasche (rechts, `NH_Tasche_T` tief) und Anschlagnut (links, mit Einführweg) sind nach unten offen. Je kurzem Schenkel ein Einzelschlitz senkrecht über der Tasche (seit Version 2, gleiche Breite wie im Steg; Rückwand trägt die Federkraft, Einlaufschräge 0,6), unten am Austritt aus der Tasche ein Einlauftrichter 45°, weil der Turm von oben über die Federn gesetzt wird. 2 Einsätze von unten wie D10 (X 102/118, Y 69,55): Die Löcher im Deckel passen ohne Änderung. Druck auf der Unterseite.
- D10H_Fuss: wird von unten in den Turm geschoben (Tol_Fest), Wiegen unter beiden Stiften, Block unter den Windungen (0,7 Luft), außen unter den Gelenkscheiben die Seitenteile (Kontur R 12,05, vorn bis Z 87). Hält, sobald der Turm auf den Deckel geschraubt ist. Druck auf der Unterseite.
- Stifte: kurzer 4 × 12 links (5,5 in der Wand geklebt, 6 Lager im Turm), langer 4 × 20 rechts (3,5 geklebt, 12,5 durch die Federn, 3,5 Lager im Turm, wie bisher). Die Stifte drehen mit dem Bügel in den Lagern des Turms.
- Federn: dieselben zwei Federn, aber umgedreht: der lange Schenkel (`NH_Schenkel_L2`, 12) ist beweglich und liegt im Steg (Richtung `NHH_Bew_W` 149° bei geschlossenem Bügel), der kurze (`NH_Schenkel_L1`, 5,5) ist fest und steht senkrecht nach oben im Turm (`NHH_Fest_W` 90°). Die schon gekürzten Federn aus D10 passen so ohne Nacharbeit. Federweg wie bisher 5° + 26° + 31° = 62° (max. 63°).
- Montage: (1) Federn mit dem langen Schenkel voran je in ihren Einzelschlitz im Steg schieben (der Trichter führt), bis die Schenkelspitze am Schlitzende anliegt; die Windungen hängen dann vor dem Stiftloch und bleiben an ihrem Platz. Langen Stift von innen durch die Windungen in die rechte Wand, kurzen in die linke Wand, einkleben. (2) Bügel 2° vor der Leer-Stellung halten (−24°, `NHH_Mont_W`), Turm von oben aufsetzen (Stifte, Windungen, Nocken und kurze Schenkel gleiten in die unten offenen Schlitze; eine Einlaufschräge spannt die kurzen Schenkel um ca. 7° vor). (3) Fuß von unten einschieben. (4) 2 × M3 × 8 von unten durch den Deckel in den Turm. Das Makro prüft das senkrechte Aufsetzen von Turm und Fuß.
- Der Hall-Schlitz im Deckel (für Version 4) liegt verdeckt unter dem Fuß.

**D11 Unterschale** (`D11_Unterschale.FCMacro` + `D11_Korrektur_1.FCMacro`):
- Boden 2 mm, Wände 2,5 mm bis zur Trennfuge Z 28 (Korrektur 1, vorher 40), Fase 1,5 an den vier unteren Außenkanten. Falz: Feder innen an der Wand, 1,2 dick, 2,5 hoch.
- Schraubsäule vorn links (bis 0,5 mm an die Ausklinkung der Grundplatte), M3 × 16 von unten, Kopfsenkung Ø6,2 bis Z 17, darüber 0,2 mm Opferschicht, Durchgang bis zur Trennfuge.
- Vorn rechts (Korrektur 1): hohe Säule bis Z 52 (1 mm unter D07), 0,1 mm Luft zu den Deckelwänden, waagerechter Gewindeeinsatz von rechts bei Y 7, Z 41,25. Die senkrechte Schraube vorn rechts entfällt.
- Boden: 6 Löcher für die Befestigung der Grundplatte, Freilöcher Ø4,4 unter allen Schrauben von oben (Schiene, D02, D04) und unter den Langlöchern des Motorhalters.
- Stirnwand rechts: Zunge Y 49–73 bis Z 40 mit halber Durchführung Ø17 um die Buchse (0,5 Luft), außen Senkung Ø21 × 0,5 um den Bund. Die Grundplatte samt Buchse, Stange und Kopf lässt sich von oben einsetzen. Micro-USB-Fassung für den Pico (Korrektur 2): Kontur des Buchsenkragens aus dem STEP (Achteck 8,0 × 2,93) + 0,2 rundum, gerade durch die Wand, außen mit R1 nach innen gewölbt auslaufend (außen 10,4 × 5,3). Bezug ist die Oberseite der echten Platine (Pico 1,0 mm dick, das STEP-Modell 1,6 mm; die Buchse im Modell sitzt deshalb 0,6 mm höher, geprüft wird mit dem abgesenkten Modell). Die Mündung ist bündig mit der Außenfläche. Bleibt bewusst so eng (Spritzwasser, Nutzer 06.10.). Seit 06.10. sitzt sie im Boden einer rechteckigen Mulde außen (`US_USB_Mulde_B/H/T` 13 × 9 × 1,8, Restwand 0,7, Einlauf R0,3), damit dicke Steckerkörper näher an die Buchse kommen (Mündung 1,2 hinter dem Muldenboden statt 3,0 hinter der Außenfläche). Die alte Tasche für die Platinennase (`d11_pico_pcb`) entfällt, seit Pico_Versatz_1 endet die Platine 1,6 mm vor der Wand.
- Kaufteil K_Fuesse: 4 Gummifüße, Mitte 28 mm von den Stirnseiten und 15 mm von Front und Rückseite.
- `D11_D12_Ecken_Rastnase` (30.09.): Die Rundung der senkrechten Kanten ist seit dem Abend wieder abgeschaltet (`DK_Ecke_V` = 0, Nutzer: vorher besser); aktiv bleiben die Rastnasen. Mit `DK_Ecke_V` > 0 (höchstens 4) wieder einschaltbar: senkrechte Außenkanten R (`DK_Ecke_V`), Innenraum R − Wand, Feder und Nut folgen der Rundung, die Bodenfase läuft als 45°-Kegel um die Ecken; die hohe Säule vorn rechts behält über der Nut 0,1 mm Luft zur Rundung. Rastnasen und Rastzungen (Stand 06.10., siehe D12): an der linken Stirnwand Vertiefungen in der Feder, die dort innen einen Sockel hat (0,9 dick, Innenraum-Werkzeuge entsprechend gekürzt), in der Rückwand innen zwei Taschen für die Haken der Rastzungen (1,05 tief, außen bleiben 1,45). R4, weil vorn rechts die Senkung der Stirnwandschraube 3,8 mm vor der Ecke liegt (R8 nur mit versetzter Schraube).
- Hälften D11_A/D11_B (`D11_D12_Halbe_3`, 05.10.): Überlappung X 78,5–84,5, außen Haut von A (1,2 vorn und hinten, untere Hälfte des Bodens), innen Lippe von B, an der Rückwand (ab Z 12, über der Grundplatte) und vorn (Z 20–36,5, zwischen Elektronikträger und Bedienfeld) um 1,3 nach innen verstärkt; oben am Band (über Z 37, Feder für das Bedienfeld) ist A voll. A und B auf dem Tisch in X zusammenschieben; die Schrauben GP_S4/GP_S5 der Grundplatte liegen auf der Fuge und klemmen beide Böden. Schattenfuge vorn und hinten.
- `D11_Korrektur_3` (29.09.): Band vorn zwischen den Wangen des Deckels (X 12,2–139,8, 3,5 dick) bis zum Knick Z 39, Oberseite rechtwinklig zum Bedienfeld (fällt nach hinten um 25° ab), darauf eine Feder 0,8 × 1,3 für die Nut des Bedienfelds.
- Druck auf dem Boden, ohne Stützen. Druckhöhe 52 mm (Säule vorn rechts), Wände 30,5 mm, Band 39 mm.

**D17 Elektronikträger** (`D17_Elektroniktraeger.FCMacro`, fertig):
- 3D-Druck-Montagehalterung für die gesamte Elektronik als Ersatz für eine geätzte Leiterplatte oder Lochrasterplatine.
- Abmessungen Grundkörper: $L = 103,5\text{ mm}$ ($X = 56,5\text{ bis }160,0$), $B = 35,5\text{ mm}$ ($Y = 3,5\text{ bis }39,0$), $H = 9,0\text{ mm}$ ($Z = 11,0\text{ bis }20,0$).
- Liegt plan auf den 4 Domen von D01 Grundplatte bei Z 11, mit 4 × M3 (Zylinderschrauben nach DIN 912 versenkt) fest verschraubt.
- Vordere rechte Ecke mit passgenauer Ausklinkung ($X \ge 156,0$, $Y \le 12,0$) für absolut kollisionsfreien Freigang um die D11 Schraubsäule `US_Saeule_X1` ($0,000\text{ mm}^3$ Kollision).
- **Adafruit TMC2209 Stepper Motor Driver Breakout Board (PID 6121):**
  - Links platziert ($X = 58,0\text{–}84,67$, $Y = 8,935\text{–}33,065$) unmittelbar neben dem NEMA 17 Schrittmotor für kürzeste Motorleitungen.
  - Passgenaue Tasche 27,27 × 24,73 mm auf Auflagehöhe Z 15,5 mit offenem Verdrahtungsschacht (20,67 × 18,13 × 3,6 mm) darunter für Stiftleisten und Lötstellen.
  - 3 × M2 × 6 direkt ins Plastik (seit 29.09. Kernloch Ø 1,8 = `ET_M2_Kern`, 6 mm tief) in stabiler Dreiecksanordnung (Lochraster 21,59 × 14,605 mm).
  - Originales STEP-Modell `TMC2209.step` (`PCB_Component`) mit Klemmen und Kühlkörper passgenau ausgerichtet. Die veralteten `K_Klemmen` wurden entfernt, da der Adafruit-Treiber eigene Motorklemmen besitzt.
- **HX711 Wägezellen-Verstärker:**
  - Mittig platziert ($X = 86,0\text{–}107,0$, $Y = 4,0\text{–}38,0$), quer orientiert (21 mm in X, 34 mm in Y, um −90° gedreht) für perfekte Raumausnutzung und 4,5 mm Sicherheitsabstand zum D05 Mitnehmer ($Y \ge 44,0$).
  - Passgenaue Tasche 21,6 × 34,6 mm auf Auflagehöhe Z 15,5 mit Verdrahtungsschacht (16,0 × 28,0 × 3,6 mm).
  - 2 × M2 × 6 direkt ins Plastik (seit 29.09. Kernloch Ø 1,8, 6 mm tief) bei $X = 88,658$ und $X = 103,858$ ($Y = 8,375$, Lochabstand $15,20\text{ mm}$), exakt kongruent mit den Befestigungsbohrungen des aktualisierten `HX711.STEP` Modells (`Part__Feature658`).
- **Raspberry Pi Pico:**
  - Rechts platziert ($X = 115,89\text{–}166,89$, $Y = 12,0\text{–}33,0$), umgedreht mit Micro-USB-Port nach rechts (+X), USB bündig am Durchbruch in der Stirnwand von D11. Träger jetzt $L = 108,5$ ($X$ bis 165,0), 2 × M2 links.
  - Durch den Y-Start bei $Y = 12,0\text{ mm}$ liegt der Pico vollständig kollisionsfrei nördlich der D11 Schraubsäule ($0,000\text{ mm}^3$ Kollision).
  - Großzügiger Freischnitt (14 mm breit) an der rechten Stirnwand für freien Zugang zum Micro-USB-/USB-C-Anschluss (Firmware-Updates und Debugging ohne Ausbau).
  - 2 × M2 × 6 am linken Ende (Kernloch Ø 1,8 mm, 6 mm tief, 11,4 mm Lochabstand).
  - Pinschlitze (seit 29.09.): beginnen bündig an der linken Taschenwand (0,57 mm vor der ersten Lötstelle) und laufen rechts 1 mm über die letzte Lötstelle aus dem Träger hinaus. Ein Schlitz, der links über die Tasche hinausragt, ergab ein offenes STL-Netz.
  - Reales STEP-Modell `Pico_Pi.step` (`RaspBerryPi_Pico_v37`) exakt auf Tasche und Auflage ausgerichtet.
- **Display ST7789V2:**
  - 1,69" Display STEP-Modell `ST7789V2.stp` (`Display_1_69_ST7789V2`) in Querformat. Die Lage setzt jetzt D14 (Glas mittig im Fenster, in der Glastasche).
- **DC-Stromversorgungsbuchse (5,5 × 2,1 mm Panel Mount):**
  - Reales STEP-Modell `DC-Buchse.STEP` (`DC_Jack_Panel_Mount_ASSY` -> `DC_Buchse`) an D15 Rückwand, Lage aus D15 ($X = 70$, $Y = 100$, $Z = 62$).
  - Frontflansch liegt bündig außen an der Rückwand an, M10/M11 Gewindekörper und Befestigungsmutter ragen ins Gehäuseinnere ($Y \in [83,2; 100,0]$), Lötösen frei zugänglich. Montagebohrung in D15: $\varnothing 10,5\text{ mm}$.
- **Netz-Wippschalter (Snap-In Montage 15 × 10,5 mm):**
  - Dummy `K_Netzschalter` an D15 Rückwand, Lage aus D15 ($X = 86,5\text{–}101,5$, $Z = 56,75\text{–}67,25$), gleiche Mittelachse wie die DC-Buchse ($Z = 62$).
  - Exakt nach Vorgabe dimensioniert für Snap-In Montage mit Ausschnittmaß $15,0 \times 10,5\text{ mm}$ (Körper durchdringt 2,5 mm Wand), Außenkragen $16,5 \times 12,0\text{ mm}$, Wipptaste und Löt-/Flachsteckkontakten im Gehäuseinneren.
- **Kabelmanagement & Zugentlastung:**
  - Durchgehende Längskabelkanäle vorn und hinten sowie 4 Kabelbinder-Schlitze (2,0 × 2,5 mm) zur sauberen Zugentlastung aller Kabelbäume.
- **Bereinigung der Dummys:**
  - Veraltete Quader-Platzhalter (`K_Pico`, `K_TMC2209`, `K_HX711`, `K_Display`, `K_Traegerplatine`, alter `K_DC_Buchse`-Quader) sowie die redundanten `K_Klemmen` wurden vollständig aus dem Dokument entfernt und durch die importierten STEP-Bauteile in der Gruppe `01_Kaufteile` ersetzt.
- Druckhinweis: Flach auf der Unterseite ($Z = 11,0\text{ mm}$) drucken, 100% stützstrukturfrei, ca. 13,5 cm³ (ca. 16,8 g PLA).

**D12 Deckel** (`D12_Deckel_4.FCMacro`, Stand 4 seit 29.09.; Stand 3 in `legacy/makros_stand3/`):
- Stand 4: zwischen den Wangen (X 12–140) keine Frontwand; alles vor der Schrägen (25° ab Knick Z 39) ist weg, die Muldenschale bildet oben die Lippe. Wangen: Seitenwände 3 mm (`DK_Wange_T`) mit Falz für die seitlichen Zungen des Bedienfelds (Lippe 1,2 bündig mit der Front, nach hinten und unten offen, der Deckel lässt sich von oben aufsetzen). Oberkante des Bedienfelds `BV_W1` als Formel aus der Muldenschale (0,3 mm Luft). Darüber seit 30.09. eine Lippe bündig mit der Front (Fuge 0,15), dahinter eine Tasche für die obere Zunge des Bedienfelds, nach unten offen, hinten eine senkrechte Anschlagfläche (`BV_Anschlag_Y`, 0,05 mm Luft), damit das Feld beim Tastendrücken nicht nach hinten kippt; senkrechte Flächen gleiten beim Aufsetzen aneinander vorbei (Absenken geprüft). Zur Mulde bleiben 1,1 mm Wand. Schnitt: `skizzen/Bedienfeld_Oberkante_Schnitt.png`. Eckblock vorn links jetzt X 2,5–11,8. Keine Öffnung und Rippe für eine Frontblende mehr. Seit 30.09. bleibt um die Wägezelle überall 1,2 mm frei (`DK_Zelle_Luft`, Quader `d12_zelle_frei`): Die rechte Wange lag nur 0,2 mm neben dem freien Ende der Zelle, das sich beim Fördern zu ihr hin biegt; sie ist dort innen 1 mm dünner.
- Schale 2,5 mm von Z 28 bis 80, obere Längskanten R8. Nut innen unten 1,3 × 2,6 für die Feder der Unterschale (Ring, nur in der Wand).
- Spritzenmulde R 15,5 über die ganze Länge (Nadel links offen, rechts für die Kolbenstange), Schale darunter 2,5 mm bis X 153,75 (1,3 mm über der Wägezelle).
- Fenster über der Flanschgabel X 153,75–165,5, Y 2,5–54,5: Flansch rundum ≥ 1 mm frei, D07 von oben sichtbar.
- Seit 30.09.: Nut innen in der Stirnwand für die M2-Köpfe des Flanschschalters (`d12_fs_nut`, `DK_FS_Nut_T` 1,2 tief, Y 33,4–44,4, von der Trennfuge bis Z 64,5, nach unten offen).
- Eckblock vorn links (X 2,5–14,8, Y 2,5–11,5) mit Gewindeeinsatz von unten. Stirnwand rechts: 2 × Senkung 90° für M3 × 8 ISO 10642, Distanzpolster Ø9 × 0,9 an D04, Aussparung für die Zunge mit oberer Buchsenhälfte.
- D10: 2 × M3-Durchgang (X 102/118, Y 68,25), Schlitz 6 × 3 für die Hall-Beinchen.
- Blendenöffnung hinten X 58–110, Z 28–70: Außenlippe 1,2, Nut 1,4 breit und 1,7 tief (seitlich und oben), Rippe innen 2 × 2.
- Seit 30.09. (`D11_D12_Ecken_Rastnase`), Kanten wieder eckig (Rundung verworfen). **Rastnasen und Rastzungen** (Stand 06.10., `D11_D12_Ecken_Rastnase`): An der Rückwand zwei Rastzungen nach dem Prinzip der Schwalbenschwänze: Federzunge 1,6 dick innen an der Deckelwand (0,1 Luft zur Unterschale), angebunden über der Nut (2,3 hoch, bei A auch an der linken Stirnwand), reicht 12 mm unter die Trennfuge; unten ein Haken 1,0 (Einlauf 60°, Rückzugsflanke 45°) in einer Tasche innen in der Rückwand der Unterschale, Überdeckung 0,9, freie Länge 13, Dehnung 1,3 %. Die Enden unter der Trennfuge sind für den Druck unter 50° angeschrägt (A links, B rechts). Lage: D12_A X 2,6–21,8 (zwischen linker Stirnwand und D02, unter dem großen Rad), D12_B X 113–141 (rechts der Rückblende). An der linken Stirnwand zwei Rastnasen ab Y 13 und 45 (zwischen Eckblock, kleinem Riemenrad und großem Rad), 12 lang, 0,8 aus der Nutwand (Überdeckung 0,7), Spitze 1,0 über der Trennfuge; die Feder hat dort innen einen Sockel 0,9, unter der Vertiefung bleiben 1,35. Die linke Deckelwand gibt als große Platte beim Einrasten nach. Vorher: 30.09. eine Nase X 8–28, 03.10. 14 Nasen 4 × 0,4, 05.10. sieben Nasen 10 × 0,45 (druckten mit der 0,4-Düse nicht, zu wenig Halt). Die Kante der Muldenlippe über dem Bedienfeld hat eine Fase 0,5 (`DK_Lippe_Fase`).
- Druck aufrecht auf der Trennfuge, Stützen nur innen (Decke, Unterseite der Muldenschale, innere Rundungen). Stand 4 etwa 83 cm³. Gedruckt werden die Hälften D12_A/D12_B auf der Stirnwand (D11_D12_Halbe_3); Schräge und Mulde stehen dabei senkrecht.
- `D12_Korrektur_2` (30.09., Entwurf Variante 3, abschaltbar, nicht in der Kette – Design bleibt vorerst wie Stand 4): linke Wange folgt der Schrägen (Haut in der Schrägen, Lippe vor der linken Zunge bleibt), die linke Stirnseite zeigt das Profil; Turm mit senkrechter 45°-Fase 4 mm (`DK_Turm_Fase`) an der Flankenkante über dem Knick. Zurück: `ZURUECK = True` im Makro setzen und ausführen, dann die Zeile in `Aufbau_Alles` entfernen.
- `D12_Korrektur_1` (nur D12_B): Stütze links am Arm von D04, Deckenverstärkung über D04, Rippe an der Rückwand (siehe 0.6). **Stand 2 (13.10.):** Die Stütze ist ein reiner Anschlag (0,3 Luft zum Arm); die Zellschrauben M5 × 12 gehen nur durch den Arm, ihre Köpfe sitzen in Taschen Ø10 × 5,2 in der rechten Fläche der Stütze, nach unten offen. D12_B lässt sich ohne Werkzeug senkrecht aufsetzen und abnehmen (geprüft), kein Nachtarieren. Kaufteil `K_Zellschrauben` (Köpfe) für die Prüfungen. Grund: Der Akku liegt im alten Werkzeugweg. Beim Druck auch in den Kopftaschen Stützen.
- Hälften D12_A/D12_B (`D11_D12_Halbe_3`, 05.10.): Überlappung 6 mm links der Fuge (X 78,5–84,5; rechts beginnt bei X 87,5 der Lagerbock D10, unter ihm darf keine Haut von A liegen). Außen Haut von A 1,2, Luft 0,1, innen Lippe von B 1,2, unter der Decke, in der hinteren Ecke und unter der Muldenschale um 1,3 verstärkt (bis 4 mm in B hinein). Die Überlappung folgt Decke, Rundung R8 hinten oben, Rückwand und Mulde (Haut von A innen in der Mulde, Lippe von B darunter); vor der Muldenlippe (Y < 21) ist A voll, damit die Fuge an der Lippe gerade bleibt. Schattenfuge außen (V-Nut 0,6 × 45°: oben, Rundung, hinten, vorn am Band, in der Mulde), `Halb_Schatten` = 0 schaltet sie ab. Das Makro simuliert die Montage (D12_A senkrecht aufsetzbar, D11_A in X anschiebbar). Bild: `skizzen/Gehaeuse_Fuge_Stand3.png`.
- `D12_Fuge_Schwalbe` (05.10., nach D12_Korrektur_1, ersetzt `D12_Fuge_Rast`): zwei Verbindungen unter der Decke bei Y 79 und 89 (zwischen Step-down und Netzschalter bzw. vor der Rundung hinten oben). An D12_B ein Zapfen, 7 hoch, der unter der verstärkten Lippe hängt und nach links unter die Decke von A ragt: Hals 3,5, Flanken 25° über 3,5 mm, gerader Kopf 4 mm lang (6,8 breit), 0,2 unter der Decke von A, rechtes Ende 45°. An D12_A je zwei Federzungen (1,2 dick, 8,1 frei federnd), die den Zapfen mit 0,05 Luft an den Flanken umfassen: Die Fuge kann höchstens 0,12 mm aufgehen; oben an der Decke sind die Zungen steif. Unten an den Zungen Rasthaken unter dem Kopf (0,35 hoch, Überdeckung 0,29, Einlauf 60°, Rückzugsflanke 35°, Dehnung 0,8 %): A hebt nicht ab, B sinkt am Rand nicht ab (Druck auf D10). Montage: D12_B zuerst, D12_A senkrecht aufsetzen (zwei Klicks), dann die Schraube vorn links; Abnehmen durch gerades Abziehen an der Fuge. Druck ohne Stützen (Zungen und Zapfen mit 45°-Enden, Flanken 25°, Haken laufen senkrecht). Ersetzt die Stände vom 30.09./01.10. (Stege, Rastzungen, Riegel) und vom 03.10. (drei Dübel 2 × 2 × 0,6).
- BOOTSEL-Taste (`D12_Bootsel_Taste`, 06.10.): In der rechten Stirnwand über dem Pico ein Tastenfeld 9 × 12 (Mitte Y wie der Taster, ab Z 32,6), frei durch einen U-Schlitz 0,7, unten ein Biegegelenk (Nut innen 1,6 hoch, außen bleiben 1,0), außen eine Griffmulde Ø6 × 0,4. Innen am Feld ein Finger 3 × 2,2, Unterseite 43° geneigt (druckbar ohne Stützen), mit einem flachen Druckstück 0,6 über BOOTSEL. Feld an der Mulde 0,5 mm eindrücken: Drehung 3,2°, Spitze 0,9 nach unten, der Taster schaltet; Gelenkdehnung 1,8 %. Lage des Tasters aus dem STEP ("BOOTSEL v3", `Pico_Boot_X/Y/Z`), Form des Fingers im Makro berechnet (nach Änderungen erneut ausführen). Der Deckel lässt sich weiter senkrecht abheben. Spritzwasser: Der U-Schlitz 0,7 ist die einzige zusätzliche Öffnung; dicht wird er mit einer Folie über dem Feld (Vorschlag, noch nicht im Modell).

**D14 Bedienfeld, Displayhalter, Tastenträger, D16 Kappen** (`D14_D16_Bedienfeld_5.FCMacro`, Stand 5 seit 13.10., Stand 4 seit 29.09., Bilder `skizzen/Bedienfeld_Stand5_*.png`, `skizzen/Bedienfeld_Stand4.png`, `skizzen/Gehaeuse_Stand4_*.png`):
- **Stand 5 (13.10., Entwurf B aus `docs/Vorschlag_Akku_Platine_Bedienfeld.md`):**
  - **Ein/Aus-Taste** (LTC2955 der Trägerplatine v2) oben rechts über Start/Stopp, wo vorher die LED saß. Gleicher Taster 12 × 12, Kappe 8 (`D16_Kappe_8_ein`) in einer Mulde Ø12 × 1 mit Fase 0,5 versenkt: Das Symbol endet 0,4 mm hinter der Front (`TK_Ein_Tief`). Kurzer Druck: Abfrage durch die Firmware; 5,3 s halten: aus ohne Firmware.
  - **Symbol ⏻:** Ring Ø6 mit Öffnung ±45° oben, Strich durch die Öffnung; Strichbreite 1,0 (`TK_Ein_Sym_B`, zwei Linien der 0,4-mm-Düse), Lücken Strich–Ring 0,91, 1,1 Rand zur Kappenkante. `Farben` färbt es wie Start/Stopp.
  - **LED** in der Ecke oben links im Kreuz (X 75,5, W 29,6).
  - **Tastenträger:** X 67,5–139,65, W 0,7–35,4, oben eine Kerbe (X 77,5–89,5 auf W 34,6) unter der Überlappungslippe der Deckelhälften. 8 Dome Ø4 am Rand statt 3 im Feld, je 4 unten und oben, rechts neben Start/Stopp und Ein/Aus. M2 × 10 mit flachem Kopf, Kopf hinten auf dem Träger (keine Senkung). Längsrippe 2,8 × 3 hinten zwischen den Beinchen. Die unterste Kante liegt 21,1 mm über der Oberseite der Platine v2.
  - Geprüft: mindestens 0,5 mm zu den Deckelhälften (Träger 0,77, Dome 0,50), keine Überschneidungen.
- Bedienfeld X 12–140, 2,5 mm, 25° geneigt vom Knick Z 39 bis `BV_W1` (36,4 mm entlang der Schräge). Seitliche Zungen 1,2 × 1,5 ab 4 mm über dem Knick hinter die Lippen der Wangen, oben eine Zunge 1,2 × 1,5 hinter die Lippe des Deckels, hinten oben 1,3 mm senkrecht als Anschlag gegen den Deckel (seit 30.09., vorher knapp 1 mm offene Fuge und nach hinten 0,4 mm Spiel), unten Nut auf der Feder des Bands.
- Display links (Platine 4 mm von der Kante), vor dem Motor (knapp 2 mm Luft). Das Makro vermisst das STEP jetzt über die Einzelkörper (Platine, Displaykörper, Pins), die alte Flächenzuordnung ist nur noch Rückfall. Fenster, Glastasche und Freistich wie Stand 3.
- `D14_Displayhalter`: Rahmen hinter der Platine (Stege 3 mm oben und unten, Stiftleiste frei), drückt sie 0,2 mm an, 2 × M2 × 5 in Dome neben der Platine. Zapfen nur noch zur Lage, kein Verstemmen.
- Tasten nach Perfusor Space: ▲ ▼ bei X 89,5 (Abstand 14 entlang der Schräge), ◀ ▶ ±14 auf halber Höhe; OK (unten) und Spritze (oben) bei X 117,5, Start/Stopp (unten) und LED (oben) bei X 132. Alle Taster mit Beinchen quer (X). Tastenträger mit 2 × M2 × 8 in Dome in den freien Ecken des Kreuzes, Durchgang für die LED-Beinchen (Ø7). Seit 30.09. nach Messung: Taster 12 × 12 × 3,3 mit Vierkant-Stößel 3,8, der 4 mm übersteht; die Kappen sitzen 2,5 tief darauf (vorher 1,5), 1,5 mm Stößel bleiben frei. LED Ø3 × 5,5 ohne Kragen: Das Loch ist vorn 0,4 mm lang enger (Ø2,6), dort liegt die Kuppe an und steht 0,35 mm vor; hinten mit Kleber sichern.
- Kappen mit eingeprägten Symbolen 0,4 mm (▲ ▼ ◀ ▶, Ring für OK, Spritze, ▶‖).
- STL-Export dreht die gekippten Teile zurück in die Drucklage (Winkel mit BV_Winkel).

Stand 3 (senkrechte Frontblende, zum Vergleich):
- Blende X 15–140, 2,5 mm, Zungen 1,2 × 1,5 seitlich und oben (Rückseite bündig), Nut unten wie der Deckel.
- Display links, um 180° gedreht (Disp_Dreh), Platine 1 mm von der linken Blendenkante. Das Makro vermisst das STEP-Modell: größte ebene Fläche quer zur Blickrichtung = Platine vorn, gleiche Ebene dahinter = Platine hinten, vorderste große Ebene = Displayfläche, alles vor der Platine, das an der Platine endet = Displaykörper, Bohrungszylinder durch die Platinendicke = Befestigungslöcher, übrige Teile vor der Platine = kurze Enden der Stiftleiste.
- Fenster (Stand 3) = größtes Rechteck mit gleichem Einzug je Ecke, das in die gerundete Displayfläche passt (Eckradien aus den Kreiskanten): 31,9 × 27,1, steht nirgends über. BV_AA_Rand verschiebt das (negativ = kleiner). Glastasche = Displaykörper + 0,2 je Seite, 1 mm Blende vor dem Glas; die Platine liegt dadurch 0,3 mm hinter der Blende und wird beim Verstemmen angezogen.
- Freistich in der Blendenrückseite für die kurzen Enden der Stiftleiste (0,4 Luft seitlich, 0,2 vorn, 0,6 mm Blende bleibt).
- Befestigung: 4 Zapfen Ø1,8 durch die Löcher Ø2,1, stehen 1,5 mm vor und werden mit dem Lötkolben verstemmt. Werden keine Löcher gefunden, meldet das Makro das.
- Tasten: Steuerkreuz Raster 14 um X 100 / Z 50, ◀ und ▶ um 90° gedreht (Beinchen oben/unten). Zusatztasten bei X 128 (Spritze oben, Start/Stopp unten). Löcher Ø9,4, LED links oben neben dem Kreuz.
- Kappen D16 (7×): Knopf Ø9 (0,8 vor der Front), Bund Ø11,5 × 1,2 hinter der Blende, Hals Ø8 × 4, Vierkantsitz 4,1 × 1,5 auf dem □4-Stößel (Presssitz). Rest-Hub bis zum Tasterring 1,5 mm.
- Tastenträger statt Platine: 7 Taschen, Schlitze für die Beinchen (stehen hinten 2 mm vor zum Anlöten), 3 × M3 × 8 von hinten in Stehbolzen in den Diagonalen des Kreuzes. Unterkante Z 29, knapp über dem TMC2209 (Meldung der Prüfung beachten).
- Druck: Blende Sichtseite unten, Tastenträger Taschen unten, Kappen Bund unten.

**D18 Akkuhalter** (Stand 4 seit 13.10., `D18_Akkuhalter.FCMacro`, Bild `skizzen/Akkuhalter_D18.png`):
- Wanne in PETG für den Akku: Boden 2 mm (Unterseite 2,5 mm über Mitnehmer und Mutter), Wände 2 mm, 7 mm über dem Boden, 0,5 Luft um den Akku, 0,5 Schaumstoff/Klettpad darunter.
- Fenster im Boden über dem Turm von D03 (Akku 1 mm darüber), Vorderwand 1 mm hinter dem Motorstecker.
- Arm auf dem Turm von D03 mit 2 × M3 × 10 in die vorhandenen Einsätze, wandert beim Riemenspannen mit.
- Schlitz links für Hauptleitung und Balancer; Kabelweg zur Platine rechts neben dem Motor vor dem Mitnehmer (X 54–60, Y 30–43,5).
- Geprüft: 2,8 mm bis zur Decke mit 10 % Aufblähen, 1,3 mm zu den M3-Köpfen des Lagerbocks D10, 3,4 mm zur Stütze in D12_B, keine Überschneidungen. Druck auf dem Boden ohne Stützen.
- Das Makro entfernt den Step-down-Halter (D18 Stand 2/3) und `K_StepDown`; `D18_Modulhalter` bleibt in der Kette, weil es den Turm an D03 baut.

**D18 Modulhalter** (Stand 3, `legacy/makros_ersetzt/D18_Modulhalter_3.FCMacro`, seit 13.10. ersetzt): U-Wanne in PETG am Turm von D03 (wandert beim Riemenspannen mit), Rastzungen für das XY-3606, siehe 0.6. Seit 29.09. stärker (Platine saß zu locker): Zungen 9 × 1,35 statt 6 × 1,2, Haken 0,6 über der Kante, Wände und Haken 1,5 über der Platine; Dehnung beim Eindrücken 2,4 %. Druck auf dem Boden.

**D19 Schienenstopper**, **D20 Endschalter**, **D21 Festlagerstütze:** siehe Makroköpfe (D19 Stand 2, D21 nicht im claude.ai-Projekt).
- **D20 Stand 7 (30.09.):** Linker Schalter (Rollenhebel, in der Säule von D02) in X verstellbar um ±1,5 mm (`ES_L_Stell`): Tasche länger, zwei Langlöcher in der Rückwand der Säule (Lasche rechts), vorn statt der dünnen Wand das neue Druckteil **D20_Klemmplatte** (2,05 mm, Kernlöcher für M2), der Schalter sitzt dafür 0,4 mm weiter hinten. Stand 8/9 (abends): Befestigung 2 × M2 × 10 mit flachem Kopf (wie am Flanschschalter, 1,8 × Ø3,5) von hinten; die Rückwand der Säule ist an den Schrauben als Langloch 0,3 mm dünner (Kopfsenkung Ø3,9, 1,35 mm Wand bleiben), der Kopf steht 1,5 mm über und reicht in die Rückwand der Unterschale. Dort innen die Nut `d11_es_nut` (`ES_L_Nut_T` 1,2 tief, X 31–39, vom unteren Kopf bis über die Feder, nach oben offen; 0,2 mm Luft zum Kopf, 1,3 mm Wand bleiben, die Feder hat dort eine Lücke). Keine Löcher in der Unterschale: Verstellen bei herausgehobener Grundplatte. Schaltpunkt in Nennlage 1 mm hinter „leer“, einstellbar von −2,5 bis +0,5 (sinnvoll −2,6 bis −0,6: 0,5 vor dem Anschlag bzw. Hebel am Anschlag nicht flach). Bilder: `skizzen/Endschalter_links_Langloch.png`, `skizzen/Endschalter_links_Nut.png` (Nut in D11).
- Rechter Schalter (ohne Hebel, in D04) bleibt fest und verschraubt (2 × M2 × 8), er markiert den maximalen sicheren Hub (Referenz für die Firmware). Nutzer 30.09.: schaltet ca. 1 mm hinter der Stößelspitze (`ES_Stoessel_PT` 1,0). Solange der Überstand `ES_Stoessel` (Platzhalter 1,0) nicht gemessen ist, meldet D20 ZU KNAPP: Er muss mindestens Schaltweg + 0,4 mm sein, sonst schaltet der Schalter erst, wenn das Gehäuse anliegt.

**D15 Rückblende** (`D15_Rueckwand.FCMacro`, Stand 4 seit 13.10.):
- Stand 4: Der Wippschalter entfällt (Ein/Aus über die Taste im Bedienfeld), kein Ausschnitt mehr; `K_Netzschalter` wird entfernt. Die DC-Buchse bleibt (Netzteil 15 V / 2,4 A).
- Seit 06.10. Typenschild eingeprägt (`Gehaeuse_Gestaltung`, 0,4 tief, Arial Bold): `JPerf-v1.0.0` im Rahmen unten, seit 13.10. „15 V ⎓ 2,4 A“ unter der DC-Buchse (ganz auf der Blende); das Ein/Aus-Zeichen ist mit dem Schalter entfallen; V-Nut an der Unterkante.
- Gleicher Einschub wie D14. DC-Buchse bei X 70 (Stand 3: echte Buchse von innen eingesetzt, Körper Ø11 innen an der Blende, Mutter außen, Bohrung Ø8,15; Kaufteil `K_DC_Buchse` als Hüllkörper), Wippschalter 15,2 × 10,7 bei X 86,5–101,5, beide Mitte Z 62 (darunter fahren Mutter und Mitnehmer bis Z 51). Rechts Platz für Sicherung oder USB-C. Noch nicht gedruckt.
- Druck Außenseite unten.

## 9. Offene Punkte und bekannte Konflikte

0. **Tabellenabgleich und Aufräumen (Abschnitt 0.4)** – ausgewertet, Makro fertig; `Param_Aufraeumen` in der GUI ausführen und speichern. Danach **fehlender Weg zur leeren Spritze (0.5)**.
0a. Werte nachtragen: eingebaute Niederhalter-Feder, alte Länge der Zellschrauben (`DK_ZS_Schraube_L_alt`), ~~Servo-Maße~~ (erledigt: STEP, D08 Stand 3), `Kolben_Abstand_leer` / `Flansch_T` nach Messung (0.5).
0b. Stellring: ggf. dünner (schleifen auf 6 mm oder gedruckter Gewindering 4 mm PETG), je nach Ergebnis von 0.5.
1. ~~Mutter_Paket_L messen~~ erledigt: 27,4 gemessen, Tabelle bleibt auf 30 (Layout, siehe 0.5).
2. Hub und Innendurchmesser: Sind 81 mm der Hub für 50 ml (dann Zylinder_Di = 28,0) oder der ganze Kolbenweg? Wichtig für die Firmware, nicht mehr für das CAD.
3. Druckproben (`Druckprobe_Rast`, STL/Probe_*.stl, Drucklage wie die Hälften, mit Brim): Schwalbenschwänze und Schattenfuge am 05.10. gedruckt und gut. Offen (06.10.): Rastzunge (`Probe_D12_Rastzunge` + `Probe_D11_Rasttasche`; zu schwer: `DK_RZ_Haken` 1,0 → 0,8 oder `DK_RZ_Halt` kleiner, zu leicht: `DK_RZ_Halt` größer), Rastnase links (`Probe_D12_Nut_Rast` + `Probe_D11_Feder_Rast`, `DK_Rast_T` 0,8), BOOTSEL-Taste (`Probe_D12_Bootsel`: Spitze muss sich gut 0,9 mm senken und zurückfedern) und Micro-USB-Fassung (`Probe_D11_USB` mit einem echten Stecker anprobieren, siehe 11a).
4. Wärme: Die Unterschale hat keine Lüftungsschlitze (Spritzwasser im Labor). Nach dem ersten Probelauf Temperatur an Motor und Treiber messen; bei Bedarf Schlitze in Front- oder Rückwand des Deckels.
5. ~~Endschalter rechts: Stößel-Überstand messen~~ überholt (19.10. geprüft): Seit D20 Stand 10 sind beide Endschalter der kleine Hebelschalter wie in D07, offen bleibt nur Punkt 26 (Hebelmaße).
6. D10 Version 4 legt `NH_Stift_Pass` selbst an (erledigt).
7. Platzhalter nachmessen (in der Tabelle mit Quelle „Platzhalter“): Spritze (Zylinder_D, Kolbenflansch, Kolben_Abstand_leer, Zylinder_Lang, Kolbenstange_D), Mutter (Flanschdicke, Körper-Ø, Bunddicke Mutter 2, Paketlänge), Borddicke 40er-Rad, alle Maße des 20er-Rads, Motor-Bundhöhe und Stecker-Überstand, Stellring, Wägezelle (Gewinde, Lochmitte bis Ende, Lochabstand), Servo MG90S, Kondensator, Flanschschalter, TO-92 des Hall-Sensors, Gummifüße.
8. Magnet muss diametral magnetisiert sein – Bestellung prüfen.
9. Motorstecker zeigt nach oben (Oberkante ca. Z 55,3): 12,7 mm unter der Muldenschale, erledigt.
10. Display (Stand 4 hält mit Displayhalter statt Verstemmen): Meldung von D14 prüfen („STEP gemessen“, Fenster „in die Displayfläche eingeschrieben“, 4 Befestigungslöcher Ø2,1, Freistich Stiftleiste, Stiftleiste rechts vom Motor).
11a. Micro-USB-Fassung (D11_Korrektur_2) mit einem echten Stecker probieren: Sitzt die Buchse durch Löttoleranzen anders, US_USB_Spiel erhöhen. Die Tasche für die Platinennase (Z 15–17,5) stammt noch aus dem 1,6-mm-Modell und hat 1 mm Luft nach oben.
11. ~~Taster messen~~ erledigt (30.09.): 12 × 12 × 3,3, Vierkant-Stößel 3,8 × 4. Kappensitz jetzt 2,5 tief.
12. ~~LED messen~~ erledigt (30.09.): Ø3 × 5,5 ohne Kragen, Beinchen ca. 6 breit. Anschlag vorn am engen Loch.
13. ~~Endschalter-Platzhalter aus Kaufteile_Elektronik~~ erledigt (19.10. geprüft): keine alten Objekte (Rolle, Stößel, Min/Max) mehr im Modell.
14. Flanschschalter (WK1-04A, gemessen): Der Flansch drückt den Hebel auf 1,5 mm über dem Gehäuse (gewollt).
15. ~~Tastensymbole~~ erledigt (Stand 4, eingeprägt). Mehrfarbig drucken wäre die Alternative.
16. ~~Tastenträger über dem TMC2209~~ mit dem geneigten Bedienfeld erledigt (Träger liegt höher, keine Überschneidung mit TMC und Pico-Steckern).
17. DC-Buchse: Liegt das STEP-Modell nicht als Baugruppe vor, kann das Makro die Mutter nicht verschieben und nimmt die Überschneidung aus der Prüfung (Meldung).
18. ~~Flanschschalter-Schrauben (D07)~~ entschieden (30.09.): 2 × M2 × 8 mit flachem Kopf, gemessen 1,8 × Ø3,5 (vorhanden). Kopf außen auf der Gabel, Nut innen in der Stirnwand des Deckels.
19. Noch Platzhalter mit Einfluss auf Druckteile: `NH_Feder_L` 6 (Länge des Windungspakets der Niederhalter-Feder; mit 2 Federn bestimmt es die Federtasche in D10), Gummifüße (mindestens 4 mm hoch). Lochbild der Endschalter seit D20 Stand 10 gemessen (gleicher Schalter wie D07, `Schalter_*`).
20. Werkzeugweg zu den Zellschrauben (`D12_Korrektur_1`): Die Prüfung (Rohr R 5 von der Fuge zur hinteren Zellschraube, Y 81) meldet den Netzschalter (Y ab 85, X 86,5–101,5) als Hindernis. Bestand schon vor dem 05.10.; mit einem schlanken Kugelkopf-Innensechskant probieren, sonst den Schalter in D15 versetzen.
21. Niederhalter „Haube“ (`D10_Niederhalter_Haube`, 06.10.): erst Probedruck der drei Teile in PETG, dabei prüfen: Stifte im Turm leichtgängig (Lager Ø4,3 liegend), Fuß stramm, Federn umgedreht im Steg, Kraft auf der Spritze. Die Kraftangabe im Makro rechnet mit den Tabellenwerten der ersten Feder (0,8 mm Draht, ca. 1,3 N); die eingebaute stärkere Feder in `Messwerte` nachtragen (0a). Entscheiden, welcher Niederhalter gedruckt wird; `STL_Export_2` exportiert beide. Seit 13.10. (Version 2, Einzelschlitze je Schenkel): Vor dem Neudruck von `D10H_Buegel` und `D10H_Turm` an den eingebauten Federn Drahtstärke `NH_Feder_d`, Innen-Ø `NH_Feder_Di`, Länge des Windungspakets `NH_Feder_L` und die Schenkellängen `NH_Schenkel_L1`/`L2` messen, in `Messwerte` eintragen und das Makro neu ausführen (es meldet bis dahin einen Hinweis). Falls die Windungen trotzdem wackeln: Messingrohr 5 × 0,45 (innen 4,1) als Hülse auf den langen Stift, dann sitzen die Windungen (innen Ø6) fast spielfrei.
22. Gehäuse-Gestaltung (`Gehaeuse_Gestaltung`, 06.10.): beim ersten Druck prüfen, ob die Gravuren auf der texturierten Platte lesbar sind (sonst `DK_GS_Gravur` 0,4 → 0,6) und ob der Flansch mit Einlaufschräge sicher in den Schlitz fällt. Rückbau jederzeit mit `ZURUECK = True` im Makro. Teil 2: Kantenschutz aufdrücken und Sitz prüfen (zu locker: `US_KS_Noppe_T` größer oder ein Tropfen Kleber), Leitungsclip mit der echten Leitung prüfen (`LC_Leitung_D`, `LC_Oeffnung`), Displayfenster gegen das echte Display (Eckradius `BV_Fenster_R`).
24. Platine v2 (13.10.): Pico wird gesteckt. Nach dem Platinenlayout USB-Fassung in D11 (`D11_Korrektur_2`) und BOOTSEL-Finger in D12_B (`D12_Bootsel_Taste`) an Lage und Höhe des Pico anpassen (Tabelle in `docs/Vorschlag_Akku_Platine_Bedienfeld.md` 4.3); D17 durch einen Platzhalter der Platine ersetzen. Kabelschutz zwischen Platine und Mitnehmer: Ideen in Abschnitt 8 des Vorschlags (Trennwand aus Folie, Servoschlaufe mit Rücken, feste Bündel sichern). Seit `D05_Korrektur_2` ist unter dem Mitnehmer 18,4 mm Platz: Die Trennwand bei Y ≈ 43 muss so hoch sein, dass die Servoschlaufe nicht darunter gerät (≈ 16 mm). Vor dem Druck von D05 die Festigkeit des vorderen Blocks am Probedruck prüfen. Der Summer BZ_ALM1 sitzt jetzt auf der Platine (Anleitung 11): prüfen, ob er durch das geschlossene Gehäuse laut genug ist.
25. Erster Druck der neuen Teile (13.10.): Ein/Aus-Symbol auf Kappe 8 im Slicer prüfen (Strich 1 mm, darf nicht fehlen), Klemmung des Tastenträgers bei Start/Stopp, D12_B senkrecht über die Zellschrauben aufsetzen (Spalt Stütze–Arm 0,3, sonst Folie), Akku im Halter (Klettpad, NTC).
23. Leitungsclips: D24 (Leitung nach unten) und D25 (Leitung gerade weg) mit der echten Leitung probieren; D25 sitzt auf Höhe der Spritzenachse, bei schräger Leitung `LC2_Z` anpassen. Farben (`Farben`): Schema wählen; zweifarbige Tasten mit Farbwechsel auf den obersten 0,6 mm (Symbole), keine eigenen Teile nötig.

26. **Gehäuse Flachpult (14.10.):** Hebel der neuen Endschalter messen: Spitze frei über dem Gehäuse (`ES_Hebel_Frei`,
    Platzhalter 3,0), im Schaltpunkt (`ES_Hebel_Schalt`, 1,8), Blechdicke (`ES_Hebel_T`, 0,3). Danach D20 und D02_Korrektur_1
    laufen lassen; links mit dem Langloch nachstellen.
27. ~~Display-Modul vermessen~~ erledigt 28.10. über das STEP (`D14_Pult` Stand 3 vermisst es selbst). Offen: am
    echten Modul nachmessen, ob das Glas 1,8 mm über der Platine steht. Die aktive Fläche liegt nicht mittig im
    Deckglas, sondern 0,7 mm weiter zum Flexkabel (Druck von Stand 4, seit Stand 5 als `Disp_AA_Versatz` berücksichtigt).
28. Druckprobe der Federzunge (Zunge des Unterteils und Tasche des Deckels) im gewählten Material, bevor das Gehäuse
    gedruckt wird; bei zu wenig Halt `GH_Rast_Nase` 0,9 → 1,1.
29. Platine v2 in KiCad: beide DXF (14.10. abends, `Platine_v2_DXF` Stand 2) neu importieren, Löcher (M2) nach
    Anleitung 10, 3.4 (seit 16.10. fünf Löcher H1–H5, die Dome im CAD folgen den Löchern). Unter dem Tastenträger (vorn, X 66–154) nur Bauteile bis 1 mm, unter Akkuwanne und Mitnehmer 9 mm;
    hohe Teile (Elkos Ø10 × 16, Module) in den Streifen hinter dem Pult, die Lasche vor dem Motor oder die Gasse Y 36–43.
    Die Platzierungsvorschläge der Anleitung 10 ab Teil 4 nennen noch die alten Zonen A/B/C.
30. BOOTSEL des Pico: Im Flachpult gibt es noch keinen Finger durch die Wand (früher `D12_Bootsel_Taste`). Der Pico
    ist seit 27.11. von oben frei (Akku daneben, Tropfschale von D18 entfallen): bei abgenommenem Deckel erreichbar.
31. Hauptdatei: Vor dem Druck `Aufbau_Alles` laufen lassen und die neue Datei zur Hauptdatei machen.
32. DC-Buchse an der Blende: Gewindelänge messen (`DC_Gewinde_L` 5,5 reicht für Restwand 1,0 + Blende 1,5 + Mutter 2,
    1 mm Rest) und den Aufdruck prüfen (`SPANNUNG`/`STROM` oben im Makro `D11_D12_Gestaltung`, 15 V / 2,4 A).
33. Display-Modul (Punkt 27): Lage und Richtung des Steckers. Seit 28.10. ist der Displayhalter links offen; hinter
    der Stiftleiste sind 16,0 mm Platz bis zum Kabelkanal D29 (7,9 mm für einen Stecker auf den langen Stiften), sonst
    Litzen direkt anlöten.
34. Netzbuchse und abnehmbarer Deckel (15.10.2026, **entschieden: B**; Stand 3: Blende im Unterteil eingebettet, Kabelkanal D29 auf D03): Die Buchse sitzt in der linken Stirnwand des
    Deckels (D12_A), der Eingang J3 links hinten auf der Platine (vor dem Motor, Z 10,8). Beim Abnehmen hinge der
    Deckel an der Leitung. Optionen:
    - A **Stecker in der Leitung:** Buchse bleibt, Leitung etwa 12 cm mit Steckverbinder (JST-VH 2-polig, 7 A, oder
      XT30) zu J3. Ohne CAD-Änderung; aber bei jedem Abnehmen innen abziehen.
    - B **Anschlussblende am Unterteil:** Blende und Buchse bleiben, wo sie sind, sitzen aber auf einem Fuß, der innen
      an der Stirnwand des Unterteils hängt (Schwalbe oder M2 von innen). Der Deckel hat dort einen nach unten offenen
      Ausschnitt, die Blende füllt ihn bündig (Falz an den Seiten). Deckel hebt frei ab, Leitung bleibt fest verlegt.
    - C **Buchse ins Unterteil vorn links**, direkt an J3 (Y etwa 3, Z etwa 20; unter dem kleinen Zahnrad stehen die
      Rippen von D03 im Weg). Kürzeste Leitung, Deckel ganz frei. Aber: Stirnfläche dort nur 24 mm hoch (kleinere
      Blende), ein Teil der Unterteil-Wand muss weichen, auf der Platine Sperrfläche in der Ecke.
    - D **Federkontakte** an der Teilung: elegant beim Abnehmen, aber für den ganzen Netzstrom (2,4 A) nicht
      zuverlässig genug. Nicht empfohlen.
    Empfehlung: B (Lage und Aussehen bleiben, Deckel ohne Handgriff abnehmbar); A als schnelle Zwischenlösung.
35. Längerer Hub (31.10.2026, Nachtrag oben): Für den nächsten Aufbau Antriebsrohr 164 mm und Gewindestange 157 mm
    zuschneiden, die geänderten Teile drucken. Danach in der Firmware die Leerposition kalibrieren und prüfen, ob
    „Inhalt messbar“ wie erwartet bei etwa 51,5 ml liegt (sonst Punkt 26: Schaltpunkt des Hebels messen).
36. Neuer Akku (27.11.2026, Nachtrag oben): Kapazität nachtragen (`DEF_BATTERY_MAH` in der Firmware). Am Druck von D18
    Stand 6 prüfen: Klick der Rastzunge (`AK_Rast_U`, `AK_Rast_V`), Leitungen in den Kabelecken (Breite neben dem Steg
    über `AK_Nase_B`, Länge der Seitenöffnungen `AK_Kabel_L`). NTC oben oder seitlich auf den Akku kleben.
    `D31_Tropfkragen` entwässert ohne die Auffangwannen von D18 auf die Platine: weglassen oder anpassen, falls das
    Deckelfenster über D07 bleibt.
37. Neuer Niederhalter (27.11.2026, `docs/Vorschlag_Niederhalter_neu.md`): Konzept wählen (Empfehlung A1 Rastriegel auf
    den heutigen Löchern; mit neuem Deckel B: B1 Klappbügel oder B3 Schnappschelle). Danach Makro statt
    `D10_Niederhalter_Haube` in der Kette, Druckprobe (Gleiten und Einrastkraft, Feder aus dem Sortiment).
    Seit 28.11.: Nutzer interessiert sich für B3; ausgearbeitet als Schnappschelle mit Federbacken (starre Backen auf
    Stiften Ø4 × 20, Schenkelfedern aus D10H, Seite `docs/entwuerfe/Niederhalter_neu/Perfusor_Federbacken.html`).
    Offen: Drahtstärke und freien Schenkelwinkel der eingebauten Federn messen, zweiten Stift 4 × 20 besorgen,
    Probe aus Mulden-Ausschnitt und einer Backe.

## 10. Nächste Teile

| Nr. | Teil | Hinweise |
|---|---|---|
| D13 | Flanschbock (optional) | Führung für den Zylinderflansch auf dem Deckel um das Fenster über D07; darf den Flansch im Betrieb nicht berühren |
| – | Displayklemme | sobald die Lochmaße der Displayplatine bekannt sind |

## 11. Arbeitsweise: kleine, additive Makros

Jedes Teil bekommt ein eigenes Makro, das auf dem bestehenden Dokument aufsetzt:

1. Hauptdatei `Spritzenpumpe_Aufbau.FCStd` öffnen (sie muss das aktive Dokument sein).
2. Das Teile-Makro ausführen. Es
   - lädt `sp_helfer.py` (neben dem Makro oder aus dem Makroordner),
   - ergänzt nur fehlende Parameter in `Param` (vorhandene Werte bleiben erhalten; bewusste Änderungen stehen ausdrücklich in `ueberschreiben`),
   - baut oder aktualisiert genau sein Teil und prüft Abstände und Überschneidungen.
3. Mehrfaches Ausführen ist unkritisch.

Vorlage für ein Teile-Makro:

```python
# -*- coding: utf-8 -*-
# D0X_Name.FCMacro – Teil X der Spritzenpumpe (FreeCAD 1.1)
import sys, importlib
import FreeCAD as App
import os
_ordner = []
try:
    _ordner.append(os.path.dirname(os.path.abspath((lambda: 0).__code__.co_filename)))
except Exception:
    pass
_ordner.append(App.getUserMacroDir(True))
for _o in _ordner:
    if os.path.isfile(os.path.join(_o, "sp_helfer.py")):
        if _o not in sys.path:
            sys.path.insert(0, _o)
        break
else:
    raise RuntimeError("sp_helfer.py nicht gefunden: %s" % App.getUserMacroDir(True))
import sp_helfer as H
importlib.reload(H)

doc, sh = H.start()

H.param_ergaenzen("Name D0X", [
    # (Alias, Wert oder "=Formel", Einheit, Beschreibung, Quelle)
    ("NX_Wand", "3", "mm", "Wandstärke", "Annahme"),
    ("NX_X0", "=Festlagerbock_X0 + 10", "mm", "Linke Fläche", "Formel"),
], ueberschreiben={
    # "Vorhandener_Alias": "neuer Wert",
})

plus = [
    H.quader("d0x_koerper", "20", "§NX_Wand", "10", "§NX_X0", "§Spindel_Y", "§Grundplatte_OK"),
]
minus = [
    H.m3_loch_z("d0x_loch", "§NX_X0 + 5", "§Spindel_Y + 1.5", "§Grundplatte_OK - 1", "§NX_Wand + 12"),
]
H.bauteil("D0X_Name", plus, minus)
H.fertig("D0X angelegt")
```

Funktionen in `sp_helfer.py`: `start`, `fertig`, `wert`, `param_ergaenzen` (mit `_letzte_zeile`, `_zeile_leer`), `gruppe`, `teil`, `ausdruck`, `quader`, `zyl_x`, `zyl_y`, `zyl_z`, `kegel_x`, `sechskant_z`, `m3_loch_z`, `einsatz_z`, `bauteil`, `kaufteil`. In Ausdrücken steht `§` für `Param.`; Zahlen ohne Einheit gelten als mm bzw. Grad. Um 45° gedrehte Quader (Fasen) baut D11 mit einer eigenen kleinen Funktion `fase`.

Weiterarbeit in Claude Code (VS Code): Arbeitsordner mit allen Makros, `sp_helfer.py`, dieser Doku und `CLAUDE.md`; Tests mit `FreeCADCmd` auf einer Kopie der `.FCStd` (Abschnitt 0.7). Erste Aufgabe: Abschnitt 0.4.
