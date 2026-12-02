"""Diagnose-Log der Pumpe über USB auslesen (Firmware: app/DiagLog, Befehle in app/AppDiag.cpp).

Aufruf (Pumpe per USB am PC, eingeschaltet):
    python log_lesen.py              neue Einträge seit dem letzten Lesen anhängen, Diagramm erneuern
    python log_lesen.py --alles      alles neu lesen (die CSV-Dateien werden ersetzt)
    python log_lesen.py --info       nur Belegung und Nummern zeigen
    python log_lesen.py --status     die aktuellen Messwerte zeigen
    python log_lesen.py --loeschen   das Log in der Pumpe löschen (fragt nach)
Optionen: --port COM8 (sonst sucht das Skript den Pico), --ziel ORDNER (Vorgabe: logs/ neben dem Skript).

Ergebnis im Zielordner:
    messwerte.csv    alle 60 s (10 s nach Start, Netzteil- und Ladewechsel) ein Satz Messwerte
    ereignisse.csv   Starts, Netzteil, Ladestatus, Akku-Schätzungen, Alarme, Fehler ...
    akku.png         Spannungen, Strom, Ladezustand und Ladestatus über der Betriebszeit
    letzte_nummer.txt  die höchste gelesene Nummer (für das nächste Anhängen)

Zeit: Es gibt keine Uhr. Jeder Eintrag hat die Startnummer (boot) und die Sekunden seit diesem Start
(t_s). Das Diagramm reiht die Starts aneinander (Betriebszeit); wie lange die Pumpe dazwischen aus war,
ist unbekannt und als senkrechte Linie markiert.

Braucht: pyserial (pip install pyserial); für das Diagramm matplotlib.
"""
import argparse
import csv
import os
import sys
import time

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    sys.exit("pyserial fehlt: pip install pyserial")

PICO_VID = 0x2E8A  # Raspberry Pi
BAUD = 115200
QUIET_S = 30.0  # so lange ohne Daten: Abbruch


def find_port():
    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        if p.vid == PICO_VID:
            return p.device
    names = ", ".join(p.device for p in ports) or "keine"
    sys.exit(f"Kein Pico gefunden (Ports: {names}). Mit --port COMx angeben.")


def open_port(name):
    try:
        s = serial.Serial(name, BAUD, timeout=0.5)
    except serial.SerialException as e:
        sys.exit(f"{name} lässt sich nicht öffnen ({e}). Ist der serielle Monitor der Arduino IDE noch offen?")
    time.sleep(0.3)
    s.reset_input_buffer()
    return s


def command(port, text, until=("#end",), quiet=QUIET_S):
    """Schickt einen Befehl und liefert die Antwortzeilen bis zu einer Zeile, die mit until beginnt."""
    port.write((text + "\n").encode("ascii"))
    lines, last = [], time.time()
    buf = b""
    while True:
        chunk = port.read(4096)
        if chunk:
            last = time.time()
            buf += chunk
            *done, buf = buf.split(b"\n")
            for raw in done:
                line = raw.decode("ascii", "replace").rstrip("\r")
                lines.append(line)
                if any(line.startswith(u) for u in until):
                    return lines
        elif time.time() - last > quiet:
            print("Keine Antwort mehr, Abbruch.")
            return lines


def show_progress(n):
    sys.stdout.write(f"\r  {n} Einträge gelesen")
    sys.stdout.flush()


def read_log(port, start):
    cmd = "log" if start <= 1 else f"log ab {start}"
    port.write((cmd + "\n").encode("ascii"))
    info, s_head, e_head, samples, events = "", None, None, [], []
    buf, last, n = b"", time.time(), 0
    while True:
        chunk = port.read(8192)
        if not chunk:
            if time.time() - last > QUIET_S:
                print("\nKeine Antwort mehr, Abbruch (unvollständig).")
                break
            continue
        last = time.time()
        buf += chunk
        *done, buf = buf.split(b"\n")
        end = False
        for raw in done:
            line = raw.decode("ascii", "replace").rstrip("\r")
            if line.startswith("S,"):
                samples.append(line[2:].split(","))
            elif line.startswith("E,"):
                events.append(line[2:].split(",", 4))
            elif line.startswith("#S,"):
                s_head = line[3:].split(",")
            elif line.startswith("#E,"):
                e_head = line[3:].split(",")
            elif line.startswith("#info"):
                info = line
            elif line.startswith("#end"):
                print(f"\r  {len(samples) + len(events)} Einträge gelesen ({line[1:]})")
                end = True
            if line.startswith(("S,", "E,")):
                n += 1
                if n % 500 == 0:
                    show_progress(n)
        if end:
            break
    return info, s_head, e_head, samples, events


def write_csv(path, head, rows, append):
    exists = os.path.exists(path) and os.path.getsize(path) > 0
    mode = "a" if append and exists else "w"
    with open(path, mode, newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        if mode == "w" and head:
            w.writerow(head)
        w.writerows(rows)


def last_seq(folder):
    try:
        with open(os.path.join(folder, "letzte_nummer.txt"), encoding="ascii") as f:
            return int(f.read().strip() or 0)
    except (OSError, ValueError):
        return 0


def plot(folder):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib fehlt: kein Diagramm (pip install matplotlib).")
        return
    path = os.path.join(folder, "messwerte.csv")
    if not os.path.exists(path):
        return
    with open(path, encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        return
    rows.sort(key=lambda r: int(r["seq"]))
    # Betriebszeit: die Starts aneinandergereiht; zwischen zwei Starts eine Lücke in den Linien
    # Die Startnummer kann sich wiederholen (Zähler zurückgesetzt): jeder Start ist (erste seq, boot, offset).
    x, starts, runs, offset, boot, last_t, gaps = [], [], [], 0.0, None, 0.0, set()
    for i, r in enumerate(rows):
        b, t = int(r["boot"]), float(r["t_s"])
        if boot is not None and b != boot:
            offset += last_t
            starts.append((offset / 3600.0, b))
            gaps.add(i)
        elif boot is None:
            starts.append((0.0, b))
        if boot is None or b != boot:
            runs.append((int(r["seq"]), b, offset))
        boot, last_t = b, t
        x.append((offset + t) / 3600.0)

    def run_offset(seq, b):
        # der letzte Start vor diesem Eintrag mit derselben Startnummer
        found = None
        for first, rb, off in runs:
            if first > seq:
                break
            if rb == b:
                found = off
        return found

    # Ein Leerpunkt vor jedem neuen Start trennt die Linien.
    order = []
    for i in range(len(rows)):
        if i in gaps:
            order.append(None)
        order.append(i)
    xs = [float("nan") if i is None else x[i] for i in order]

    def col(name, scale=1.0):
        out = []
        for i in order:
            v = None if i is None else rows[i].get(name, "")
            out.append(float(v) * scale if v not in ("", None) else float("nan"))
        return out

    def series(fn):
        return [float("nan") if i is None else fn(rows[i]) for i in order]

    # Schätzungen des Ladezustands aus der Spannung (Ereignis "battery")
    est_x, est_y = [], []
    epath = os.path.join(folder, "ereignisse.csv")
    if os.path.exists(epath):
        with open(epath, encoding="utf-8") as f:
            for e in csv.DictReader(f):
                if e.get("event") != "battery" or "estimate" not in e.get("details", ""):
                    continue
                kv = dict(p.split("=", 1) for p in e["details"].split() if "=" in p)
                off = run_offset(int(e["seq"]), int(e["boot"]))
                if off is not None and "soc_after" in kv:
                    est_x.append((off + float(e["t_s"])) / 3600.0)
                    est_y.append(float(kv["soc_after"]))

    charger_code = {"unknown": 0, "off": 1, "charging": 2, "blinking": 3}
    fig, ax = plt.subplots(4, 1, figsize=(12, 10), sharex=True)
    ax[0].plot(xs, col("vbat_adc_v"), label="Akku ADC (vor Sicherung)", lw=1)
    ax[0].plot(xs, col("ina_v"), label="Akku INA226 (hinter Sicherung)", lw=1)
    ax[0].set_ylabel("V")
    ax[0].legend(loc="lower left", fontsize=8)
    ax[1].plot(xs, col("ina_a"), color="tab:red", lw=1)
    ax[1].axhline(0, color="grey", lw=0.5)
    ax[1].set_ylabel("A (+ = Entladen)")
    ax[2].plot(xs, col("soc_pct"), label="geschätzt", lw=1)
    ax[2].plot(xs, col("shown_pct"), label="angezeigt", lw=1, ls="--")
    if est_x:
        ax[2].plot(est_x, est_y, "x", color="black", label="Schätzung aus der Spannung")
    ax[2].set_ylabel("Ladezustand %")
    ax[2].legend(loc="lower left", fontsize=8)
    ax[3].step(xs, series(lambda r: charger_code.get(r["charger"], 0)), where="post", label="Lader (STAT)")
    ax[3].step(xs, series(lambda r: int(r["mains"]) * 0.5), where="post", label="Netzteil", alpha=0.6)
    ax[3].set_yticks([0, 0.5, 1, 2, 3])
    ax[3].set_yticklabels(["?", "Netz", "aus", "lädt", "blinkt"])
    ax[3].legend(loc="upper left", fontsize=8)
    ax[3].set_xlabel("Betriebszeit h (Starts aneinandergereiht)")
    for a in ax:
        a.grid(alpha=0.3)
        for xs, b in starts:
            a.axvline(xs, color="black", lw=0.6, ls=":")
    for xs, b in starts:
        ax[0].annotate(f"Start {b}", (xs, 1), xycoords=("data", "axes fraction"), fontsize=7, rotation=90,
                       va="top", ha="right")
    fig.suptitle("Diagnose-Log Akku")
    fig.tight_layout()
    out = os.path.join(folder, "akku.png")
    fig.savefig(out, dpi=110)
    print(f"Diagramm: {out}")


def main():
    ap = argparse.ArgumentParser(description="Diagnose-Log der Pumpe über USB auslesen.")
    ap.add_argument("--port", help="z. B. COM8 (sonst automatisch)")
    ap.add_argument("--ziel", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "logs"))
    ap.add_argument("--alles", action="store_true", help="alles neu lesen, CSV-Dateien ersetzen")
    ap.add_argument("--info", action="store_true", help="nur Belegung zeigen")
    ap.add_argument("--status", action="store_true", help="aktuelle Messwerte zeigen")
    ap.add_argument("--loeschen", action="store_true", help="das Log in der Pumpe löschen")
    a = ap.parse_args()

    port = open_port(a.port or find_port())
    with port:
        if a.info:
            for line in command(port, "log info", until=("#info",)):
                if line.startswith("#info"):
                    print(line)
            return
        if a.status:
            for line in command(port, "status", until=("#status",)):
                if line.startswith("#status"):
                    print(line)
            return
        if a.loeschen:
            if input("Das ganze Diagnose-Log in der Pumpe löschen? (ja/nein) ").strip().lower() != "ja":
                print("Nichts gelöscht.")
                return
            for line in command(port, "log loeschen", until=("#ok", "#unknown", "#busy")):
                if line.startswith("#"):
                    print(line)
            print("Die Pumpe löscht jetzt Block für Block, solange der Motor steht (einige Sekunden).")
            return

        os.makedirs(a.ziel, exist_ok=True)
        start = 0 if a.alles else last_seq(a.ziel) + 1
        print(f"Lese {'alles' if start <= 1 else f'ab Nummer {start}'} ...")
        info, s_head, e_head, samples, events = read_log(port, start)
        if info:
            print(info)
        if info.startswith("#info enabled=0"):
            print("In der Pumpe ist kein Log-Bereich. Arduino IDE: Werkzeuge > Flash Size > "
                  "4MB (Sketch: 3MB, FS: 1MB), dann neu hochladen.")
            return
        append = not a.alles
        write_csv(os.path.join(a.ziel, "messwerte.csv"), s_head, samples, append)
        write_csv(os.path.join(a.ziel, "ereignisse.csv"), e_head, events, append)
        seqs = [int(r[0]) for r in samples + events if r and r[0].isdigit()]
        if seqs:
            with open(os.path.join(a.ziel, "letzte_nummer.txt"), "w", encoding="ascii") as f:
                f.write(str(max(seqs)))
        print(f"{len(samples)} Messwerte, {len(events)} Ereignisse -> {a.ziel}")
    plot(a.ziel)


if __name__ == "__main__":
    main()
