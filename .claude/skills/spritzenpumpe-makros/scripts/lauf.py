# -*- coding: utf-8 -*-
"""Makros auf einer KOPIE eines FreeCAD-Dokuments ausführen (headless mit FreeCADCmd).

Aufruf (Pfade absolut oder relativ zum Repo):
  freecadcmd.exe lauf.py --pass <quelle.FCStd> <kopie.FCStd> <Makro1,Makro2,...> [speichern=1]

- Kopiert <quelle> nach <kopie> (überschreibt eine alte Kopie), öffnet die Kopie, führt die Makros aus
  makros/ in der angegebenen Reihenfolge aus und speichert die Kopie (außer speichern=0).
- Ist <quelle> leer ("-"), wird <kopie> direkt geöffnet (weitere Makros auf einer schon bearbeiteten Kopie).
- Bricht bei der ersten Ausnahme ab und gibt den Traceback aus.
Das Original wird nie verändert.
"""
import os
import shutil
import sys
import traceback

import FreeCAD as App

HIER = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HIER, "..", "..", "..", ".."))
MAKROS = os.path.join(REPO, "makros")

args = sys.argv[sys.argv.index("--pass") + 1:] if "--pass" in sys.argv else sys.argv[1:]
quelle, kopie, kette = args[0], args[1], [m for m in args[2].split(",") if m]
speichern = not (len(args) > 3 and args[3] in ("0", "speichern=0"))


def pfad(p):
    return p if os.path.isabs(p) else os.path.join(REPO, p)


kopie = pfad(kopie)
if quelle != "-":
    quelle = pfad(quelle)
    if os.path.abspath(quelle) == os.path.abspath(kopie):
        raise SystemExit("Quelle und Kopie sind gleich – das Original wird nie direkt bearbeitet.")
    os.makedirs(os.path.dirname(kopie), exist_ok=True)
    shutil.copyfile(quelle, kopie)

doc = App.openDocument(kopie)
ok = True
for m in kette:
    p = os.path.join(MAKROS, m if m.endswith(".FCMacro") else m + ".FCMacro")
    print("\n######## %s" % m, flush=True)
    try:
        exec(compile(open(p, encoding="utf-8").read(), p, "exec"), {"__name__": "__main__", "__file__": p})
    except Exception:
        print("AUSNAHME in %s:\n%s" % (m, traceback.format_exc()), flush=True)
        ok = False
        break
if speichern and ok:
    App.getDocument(doc.Name).save()
    print("\ngespeichert: %s" % kopie)
