# -*- coding: utf-8 -*-
"""Schnelle statische Prüfung der Makrokette in Aufbau_Alles (Sekunden statt eines Neuaufbaus).

Aufruf: python kette_pruefen.py      (normales Python, kein FreeCAD nötig)

Prüft für jedes Makro in KETTE:
  - Existiert die Datei?
  - Benutzt es Aliase (§X, w("X"), H.wert("X"), Formeln in param_ergaenzen), die weder es selbst noch
    ein früheres Makro der Kette anlegt? Das findet z. B. einen fehlenden Alias, der bisher nur aus
    einem gelöschten alten Stand im Dokument stand.
Die Liste ist ein Hinweis: Aliase, die nur hinter `if H._zelle("X")` benutzt oder im Makro auf
anderem Weg angelegt werden (Schleifen, berechnete Werte), erscheinen auch. Diese kurz im Makro
nachsehen.
"""
import os
import re

HIER = os.path.dirname(os.path.abspath(__file__))
M = os.path.abspath(os.path.join(HIER, "..", "..", "..", "..", "makros"))
src = open(os.path.join(M, "Aufbau_Alles.FCMacro"), encoding="utf-8").read()
kette = re.findall(r'\("([A-Za-z0-9_]+)", "', src.split("KETTE = [")[1].split("\n]")[0])

DEF = re.compile(r"""\(\s*["']([A-Za-z_]\w*)["']\s*,\s*["']([^"']*)["']""")
USE = re.compile(r"""§([A-Za-z_]\w*)|\bw\(\s*["']([A-Za-z_]\w*)["']|H\.wert\(\s*["']([A-Za-z_]\w*)["']|"""
                 r"""Param\.([A-Za-z_]\w*)|_zelle\(\s*["']([A-Za-z_]\w*)["']""")
GUARD = re.compile(r"""_zelle\(\s*["']([A-Za-z_]\w*)["']\s*\)""")
FUNK = {"sqrt", "pi", "cos", "sin", "tan", "atan", "atan2", "acos", "asin", "abs", "min", "max", "mod",
        "floor", "ceil", "hypot", "Param", "mm", "deg"}

# Bekannte Sonderfälle: D14 legt die Stift- und Lochmaße beim Vermessen des Display-STEP an,
# D18 setzt Namen per % zusammen (SD_Binder_X1/X2, SD_Schraube_Y1/Y2).
SONDERFAELLE = {"BV_Stift_X0", "BV_Stift_X1", "BV_Stift_Y", "BV_Stift_Z0", "BV_Stift_Z1", "Disp_Loch_",
                "SD_Binder_X", "SD_Schraube_Y"}
bekannt = set(SONDERFAELLE)
fehler = 0
for m in kette:
    p = os.path.join(M, m + ".FCMacro")
    if not os.path.isfile(p):
        print("FEHLT      %s.FCMacro" % m)
        fehler += 1
        continue
    t = open(p, encoding="utf-8").read()
    defs = DEF.findall(t)
    neu = {a for a, _w in defs}
    # weitere Arten, Aliase anzulegen: ("X", None, ...) in Listen, "X": "..." in Wörterbüchern
    neu |= set(re.findall(r"""\(\s*["']([A-Za-z_]\w*)["']\s*,\s*None""", t))
    neu |= set(re.findall(r"""["']([A-Za-z_]\w*)["']\s*:\s*["']=""", t))
    benutzt = set()
    for g in USE.findall(t):
        benutzt |= {x for x in g if x}
    for _a, w in defs:
        if w.startswith("="):
            benutzt |= {x for x in re.findall(r"[A-Za-z_]\w*", w[1:]) if x not in FUNK}
    geschuetzt = set(GUARD.findall(t))
    offen = sorted(a for a in benutzt - bekannt - neu - {"Kopf_Pos", "Greifer_Winkel", "Niederhalter_Winkel"}
                   if "_" in a and not a.isupper())
    if offen:
        sicher = [a for a in offen if a not in geschuetzt]
        hinweis = [a for a in offen if a in geschuetzt]
        if sicher:
            print("PRÜFEN     %-24s %s" % (m, ", ".join(sicher)))
        if hinweis:
            print("abgefragt  %-24s %s" % (m, ", ".join(hinweis)))
    bekannt |= neu
print("%d Makros in KETTE, %d fehlen" % (len(kette), fehler))
