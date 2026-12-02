---
name: spritzenpumpe-makros
description: Arbeitsweise für die FreeCAD-Makros der DIY-Spritzenpumpe (makros/*.FCMacro, sp_helfer.py, Tabelle Param in der Hauptdatei Spritzenpumpe_Aufbau.FCStd). Verwende diesen Skill immer, wenn ein Makro der Spritzenpumpe neu erstellt, korrigiert, erweitert oder getestet wird, wenn ein Teil D01–D21 oder ein Kaufteil geändert werden soll, wenn Messwerte eingetragen, Parameter der Tabelle Param geändert, das Modell neu aufgebaut (Aufbau_Alles) oder die Tabelle aufgeräumt werden soll – auch wenn nur „ändere D08“, „neues Teil“, „Wert nachtragen“ oder „teste das Makro“ gesagt wird.
---

# Makros der Spritzenpumpe überarbeiten und erstellen

Das Modell entsteht vollständig aus additiven FreeCAD-Makros in `makros/`. Einzige Quelle für Maße ist
die Tabelle `Param`. Alles hier dient zwei Zielen: **gedruckte Teile nicht versehentlich verändern** und
**das Modell jederzeit mit `Aufbau_Alles` reproduzierbar halten**.

Vor der Arbeit lesen: `CLAUDE.md` (Regeln) und in `Spritzenpumpe_Projektdoku.md` Abschnitt 0 (Stand),
Abschnitt 5 (Makrokette, CAD-Regeln, Fallstricke) und den Abschnitt 8 des betroffenen Teils.
Sprache überall Deutsch (Kommentare, Ausgaben, Tabellentexte).

## Wo gehört eine Änderung hin?

| Anliegen | Ort |
|---|---|
| Nutzer hat etwas gemessen oder legt einen Wert bewusst fest | Zeile in `makros/Messwerte.FCMacro` (WERTE), Quelle `gemessen`/`Annahme`. Nicht in ein Teile-Makro. |
| Neues Teil | neues Makro `DXX_Name.FCMacro` nach `assets/vorlage_teil.FCMacro`, in `Aufbau_Alles` KETTE eintragen |
| Teil ändern, das ein Grundmakro baut | Korrekturmakro `DXX_Korrektur_N.FCMacro` (siehe unten) **oder** das Grundmakro direkt ändern, wenn der alte Stand nirgends mehr gebraucht wird. Kleine Fehler (fehlender Alias, falsche Formel) direkt im Makro beheben. |
| Neues Alias-Präfix (neues Teil) | `PRAEFIX` in `makros/Param_Aufraeumen.FCMacro` ergänzen, sonst landet es unter „Sonstiges“ |
| Alias wird nicht mehr gebraucht | in `LOESCHEN` von `Param_Aufraeumen` eintragen (das Makro löscht nur, was nirgends mehr benutzt wird) |
| Neuer Stand ersetzt ein Makro | altes Makro löschen, KETTE und Doku Abschnitt 5 anpassen; nie zwei Stände desselben Teils im Ordner lassen |

## Konventionen (warum sie wichtig sind)

- **Additiv und wiederholbar:** Ein Makro darf beliebig oft laufen. `H.param_ergaenzen` legt nur fehlende
  Aliase an; vorhandene Werte (evtl. Messwerte) bleiben. Bewusste Änderungen nur über `ueberschreiben=`,
  mit Kommentar warum – sonst überschreibt ein erneuter Lauf still die Werte des Nutzers.
- **Aliase:** ASCII, Präfix je Teil (GP D01, FL D02, MH D03, ZB/LB D04, ZM D05, FG D07, FK D08, FA D09,
  NH D10, US D11, DK D12, BV/TK D14/D16, BH D15, ET D17, SD D18 (Turm), AK D18 (Akku, Akkuwanne), SA D19, ES D20, DP D22, BL Blenden, TA, LED, Disp;
  seit 14.10.2026 GH = Gehäuse Flachpult (Layout, Sockel, Unterteil, Deckel, Pult, Schrauben GH_S_*), GG = Gestaltung
  (USB-Fassung, DC-Blende D26, Gravur), LC/LC2 = Leitungsclip D24/D25, PV2 = Platine v2).
- **Formeln** in der Tabelle schreiben Aliase direkt (`=Hub + 2`), `§` gibt es nur in Objekt-Ausdrücken
  (`H.quader(..., "§Hub + 2", ...)`). `param_ergaenzen` trägt Formeln erst ein, wenn alle Aliase existieren.
- **Namen:** Druckteile `DXX_Name`, Kaufteile `K_Name` (per `H.kaufteil`), Hilfsobjekte klein mit Präfix
  (`dxx_…`, `k_…`). Objektnamen nie mit Ziffer beginnen; Gruppen über `H.gruppe(label)`.
- **Bewegte Teile** (Wagen, Mitnehmer, Stange, Kopf, Ärmchen): X-Ausdruck `+ §Kopf_Pos`.
- **Prüfungen am Ende jedes Makros:** Abstände `ok` / `ZU KNAPP` und Überschneidungen mit allen Kauf- und
  Druckteilen bei `Kopf_Pos` 0 und `Hub` (Block steht in der Vorlage). Der Nutzer liest diese Ausgabe.
- **Vorbedingungen** am Anfang prüfen (`if H._zelle("X") is None: raise RuntimeError("Erst … ausführen")`),
  damit die Reihenfolge in `Aufbau_Alles` nachvollziehbar bleibt.
- Kopfkommentar: Zweck, Aufbau, Montage (Schrauben mit Norm und Länge), Druck (Lage, Stützen, Material),
  Reihenfolge („Nach jedem Lauf von X wiederholen“).

`sp_helfer.py` (Funktionen): `start()` → `(doc, sh)`, `fertig(text)`, `wert(alias)`,
`param_ergaenzen(abschnitt, liste, ueberschreiben)`, `gruppe(label)`, `teil(typ, name)`,
`ausdruck(obj, eigenschaft, text)`, `quader(name, lx, ly, lz, x, y, z)` (Ecke x,y,z),
`zyl_x/zyl_y/zyl_z(name, r, l, x, y, z)` (Start bei x bzw. y bzw. z, Achse durch die anderen zwei),
`kegel_x(name, r1, r2, h, x, y, z)`, `sechskant_z(name, sw, h, x, y, z)`,
`m3_loch_z(name, x, y, z_unten, laenge, liegend=False)`, `einsatz_z(name, x, y, z_oben)`,
`bauteil(name, plus, minus, gruppe_label, farbe)` (Part::Cut aus Vereinigungen), `kaufteil(name, teile, farbe)`,
intern `_zelle(alias)`, `_zeile(zelle)`, `_vereinen`, `_verstecken`. Farben `H.PLA`, `H.STAHL`, `H.DUNKEL`, `H.ALU`.

Geneigtes Bedienfeld (D14 seit Stand 4, 25° um die Knicklinie Y 0 / Z `BV_Knick_Z`): Teile senkrecht bauen
(Y = Tiefe hinter der Front, Z = `BV_Knick_Z` + Weg entlang der Schräge) und dann `H.kippen(obj)` auf das
boolesche Ergebnis (Cut, MultiFuse, Common): setzt dessen Placement mit Ausdrücken auf `BV_Winkel`.
`H.gekippt(name, teile)` vereint mindestens zwei Körper und kippt sie, `H.quader_schraeg(name, lx, lv, lw, x, v0, w0)`
legt einen einzelnen Quader direkt schräg (v = Tiefe, w = Weg entlang der Schräge), `H.schraeg_zu_welt(v, w)`
rechnet für Prüfungen in Weltkoordinaten um. Grundkörper nie mit `kippen` drehen (ihr Placement ist ihre Lage);
STEP-Teile (App::Part) mit `KIPP.multiply(lage_senkrecht)` setzen wie das Display in D14.

### Korrekturmakros

Sie bauen Objekte eines Grundmakros um, z. B. indem sie die Werkzeugliste eines Teils ändern:
`wz = doc.getObject("d08_klappe_werkzeuge"); wz.Shapes = [o for o in wz.Shapes if o.Name not in ALT] + [neu]`,
danach nicht mehr benutzte Hilfsobjekte löschen (`if not o.InList: doc.removeObject(o.Name)`).
Läuft das Grundmakro erneut, ist die Korrektur weg – deshalb steht in `Aufbau_Alles` die Korrektur direkt
dahinter. Wenn ein Grundmakro einen neuen Stand bekommt, prüfen, ob die Korrektur die neuen Hilfsobjekte kennt
(Beispiel: D08_Korrektur_1 musste die Kanäle aus D08 Stand 3 in ihre ALT-Liste aufnehmen).

## Fallstricke (alle schon passiert)

- **Nie `sh.setAlias(zelle, "")`**: FreeCAD schreibt dann alle Ausdrücke im Dokument auf Zelladressen um
  (`Param.B211`). Tabelle umbauen nur mit `clearAll()` + Neuschreiben (siehe `Param_Aufraeumen`).
- **Part::Feature-Teile** (D10 Niederhalter, Hebel `k_esl_hebel`, seit 14.10.2026 auch das ganze Gehäuse Flachpult
  `D11_D12_Flachpult`, `D14_Pult`, `K_Platine_v2`, seit 15.10.2026 die Außenform des Antriebskopfs `d08g_*_form` aus
  `D08_Form_Flachpult`, mit `Param.Kopf_Pos` in X verschoben) rechnen ihre Form beim Makrolauf; nach Wertänderungen das Makro
  erneut ausführen. Ein Dokument kann deshalb veraltete Formen enthalten. In Teiltests prüft ein Makro gegen den alten
  Stand der später erzeugten Teile: Überschneidungen erst nach dem Lauf aller betroffenen Makros bewerten.
- **Fasen an Schnittflächen** (OCC `makeChamfer`) scheitern an fertigen Teilen mit vielen kleinen Kanten (Lippen,
  Zungen). Die Fase am rohen Profilkörper bilden und den Ring (roh minus gefast) vom Teil abziehen (`nut_x` in
  `D11_D12_Flachpult`). Angeformte Lippen müssen 0,01 in die Wand greifen, sonst entsteht ein zweiter Körper.
  Seit `GH_Fuge` 0 gibt es keine Fasen an den Teilungen mehr; `D11_D12_Teilung` setzt die Dome der Hälften genau an
  die Teilungsebene (sonst überschneiden sich die Hälften um 1 mm³) und lässt Lippen erst über einem Dom beginnen
  (sonst zerfällt die Hälfte in zwei Körper).
- **D11_D12_Gestaltung** bearbeitet die Formen von D11_Unterteil und D12_Deckel nach D11_D12_Flachpult. Es merkt
  sich die Rohformen (`gg_roh_*`) und erkennt am Volumen (`GG_Volumen`), ob es schon lief; danach immer
  D11_D12_Teilung. Gravuren mit `in_welt(koerper(...), Ursprung, u, v, n)`: u × v muss n ergeben, sonst ist
  die Schrift gespiegelt (linke Stirnseite: u = -Y, v = Z, n = -X).
- **Höhenzonen der Platine** rechnet `Platine_v2_DXF` aus dem Modell (z-Puffer der vernetzten Teile von unten). Teile
  werden vorher auf Z ≥ Platinenoberseite beschnitten, sonst zählen Dome unter der Platine als Hindernis.
- **Das Basis-Makro** `Spritzenpumpe_Makro_5` überschreibt alle seine Tabellenwerte – nur im Neuaufbau.
- **Headless gespeicherte Dateien verlieren die GUI-Daten** (Farben, Sichtbarkeit). Die Hauptdatei
  `Spritzenpumpe_Aufbau.FCStd` nie headless speichern; Änderungen daran macht der Nutzer in der GUI
  (Makros ausführen, speichern).
- Das Dokument heißt intern wie die Datei (`Spritzenpumpe_Aufbau`). Makros holen es über `H.start()`
  (aktives Dokument mit `Param`), nie über einen festen Namen. Nur das Basis-Makro legt beim Neuaufbau
  ein Dokument „Spritzenpumpe“ an; `Aufbau_Alles` speichert es als `Spritzenpumpe_Neuaufbau.FCStd`.
- **Makro-Dateien haben CRLF-Zeilenenden.** Beim Ersetzen per Python-Skript `open(..., encoding="utf-8")`
  benutzen (Textmodus); `"\n"` in eingefügten Strings nicht doppelt maskieren, sonst landet ein echter
  Zeilenumbruch im String. Danach immer `scripts/syntax.py` laufen lassen. Für kleine Änderungen das
  Edit-Werkzeug nehmen.
  Achtung: Python im Textmodus schreibt unter Windows CRLF, auch in Dateien, die vorher LF hatten (D17,
  D18 u. a.). Zeilenendenfest ersetzen: Datei mit `newline=""` lesen, `\n` in Such- und Ersatztext auf das
  Zeilenende der Datei umstellen, mit `newline=""` schreiben. In Bash-Heredocs wird `\\n` zu einem echten
  Umbruch: Ersetzungen mit Escape-Folgen besser als Skriptdatei schreiben oder mit dem Edit-Werkzeug.
- **Offene STL-Netze trotz gültiger Form:** Ein Werkzeug, das knapp neben oder über eine Taschenwand
  hinausragt (z. B. Pinschlitz 0,33 mm links über die Pico-Tasche), ergibt winzige Stufenflächen, an denen
  die Vernetzung scheitert (`STL_Export_2` meldet „nicht geschlossen“). Werkzeuge bündig mit der Wand
  beginnen lassen oder deutlich (≥ 0,5 mm) überstehen lassen.
- FreeCADCmd-Skripte nicht wie Python-Module benennen (`imp.py`, `test.py` werden nicht ausgeführt).
- **Keine Makros ändern, während der Nutzer oder ein Hintergrundlauf `Aufbau_Alles` ausführt:** Der Aufbau
  liest jedes Makro erst bei seinem Schritt. Am 30.09. lief ein Neuaufbau mit dem alten Deckel (Griff-Löcher),
  aber schon mit der neuen Löschliste in `Param_Aufraeumen` -> kaputte Tabelle. Vorher fragen, ob ein Lauf aktiv ist.
- `Param_Aufraeumen` löscht einen Alias aus `LOESCHEN` nur, wenn weder Objekte noch Formeln bleibender Aliase ihn
  brauchen (auch über mehrere Stufen). Im Neuaufbau melden Prüfungen vor späteren Korrekturmakros manchmal
  Berührungen, die die Korrektur danach behebt (D20 vor `D02_Korrektur_1`): Solche Fälle als Hinweis ausgeben.
- **Rückgängig (Strg+Z) nach Makros** zerlegt den Zustand der Tabelle (`Transactions.cpp … Bad dynamic_cast`,
  `Param` ungültig bis zum Neuladen; nachgestellt 30.09.). `H.fertig()` leert deshalb in der GUI die
  Rückgängig-Liste. Versuchsstände daher immer mit einem eigenen Rückweg bauen (Schalter wie `ZURUECK`
  in `D12_Korrektur_2`) oder so, dass das Grundmakro sie beim nächsten Lauf wieder entfernt.
- `getContents()` liefert Textzellen mit führendem `'`.
- Einheitenlose Zellen; Winkelfunktionen nehmen Grad. Umkehrfunktionen (acos, atan2) liefern Werte mit °
  und passen nicht zu einheitenlosen Zellen: Winkel vorgeben, Längen daraus berechnen.
- Teile im Deckel dürfen nicht unter der Mechanik liegen (Deckel wird von oben aufgesetzt).
- Prüfungen eines Makros gelten für den Stand, auf dem es läuft. Makros vor `Hub_Korrektur_2` in der Kette
  (D04, D05, D07) prüfen im Neuaufbau das alte Layout. Nach Änderungen am Layout diese Makros auf dem
  fertigen Stand erneut laufen lassen (so fiel am 30.09. D07 mit zu kurzem M2-Gewinde auf).
- Die Wägezelle darf nur D04 (festes Ende) und D07 (freies Ende) berühren. Alles andere braucht Luft
  (Deckel `DK_Zelle_Luft` 1,2), sonst läuft Kraft an der Zelle vorbei. Die Überschneidungsprüfung sieht
  das nicht, denn sie meldet erst ab 1 mm³ Überschneidung. Den Abstand mit `distToShape` prüfen.

## Testen (immer auf einer Kopie)

FreeCADCmd: `%LOCALAPPDATA%/Programs/FreeCAD 1.1/bin/freecadcmd.exe` (im Folgenden `FC`),
Python ohne FreeCAD: `…/FreeCAD 1.1/bin/python.exe`. Kopien in das Scratchpad der Session legen.
Skripte liegen in `.claude/skills/spritzenpumpe-makros/scripts/` (im Folgenden `SK`): `syntax.py`,
`lauf.py`, `vergleich.py`, `kette_pruefen.py` und (nur auf Wunsch) `aufbau_test.py`.
Zum Anschauen ohne GUI (matplotlib, PNG): `FC SK/schnitt.py --pass <datei> <aus.png> x 40,80,120 [Kopf_Pos]`
(Schnitte, Teile beschriftet; gut für Platzfragen) und `FC SK/ansicht.py --pass <datei> <präfix> [Kopf_Pos]`
(schattierte Ansichten links, rechts, vorn oben, senkrecht aufs Bedienfeld). Bilder mit dem Read-Werkzeug
ansehen; für den Nutzer in `skizzen/` ablegen.

1. Syntax: `python SK/syntax.py`
2. Makro(s) auf einer Kopie der Hauptdatei ausführen und Ausgabe lesen:
   `FC SK/lauf.py --pass Spritzenpumpe_Aufbau.FCStd <scratch>/k/Spritzenpumpe_Aufbau.FCStd D08_Antriebskopf_3,D08_Korrektur_1 2>&1 | grep -av "%)"`
   Ausgaben `ZU KNAPP`, `ÜBERSCHNEIDUNG`,
   `AUSNAHME`, `FEHLER` auswerten.
3. Vorher/nachher vergleichen: `FC SK/vergleich.py --pass Spritzenpumpe_Aufbau.FCStd <scratch>/k/Spritzenpumpe_Aufbau.FCStd`
   Zeigt geänderte Werte und Teile. Jede Änderung an einem gedruckten Teil (Doku Abschnitt 8, Ordner STL/)
   muss gewollt sein und dem Nutzer genannt werden.
4. Bei neuen Makros, neuen Aliasen oder geänderter Reihenfolge: `python SK/kette_pruefen.py` (Sekunden).
   Es meldet Aliase, die ein Makro benutzt, aber weder selbst noch ein früheres Makro in `KETTE` anlegt.
   Zeilen „PRÜFEN“ im Makro nachsehen; „abgefragt“ steht hinter `if H._zelle(...)` und ist meist in Ordnung.
5. Nach neuen Aliasen: `Param_Aufraeumen` auf der Kopie laufen lassen; alle Prüfungen müssen `ok` sein.

**Keinen kompletten Neuaufbau pro Änderung.** `Aufbau_Alles` bzw. `SK/aufbau_test.py` dauert 15–30 min
(Wunsch des Nutzers, 29.09.2026). Nur ausführen, wenn der Nutzer es ausdrücklich will oder nach größeren
Umbauten der Kette, und dann einmal am Ende, im Hintergrund, nie parallel zu anderen FreeCAD-Läufen
(die bremsen sich gegenseitig aus). Vergleich danach mit `vergleich.py`; erwartete Rest-Unterschiede:
`Greifer_Winkel` (Anzeige), veraltete Part::Feature-Formen in der Hauptdatei, Rundung 0,001 bei STEP-Messwerten.
Für den Alltag reichen Schritte 1–5: nur die geänderten Makros auf einer Kopie, Vergleich, Kettenprüfung.

**Kompletten Testlauf immer speichern (Wunsch des Nutzers, 15.10.2026):** `aufbau_test.py` in eine Datei im Scratchpad
bauen und sie nach einem Lauf ohne `AUSNAHME`/`Traceback` als `Spritzenpumpe_Neuaufbau_Testlauf.FCStd` in den
Hauptordner kopieren (ersetzt den vorigen Testlauf; `Spritzenpumpe_Neuaufbau.FCStd` ist der GUI-Lauf des Nutzers und
bleibt unberührt). Der Nutzer öffnet sie in FreeCAD und muss nicht selbst neu bauen. Ohne GUI gibt es keine Farben (nach dem Öffnen `Farben` ausführen); die
Sichtbarkeit wird gespeichert, wenn Makros sie über `H._sichtbar`/`H._verstecken` setzen (App-Eigenschaft
`Visibility`), nie nur über `o.ViewObject.Visibility` unter `if App.GuiUp`.

## Abschluss

- Doku nachziehen: Abschnitt 5 (Makrotabelle), Abschnitt 8 (Teil), ggf. 0 (Stand) und 9 (offene Punkte).
- Dem Nutzer sagen, welche Makros er in der GUI in welcher Reihenfolge auf der Hauptdatei ausführen soll
  (danach `Param_Aufraeumen`, bei „Alles ok“ speichern) und welche gedruckten Teile sich ändern.
