"""Kraft am Kolben live über USB anzeigen und aufzeichnen (Firmware: Befehl "druck", app/AppDiag.cpp).

Zum Einstellen der Druckstufen. Das Diagramm zeigt
    - die geglättete Kraft (die prüft der Druckalarm) und die schnelle Kraft (die prüft die harte Grenze),
    - die gewählte Grenze, die drei Druckstufen und die harte Grenze,
    - während einer Infusion die mitlaufende Grundlinie und die Schwelle der Anstiegswarnung.
Jede Zeile kommt zusätzlich in eine CSV-Datei.

Aufruf (Pumpe per USB am PC und eingeschaltet, den seriellen Monitor der Arduino IDE schließen):
    python druck_live.py                   Diagramm der letzten 2 Minuten, 10 Werte pro Sekunde
    python druck_live.py --hz 20           20 Werte pro Sekunde (1-50)
    python druck_live.py --fenster 600     die letzten 10 Minuten zeigen
    python druck_live.py --ohne-diagramm   nur aufzeichnen, die Werte in der Konsole
Optionen: --port COM8 (sonst sucht das Skript den Pico), --ziel ORDNER (Vorgabe: logs/ neben dem Skript).
Beenden: Fenster schließen oder Strg+C. Die Pumpe hört dann auf zu senden.

Ergebnis: logs/druck_JJJJMMTT_HHMMSS.csv mit den Spalten der Firmware (t_s = Sekunden seit dem
Einschalten der Pumpe, Dezimalpunkt).

Braucht: pyserial (pip install pyserial); für das Diagramm matplotlib.
"""
import argparse
import collections
import csv
import math
import os
import sys
import time

from log_lesen import find_port, open_port

COLS = ["t_s", "kraft_n", "kraft_schnell_n", "grundlinie_n", "grenze_n", "hart_n", "anstieg_ab_n", "zustand",
        "pumpe", "rate_ml_h", "pos_mm", "roh"]
LEVELS = [("niedrig", "Niedrig"), ("mittel", "Mittel"), ("hoch", "Hoch")]
STATE_TEXT = {"normal": "normal", "warnung": "erhöht", "okklusion": "OKKLUSION", "hart": "HARTE GRENZE",
              "sensor": "Sensorfehler"}
NO_DATA_S = 3.0


def num(text):
    try:
        return float(text)
    except ValueError:
        return math.nan


def de(v, digits=1):
    return "--" if math.isnan(v) else f"{v:.{digits}f}".replace(".", ",")


def parse_info(line):
    """'#druck an=10 niedrig=20.0 ...' -> {'an': 10.0, 'niedrig': 20.0, ...}"""
    info = {}
    for token in line.split()[1:]:
        if "=" in token:
            k, v = token.split("=", 1)
            info[k] = num(v)
    return info


class Stream:
    """Reads the lines of the pump, writes them to the CSV file, keeps the last row and the settings."""

    def __init__(self, port, writer, fh):
        self.port, self.writer, self.fh = port, writer, fh
        self.buf = b""
        self.rows = 0
        self.info = {}
        self.last = None

    def poll(self):
        new = []
        chunk = self.port.read(self.port.in_waiting or 1)
        if not chunk:
            return new
        self.buf += chunk
        *done, self.buf = self.buf.split(b"\n")
        for raw in done:
            line = raw.decode("utf-8", "replace").rstrip("\r")
            if line.startswith("D,"):
                parts = line[2:].split(",")
                if len(parts) != len(COLS):
                    continue
                self.writer.writerow(parts)
                row = dict(zip(COLS, parts))
                new.append(row)
                self.rows += 1
                self.last = row
            elif line.startswith("#druck an"):
                self.info = parse_info(line)
        if new and self.rows % 50 < len(new):
            self.fh.flush()
        return new

    def status(self):
        r = self.last
        if r is None:
            return "warte auf Werte ..."
        level = LEVELS[int(self.info.get("gewaehlt", 1))][1] if self.info else "?"
        return (f"Kraft {de(num(r['kraft_n']))} N  |  Grenze {de(num(r['grenze_n']), 0)} N ({level})  |  "
                f"Druck {STATE_TEXT.get(r['zustand'], r['zustand'])}  |  Pumpe {r['pumpe']}  |  "
                f"{de(num(r['rate_ml_h']), 2)} ml/h")


def run_console(stream):
    shown = 0.0
    while True:
        stream.poll()
        if time.time() - shown >= 1.0:
            shown = time.time()
            sys.stdout.write("\r" + stream.status().ljust(110))
            sys.stdout.flush()


def run_plot(stream, window_s):
    import matplotlib.pyplot as plt

    n = 20000
    data = {k: collections.deque(maxlen=n) for k in ("t", "kraft", "schnell", "grund", "anstieg", "grenze", "hart")}
    fig, ax = plt.subplots(figsize=(11, 5.5))
    fig.canvas.manager.set_window_title("Druck live")
    l_kraft, = ax.plot([], [], color="#1f77b4", lw=2.0, label="Kraft geglättet (Druckalarm)")
    l_schnell, = ax.plot([], [], color="#1f77b4", lw=0.8, alpha=0.45, label="Kraft schnell (harte Grenze)")
    l_grund, = ax.plot([], [], color="0.45", lw=1.2, ls="--", label="Grundlinie")
    l_anstieg, = ax.plot([], [], color="#ff9f1c", lw=1.2, ls=":", label="Anstiegswarnung ab")
    l_grenze, = ax.plot([], [], color="#d62728", lw=1.6, label="Gewählte Grenze")
    l_hart, = ax.plot([], [], color="#7f0000", lw=1.2, ls="--", label="Harte Grenze")
    level_lines = []
    ax.set_xlabel("Sekunden seit Aufnahmebeginn")
    ax.set_ylabel("Kraft am Kolben (N)")
    ax.grid(True, alpha=0.3)
    ax.legend(loc="upper left", fontsize=8)
    title = fig.suptitle("warte auf Werte ...", fontsize=10)
    plt.ion()
    plt.show(block=False)

    t0, drawn, levels_for = None, 0.0, None
    while plt.fignum_exists(fig.number):
        for r in stream.poll():
            t = num(r["t_s"])
            if t0 is None:
                t0 = t
            data["t"].append(t - t0)
            data["kraft"].append(num(r["kraft_n"]))
            data["schnell"].append(num(r["kraft_schnell_n"]))
            data["grund"].append(num(r["grundlinie_n"]))
            data["anstieg"].append(num(r["anstieg_ab_n"]))
            data["grenze"].append(num(r["grenze_n"]))
            data["hart"].append(num(r["hart_n"]))
        if time.time() - drawn < 0.2 or not data["t"]:
            plt.pause(0.05)
            continue
        drawn = time.time()
        t = list(data["t"])
        for line, key in ((l_kraft, "kraft"), (l_schnell, "schnell"), (l_grund, "grund"), (l_anstieg, "anstieg"),
                          (l_grenze, "grenze"), (l_hart, "hart")):
            line.set_data(t, list(data[key]))
        right = max(t[-1], window_s)
        ax.set_xlim(right - window_s, right)
        seen = [v for tt, v in zip(t, data["kraft"]) if tt >= right - window_s and not math.isnan(v)]
        grenze = data["grenze"][-1]
        top = max([5.0, grenze if not math.isnan(grenze) else 0.0] + seen) * 1.15
        bottom = min([0.0] + seen) - 1.0
        ax.set_ylim(bottom, top)
        if stream.info and levels_for != stream.info:  # the three levels as faint lines with their names
            levels_for = dict(stream.info)
            for item in level_lines:
                item.remove()
            level_lines = []
            for key, name in LEVELS:
                v = stream.info.get(key, math.nan)
                if math.isnan(v):
                    continue
                level_lines.append(ax.axhline(v, color="0.6", lw=0.8, ls="-.", zorder=0))
                level_lines.append(ax.annotate(f"{name} {de(v, 0)} N", xy=(1.0, v), xycoords=("axes fraction", "data"),
                                               xytext=(-4, 2), textcoords="offset points", ha="right", va="bottom",
                                               fontsize=8, color="0.4"))
        state = stream.last["zustand"] if stream.last else "normal"
        title.set_text(stream.status())
        title.set_color("#d62728" if state in ("okklusion", "hart", "sensor") else
                        "#c77c00" if state == "warnung" else "black")
        fig.canvas.draw_idle()
        plt.pause(0.05)


def main():
    ap = argparse.ArgumentParser(description="Kraft am Kolben live (Befehl druck der Pumpe)")
    ap.add_argument("--port")
    ap.add_argument("--hz", type=int, default=10, help="Werte pro Sekunde, 1-50 (Vorgabe 10)")
    ap.add_argument("--fenster", type=float, default=120.0, help="sichtbare Sekunden (Vorgabe 120)")
    ap.add_argument("--ohne-diagramm", action="store_true", help="nur aufzeichnen und in der Konsole zeigen")
    ap.add_argument("--ziel", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "logs"))
    a = ap.parse_args()

    os.makedirs(a.ziel, exist_ok=True)
    path = os.path.join(a.ziel, time.strftime("druck_%Y%m%d_%H%M%S.csv"))
    port = open_port(a.port or find_port())
    port.timeout = 0.05
    with open(path, "w", newline="", encoding="utf-8") as fh:
        writer = csv.writer(fh)
        writer.writerow(COLS)
        stream = Stream(port, writer, fh)
        port.write(f"druck {max(1, min(50, a.hz))}\n".encode("ascii"))
        started = time.time()
        while time.time() - started < NO_DATA_S and stream.last is None:
            stream.poll()
        if stream.last is None:
            print("Keine Druckwerte. Läuft eine Firmware mit dem Befehl \"druck\" (ab 29.10.2026)?")
        else:
            print(f"Aufzeichnung: {path}")
            if stream.info.get("kalibriert") == 0:
                print("Hinweis: Kraftsensor nicht kalibriert, die Kraft bleibt 0 N (Spalte roh zeigt die Rohwerte).")
        try:
            if a.ohne_diagramm:
                run_console(stream)
            else:
                run_plot(stream, a.fenster)
        except KeyboardInterrupt:
            pass
        finally:
            port.write(b"druck aus\n")
            time.sleep(0.2)
            port.close()
            fh.flush()
    print(f"\n{stream.rows} Zeilen gespeichert: {path}")


if __name__ == "__main__":
    main()
