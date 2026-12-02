# -*- coding: utf-8 -*-
"""Zwei FreeCAD-Dokumente vergleichen: Tabelle Param und alle Teile (headless mit FreeCADCmd).

Aufruf:
  freecadcmd.exe vergleich.py --pass <vorher.FCStd> <nachher.FCStd> [bericht.txt]

Gibt aus (und schreibt optional in bericht.txt):
  - Aliase nur in einem der beiden Dokumente
  - Werte, die sich unterscheiden (mit Inhalt/Formel)
  - Teile (Gruppen 00_/01_/02_) nur in einem Dokument, und Teile mit anderer Bounding Box oder
    anderem Volumen (gerundet 0,01 mm / 0,1 mm³)
  - Objekte mit Fehlerstatus
Damit prüft man nach jeder Makroänderung, dass sich nur das geändert hat, was sich ändern sollte –
besonders an gedruckten Teilen.
"""
import os
import sys

import FreeCAD as App

args = sys.argv[sys.argv.index("--pass") + 1:] if "--pass" in sys.argv else sys.argv[1:]


def lesen(p):
    d = App.openDocument(p)
    sh = d.getObject("Param")
    d.recompute()
    werte, inhalt = {}, {}
    for c in sh.getUsedCells():
        a = sh.getAlias(c)
        if a:
            try:
                werte[a] = round(float(sh.get(a)), 6)
            except Exception:
                werte[a] = None
            inhalt[a] = sh.getContents(c)
    teile = {}
    for g in d.Objects:
        if g.isDerivedFrom("App::DocumentObjectGroup") and g.Label.startswith(("00_", "01_", "02_")):
            for o in g.Group:
                if o is sh:
                    continue
                if hasattr(o, "Shape") and not o.Shape.isNull():
                    b = o.Shape.BoundBox
                    teile[o.Name] = (o.Label, tuple(round(v, 2) for v in (b.XMin, b.XMax, b.YMin, b.YMax, b.ZMin, b.ZMax))
                                     + (round(o.Shape.Volume, 1),))
                else:
                    teile[o.Name] = (o.Label, None)
    fehler = [o.Label for o in d.Objects if "Invalid" in o.State or "Error" in o.State]
    App.closeDocument(d.Name)
    return werte, inhalt, teile, fehler


a, b = lesen(args[0]), lesen(args[1])
z = []
z.append("Aliase nur vorher:  %s" % sorted(set(a[0]) - set(b[0])))
z.append("Aliase nur nachher: %s" % sorted(set(b[0]) - set(a[0])))
z.append("Werte verschieden (vorher -> nachher):")
for k in sorted(set(a[0]) & set(b[0])):
    if a[0][k] != b[0][k]:
        z.append("  %-26s %-12s -> %-12s | %s" % (k, a[0][k], b[0][k], b[1][k][:70]))
z.append("Teile nur vorher:  %s" % sorted(a[2][n][0] for n in set(a[2]) - set(b[2])))
z.append("Teile nur nachher: %s" % sorted(b[2][n][0] for n in set(b[2]) - set(a[2])))
z.append("Teile verschieden (XMin XMax YMin YMax ZMin ZMax Volumen):")
for n in sorted(set(a[2]) & set(b[2])):
    if a[2][n][1] != b[2][n][1]:
        z.append("  %-24s %s\n  %-24s %s" % (a[2][n][0], a[2][n][1], "", b[2][n][1]))
z.append("Fehlerstatus nachher: %s" % (b[3] or "keiner"))
text = "\n".join(z)
print(text)
if len(args) > 2:
    with open(args[2], "w", encoding="utf-8") as f:
        f.write(text + "\n")
