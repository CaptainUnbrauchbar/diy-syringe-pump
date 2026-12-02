# -*- coding: utf-8 -*-
"""Kompletter Neuaufbau mit makros/Aufbau_Alles.FCMacro in eine Testdatei (headless, ca. 10 Minuten).

Aufruf: freecadcmd.exe aufbau_test.py --pass <ziel.FCStd>
Danach mit vergleich.py gegen das Original (oder eine bearbeitete Kopie) vergleichen.
Im Hintergrund starten und die Ausgabe in eine Logdatei leiten; Fortschritt: Zeilen mit "====".
"""
import os
import sys

import FreeCAD as App

args = sys.argv[sys.argv.index("--pass") + 1:] if "--pass" in sys.argv else sys.argv[1:]
ziel = os.path.abspath(args[0])
HIER = os.path.dirname(os.path.abspath(__file__))
p = os.path.abspath(os.path.join(HIER, "..", "..", "..", "..", "makros", "Aufbau_Alles.FCMacro"))
src = open(p, encoding="utf-8").read()
alt = 'ZIEL = os.path.join(os.path.dirname(ORDNER), "Spritzenpumpe_Neuaufbau.FCStd")'
if alt not in src:
    raise SystemExit("ZIEL-Zeile in Aufbau_Alles.FCMacro nicht gefunden")
os.makedirs(os.path.dirname(ziel), exist_ok=True)
exec(compile(src.replace(alt, "ZIEL = %r" % ziel), p, "exec"), {"__name__": "__main__"})
