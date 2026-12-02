# Schattierte Ansichten (matplotlib, Maleralgorithmus): FreeCADCmd ansicht.py --pass <datei.FCStd> <ausgabe_praefix> [Kopf_Pos]
# Erzeugt <praefix>_links.png, _rechts.png, _vorn_oben.png, _bedienfeld.png (Blick senkrecht aufs Bedienfeld).
import FreeCAD as App, Part, sys, math
import numpy as np
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
args = sys.argv[sys.argv.index("--pass") + 1:]
datei, prefix = args[0], args[1]
d = App.openDocument(datei)
sh = d.getObject("Param")
if len(args) > 2:
    sh.set(sh.getCellFromAlias("Kopf_Pos"), args[2])
d.recompute()
HELL, DUNKEL, WEISS, SCHWARZ = (0.86, 0.87, 0.88), (0.25, 0.27, 0.30), (0.95, 0.95, 0.93), (0.05, 0.05, 0.07)
def farbe(o):
    n = o.Label
    if n.startswith(("D11_A", "D11_B", "D12_A", "D12_B")): return HELL
    # Gehäuse Flachpult (14.10.2026): Unterteil hellgrau, Deckel weiß, Sockel dunkel, Pult grau
    if n.startswith("D11_Unterteil"): return HELL
    if n.startswith("D12_Deckel"): return WEISS
    if n in ("D01_Grundplatte", "D27_Bodenschale"): return (0.17, 0.18, 0.21)
    if n.startswith("D14_Pult"): return (0.29, 0.31, 0.34)
    if n == "K_DC_Buchse": return DUNKEL
    if n.startswith("D26"): return (0.29, 0.31, 0.34)
    if n.startswith("D24"): return (0.2, 0.75, 0.3)
    if n.startswith("D14_Bedienfeld"): return DUNKEL
    if n.startswith("D16"): return WEISS
    if n.startswith(("D08", "D09")): return (0.75, 0.78, 0.8)
    if n.startswith("D10"): return (0.8, 0.82, 0.84)
    if n.startswith("D22"): return (0.3, 0.6, 0.9)
    if "ST7789" in n or n.startswith("Display"): return SCHWARZ
    if n == "K_Spritze": return (0.8, 0.9, 1.0)
    if n == "K_LED": return (0.2, 0.8, 0.3)
    return (0.7, 0.7, 0.7)
SICHTBAR = ("D11_A", "D11_B", "D12_A", "D12_B", "D14_Bedienfeld", "D16", "D08_Antriebskopf", "D08_Klappe",
            "D08_Klemmdeckel", "D09", "D10", "K_Spritze", "ST7789", "Display", "k_stange", "K_LED", "D07", "D22", "d22", "K_Fuesse",
            "D11_Unterteil", "D12_Deckel", "D01_Grundplatte", "D14_Pult", "K_DC_Buchse", "D24", "D26", "D27")
objs = []
for g in d.Objects:
    if g.TypeId == "App::DocumentObjectGroup" and g.Label in ("01_Kaufteile", "02_Druckteile", "02_Druckteile_Halbe"):
        for o in g.Group:
            if any(o.Label.startswith(s) or s in o.Label for s in SICHTBAR):
                objs.append(o)
tri = []   # (pts3x3, farbe)
for o in objs:
    try:
        s = Part.getShape(o)
        pts, fs = s.tessellate(0.25)
    except Exception as e:
        print("nicht tesselliert", o.Label, e); continue
    P = np.array([[p.x, p.y, p.z] for p in pts])
    c = farbe(o)
    for f in fs:
        tri.append((P[list(f)], c, o.Label))
print(len(tri), "Dreiecke")
def ansicht(name, az, el, xlim=None, ylim=None, groesse=(12, 8)):
    a, e = math.radians(az), math.radians(el)
    # Blickrichtung (von der Kamera zur Szene)
    blick = np.array([math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), -math.sin(e)])
    rechts = np.array([math.cos(a), -math.sin(a), 0.0])
    oben = np.cross(rechts, blick)
    licht = np.array([-0.35, -0.55, 0.75]); licht /= np.linalg.norm(licht)
    polys, cols, tiefe = [], [], []
    for P, c, lab in tri:
        n = np.cross(P[1] - P[0], P[2] - P[0]); nn = np.linalg.norm(n)
        if nn < 1e-9: continue
        n /= nn
        if np.dot(n, blick) > 0: n = -n
        hell = 0.45 + 0.55 * max(0.0, float(np.dot(n, licht)))
        polys.append(np.stack([P @ rechts, P @ oben], axis=1))
        cols.append(tuple(min(1, ci * hell) for ci in c))
        tiefe.append(float((P @ blick).mean()))
    ordnung = np.argsort(tiefe)[::-1]
    fig, ax = plt.subplots(figsize=groesse)
    ax.add_collection(PolyCollection([polys[i] for i in ordnung], facecolors=[cols[i] for i in ordnung],
                                     edgecolors="none", antialiased=False))
    ax.autoscale(); ax.set_aspect("equal"); ax.axis("off")
    if xlim: ax.set_xlim(*xlim)
    if ylim: ax.set_ylim(*ylim)
    fig.tight_layout(); fig.savefig("%s_%s.png" % (prefix, name), dpi=110, facecolor="white")
    plt.close(fig)
    print("gespeichert", name)
ansicht("links", 35, 22)
ansicht("rechts", -35, 22)

ansicht("vorn_oben", 0, 40)
# Nahansicht senkrecht auf das Bedienfeld
w_ = float(sh.get("BV_Winkel"))
ansicht("bedienfeld", 0, w_, groesse=(12, 6))
