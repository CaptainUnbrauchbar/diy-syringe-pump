# Abgleich Tabelle `Param` – Liste zur Freigabe

> **Umgesetzt (29.09.)** in `makros/Param_Aufraeumen.FCMacro`:
> - Gelöscht werden L1 (94) und 8 weitere Aliase, die `D07_Flanschgabel_4` selbst als löschbar meldet (`FG_Verst_*`, `FG_Schalter_Versatz_Y`, `FG_Schalter_Hebel_Luft`, `Schalter_Loch_Z`, `M2_Senk_D`). `SD_Version` bleibt.
> - L2 und S bleiben. Quellen nach 6.3 vereinheitlicht, Beschreibungen nach 6.1 korrigiert.
> - Die Tabelle ist nach Baugruppen sortiert, `Kopf_Pos`, `Greifer_Winkel` und `Niederhalter_Winkel` stehen in den Zeilen 3–5.
> - Ersetzte Makros liegen in `makros/archiv/`.
>
> Nachtrag: Frage 5 ist entschieden, D08 Stand 3 und D09 Stand 3 sind aktuell (Servos passen). `D08_Korrektur_2` ist archiviert, und
> `Param_Aufraeumen` löscht deren 4 Werte. Frage 7: `D01_Korrektur_1` ist ergänzt, `Spritze_Messung_1` entfällt.
> Offen bleiben die Messwerte in 6.1.

Stand 29.09.2026. Grundlage: `Spritzenpumpe.FCStd` (Stand 02:25), headless mit FreeCADCmd 1.1.1 auf einer Kopie
ausgewertet, dazu alle Makros in `makros/`. Am Dokument wurde nichts geändert.

## 1. Ergebnis in Kürze

- **Die Tabelle ist nicht beschädigt.** Die 1731 „Probleme“ des ersten Exports waren Fehlalarme (FreeCAD liefert
  Textzellen mit führendem `'`; in `Param_Export.FCMacro` behoben). Es gibt keine überschriebenen Zeilen, keine
  Ausdrücke mit fehlendem Alias, keine Formel mit Fehler oder `nan`. Kein Objekt hat nach `recompute` einen Fehlerstatus.
  Die Zeilen 1000–1006 sind der zusammenhängende Rest von D18 Stand 3.
- **Das Dokument ist sauber.** 2079 von 2082 Objekten gehören zu einem fertigen Teil. Verwaist sind nur
  `d21_fuss`, `d21_hals`, `d21_oben` (D21 ist durch die Stütze in `D02_Korrektur_1` ersetzt).
- 861 Aliase: **734 werden gebraucht.** Sie stecken in der Geometrie, in einer Formel oder werden von einem
  aktuellen Makro gelesen, z. B. D10 (Form im Makro) und die Prüfungen. **127 sind Kandidaten:**
  - 94 zum Löschen (L1),
  - 16, die ein aktuelles Makro anlegt, aber nicht nutzt (L2),
  - 16 Stammdaten aus dem Basis-Makro (S).

Einstufung „gebraucht“, geprüft in dieser Reihenfolge:
1. Ausdruck eines Objekts, das zu einem Teil in `01_Kaufteile`, `02_Druckteile`, `02_Druckteile_Halbe` oder
   `00_Toleranzprobe` gehört;
2. von einem aktuellen Makro außerhalb von `param_ergaenzen` gelesen;
3. von einer Formel aus 1 oder 2 benutzt.

Nicht als Nutzung gezählt:
- Aliase, die ein Makro selbst als abgelöst markiert („nicht mehr verwendet …“, „nur D05 Stand 1 …“);
- Werte, die nur ein Grundmakro liest, dessen Objekte eine Korrektur ersetzt (`D05_Mitnehmer`,
  `D08_Antriebskopf_2`, `D18_Modulhalter`).

Löschen ist auch für einen späteren Neuaufbau unkritisch: `param_ergaenzen` legt fehlende Werte beim nächsten Lauf
mit Vorgabewert wieder an.

## 2. Makrostand

| Status | Makros |
|---|---|
| aktuell (Kette) | Spritzenpumpe_Makro_5, D04_Zell_Lagerbock, D02_Korrektur_1, D03_Korrektur_1, D05_Mitnehmer, D05_Korrektur_1, D07_Flanschgabel_4, D08_Antriebskopf_2, D08_Korrektur_1, D08_Korrektur_2, **D09_Greiferaermchen_2**, D10_Niederhalter, D10_Korrektur_1, Hub_Korrektur_1, D11_Unterschale, D17_Elektroniktraeger, Kaufteile_Elektronik, Pico_Versatz_1, D11_Korrektur_1, D11_Korrektur_2, D12_Deckel, D11_D12_Halbe_2, D12_Korrektur_1, D14_D16_Frontblende_2, D15_Rueckwand, D18_Modulhalter (nur wegen des Turms an D03), D18_Modulhalter_3, D19_Schienenstopper, D20_Endschalter_3, Fix_Fehlende_Parameter |
| Werkzeuge | Param_Export, STL_Export_2, Kinematik_Controller (GUI-Schieberegler), D09_Greifer_Kinematik (Ausdrücke für `Greifer_Winkel`) |
| ersetzt → archivieren | D07_Flanschgabel, _2, _3 · D11_D12_Halbe · D20_Endschalter, _2 · D21_Festlagerstuetze · D04_Korrektur_1 (in D04 enthalten) · STL_Export |
| **nie gelaufen** | **D08_Antriebskopf_3**: seine Aliase `FK_Kanal_*` fehlen, `Servo_Dom_H` steht auf 2,8. Damit passt auch **D09_Greiferaermchen_3** nicht, denn es bricht ohne `Servo_Nase_D` aus D08 Stand 3 ab. Siehe Frage 5 |
| fehlen im Ordner | D01_Korrektur_1, Spritze_Messung_1 (in der Doku-Reihenfolge genannt) |

Die Doku (Abschnitt 5) nennt noch `D07_Flanschgabel_2`, `D09_Greiferaermchen_2` und `D21`. Aktuell sind
D07 Stand 4 und D09 Stand 2, D21 entfällt.

## 3. L1 – löschen (94), nicht in der Geometrie, veralteter Stand

| Abschnitt | Aliase | Grund |
|---|---|---|
| D05 Stand 1 | ZM_Kabel_D, ZM_Kabel_H, ZM_Klemm_Schlitz, ZM_Klemm_Schraube_Y, ZM_Klemm_Schraube_L, ZM_Klemm_Mutter_Z | von D05_Korrektur_1 als ersetzt markiert |
| D08 Stand 1/2 | FK_Kabel_D, FK_X_Kabel, FK_Kabel_Band, FK_Pfad_B | von D08_2 bzw. D08_Korrektur_1 als ersetzt markiert |
| D10 Stand 2/3 | NH_Arm_W, NH_Arm_L, NH_Arm_T, NH_Leiste_R, NH_Leiste_Y, NH_Leiste_Z, NH_Lasche_R, NH_Nase_W, NH_Nase_B, NH_Nase_R, NH_Steg_T, NH_Basis_T, NH_Feder_R_fest, NH_Feder_W_fest, NH_Schale_Luft, NH_Schale_T, NH_Schale_W0, NH_Schale_W1, NH_Schale_Ri, NH_Rippe_R, NH_Verb_L, NH_Verb_Z0, NH_Verb_Z1, NH_Anschl_D, NH_Anschl_L, NH_Anschl_R, NH_Anschl_W, NH_Anschl_Ueber, NH_Block_B, NH_Block_L, NH_Block_WA, NH_Block_WB, NH_Feder_Hand, NH_Feder_Phi, NH_Feder_Vorsp, NH_Feder_dY, NH_Feder_dZ, NH_Feder_Nut_W, NH_Feder_Lk, NH_Feder_Tasche_T, NH_Mitn_D, NH_Mitn_L, NH_Mitn_R, NH_Mitn_W, NH_Mitn_Ueber (45) | D10 Version 4 markiert sie als „nicht mehr verwendet“ oder legt sie gar nicht mehr an |
| D18 Stand 2 (Halter) | SD_Rand_H, SD_Steg_B, SD_Steg_Ende, SD_Binder_B, SD_Binder_Nut, SD_X0, SD_Binder_X1, SD_Binder_X2 | Halter durch Stand 3 ersetzt. **Bleiben:** SD_Y0, SD_Luft, SD_Rand, SD_Schraube_Y2 (Turm an D03), **SD_Version** (sonst überschreibt D18 beim nächsten Lauf SD_Arm_X0) |
| D21 | FS_Fuss_B, FS_Riemen_Luft, FS_Schiene_Luft, FS_Motor_Luft, FS_Wagen_Luft, FS_Y0, FS_Y1, FS_Fuss_Y1, FS_X0, FS_X1, FS_X_Hals, FS_Z_Schiene, FS_Z_Wagen, FS_Z1, FS_Fuss_Z1 (15) | Teil entfällt; dazu die Objekte d21_fuss/hals/oben löschen |
| Elektronik alt (Quader-Platzhalter vor den STEP-Modellen) | Traeger_D, Pico_Sockel_H, TMC_L, TMC_B, TMC_H, TMC_X0, TMC_Y0, Disp_Glas_B, Disp_Glas_D | Platzhalter wurden durch STEP ersetzt |
| D14 Stand 1 | BV_Disp_Rand, BV_T_X, BV_T_dX, BV_T_Z, BV_T_dZ, BV_Steh_dX | Stand 2 nutzt eigene Werte |
| D12 Korrektur 1 | DK_ZS_Kopf_H | angelegt, nirgends benutzt |

Bei ZM_Klemm_Y0/Y1 ist die Beschreibung ebenfalls „Stand 1“, beide stecken aber noch im Klemmdeckel von D05_Korrektur_1: **behalten**.

## 4. L2 – aktuelles Makro legt sie an, nutzt sie aber nicht (16)

| Makro | Aliase |
|---|---|
| D17_Elektroniktraeger / Kaufteile_Elektronik | TMC_Kuehl_B, TMC_Kuehl_H, TMC_Z0, HX711_H, HX711_Z0, Disp_L, Disp_B, Disp_D, TMC_Ada_H, TMC_Ada_Loch_D, HX711_Loch_A, Pico_Loch_X, Pico_Loch_Y, Pico_Loch_D |
| D10_Niederhalter | Hall_Elem_T |
| D10_Korrektur_1 | NH_Feder_Links (= 1, gemessen: Feder linksgewickelt) |

D17 hat die Lochmaße fest im Code, statt diese Aliase zu lesen. Vorschlag: **behalten** (Kaufteildaten, sie werden
sonst beim nächsten Lauf wieder angelegt). Zum Löschen müssten sie auch aus den Makros entfernt werden.

## 5. S – Stammdaten aus dem Basis-Makro, nirgends benutzt (16)

Lager_d, Schiene_Loch_D, Schiene_Senkung_D, Schiene_Senkung_T, Wagen_L1, Wagen_Gewinde_T, Spindel_Steigung,
Mutter_Loch_D, Mutter2_Laenge, Feder_L, Uebersetzung, Buchse_Di, Tol_Buchse, Tol_Stange, M4_D, M5_D.

Vorschlag: **behalten**. Das sind Datenblatt- und Toleranzwerte, `Spindel_Steigung` und `Uebersetzung` braucht die Firmware.

## 6. Werte prüfen

### 6.1 Tabelle ≠ Messung / Doku

| Alias | Tabelle | Messung / Doku | Folge |
|---|---|---|---|
| Kolben_Abstand_leer | 35,7 „gemessen“ | 37,1 − 3,0 − 2,0 = **32,1** (direkt ca. 32,6) | 3,1–3,6 mm Unterschied, genau die Größenordnung des fehlenden Wegs (Abschnitt 0.5). Bestimmt Kopf_Flaeche_X und damit Stange_L, D08, D09 |
| Flansch_T | 3,2 „gemessen“ | 3,0 | Schlitz D07 gedruckt mit 3,2, nicht ändern ohne Neudruck |
| Mutter_Paket_L | 30, Quelle „Gemessen“ | gemessen 27,4 | Wert bleibt (Layout 168), Quelle → „Annahme“, Beschreibung „Layoutmaß, gemessen 27,4“ |
| Stange_L | 163,4 (Formel) | eingebaut 159 | im Modell Formel lassen; tatsächliches Maß in der Beschreibung oder als eigener Wert `Stange_L_ist` |
| NH_Feder_d / _Di / _n / _Max / _Da | 0,8 / 6 / 5 / 63 | stärkere Feder eingebaut | Daten der eingebauten Feder nachtragen, dann D10 + D10_Korrektur_1 |
| NH_Feder_L | 6, Beschreibung „nicht mehr verwendet“ | wird über `NH_Tasche_T` benutzt | Beschreibung falsch → korrigieren |
| Servo_H, Servo_Lasche_A, Servo_Dom_H | 22,7 / 4,3 / 2,8 Platzhalter | STEP M90S_ali: Dom 5,7; eingebaut 5 mm Überstand | siehe Frage 5 |
| DK_ZS_Schraube_L_alt | 12 Platzhalter | nachmessen | bestimmt die Senkungstiefe in D12_B |
| Zylinder_Di | 29 Platzhalter | 28,0, falls 81 mm = 50 ml | nur Firmware |
| Greifer_Winkel | 45 | Doku: Ärmchen im Modell geschlossen (0) | Prüfungen laufen bei 45° |

### 6.2 Platzhalter, die in der Geometrie stecken (70)

Spritze (Zylinder_D, Zylinder_Di, Kolbenstange_D) · Mutter (Mutter_Flansch_T, Mutter_Koerper_D, Mutter2_Bund_T) ·
20er-Rad (alle 7) und Rad_gross_Bord_T · Motor_Bund_H, Motor_Stecker_H · Stellring_D, Stellring_B · Wägezelle
(Zelle_Gewinde_D, Zelle_Loch_Rand, Zelle_Loch_Abstand) · Flanschschalter (Schalter_B, Schalter_Loch_Z) ·
Servo (10) + Servo_Welle_D/L · Kond_D/L · Hall_B/H/T, NH_Hall_Elem_H · US_Fuss_D/H · Taster (TA_Kopf_H, TA_Hals_D,
TA_Kragen_D/H) · LED (4) · BH_Mutter_D · Endschalter (ES_Rolle_R/B, ES_Stoessel, ES_Anschluss, ES_Stoessel_PT,
ES_Loch_D/A/H, ES_Hebel_B) · Dupont_B, Pico_Stecker_H · DK_ZS_Schraube_L_alt.

Stellring_B (8) ist laut Doku eingebaut (Stahl DIN 705, 8 mm): Quelle → „gemessen“. Bei den Teilen, die schon
gedruckt und montiert sind (Rad, Motor, Zelle, Endschalter, Taster), reicht wahrscheinlich die Quelle „Probe ok“.

### 6.3 Spalte D (Quelle) vereinheitlichen

Neben den erlaubten Werten kommen vor: Kaufteil (36), STEP gemessen (17), fest (6), Formel (D15)/(D14) (8),
STEP (eingeschrieben) (4), Makro (3), Gemessen, nicht geprüft, Hersteller, Probe, D04 gemessen, Datenblatt D2F.

Vorschlag:
- Kaufteil, Hersteller, Datenblatt D2F → Datenblatt
- STEP gemessen, STEP (eingeschrieben) → Datenblatt, mit dem Hinweis „aus STEP“ in der Beschreibung
- Formel (D14/D15) → Formel
- Gemessen, D04 gemessen → gemessen
- Probe → Probe ok
- nicht geprüft → Annahme
- fest, Makro: Versionszähler der Makros; als eigene Quelle „fest“ zulassen

## 7. Nebenbefunde

1. `sp_helfer.py` im Projektordner ist noch die **alte, fehlerhafte** Version (`range(1, 1000)`); die korrigierte
   liegt in `makros/`. Die alte löschen.
2. FreeCAD-Makropfad zeigt auf den leeren Ordner `%APPDATA%\FreeCAD\v1-1\Macro` → auf `makros/` umstellen.
3. D08_Antriebskopf_3 würde laut Kopf den Servo tiefer setzen (Dom 5,7 statt 2,8) und die Klappe dicker machen.
   Das passt zur Feststellung „Servomodell 2,7 mm zu kurz, 5 mm Überstand gemessen“. D08_Korrektur_1/2 bauen aber
   auf Stand 2 auf, und die Teile sind gedruckt.

## 8. Fragen zur Freigabe

1. **L1 löschen** (94 Aliase + 3 verwaiste D21-Objekte)? Ausnahmen?
2. **L2 und S behalten** wie vorgeschlagen?
3. **Quellen vereinheitlichen** nach 6.3 und die Korrekturen aus 6.1 an Quelle und Beschreibung
   (Mutter_Paket_L, NH_Feder_L, Stellring_B) mit ins Aufräum-Makro?
4. **Sortierung:** Abschnitte nach Baugruppen zusammenfassen (z. B. alle D08-Abschnitte zu einem, Reihenfolge
   Gehäuse → Kaufteile → D01 … D21 → Elektronik)?
5. **D08 Stand 3:** archivieren (Stand 2 + Korrekturen bleiben maßgeblich) oder später gezielt die Servomaße
   aus dem STEP übernehmen? Für das Aufräumen genügt „archivieren“.
6. **Ersetzte Makros** (Tabelle in Abschnitt 2) nach `makros/archiv/` verschieben?
7. Wo sind **D01_Korrektur_1** und **Spritze_Messung_1**?

Nach der Freigabe: `Param_Aufraeumen.FCMacro` schreiben. Es baut die Tabelle mit denselben Aliasnamen neu auf und
prüft danach: kein Fehlerstatus, alle Bounding Boxes gleich wie in `Param_Teile.csv`. Getestet wird zuerst headless
auf einer Kopie.
