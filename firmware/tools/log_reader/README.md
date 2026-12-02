# Diagnose-Log auslesen

Die Firmware schreibt Messwerte und Ereignisse in einen Ringspeicher von 1 MB im Flash des Pico
(etwa 32 000 Einträge, rund 3 Wochen Betrieb). Beschreibung: `../../docs/DESIGN.md`, Abschnitt 10.

## Voraussetzung in der Arduino IDE

Werkzeuge > Flash Size: **4MB (Sketch: 3MB, FS: 1MB)**, dann die Firmware hochladen. Ohne diese
Einstellung läuft die Pumpe normal, aber das Log ist aus (Service > Diagnose-Log zeigt „aus“).

## Auslesen

Pumpe einschalten, per USB an den PC, den seriellen Monitor der Arduino IDE schließen:

```
pip install pyserial matplotlib
python log_lesen.py              # neue Einträge anhängen, Diagramm erneuern
python log_lesen.py --alles      # alles neu lesen
python log_lesen.py --info       # Belegung
python log_lesen.py --status     # aktuelle Messwerte
python log_lesen.py --loeschen   # Log in der Pumpe löschen (fragt nach)
```

Der Port wird gesucht (Raspberry Pi, USB-ID 2E8A), sonst `--port COM8`.

Ergebnis in `logs/` (nicht im Git):

| Datei | Inhalt |
|---|---|
| `messwerte.csv` | Startnummer, Sekunden seit Start, Netzteil- und Akkuspannungen, Strom, Ladezustand geschätzt und angezeigt, Rest- und Gesamtkapazität, Ladestatus, Fehlerbits, Temperatur |
| `ereignisse.csv` | Starts, Netzteil, Ladestatus, **jede Schätzung des Ladezustands mit ihren Eingangswerten**, Fehler, Alarme, Pumpenzustand; Wägezelle: `load_cell` = Ursache von E10 (`no_sample` kein Messwert, `saturated` am Bereichsende, `dout_low` Datenleitung hängt, `same_value` immer gleicher Wert), `load_cell_gap` = Messlücke ohne Alarm (`gap_ms`, Anzahl, längste); Endschalter: `switch_release` = jede Fahrt, die auf einem Endschalter beginnt (`travel_mm` bis er frei wurde, `limit_mm`, `freed` 0 = „falsche Richtung“, `proven` = Grenze 5 mm, `bounces` = danach wieder gedrückt, Flattern) |
| `akku.png` | Spannungen, Strom, Ladezustand (Schätzungen aus der Spannung als Kreuz), Ladestatus über der Betriebszeit |

Für Excel: Daten > Aus Text/CSV, Trennzeichen Komma, Dateiursprung „Englisch (USA)“, damit die
Dezimalpunkte stimmen.

## Druck live (Druckstufen einstellen)

```
python druck_live.py                   # Diagramm der letzten 2 Minuten, 10 Werte pro Sekunde
python druck_live.py --hz 20           # 20 Werte pro Sekunde (1-50)
python druck_live.py --fenster 600     # die letzten 10 Minuten
python druck_live.py --ohne-diagramm   # nur aufzeichnen, Werte in der Konsole
```

Zeigt die geglättete Kraft (die prüft der Druckalarm), die schnelle Kraft (harte Grenze), die gewählte
Grenze, die drei Druckstufen und während einer Infusion die Grundlinie mit der Schwelle der
Anstiegswarnung. Läuft auch während einer Infusion. Jede Zeile kommt in `logs/druck_JJJJMMTT_HHMMSS.csv`.
Beenden: Fenster schließen oder Strg+C.

So findest du die Grenzen: mit dem echten Schlauch und der echten Nadel bei den üblichen Raten
infundieren und die normale Kraft und ihre Spitzen ablesen; dann den Schlauch abklemmen und den
Anstieg ansehen. Die Stufen (Service > Druckalarm) mit Abstand über die normalen Spitzen legen.

## Von Hand

Im seriellen Monitor (115200 Baud): `log`, `log ab <nr>`, `log info`, `log loeschen`, `zaehler loeschen` (Nutzungszähler auf 0), `status`,
`druck` (oder `druck 20` für 20 Werte/s), `druck aus`, `hilfe`.
