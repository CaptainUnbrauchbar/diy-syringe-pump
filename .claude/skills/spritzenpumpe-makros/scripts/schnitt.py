# Schnittbilder (matplotlib): FreeCADCmd schnitt.py --pass <datei.FCStd> <ausgabe.png> <x|y|z> <pos1,pos2,...> [Kopf_Pos]
import FreeCAD as App, sys, math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon
args = sys.argv[sys.argv.index("--pass") + 1:]
datei, png, achse, pos = args[0], args[1], args[2], [float(p) for p in args[3].split(",")]
d = App.openDocument(datei)
sh = d.getObject("Param")
if len(args) > 4:
    sh.set(sh.getCellFromAlias("Kopf_Pos"), args[4]); d.recompute()
teile = []
for g in d.Objects:
    if g.TypeId == "App::DocumentObjectGroup" and g.Label in ("01_Kaufteile", "02_Druckteile"):
        for o in g.Group:
            if hasattr(o, "Shape") and not o.Shape.isNull() and o.Shape.Volume > 1:
                teile.append(o)
halbe = ("D11_A", "D11_B", "D12_A", "D12_B")
teile = [o for o in teile if o.Name not in halbe]
normal = {"x": App.Vector(1, 0, 0), "y": App.Vector(0, 1, 0), "z": App.Vector(0, 0, 1)}[achse]
ij = {"x": (1, 2), "y": (0, 2), "z": (0, 1)}[achse]
farben = plt.cm.tab20.colors
n = len(pos)
fig, axs = plt.subplots(1, n, figsize=(7 * n, 7))
if n == 1: axs = [axs]
for ax, p in zip(axs, pos):
    for k, o in enumerate(teile):
        bb = o.Shape.BoundBox
        lo, hi = {"x": (bb.XMin, bb.XMax), "y": (bb.YMin, bb.YMax), "z": (bb.ZMin, bb.ZMax)}[achse]
        if not (lo <= p <= hi): continue
        try:
            wires = o.Shape.slice(normal, p)
        except Exception:
            continue
        f = farben[k % 20]
        for wi in wires:
            pts = [v for v in wi.discretize(Deflection=0.2)]
            xy = [(q[ij[0]], q[ij[1]]) for q in pts]
            if len(xy) > 2:
                ax.add_patch(Polygon(xy, closed=True, fc=f + (0.35,), ec=f, lw=0.8))
        if wires:
            c = wires[0].BoundBox.Center
            ax.text(c[ij[0]], c[ij[1]], o.Name[:14], fontsize=6)
    ax.set_title("%s = %.1f" % (achse.upper(), p))
    ax.set_aspect("equal"); ax.autoscale(); ax.grid(True, lw=0.3)
    ax.set_xlabel("XYZ"[ij[0]]); ax.set_ylabel("XYZ"[ij[1]])
fig.tight_layout(); fig.savefig(png, dpi=110)
print("gespeichert", png)
