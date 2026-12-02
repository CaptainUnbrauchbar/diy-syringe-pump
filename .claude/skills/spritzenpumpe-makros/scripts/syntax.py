# -*- coding: utf-8 -*-
"""Alle Makros in makros/ auf Python-Syntax prüfen (normales Python, kein FreeCAD nötig).

Aufruf: python syntax.py        (z. B. mit dem python.exe aus dem FreeCAD-bin-Ordner)
Findet vor allem Zeilenumbrüche, die beim Einfügen per Skript in Strings gerutscht sind.
"""
import glob
import os
import sys

HIER = os.path.dirname(os.path.abspath(__file__))
MAKROS = os.path.abspath(os.path.join(HIER, "..", "..", "..", "..", "makros"))
fehler = 0
for p in sorted(glob.glob(os.path.join(MAKROS, "*.FCMacro")) + [os.path.join(MAKROS, "sp_helfer.py")]):
    try:
        compile(open(p, encoding="utf-8").read(), p, "exec")
    except SyntaxError as e:
        fehler += 1
        print("SYNTAXFEHLER %s Zeile %s: %s" % (os.path.basename(p), e.lineno, e.msg))
print("%d Dateien geprüft, %d Fehler" % (len(glob.glob(os.path.join(MAKROS, "*.FCMacro"))) + 1, fehler))
sys.exit(1 if fehler else 0)
