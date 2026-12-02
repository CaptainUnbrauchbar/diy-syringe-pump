"""Bilder zur Anleitung 14 (Tastenmatrix verdrahten). Aufruf: python matrix_bilder.py <Zielordner>"""
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Circle, FancyBboxPatch, Polygon, Rectangle

OUT = sys.argv[1]
plt.rcParams["font.family"] = "DejaVu Sans"

INK = "#1a1a1a"
MUTED = "#666666"
PLATE = "#f2efe8"
METAL = "#b5b5b5"
COL = {
    "Z0": "#D55E00",  # Zeile 0
    "Z1": "#CC79A7",  # Zeile 1
    "S0": "#0072B2",  # Spalte 0
    "S1": "#009E73",  # Spalte 1
    "S2": "#E69F00",  # Spalte 2
    "SS": "#56B4E9",  # Start/Stopp
    "GND": "#222222",
    "LED": "#8f8f8f",
    "PWR": "#7a5c3a",
}
# (Zeile, Spalte) -> Taste, wie Firmware (Bit = Zeile * 3 + Spalte)
KEYS = {(0, 0): "▲", (0, 1): "▼", (0, 2): "◀", (1, 0): "▶", (1, 1): "OK", (1, 2): "Spritze"}
KEYSUB = {(0, 0): "hoch", (0, 1): "runter", (0, 2): "links", (1, 0): "rechts", (1, 1): "", (1, 2): ""}
NL = "\n"


def save(fig, name):
    fig.savefig(os.path.join(OUT, name), dpi=150, bbox_inches="tight", facecolor="white", pad_inches=0.15)
    plt.close(fig)


# ---------------------------------------------------------------- Bild 1: Schaltbild
def switch_v(ax, x, ya, yb, lw=1.6):
    r = 0.07
    for y in (ya, yb):
        ax.add_patch(Circle((x, y), r, fill=True, fc="white", lw=lw, ec=INK, zorder=5))
    xb = x - 0.24
    ax.plot([xb, xb], [ya + 0.06, yb - 0.06], color=INK, lw=lw * 1.4, solid_capstyle="butt", zorder=5)
    ym = (ya + yb) / 2
    ax.plot([xb, xb - 0.3], [ym, ym], color=INK, lw=lw, zorder=5)
    ax.plot([xb - 0.3, xb - 0.3], [ym - 0.1, ym + 0.1], color=INK, lw=lw, zorder=5)


def diode_h(ax, x0, x1, y, c_in, c_out, lw=1.6):
    xm = (x0 + x1) / 2
    w, h = 0.2, 0.2
    ax.plot([x0, xm - w], [y, y], color=c_in, lw=lw, zorder=4)
    ax.add_patch(Polygon([[xm - w, y + h], [xm - w, y - h], [xm + w, y]], closed=True, fc=INK, ec=INK, zorder=5))
    ax.plot([xm + w, xm + w], [y - h, y + h], color=INK, lw=lw * 1.6, zorder=5, solid_capstyle="butt")
    ax.plot([xm + w, x1], [y, y], color=c_out, lw=lw * 1.6, zorder=4)


def hline_hops(ax, x0, x1, y, hops, color, lw, r=0.17):
    cur = x0
    for h in sorted(hh for hh in hops if x0 < hh < x1):
        ax.plot([cur, h - r], [y, y], color=color, lw=lw, solid_capstyle="round", zorder=3)
        t = np.linspace(np.pi, 0, 30)
        ax.plot(h + r * np.cos(t), y + r * np.sin(t), color=color, lw=lw, zorder=3)
        cur = h + r
    ax.plot([cur, x1], [y, y], color=color, lw=lw, solid_capstyle="round", zorder=3)


def dot(ax, x, y, c, r=0.085):
    ax.add_patch(Circle((x, y), r, fc=c, ec=c, zorder=6))


def bild_schaltbild():
    fig, ax = plt.subplots(figsize=(12.6, 7.4))
    ax.set_xlim(-0.3, 19.7)
    ax.set_ylim(-0.75, 8.9)
    ax.set_aspect("equal")
    ax.axis("off")
    lw = 2.4
    cols = {0: 4.5, 1: 8.4, 2: 12.3}
    rows = {0: 5.0, 1: 2.4}
    pin_y = {1: 7.55, 2: 7.1, 3: 6.65, 4: rows[0], 5: rows[1]}
    xJ = 14.3
    dx_node, drop = 2.3, 1.4

    ax.text(-0.2, 8.6, "Tastenmatrix 2 × 3 am Bedienfeld-Stecker J8 – Schaltbild", fontsize=15, weight="bold",
            color=INK, va="center")

    # Stromweg der Taste ▲ hinterlegt
    xn0, yr0, xc0 = cols[0] - dx_node, rows[0], cols[0]
    ax.plot([xn0, xn0, xc0], [yr0, yr0 - drop, yr0 - drop], color="#fde2a2", lw=15, solid_capstyle="round",
            solid_joinstyle="round", zorder=1)
    ax.annotate(NL.join(["Stromweg, wenn ▲ gedrückt ist:", "Zeile 0 → Taster → Diode", "→ Spalte 0"]),
                xy=(xn0 + 0.05, yr0 + 0.12), xytext=(-0.2, 7.05), fontsize=10, color=INK, ha="left", va="center",
                arrowprops=dict(arrowstyle="-|>", color=MUTED, lw=1.0, shrinkA=4, shrinkB=2))

    # Spalten: senkrecht von der untersten Diode bis zur Höhe des Pins, dann waagrecht zu J8
    for c, xc in cols.items():
        ybot = rows[1] - drop
        ytop = pin_y[c + 1]
        k = f"S{c}"
        ax.plot([xc, xc, xJ], [ybot, ytop, ytop], color=COL[k], lw=lw, zorder=3, solid_capstyle="round",
                solid_joinstyle="round")
        ax.text(xc, ybot - 0.25, f"Spalte {c}{NL}KEY_COL{c}{NL}J8 Pin {c + 1}", color=COL[k], fontsize=9.5,
                weight="bold", ha="center", va="top", linespacing=1.15)

    # Zeilen: waagrecht mit Brücken über die Spalten
    for r, yr in rows.items():
        k = f"Z{r}"
        x0 = cols[0] - dx_node
        hline_hops(ax, x0 - 0.35, xJ, yr, list(cols.values()), COL[k], lw)
        ax.text(x0 - 0.45, yr, f"Zeile {r}{NL}KEY_ROW{r}{NL}J8 Pin {4 + r}", color=COL[k], fontsize=9.5,
                weight="bold", ha="right", va="center", linespacing=1.15)

    # Zellen: Zeile -> Taster -> Diode (Ring zur Spalte) -> Spalte
    for (r, c), name in KEYS.items():
        xc, yr = cols[c], rows[r]
        xn = xc - dx_node
        ya, yb = yr - 0.32, yr - 0.95
        yd = yr - drop
        zk, sk = f"Z{r}", f"S{c}"
        dot(ax, xn, yr, COL[zk])
        ax.plot([xn, xn], [yr, ya], color=COL[zk], lw=lw * 0.75, zorder=4)
        switch_v(ax, xn, ya, yb)
        ax.plot([xn, xn], [yb, yd], color=INK, lw=lw * 0.6, zorder=4)
        diode_h(ax, xn, xc, yd, INK, COL[sk], lw=lw * 0.6)
        dot(ax, xc, yd, COL[sk])
        label = name if not KEYSUB[(r, c)] else f"{name}  {KEYSUB[(r, c)]}"
        ax.text(xn + 0.2, (ya + yb) / 2 + 0.02, label, fontsize=12 if len(name) < 3 else 11.5, weight="bold",
                color=INK, va="center")

    # J8
    ax.add_patch(FancyBboxPatch((xJ, 1.9), 1.3, 6.1, boxstyle="round,pad=0,rounding_size=0.12", fc="#fafafa",
                                ec=INK, lw=1.5, zorder=2))
    ax.text(xJ + 0.65, 8.15, "J8", fontsize=13, weight="bold", ha="center", va="bottom")
    pin_net = {1: "S0", 2: "S1", 3: "S2", 4: "Z0", 5: "Z1"}
    pin_txt = {1: "KEY_COL0", 2: "KEY_COL1", 3: "KEY_COL2", 4: "KEY_ROW0", 5: "KEY_ROW1"}
    for p, y in pin_y.items():
        ax.add_patch(Circle((xJ + 0.3, y), 0.1, fc="white", ec=INK, lw=1.2, zorder=4))
        ax.text(xJ + 0.55, y, str(p), fontsize=11, weight="bold", va="center", zorder=4)
        ax.text(xJ + 1.5, y, pin_txt[p], fontsize=9.5, weight="bold", color=COL[pin_net[p]], va="center")
    ax.text(xJ + 1.5, 3.7, NL.join(["auf der Trägerplatine", "(schon bestückt):", "Zeilen je 10 kΩ nach 3,3 V,",
                                    "Spalten je 1 kΩ in Reihe"]),
            fontsize=9, color=MUTED, va="center", linespacing=1.2)
    ax.text(xJ - 0.05, 1.6, "Pin 6–10: Start/Stopp, GND, LED" + NL + "(nicht in der Matrix, siehe Rückansicht)",
            fontsize=9, color=MUTED, ha="left", va="top", linespacing=1.2)

    # Diode erklärt
    lx, ly = xJ + 0.1, -0.05
    ax.plot([lx, lx + 1.2], [ly, ly], color=INK, lw=1.5)
    ax.add_patch(Polygon([[lx + 0.4, ly + 0.2], [lx + 0.4, ly - 0.2], [lx + 0.8, ly]], closed=True, fc=INK, ec=INK))
    ax.plot([lx + 0.8, lx + 0.8], [ly - 0.2, ly + 0.2], color=INK, lw=2.4, solid_capstyle="butt")
    ax.text(lx + 1.45, ly, "Strich = Ring = Kathode:" + NL + "zeigt immer zur Spalte", fontsize=10, weight="bold",
            va="center", linespacing=1.2)
    save(fig, "Anleitung_14_Schaltbild.png")


# ---------------------------------------------------------------- Bild 2: Rückansicht
def catmull(points, n=28):
    P = np.array(points, float)
    if len(P) == 2:
        return P
    P = np.vstack([P[0] - (P[1] - P[0]), P, P[-1] + (P[-1] - P[-2])])
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        t = np.linspace(0, 1, n, endpoint=False)[:, None]
        out.append(0.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t ** 2
                          + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(P[-2][None, :])
    return np.vstack(out)


def wire(ax, pts, color, lw=2.6, z=6):
    xy = catmull(pts)
    ax.plot(xy[:, 0], xy[:, 1], color="white", lw=lw + 2.6, solid_capstyle="round", zorder=z)
    ax.plot(xy[:, 0], xy[:, 1], color=color, lw=lw, solid_capstyle="round", zorder=z + 0.1)


def solder(ax, x, y, c, r=0.95):
    ax.add_patch(Circle((x, y), r, fc=c, ec="white", lw=1.2, zorder=9))


LEGS = {"UL": (-6.25, 2.5), "UR": (6.25, 2.5), "LL": (-6.25, -2.5), "LR": (6.25, -2.5)}


def key_rear(ax, u, v, label, sub="", fs=17):
    ax.add_patch(Rectangle((u - 6, v - 6), 12, 12, fill=True, fc="#ffffff", ec="#a5a5a5", lw=1.0, ls=(0, (3, 2)),
                           zorder=2))
    for du, dv in LEGS.values():
        ax.add_patch(Rectangle((u + du - 0.6, v + dv - 0.5), 1.2, 1.0, fc=METAL, ec="#7d7d7d", lw=0.8, zorder=3))
    ax.text(u, v + (0.9 if sub else 0), label, fontsize=fs, weight="bold", ha="center", va="center", color=INK,
            zorder=4)
    if sub:
        ax.text(u, v - 2.6, sub, fontsize=9, ha="center", va="center", color=MUTED, zorder=4)


def diode_rear(ax, x, y_top, y_bot):
    """Diode senkrecht: oben Anode (am Tasterbein), unten Ring (Kathode)."""
    L, W = 3.8, 1.8
    yc = (y_top + y_bot) / 2
    ax.plot([x, x], [y_top, yc + L / 2], color="#8c8c8c", lw=1.6, zorder=7)
    ax.plot([x, x], [yc - L / 2, y_bot], color="#8c8c8c", lw=1.6, zorder=7)
    ax.add_patch(FancyBboxPatch((x - W / 2, yc - L / 2), W, L, boxstyle="round,pad=0,rounding_size=0.6",
                                fc="#ec9a62", ec="#9c4a1c", lw=0.9, zorder=8))
    ax.add_patch(Rectangle((x - W / 2, yc - L / 2 + 0.25), W, 0.85, fc="#111111", ec="none", zorder=8.5))


def bild_rueckansicht():
    fig, ax = plt.subplots(figsize=(13.5, 10.2))
    ax.set_xlim(-26, 128)
    ax.set_ylim(-56, 42)
    ax.set_aspect("equal")
    ax.axis("off")

    ax.text(-25, 40, "Rückansicht: Tastenträger von hinten, so wie er beim Löten vor dir liegt", fontsize=15,
            weight="bold", color=INK, va="center")
    ax.text(-25, 36, "Links und rechts sind gegenüber der Front vertauscht. Gestrichelt: Tastergehäuse, grau: die "
            "Beinchen. Das Display liegt rechts daneben.", fontsize=10.5, color=MUTED, va="center")

    ax.add_patch(FancyBboxPatch((-13, -14), 96, 45, boxstyle="round,pad=0,rounding_size=2.5", fc=PLATE,
                                ec="#c2bcae", lw=1.2, zorder=1))

    # Lage aus D14_Pult (Front: X1 75 + k * 17,5; S1 15,5 + j * 10), hier gespiegelt: u = (4 - k) * 17,5, v = j * 10
    P = {"ein": (0, 20), "syr": (17.5, 20), "up": (52.5, 20), "led": (70, 21), "right": (35, 10),
         "left": (70, 10), "ss": (0, 0), "ok": (17.5, 0), "down": (52.5, 0)}
    key_rear(ax, *P["ein"], "Ein/Aus", "", fs=12)
    key_rear(ax, *P["syr"], "Spritze", "", fs=10.5)
    key_rear(ax, *P["up"], "▲", "hoch")
    key_rear(ax, *P["right"], "▶", "rechts")
    key_rear(ax, *P["left"], "◀", "links")
    key_rear(ax, *P["ss"], "Start/" + NL + "Stopp", "", fs=11)
    key_rear(ax, *P["ok"], "OK", "", fs=15)
    key_rear(ax, *P["down"], "▼", "runter")

    def leg(name, which):
        u, v = P[name]
        du, dv = LEGS[which]
        return (u + du, v + dv)

    # Matrix: Zeile an das Bein oben links, Diode am Bein unten rechts (diagonal), Ring unten = Spalte
    ends = {}
    for name in ("up", "down", "left", "right", "ok", "syr"):
        x, y = leg(name, "LR")
        diode_rear(ax, x, y, y - 6.0)
        ends[name] = (x, y - 6.0)

    A = {n: leg(n, "UL") for n in ("up", "down", "left", "right", "ok", "syr")}
    B = ends
    pin_u = {p: 8 + (p - 1) * 6 for p in range(1, 11)}
    pv = -37.5  # Oberkante Stecker

    # Zeile 0: ◀ -> ▲ -> ▼ -> Pin 4 (zwischen ▲ und ▼ quer über die Tastenfelder)
    z0 = [A["left"], (61.3, 15.5), (61.3, 24.5), (57, 28.6), (49, 28.6), (44.6, 26.0), A["up"]]
    wire(ax, z0, COL["Z0"])
    wire(ax, [A["up"], (48.4, 19.0), (48.4, 6.5), A["down"]], COL["Z0"])
    wire(ax, [A["down"], (48.2, -1.5), (48.2, -11), (38, -19), (28, -28), (pin_u[4], pv)], COL["Z0"])
    # Zeile 1: ▶ -> Spritze -> OK -> Pin 5
    z1 = [(x - 35, y) for x, y in z0]
    wire(ax, z1, COL["Z1"])
    wire(ax, [A["syr"], (12.4, 19.0), (12.4, 6.5), A["ok"]], COL["Z1"])
    wire(ax, [A["ok"], (12.6, -1.5), (13.0, -11), (22, -19), (30, -27), (pin_u[5], pv)], COL["Z1"])
    # Spalte 0: ▲ -> ▶ -> Pin 1
    wire(ax, [B["up"], (53, 10.2), (47.5, 9.8), (44.6, 8.0), (44.0, 3.6), (42.8, 1.6), B["right"]], COL["S0"])
    wire(ax, [B["right"], (39.8, -2.5), (37, -10), (24, -18.5), (12, -26), (pin_u[1], -31), (pin_u[1], pv)],
         COL["S0"])
    # Spalte 1: ▼ -> OK -> Pin 2
    wire(ax, [B["down"], (41, -8.5), B["ok"]], COL["S1"])
    wire(ax, [B["ok"], (22.0, -12), (17, -22), (pin_u[2], -31), (pin_u[2], pv)], COL["S1"])
    # Spalte 2: Pin 3 -> Spritze, von dort ein zweiter Draht unten herum zu ◀
    wire(ax, [(pin_u[3], pv), (pin_u[3], -31), (25.6, -16), (25.6, -4), (25.6, 8.2), B["syr"]], COL["S2"])
    wire(ax, [B["syr"], (27.0, 8.2), (27.0, -4), (28.5, -11.6), (40, -11.8), (72, -11.8), (76.25, -8),
              B["left"]], COL["S2"])

    # Start/Stopp: Bein oben links -> Pin 6, Bein unten rechts -> Pin 7 (GND)
    ss_a, ss_b = leg("ss", "UL"), leg("ss", "LR")
    wire(ax, [ss_a, (-8.2, -1.0), (-7.6, -10.5), (0, -15.5), (20, -21.5), (34, -28), (pin_u[6], pv)], COL["SS"],
         lw=2.2)
    wire(ax, [ss_b, (7.2, -8), (13, -14.5), (30, -21.5), (41, -28.5), (pin_u[7], pv)], COL["GND"], lw=2.2)
    solder(ax, *ss_a, COL["SS"])
    solder(ax, *ss_b, COL["GND"])

    # Ein/Aus: diagonal (oben rechts, unten links) -> J_PWR1 (eigener 2-poliger Stecker)
    e_a, e_b = leg("ein", "UR"), leg("ein", "LL")
    jp_u = {1: -19.5, 2: -14.5}
    wire(ax, [e_a, (7.4, 26.2), (1, 28.8), (-8, 28.4), (-12.6, 24), (-12.6, 0), (-13.6, -18), (jp_u[1], -30),
              (jp_u[1], pv)], COL["PWR"], lw=2.2)
    wire(ax, [e_b, (-9.6, 15.5), (-10.2, 0), (-10.6, -16), (jp_u[2], -28), (jp_u[2], pv)], COL["PWR"], lw=2.2)
    solder(ax, *e_a, COL["PWR"])
    solder(ax, *e_b, COL["PWR"])

    # Duo-LED Ø3 über ◀ (von hinten oben rechts): drei Beine, Kathode meist das längste
    lu, lv = P["led"]
    ax.add_patch(Circle((lu, lv), 2.6, fc="#fbfbfb", ec="#a5a5a5", lw=1.0, ls=(0, (3, 2)), zorder=2))
    led_legs = {"rot": (lu - 2.54, lv), "K": (lu, lv), "grün": (lu + 2.54, lv)}
    for nm, (x, y) in led_legs.items():
        ax.add_patch(Rectangle((x - 0.35, y - 0.35), 0.7, 0.7, fc=METAL, ec="#7d7d7d", lw=0.8, zorder=3))
    ax.text(lu - 1, 28.6, "Duo-LED", fontsize=9.5, ha="center", va="center", color=MUTED, zorder=4)
    led_pin = {"rot": 8, "grün": 9, "K": 10}
    lanes = {"rot": 78.6, "K": 80.4, "grün": 82.2}
    for nm, (x, y) in led_legs.items():
        c = COL["GND"] if nm == "K" else COL["LED"]
        lane = lanes[nm]
        wire(ax, [(x, y), (x + 0.4, y + 3.2 + (2.54 - (x - lu)) * 0.3), (lane - 1.2, 25.5), (lane, 18), (lane, -6),
                  (lane - 3, -18), (pin_u[led_pin[nm]] + 3, -29), (pin_u[led_pin[nm]], pv)], c, lw=1.8)
        solder(ax, x, y, c, r=0.7)
    ax.text(lu, lv - 2.4, "rot   K   grün", fontsize=7.5, ha="center", va="top", color=MUTED, zorder=10)

    # Lötpunkte der Matrix oben drauf
    for n in A:
        r = 0 if n in ("up", "down", "left") else 1
        solder(ax, *A[n], COL[f"Z{r}"])
    colof = {"up": 0, "right": 0, "down": 1, "ok": 1, "left": 2, "syr": 2}
    for n in B:
        solder(ax, *B[n], COL[f"S{colof[n]}"])

    # Stecker J8 (Kabelseite) und J_PWR1
    ax.add_patch(FancyBboxPatch((pin_u[1] - 3.5, pv - 6.5), pin_u[10] - pin_u[1] + 7, 6.5,
                                boxstyle="round,pad=0,rounding_size=0.8", fc="#f7f7f7", ec=INK, lw=1.4, zorder=5))
    pin_net = {1: "S0", 2: "S1", 3: "S2", 4: "Z0", 5: "Z1", 6: "SS", 7: "GND", 8: "LED", 9: "LED", 10: "GND"}
    for p, u in pin_u.items():
        ax.add_patch(Circle((u, pv - 2.4), 1.25, fc=COL[pin_net[p]], ec="white", lw=1.2, zorder=11))
        ax.text(u, pv - 5.0, str(p), fontsize=10, weight="bold", ha="center", va="center", zorder=11)
    ax.text((pin_u[1] + pin_u[10]) / 2, pv - 8.6, "J8 (10-polig) – Pin 1 ist auf der Platine das eckige Pad",
            fontsize=10.5, weight="bold", ha="center", va="top")
    ax.add_patch(FancyBboxPatch((jp_u[1] - 3, pv - 6.5), jp_u[2] - jp_u[1] + 6, 6.5,
                                boxstyle="round,pad=0,rounding_size=0.8", fc="#f7f7f7", ec=INK, lw=1.4, zorder=5))
    for p, u in jp_u.items():
        ax.add_patch(Circle((u, pv - 2.4), 1.25, fc=COL["PWR"], ec="white", lw=1.2, zorder=11))
        ax.text(u, pv - 5.0, str(p), fontsize=10, weight="bold", ha="center", va="center", zorder=11)
    ax.text((jp_u[1] + jp_u[2]) / 2, pv - 8.6, "J_PWR1", fontsize=10.5, weight="bold", ha="center", va="top")

    # Legende
    lx, ly = 92, 26
    items = [("Z0", "Zeile 0 → J8 Pin 4", "◀  ▲  ▼"), ("Z1", "Zeile 1 → J8 Pin 5", "▶  Spritze  OK"),
             ("S0", "Spalte 0 → J8 Pin 1", "▲  ▶"), ("S1", "Spalte 1 → J8 Pin 2", "▼  OK"),
             ("S2", "Spalte 2 → J8 Pin 3", "◀  Spritze"), ("SS", "Start/Stopp → J8 Pin 6", "keine Diode"),
             ("GND", "GND → J8 Pin 7 und 10", "Start/Stopp, LED-Kathode"),
             ("LED", "LED rot → Pin 8, grün → Pin 9", "Vorwiderstand auf der Platine"),
             ("PWR", "Ein/Aus → J_PWR1", "keine Diode, Polung egal")]
    ax.text(lx, ly + 4.5, "Leitungen", fontsize=12, weight="bold", va="center")
    for i, (k, t1, t2) in enumerate(items):
        y = ly - i * 6.0
        ax.plot([lx, lx + 6], [y, y], color=COL[k], lw=4, solid_capstyle="round")
        ax.text(lx + 8, y + 0.9, t1, fontsize=10, weight="bold", va="center", color=INK)
        ax.text(lx + 8, y - 1.9, t2, fontsize=9, va="center", color=MUTED)
    y = ly - len(items) * 6.0 - 1
    diode_rear(ax, lx + 3, y + 2.6, y - 3.4)
    ax.text(lx + 8, y + 0.6, "Diode: Anode am Taster,", fontsize=10, weight="bold", va="center")
    ax.text(lx + 8, y - 2.0, "Ring zum Spalten-Draht", fontsize=10, weight="bold", va="center")
    ax.text(lx, y - 7.5, "Farben nur zur Unterscheidung." + NL + "Drahtverlauf frei, es zählen" + NL +
            "nur die Lötpunkte.", fontsize=9, color=MUTED, va="top", linespacing=1.25)
    save(fig, "Anleitung_14_Rueckansicht.png")


# ---------------------------------------------------------------- Bild 3: ein Taster im Detail
def bild_taster():
    fig, ax = plt.subplots(figsize=(12.5, 5.6))
    ax.set_xlim(0, 125)
    ax.set_ylim(-4, 52)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.text(0.5, 50, "Eine Taste im Detail (von hinten)", fontsize=15, weight="bold", va="center")

    # Taster vergrößert
    cx, cy, s = 26, 22, 2.0
    ax.add_patch(Rectangle((cx - 6 * s, cy - 6 * s), 12 * s, 12 * s, fc="white", ec="#a5a5a5", lw=1.2,
                           ls=(0, (4, 3))))
    pos = {k: (cx + du * s, cy + dv * s) for k, (du, dv) in LEGS.items()}
    for k, (x, y) in pos.items():
        ax.add_patch(Rectangle((x - 1.3, y - 1.0), 2.6, 2.0, fc=METAL, ec="#6f6f6f", lw=1.0, zorder=3))
    ax.text(cx + 4, cy + 8.5, "Taster 12 × 12", fontsize=10.5, ha="center", va="center", color=MUTED)
    (xa, ya), (xb, yb) = pos["UL"], pos["LR"]
    ax.plot([xa, xb], [ya, yb], color="#444444", lw=1.3, ls=(0, (2, 2)), zorder=2)
    ax.text(cx - 10.5, cy - 7.5, "diagonal gegenüber:" + NL + "schaltet immer", fontsize=10, color="#444444",
            ha="left", va="center", weight="bold")
    for k in ("UR", "LL"):
        x, y = pos[k]
        ax.text(x + (2.2 if k == "UR" else -2.2), y, "frei", fontsize=9.5, color=MUTED,
                ha="left" if k == "UR" else "right", va="center")
    # Zeilen-Draht an UL
    ax.plot([xa - 14, xa], [ya + 4, ya], color=COL["Z0"], lw=3, solid_capstyle="round", zorder=4)
    solder(ax, xa, ya, COL["Z0"], r=1.2)
    ax.text(xa - 14.5, ya + 4, "Zeilen-Draht" + NL + "(J8 Pin 4 oder 5)", fontsize=10, color=COL["Z0"],
            weight="bold", ha="right", va="center")
    # Diode an LR nach unten, Ring unten
    L, W = 7.6, 3.4
    y_top, y_bot = yb, yb - 16
    yc = (y_top + y_bot) / 2
    ax.plot([xb, xb], [y_top, yc + L / 2], color="#8c8c8c", lw=2.2, zorder=4)
    ax.plot([xb, xb], [yc - L / 2, y_bot], color="#8c8c8c", lw=2.2, zorder=4)
    ax.add_patch(FancyBboxPatch((xb - W / 2, yc - L / 2), W, L, boxstyle="round,pad=0,rounding_size=1.2",
                                fc="#ec9a62", ec="#9c4a1c", lw=1.0, zorder=5))
    ax.add_patch(Rectangle((xb - W / 2, yc - L / 2 + 0.5), W, 1.6, fc="#111111", ec="none", zorder=6))
    solder(ax, xb, yb, "#8c8c8c", r=1.0)
    ax.text(xb + 3, yc + 1.6, "Diode: Anode am Taster", fontsize=10, ha="left", va="center")
    ax.annotate("Ring unten", xy=(xb + W / 2, yc - L / 2 + 1.3), xytext=(xb + 7, yc - 3.2), fontsize=10,
                weight="bold", va="center", arrowprops=dict(arrowstyle="-|>", color=INK, lw=1.1))
    ax.plot([xb, xb + 12], [y_bot, y_bot - 1.5], color=COL["S0"], lw=3, solid_capstyle="round", zorder=4)
    solder(ax, xb, y_bot, COL["S0"], r=1.2)
    ax.text(xb + 12.5, y_bot - 1.5, "Spalten-Draht (J8 Pin 1, 2 oder 3)", fontsize=10, color=COL["S0"],
            weight="bold", ha="left", va="center")

    # Diode: Bauteil und Symbol
    ox, oy = 82, 36
    ax.text(ox - 4, 45, "Bauteil und Symbol", fontsize=12, weight="bold", va="center")
    ax.plot([ox - 4, ox + 26], [oy, oy], color="#8c8c8c", lw=2.2)
    ax.add_patch(FancyBboxPatch((ox + 5, oy - 1.7), 12, 3.4, boxstyle="round,pad=0,rounding_size=1.2", fc="#ec9a62",
                                ec="#9c4a1c", lw=1.0, zorder=3))
    ax.add_patch(Rectangle((ox + 14, oy - 1.7), 1.7, 3.4, fc="#111111", ec="none", zorder=4))
    ax.text(ox - 4, oy - 4.5, "Anode", fontsize=10, ha="left", va="center")
    ax.text(ox + 26, oy - 4.5, "Kathode (Ring)", fontsize=10, ha="right", va="center")
    sy = oy - 16
    ax.plot([ox - 4, ox + 26], [sy, sy], color=INK, lw=1.8)
    ax.add_patch(Polygon([[ox + 8, sy + 2.6], [ox + 8, sy - 2.6], [ox + 14.5, sy]], closed=True, fc=INK, ec=INK,
                         zorder=3))
    ax.plot([ox + 14.5, ox + 14.5], [sy - 2.6, sy + 2.6], color=INK, lw=3, solid_capstyle="butt")
    ax.annotate("", xy=(ox + 22, sy + 4.2), xytext=(ox + 1, sy + 4.2),
                arrowprops=dict(arrowstyle="-|>", color=MUTED, lw=1.1))
    ax.text(ox + 11.5, sy + 5.8, "Stromrichtung", fontsize=9, color=MUTED, ha="center", va="bottom")
    ax.text(ox - 4, sy - 7.5, "Ring = Strich im Symbol = Kathode." + NL + "Bei schwarzen Dioden ist der Ring grau.",
            fontsize=10, ha="left", va="top", linespacing=1.3)
    save(fig, "Anleitung_14_Taster.png")


bild_schaltbild()
bild_rueckansicht()
bild_taster()
print("ok")
