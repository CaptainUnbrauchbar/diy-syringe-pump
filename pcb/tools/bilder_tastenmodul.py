"""Verdrahtungsplan des Tastenmoduls (D14_Pult Stand 9, GH_TT_Variante 2), Matrix ohne Dioden.

Aufruf: python bilder_tastenmodul.py <Zielordner>
Maße im Pultsystem (x längs, s entlang der Front, wie D14_Pult mit Hub_Reserve 5). Gezeichnet wird die Rückansicht
(Rahmen liegt mit der Lippe auf dem Tisch, Taster eingelegt, Beinchen zeigen nach oben): x ist gespiegelt.
"""
import math
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle

OUT = sys.argv[1]
plt.rcParams["font.family"] = "DejaVu Sans"
INK, MUTED, PLATE = "#1a1a1a", "#666666", "#e9e6df"
COL = {"Z0": "#D55E00", "Z1": "#CC79A7", "S0": "#0072B2", "S1": "#009E73", "S2": "#E69F00", "SS": "#56B4E9",
       "GND": "#222222", "LED": "#8f8f8f", "PWR": "#7a5c3a"}

# Modul (aus D14_Pult, Stand 9)
M_X0, M_X1, M_S0, M_S1, WAND = 69.05, 155.95, 8.15, 43.5, 1.2
KERBE = (143.4, 42.2)
ECKEN = [(72.0, 13.5), (72.0, 41.5)]                  # Displayhalter-Köpfe, Aussparung R 3,4
SAEULEN = [(86.25, 20.5), (86.25, 30.5), (138.75, 20.5), (138.75, 30.5)]
VERB = [(78.5, 14.0), (112.5, 37.5), (138.75, 25.5)]
J8 = (98.4, 25.5, 6.0, 2.4)                           # Ausgang im Boden: Mitte, Breite, Höhe
STEGE = [(95.4, 101.4, 21.9, 23.5), (95.4, 101.4, 27.5, 29.1), (152.35, 153.95, 23.3, 27.7)]
PWR_S = 25.5
LED = (77.5, 35.5)
B2, BZ = 6.25, 2.5                                    # Beinchen: x ± 6,25, s ± 2,5
# Taste: Name, x, s, Netz am Beinchen oben links (Vorderansicht), Netz am Beinchen unten rechts
TASTEN = [("◀", 77.5, 25.5, "Z0", "S2"), ("▲", 95.0, 35.5, "Z0", "S0"), ("▼", 95.0, 15.5, "Z0", "S1"),
          ("▶", 112.5, 25.5, "Z1", "S0"), ("Spritze", 130.0, 35.5, "Z1", "S2"), ("OK", 130.0, 15.5, "Z1", "S1"),
          ("Start/\nStopp", 147.5, 15.5, "SS", "GND"), ("Ein/Aus", 147.5, 35.5, "PWR", "PWR")]


def bein(x, s, ecke):
    """Beinchen 'ol' (oben links in der Vorderansicht) oder 'ur' (unten rechts)."""
    return (x - B2, s + BZ) if ecke == "ol" else (x + B2, s - BZ)


B = {n: {"ol": bein(x, s, "ol"), "ur": bein(x, s, "ur")} for n, x, s, _a, _b in TASTEN}
J8_P = (J8[0], J8[1])
PWR_P = (M_X1, PWR_S)
# Ketten: Litze von Beinchen zu Beinchen, das letzte Stück in den Ausgang
KETTEN = [
    ("S0", "J8 Pin 1", [B["▶"]["ur"], B["▲"]["ur"], J8_P]),
    ("S1", "J8 Pin 2", [B["OK"]["ur"], B["▼"]["ur"], J8_P]),
    ("S2", "J8 Pin 3", [B["Spritze"]["ur"], B["◀"]["ur"], J8_P]),
    ("Z0", "J8 Pin 4", [B["◀"]["ol"], B["▲"]["ol"], B["▼"]["ol"], J8_P]),
    ("Z1", "J8 Pin 5", [B["Spritze"]["ol"], B["OK"]["ol"], B["▶"]["ol"], J8_P]),
    ("SS", "J8 Pin 6", [B["Start/\nStopp"]["ol"], J8_P]),
    ("GND", "J8 Pin 7", [B["Start/\nStopp"]["ur"], J8_P]),
    ("LED", "J8 Pin 8, 9, 10", [LED, J8_P]),
    ("PWR", "J_PWR1", [B["Ein/Aus"]["ol"], PWR_P]),
    ("PWR", "J_PWR1", [B["Ein/Aus"]["ur"], PWR_P]),
]


def X(x):
    return -x                                         # Rückansicht: x gespiegelt


def bild():
    fig, ax = plt.subplots(figsize=(15, 8.6))
    ax.set_aspect("equal")
    ax.add_patch(Rectangle((X(M_X1), M_S0), M_X1 - M_X0, M_S1 - M_S0, fc=PLATE, ec=INK, lw=1.4, zorder=1))
    ax.add_patch(Rectangle((X(M_X1) + WAND, M_S0 + WAND), M_X1 - M_X0 - 2 * WAND, M_S1 - M_S0 - 2 * WAND, fc="none",
                           ec=MUTED, lw=0.6, ls=(0, (3, 2)), zorder=1))
    ax.add_patch(Rectangle((X(M_X1), KERBE[1]), M_X1 - KERBE[0], M_S1 - KERBE[1], fc="white", ec=INK, lw=0.8, zorder=2))
    for x, s in ECKEN:
        ax.add_patch(Circle((X(x), s), 3.4, fc="white", ec=INK, lw=0.8, zorder=2))
    # Taster: Gehäuse, alle vier Beinchen grau
    for n, x, s, _a, _b in TASTEN:
        ax.add_patch(Rectangle((X(x) - 6, s - 6), 12, 12, fc="white", ec=MUTED, lw=0.9, ls=(0, (4, 2)), zorder=3))
        for dx in (-B2, B2):
            for ds in (-BZ, BZ):
                ax.add_patch(Rectangle((X(x + dx) - 0.45, s + ds - 0.45), 0.9, 0.9, fc="#b5b5b5", ec="none", zorder=4))
        ax.text(X(x), s - 0.4 if "\n" in n else s, n, ha="center", va="center", fontsize=12 if len(n) < 3 else 9.5,
                fontweight="bold", color=INK, zorder=4)
        for fx in (-3.6, 3.6):                        # Stützfüße der Schale (liegen dahinter)
            for fs in (-4.6, 4.6):
                ax.add_patch(Rectangle((X(x + fx) - 1.2, s + fs - 1.2), 2.4, 2.4, fc="none", ec="#c9c4b8", lw=0.6,
                                       zorder=3))
    for x, s in SAEULEN:
        ax.add_patch(Circle((X(x), s), 2.0, fc="#d4cfc4", ec=MUTED, lw=0.6, zorder=3))
    for x, s in VERB:
        ax.add_patch(Circle((X(x), s), 2.2, fc="#d4cfc4", ec=MUTED, lw=0.6, zorder=3))
    for x0, x1, s0, s1 in STEGE:
        ax.add_patch(Rectangle((X(x1), s0), x1 - x0, s1 - s0, fc="#bdb6a6", ec=MUTED, lw=0.6, hatch="////", zorder=3))
    ax.add_patch(Rectangle((X(J8[0] + J8[2] / 2), J8[1] - J8[3] / 2), J8[2], J8[3], fc="white", ec=INK, lw=1.2, zorder=6))
    ax.annotate("Ausgang J8 (im Boden der Schale, Stege darüber und darunter)", xy=(X(J8[0]), J8[1] - J8[3] / 2),
                xytext=(X(J8[0]), M_S0 - 3.0), ha="center", va="top", fontsize=8.5, color=INK, zorder=7,
                arrowprops=dict(arrowstyle="-|>", color=INK, lw=0.8))
    ax.add_patch(Rectangle((X(M_X1) - 0.6, PWR_S - 1.2), 1.8, 2.4, fc="white", ec=INK, lw=1.2, zorder=6))
    ax.text(X(M_X1) - 1.0, PWR_S, "Ausgang\nJ_PWR1", ha="right", va="center", fontsize=8.5, color=INK, zorder=7)
    ax.add_patch(Circle((X(LED[0]), LED[1]), 2.75, fc="white", ec=INK, lw=0.9, zorder=3))
    ax.text(X(LED[0]), LED[1] + 3.6, "Duo-LED", ha="center", va="bottom", fontsize=8.5, color=INK, zorder=7)
    # Leitungen
    gezeigt = set()
    for netz, ziel, pkt in KETTEN:
        xs_, ss_ = [X(p[0]) for p in pkt], [p[1] for p in pkt]
        ax.plot(xs_, ss_, color=COL[netz], lw=2.6, solid_capstyle="round", zorder=8, alpha=0.95,
                label=None if (netz, ziel) in gezeigt else "%s → %s" % (netz, ziel))
        gezeigt.add((netz, ziel))
        for p in pkt[:-1]:
            ax.add_patch(Circle((X(p[0]), p[1]), 0.75, fc=COL[netz], ec="white", lw=0.8, zorder=9))
    ax.set_xlim(X(M_X1) - 9, X(M_X0) + 3)
    ax.set_ylim(M_S0 - 6, M_S1 + 3)
    ax.axis("off")
    ax.set_title("Tastenmodul von hinten (Rahmen liegt mit der Lippe auf dem Tisch), Matrix ohne Dioden\n"
                 "Punkte = benutzte Beinchen (immer diagonal), Linien = Reihenfolge der Litzen; Verlauf am Boden "
                 "zwischen den Stützfüßen frei, zum Schluss unter dem Steg in den Ausgang", fontsize=11)
    leg = ax.legend(loc="upper left", bbox_to_anchor=(1.0, 1.0), fontsize=9, frameon=False,
                    title="Netz → Stecker", title_fontsize=10)
    leg._legend_box.align = "left"
    fig.savefig(os.path.join(OUT, "Anleitung_14_Tastenmodul.png"), dpi=150, bbox_inches="tight", facecolor="white",
                pad_inches=0.15)
    plt.close(fig)


def laengen():
    """Litzenlängen innen (Strecke x 1,3 + 10 mm, auf 5 mm gerundet) je Stück der Kette."""
    zeilen = []
    for netz, ziel, pkt in KETTEN:
        stuecke = []
        for a, b in zip(pkt[:-1], pkt[1:]):
            l_ = math.hypot(a[0] - b[0], a[1] - b[1]) * 1.3 + 10
            stuecke.append(int(5 * math.ceil(l_ / 5)))
        zeilen.append((netz, ziel, stuecke))
    return zeilen


if __name__ == "__main__":
    bild()
    for netz, ziel, st in laengen():
        print("%-4s %-16s innen %s mm" % (netz, ziel, " + ".join(str(x) for x in st)))
