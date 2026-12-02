# Portfolio (LaTeX)

Drei Seiten A4 auf Englisch für Bewerbungen: Überblick und Vorgehen, Hardware, Firmware und Stand.

| Datei | Inhalt |
|---|---|
| `main.tex` | alle Texte; Name, Zeitraum und Repo-Link oben unter „settings“ |
| `main.pdf` | fertiges PDF (nach jeder Änderung neu bauen) |
| `images/` | Bilder, erzeugt von `tools/make_images.py` |
| `tools/make_images.py` | Fotos aus `docs/bilder/` zuschneiden, Entwicklungsreihe aus `docs/archiv/CAD_Entwicklung/` und Firmware-Bildschirme aus `firmware/tools/ui_preview/out/frames/` mit englischen Beschriftungen |

## PDF bauen

```
cd docs/portfolio
tectonic -X compile main.tex
```

Tectonic lädt fehlende LaTeX-Pakete beim ersten Lauf selbst. Alternativ `main.tex` und den Ordner `images/` als
ZIP in Overleaf hochladen (Compiler pdfLaTeX oder XeLaTeX, beide gehen).

Bilder neu erzeugen (z. B. nach neuen Fotos): `python docs/portfolio/tools/make_images.py`, Zuschnitte stehen im
Skript unter `photos()`.
