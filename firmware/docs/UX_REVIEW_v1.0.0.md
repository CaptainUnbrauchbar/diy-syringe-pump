# UX- & UI-Review – Perfusor-Firmware v1.0.0 (inkl. Entscheidungen)

**Datum:** 2026-11-28  
**Prüfgrundlage:** Vollständige Code-Analyse (`firmware/diy_perfusor/src/`) + visuelle und automatisierte Auswertung aller **264 Simulator-Tour-Frames** sowie der **43 Widget-Gallery-Frames** (280 × 240 px, 1,69″ IPS).  
**Prüfmaßstab:** Gebrauchstauglichkeit und Risikominimierung für Infusionspumpen (**IEC 62366** Use-Error-Vermeidung, **IEC 60601-1-8** Alarmsysteme, **IEC 60601-2-24** Infusionspumpen-Ergonomie) sowie visuelles UI-Design (Kontrast, Hierarchie, Konsistenz, Layout).

---

## Entscheidungs-Matrix (abgestimmt 2026-11-28)

| ID | Prio | Kurzbeschreibung | Entscheidung | Details / Vorgaben |
|---|---|---|---|---|
| **`S1`** | P0 | `S/S` auf `AlarmScreen` quittiert + startet in 1 Druck | **Umsetzen** | Zweistufiges Fortsetzen nach High-Alarmen (`OK` quittiert → `MainScreen` pausiert → bewusster zweiter Druck auf `S/S`); Ausnahme `PausedTooLong` (Medium) behält `S/S = Weiter`. |
| **`S2`** | P0 | Zeit-Bolus (`0:03 min`, Startwert = Max., `S/S`-Falle, `Ende`) | **Umsetzen** | Eindeutiges Format (`3 s` / `1 min 05 s`), konservativer Startwert, `lastBolusMl` erst bei Start speichern, `S/S` auf `Bolus prüfen` ignorieren, Softkey `Ende` → **`Bolus Aus`**, Basalrate sichtbar halten. |
| **`S3`** | P0 | `Leitung füllen`: Warnung „Vom Patienten trennen!“ | **Ignoriert** | Bewusst nicht umgesetzt. |
| **`S4`** | P0 | `⏯ Weiter` während Druckabbau (`Motion::Relief`) aktiv | **Umsetzen** | `resume()` sperren und `⏯ Weiter` ausblenden, solange Druckabbau läuft. |
| **`S5`** | P0 | Inkonsistente `backPrimary`-Markierung + Pause-Ausschalttext | **Umsetzen** | `backPrimary = true` bei `Druckalarm ist aus`, `Infusion beenden?`, `Spritze entnehmen?` (während Infusion/Pause); Text bei pausierter Infusion präzisieren. |
| **`S6`** | P0 | Live-Ratenänderung (10×-Falle) & `Druckalarm → Aus` ohne Rückfrage | **Umsetzen** | Im Live-Raten-Editor aktuelle Rate anzeigen + Rückfrage bei starkem Sprung (≥ 2× / ≤ 0,5×); Rückfrage bei `Druckalarm → Aus` während aktiver Infusion. |
| **`S7`** | P0 | `AlarmScreen`: Zustandszeile unterdrückt; Multi-Alarm; Audio-Pause | **Umsetzen (inkl. optional)** | **Besonders wichtig (Nutzerfeedback):** Zustandszeile (*„Infusion läuft weiter · X ml/h“* vs. *„Infusion gestoppt (pausiert)“*) garantiert auf jedem Alarm sichtbar; Multi-Alarm-Zähler `1/2`; 2-min-Audio-Pause (`▶ Ton aus`) inkl. Statussymbol; dauerhafte Banner bei fortbestehenden Warnungen. |
| **`I1`** | P1 | Springende Softkey-Reihenfolge (`◀` mal links, mal rechts) | **Umsetzen** | Einheitlich: Links = `◀ Zurück/Abbrechen` (bzw. Navigation), Rechts = Bestätigen/Vorwärts (`OK`/`▶`/`S/S`); `MainScreen` behält `OK Menü` links, Hauptaktion rechts. |
| **`I2`** | P1 | `ProgramScreen` heißt `"Hauptmenü"` + implizite Defaults | **Umsetzen** | Titel **`Infusionswerte`**; dezentes Tag **`Standard`** für unbearbeitete Standardwerte. |
| **`I3`** | P1 | `ValueEditScreen`: tote Taste `◀▶ Stelle` bei `"Ganze Spritze"` | **Umsetzen** | Im `isOff()`-Zustand direkt `◀ Abbrechen` (kurzer Druck bricht ab) + `OK Fertig`, kein `"◀ halten"`-Hinweis. |
| **`I4`** | P1 | `OK Aus` bei leerer Spritze sperrt `Menü` | **Umsetzen** | `OK` bleibt konsistent **`Menü`**; Ausschalten über Hardware-Taste `⏻`. |
| **`I5`** | P1 | `Druckalarm`-Auswahl (`Aus` weggescrollt) + **Einheit `N` → `PSI`** | **Umsetzen (erweitert)** | Alle 4 Optionen ohne Scrollen sichtbar (falls nicht möglich: `Aus` oben); Grenzwert als dezentes Tag in jeder Zeile; **gesamte Firmware-Anzeige/Eingabe von Newton (`N`) auf `PSI` umstellen** (Umrechnung aus `mlPerCm`: `PSI = N / (10 * mlPerCm) * 14,50377`; interne FRAM/Flash-Speicherung `SettingsData` v8 bleibt in `N` für volle Kompatibilität). |
| **`I6`** | P1 | Nachtmodus-LED & Tastensperre im gedimmten Modus | **Umsetzen** | Dezentes grünes LED-Aufblitzen alle 5 s im Nachtmodus; dezentes Mond-Icon in Statusleiste; **Tastensperre im gedimmten Modus:** der erste Druck auf eine **beliebige** Taste (inkl. `S/S`, `SYR`, `⏻`) weckt das Display auf und wird funktional ignoriert. |
| **`I7`** | P1 | Verstecktes Servo-Easter-Egg in `Geräteinfo` | **Ignoriert** | Bleibt unverändert. |
| **`V1`** | P2 | Kontrastfehler `Infusion beendet` (1,98 : 1) & Alarm-Kontrast | **Umsetzen** | `onColor()`-Schwelle auf `135` (`Infusion beendet` → 8,65 : 1); `ALARM` tiefer für ≥ 4,8 : 1 mit Weiß; `ALARM_TEXT` für roten Text auf dunklem Grund; Hinweise in `TEXT_DIM` statt `TEXT_FAINT`. |
| **`V2`** | P2 | Falsche Warnfarben (`Akku fast leer`, `SafeMode`) & `⏻`-Icon | **Umsetzen** | Rotes Banner bei `BatteryLevel::Critical`, rotes `SafeMode`, einheitlich `Icon::Battery` bei allen Akku-Alarmen/-Dialogen. |
| **`V3`** | P2 | Dominantes `Spritze 50 ml`-Banner & Druckstufe / unkalibriert | **Umsetzen** | Beruhigter `Spritze 50 ml`-Balken (**ohne zusätzlichen Text**); aktive Druckstufe neben `Druck` (`Druck · Mittel`); unkalibriert deutlich in `WARN`; `Rate` auf `Überprüfen` hervorgehoben. |
| **`V4`** | P2 | Layout-Kollisionen, enge Ränder, Clamping-Toast verdeckt `Zeit` | **Umsetzen** | Nach Ermessen bereinigen (`SyringeScreen`-Pfeile, `Bolus`/`Prime`-Abstand, `Infusionsdaten`-Zeilen, zweizeilige Alarm-Header, `ProgramScreen`-Toast oben + `angepasst`-Tag, `Ganze Spritze`-Schriftgröße, dynamische `Bolusmodus`-Erklärung, `OffUsb`-Abstand). |
| **`V5`** | P2 | Unbeleuchtete Druckbalken-Segmente | **Umsetzen (sehr dezent)** | Nur minimale Abdunklung (`95` → `78`), da auf realer Display-Hardware gut unterscheidbar. |
| **`P1`** | P3 | Veraltete *„12-V-Netzteil“*-Texte in 3 Service-Screens | **Umsetzen** | Einheitlich *„Bitte das Netzteil anschließen.“* |
| **`P2`** | P3 | Terminologie-Brüche | **Umsetzen** | **`Voralarm vor Ende`**, **`Voralarm mit Ton`**, **`Voralarm Zeit`**; `Infusionsdaten`: `Versorgung`; `Überprüfen`: `Aus`; `Ladeanzeige`: *„Netzteil verbunden“* / *„Laden pausiert.“*; kürzeres Alarm-Präfix im `Protokoll`; einheitliche `▲▼`-Marken bei Kalibrierung. |
| **`P3`** | P3 | Wizard-Punkte auf `Leitung` & dauerhaftes `E60`-Banner | **Umsetzen** | Nach Ermessen: 4-Schritt-Dots im Assistenten bzw. klares `E60`-Banner auf `MainScreen` mit ausgeblendeten toten Softkeys. |
| **`P4`** | P3 | Leere Softkey-Leiste bei `Spritze entnehmen` | **Umsetzen** | Nach Ermessen: dezenter Statustext *„Wartet auf Entnahme …“* in der Fußzeile. |

---

## Detailbefunde (Referenz)

### Kategorie A – Sicherheit & Fehlbedienungsrisiken (P0)
- **`S1`**: `AlarmScreen.cpp:90–112`, `AppKeys.cpp:310–313` — Ein Druck auf `S/S` auf High-Alarmen quittierte und startete die Infusion sofort neu (Reflex-Fehlbedienung + Multi-Alarm-Lücke).
- **`S2`**: `AppMenus.cpp:218–237`, `BolusScreen.cpp:97–138`, `MainScreen.cpp:364–423` — `0:03 min` (60×-Falle für 3 s), Vorbelegung mit `bolusLimitMl()`, `lastBolusMl` vor Abbruch gespeichert, `S/S` stoppte/startete Basalinfusion auf `Bolus prüfen`, doppeldeutiges Softkey `Ende` statt `Bolus Aus`, Basalrate ausgeblendet.
- **`S3` *(ignoriert)***: `PrimeScreen.cpp` — Bewusst ohne Zusatzwarnung belassen.
- **`S4`**: `Pump.cpp:787, 908`, `MainScreen.cpp:432` — `⏯ Weiter` während `Motion::Relief` sichtbar und aktiv, brach Druckabbau ab.
- **`S5`**: `AppKeys.cpp:92, 214`, `AppMenus.cpp:305`, `App.cpp:312` — `backPrimary = true` fehlte bei kritischen Rückfragen; `Ausschalten?` sagte auch bei Pause *„Die Infusion läuft.“*.
- **`S6`**: `AppMenus.cpp:258–288` — Live-`Rate ändern` ohne Anzeige der aktuellen Rate und ohne Bestätigung bei großen Sprüngen; `Druckalarm → Aus` während Infusion ohne Rückfrage.
- **`S7`**: `AlarmScreen.cpp:149–169`, `Alarms.cpp:191` — `showState` wurde ab 2+2 Zeilen weggerechnet; fehlender Multi-Alarm-Zähler (`1/2`); fehlende Audio-Pause (2 min).

### Kategorie B – Bedienkonsistenz & Nutzerführung (P1)
- **`I1`**: `DialogScreen`, `ValueEditScreen`, `MenuScreen`, `ChoiceScreen`, `BolusScreen`, `ReviewScreen`, Service-Screens — `◀` wechselte zwischen linker und rechter Seite.
- **`I2`**: `ProgramScreen.h:14`, `ProgramScreen.cpp` — Irreführender Titel `"Hauptmenü"` → `"Infusionswerte"`, dezentes Tag `"Standard"`.
- **`I3`**: `ValueEditScreen.cpp:185, 382–383` — Tote Softkey-Anzeige `◀▶ Stelle` bei `"Ganze Spritze"`.
- **`I4`**: `MainScreen.cpp:89–92, 418` — `OK Aus` bei leerer Spritze sperrte das Menü.
- **`I5`**: `AppMenus.cpp:320`, `ChoiceScreen`, `Syringe`, `Format`, alle Service-Druck-/Kraft-Screens — Option `Aus` war weggescrollt; globale Umstellung von Newton (`N`) auf `PSI`.
- **`I6`**: `AppKeys.cpp:20–65`, `App.cpp:365–381`, `Pump.cpp:1484`, `Indicators.cpp` — Dezentes 5-s-LED-Aufblitzen im Nachtmodus; Mond-Icon; Tastensperre im gedimmten Modus für beliebige Taste.
- **`I7` *(ignoriert)***: `AboutScreen.cpp:99–164` — Easter-Egg bleibt unverändert.

### Kategorie C – Visuelles UI-Design, Kontrast & Layout (P2)
- **`V1`**: `Widgets.cpp:72–78`, `Theme.h` — `TEXT` auf `RUN` hatte nur 1,98 : 1 (`lum = 148,6 <= 150`); `TEXT` auf `ALARM` 4,03 : 1; `ALARM` auf `BAR_BG` 3,74 : 1; `TEXT_FAINT` auf `SURFACE` 3,16 : 1.
- **`V2`**: `MainScreen.cpp:314`, `AlarmScreen.cpp:30–32`, `AppKeys.cpp:193`, `App.cpp:110` — Gelbes Banner bei kritischem Akku, gelbes `SafeMode`, `Icon::Power` statt `Icon::Battery`.
- **`V3`**: `MainScreen.cpp:300–390`, `ReviewScreen.cpp` — Zu lautes `Spritze 50 ml`-Banner, fehlende Druckstufe neben `Druck`, blasses graues `aus` bei unkalibriert, fehlende Hervorhebung von `Rate` auf `Überprüfen`.
- **`V4`**: `SyringeScreen`, `ProgramScreen`, `InfusionInfoScreen`, `BolusScreen`, `AlarmScreen`, `ChoiceScreen`, `PowerScreens` — Diverse Abstands-, Umbruch- und Toast-Überlappungen.
- **`V5`**: `Widgets.cpp:464` — Sehr dezente Anpassung der unbeleuchteten Druckbalken-Segmente.

### Kategorie D – Wording, Konsistenz & Service-Feinschliff (P3)
- **`P1`**: `EmptyCalScreen.cpp:71, 574`, `VolumeCalScreen.cpp:109` — Veraltetes *„12-V-Netzteil“*.
- **`P2`**: `AppMenus.cpp`, `InfusionInfoScreen.cpp`, `ReviewScreen.cpp`, `PowerScreens.cpp`, `BoardScreens.cpp`, `VolumeCalScreen.cpp` — Einheitliche Begriffe und Markierungen.
- **`P3`**: `PrimeScreen.cpp`, `MainScreen.cpp` — Assistenten-Fortschritt und dauerhafter `E60`-Hinweis.
- **`P4`**: `SyringeScreen.cpp` — Statustext statt leerem Fußbalken bei `WaitRemoval`.
