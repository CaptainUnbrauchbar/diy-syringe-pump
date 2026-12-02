"""Motortreiber prüfen und einmessen (Firmware: Befehle "motor" und "motor live", app/AppDiag.cpp).

Für einen leisen Motor (29.10.2026). Ohne Option: der Bericht des Treibers – eingestellter und echter Strom,
StealthChop-Register, die gelernten Motorwerte (Spulenwiderstand, Gegen-EMK) und daraus eine Stromempfehlung.

Mit --live SEK: zeichnet SEK Sekunden lang die StealthChop-Regelung auf (10 Werte pro Sekunde). In der Zeit an
der Pumpe eine Referenzfahrt oder das Parken auslösen (oder Service > Tests > Motor). Danach:
    - logs/motor_JJJJMMTT_HHMMSS.csv (Spalten der Firmware, t_s = Sekunden seit dem Einschalten der Pumpe),
    - logs/motor_JJJJMMTT_HHMMSS.png: Geschwindigkeit, PWM_SCALE_SUM/-AUTO, PWM_OFS/GRAD_AUTO, Strom (CS),
    - eine Bewertung: Regelabweichung bei gleichmäßiger Fahrt (PWM_SCALE_AUTO nahe 0 = gut abgestimmt),
      Spannungsreserve (PWM_SCALE_SUM unter 255), Stromabsenkung im Stillstand,
    - zum Schluss noch einmal der Bericht.

Aufruf (Pumpe per USB am PC und eingeschaltet, den seriellen Monitor der Arduino IDE schließen):
    python motor_pruefen.py               Bericht
    python motor_pruefen.py --live 30     30 s aufzeichnen und bewerten
Optionen: --port COM8 (sonst sucht das Skript den Pico), --ziel ORDNER (Vorgabe: logs/ neben dem Skript).

Braucht: pyserial (pip install pyserial); für das Bild matplotlib.
"""
import argparse
import csv
import os
import statistics
import sys
import time

import serial

from log_lesen import find_port, open_port

COLS = ["t_s", "pos_mm", "v_mm_s", "stealth", "stillstand", "cs_actual", "scale_sum", "scale_auto", "ofs_auto",
        "grad_auto", "tstep", "vm_v", "pumpe"]

TEXT = {
    "seite": "Endschalter (letzte Fahrt vom Schalter weg)", "frei_nach_mm": "frei nach (mm)",
    "grenze_mm": "erlaubt bis (mm)", "frei": "frei geworden (0 = falsche Richtung)",
    "bewiesen": "Richtung bewiesen (Grenze 5 mm)", "flattern": "danach wieder gedrückt (Flattern)",
    "online": "Treiber antwortet", "vm_v": "Versorgung VM (V)", "strom_soll_ma": "Strom eingestellt (mA)",
    "strom_ist_ma": "Strom tatsächlich (mA)", "cs": "Stromstufe CS (0-31)", "vsense": "VSENSE (1 = feiner Bereich)",
    "halt_faktor": "Haltestrom-Faktor", "leise": "Leiser Modus", "leise_bis_mm_s": "Leise bis (mm/s)",
    "ofs_start": "Startwert PWM_OFS", "grad_start": "Startwert PWM_GRAD", "ofs_auto": "PWM_OFS_AUTO jetzt",
    "grad_auto": "PWM_GRAD_AUTO jetzt", "scale_sum": "PWM_SCALE_SUM jetzt", "scale_auto": "PWM_SCALE_AUTO jetzt",
    "cs_actual": "CS jetzt", "stillstand": "Stillstand", "stealth": "StealthChop aktiv", "gelernt": "Motor gelernt",
    "spule_ohm": "Spulenwiderstand (Ohm)", "gegen_emk_vs_rad": "Gegen-EMK (V s/rad)",
    "haltemoment_ncm": "Haltemoment beim Strom (Ncm, Schätzung)", "kraftgrenze_n": "Harte Kraftgrenze (N)",
    "moment_noetig_ncm": "Nötiges Moment mit Reserve 2 (Ncm)", "strom_noetig_ma": "Nötiger Strom (mA)",
    "untergrenze_leise_ma": "StealthChop-Untergrenze bei VM (mA)",
    "untergrenze_15v_ma": "StealthChop-Untergrenze am Netzteil (mA)",
}


def command(port, text, wait_s=1.5):
    port.reset_input_buffer()
    port.write((text + "\n").encode("ascii"))
    lines, end = [], time.time() + wait_s
    buf = b""
    while time.time() < end:
        buf += port.read(port.in_waiting or 1)
        *done, buf = buf.split(b"\n")
        for raw in done:
            line = raw.decode("utf-8", "replace").rstrip("\r")
            if line.startswith("#motor"):
                lines.append(line)
                end = time.time() + 0.3  # the report is complete when nothing follows
    return lines


def show_report(port):
    lines = command(port, "motor")
    if not lines:
        sys.exit("Keine Antwort auf \"motor\". Ist die Firmware mit dem Befehl aufgespielt (ab 29.10.2026)?")
    for line in lines:
        words = line.split()
        title = words[1] if len(words) > 1 and "=" not in words[1] else ""
        if title in ("empfehlung",) and "strom_ma=" not in line:
            print("Empfehlung: " + " ".join(words[2:]))
            continue
        if title:
            print(f"-- {title}")
        for w in words[1:]:
            if "=" in w:
                k, v = w.split("=", 1)
                print(f"   {TEXT.get(k, k):45s} {v}")
        if title == "empfehlung":
            print("   " + " ".join(w for w in words[2:] if "=" not in w))
    return lines


def reconnect(name, until):
    """Die Pumpe hat neu gestartet oder USB war kurz weg: neu verbinden, solange die Zeit reicht."""
    while time.time() < until:
        time.sleep(1.0)
        try:
            port = serial.Serial(name, 115200, timeout=0.5)
            time.sleep(0.5)
            port.reset_input_buffer()
            port.write(b"motor live 10\n")
            print(f"   wieder verbunden ({time.strftime('%H:%M:%S')})")
            return port
        except serial.SerialException:
            continue
    return None


def record(port, seconds, folder):
    os.makedirs(folder, exist_ok=True)
    stamp = time.strftime("%Y%m%d_%H%M%S")
    path_csv = os.path.join(folder, f"motor_{stamp}.csv")
    rows = []
    name = port.port
    port.reset_input_buffer()
    port.write(b"motor live 10\n")
    print(f"Zeichne {seconds} s auf – jetzt Referenzfahrt oder Parken auslösen ...")
    end, buf = time.time() + seconds, b""
    with open(path_csv, "w", newline="", encoding="utf-8") as fh:  # line by line: a break keeps what came
        w = csv.writer(fh)
        w.writerow(COLS)
        try:
            while time.time() < end:
                try:
                    buf += port.read(port.in_waiting or 1)
                except serial.SerialException:
                    print(f"   USB-Verbindung unterbrochen ({time.strftime('%H:%M:%S')}), verbinde neu ...")
                    try:
                        port.close()
                    except serial.SerialException:
                        pass
                    port, buf = reconnect(name, end), b""
                    if port is None:
                        break
                    continue
                *done, buf = buf.split(b"\n")
                for raw in done:
                    line = raw.decode("utf-8", "replace").rstrip("\r")
                    if line.startswith("M,"):
                        parts = line.split(",")[1:]
                        if len(parts) == len(COLS):
                            rows.append(parts)
                            w.writerow(parts)
                            fh.flush()
                    elif line and not line.startswith(("#", "alive")):
                        print("   Pumpe: " + line)  # Meldungen der Firmware (z. B. "motor tune: ...")
        except KeyboardInterrupt:
            pass
    if port is not None:
        try:
            port.write(b"motor aus\n")
            time.sleep(0.3)
        except serial.SerialException:
            pass
    print(f"{len(rows)} Zeilen -> {path_csv}")
    return rows, path_csv, port


def evaluate(rows):
    data = [dict(zip(COLS, r)) for r in rows]
    for d in data:
        for k in COLS[:-1]:
            d[k] = float(d[k])
    moving = [d for d in data if abs(d["v_mm_s"]) >= 0.8 and d["stealth"] == 1]
    if not moving:
        print("Keine Fahrt im leisen Modus mit mindestens 0,8 mm/s aufgezeichnet.")
        return data
    vmax = max(abs(d["v_mm_s"]) for d in moving)
    steady = [d for d in moving if abs(abs(d["v_mm_s"]) - vmax) < 0.02]
    sa = [d["scale_auto"] for d in steady] or [d["scale_auto"] for d in moving]
    ss = [d["scale_sum"] for d in moving]
    print(f"Fahrt im leisen Modus: {len(moving)} Werte, bis {vmax:.2f} mm/s")
    print(f"   PWM_SCALE_AUTO bei gleichmäßiger Fahrt: Mittel {statistics.mean(sa):+.1f}, "
          f"größter Betrag {max(abs(x) for x in sa):.0f}  (nahe 0 = Abstimmung passt, über ±10 = noch nicht)")
    print(f"   PWM_SCALE_SUM: höchstens {max(ss):.0f} von 255  (255 = Spannung reicht nicht, Motor wird rau)")
    print(f"   PWM_OFS_AUTO / PWM_GRAD_AUTO am Ende: {moving[-1]['ofs_auto']:.0f} / {moving[-1]['grad_auto']:.0f}")
    still = [d for d in data if d["stillstand"] == 1]
    if still:
        print(f"   Strom im Stillstand: CS {min(d['cs_actual'] for d in still):.0f} bis "
              f"{max(d['cs_actual'] for d in still):.0f} (Fahrt: CS {max(d['cs_actual'] for d in moving):.0f})")
    return data


def plot(data, path_png):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("Ohne matplotlib kein Bild.")
        return
    t = [d["t_s"] - data[0]["t_s"] for d in data]
    fig, ax = plt.subplots(4, 1, sharex=True, figsize=(10, 9))
    ax[0].plot(t, [abs(d["v_mm_s"]) for d in data], color="#2a6fdb")
    ax[0].set_ylabel("Geschw. (mm/s)")
    ax[1].plot(t, [d["scale_sum"] for d in data], label="PWM_SCALE_SUM", color="#2a6fdb")
    ax[1].axhline(255, color="#c0392b", lw=0.8, ls="--")
    ax[1].set_ylabel("Amplitude")
    ax[1].legend(loc="upper right")
    ax[2].plot(t, [d["scale_auto"] for d in data], label="PWM_SCALE_AUTO", color="#d35400")
    ax[2].axhline(0, color="#7f8c8d", lw=0.8)
    ax[2].set_ylabel("Regelabw.")
    ax[2].legend(loc="upper right")
    ax[3].plot(t, [d["ofs_auto"] for d in data], label="PWM_OFS_AUTO", color="#16a085")
    ax[3].plot(t, [d["grad_auto"] for d in data], label="PWM_GRAD_AUTO", color="#8e44ad")
    ax[3].plot(t, [d["cs_actual"] for d in data], label="CS (Strom)", color="#7f8c8d", ls=":")
    ax[3].set_ylabel("Werte")
    ax[3].set_xlabel("Zeit (s)")
    ax[3].legend(loc="upper right")
    for a in ax:
        a.grid(alpha=0.3)
    fig.tight_layout()
    fig.savefig(path_png, dpi=110)
    print(f"Bild -> {path_png}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port")
    ap.add_argument("--live", type=float, default=0, help="Sekunden aufzeichnen")
    ap.add_argument("--ziel", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "logs"))
    a = ap.parse_args()
    port = open_port(a.port or find_port())
    try:
        if a.live > 0:
            rows, path_csv, port = record(port, a.live, a.ziel)
            if rows:
                data = evaluate(rows)
                plot(data, path_csv[:-4] + ".png")
            print()
            if port is None:
                sys.exit("Keine Verbindung zur Pumpe mehr.")
        show_report(port)
    finally:
        if port is not None:
            port.close()


if __name__ == "__main__":
    main()
