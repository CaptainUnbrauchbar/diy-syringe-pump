#!/usr/bin/env python3
"""Exportiert alle KiCad-SchaltplÃ¤ne (*.kicad_sch) eines Ordners als Netzliste und PNG.

FÃ¼r jede Schaltplandatei werden im Unterordner ``netlist/`` erzeugt:
  * ``<name>.net``  â€“ KiCad-Netzliste (Format wÃ¤hlbar via --format)
  * ``<name>.png``  â€“ Gerenderte Ansicht des Blatts

Ablauf: kicad-cli exportiert Netzliste und PDF, PyMuPDF rendert das PDF zu PNG
(kicad-cli kann SchaltplÃ¤ne nicht direkt als PNG exportieren).

Voraussetzungen:
  * KiCad (kicad-cli) â€“ wird im PATH, Ã¼ber $KICAD_CLI oder an Standardpfaden gesucht
  * pip install pymupdf

Beispiel:
  python pcb/export_netlists.py
  python pcb/export_netlists.py pcb/pump_carrier_pcb --dpi 200
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_SCH_DIR = SCRIPT_DIR / "pump_carrier_pcb"


def find_kicad_cli() -> str:
    """Sucht die kicad-cli-Executable."""
    env = os.environ.get("KICAD_CLI")
    if env and Path(env).is_file():
        return env

    found = shutil.which("kicad-cli")
    if found:
        return found

    home = Path.home()
    candidates = [
        home / "bin" / "kicad-cli.exe",
        *Path("C:/Program Files/KiCad").glob("*/bin/kicad-cli.exe"),
        *(home / "AppData/Local/Programs/KiCad").glob("*/bin/kicad-cli.exe"),
        Path("/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli"),
        Path("/usr/bin/kicad-cli"),
        Path("/usr/local/bin/kicad-cli"),
    ]
    for c in sorted(candidates, reverse=True):  # neueste Version zuerst
        if c.is_file():
            return str(c)

    sys.exit("Fehler: kicad-cli nicht gefunden. Pfad Ã¼ber Umgebungsvariable KICAD_CLI setzen.")


def run(cmd: list[str]) -> None:
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(
            f"Befehl fehlgeschlagen ({result.returncode}): {' '.join(cmd)}\n"
            f"{result.stdout}{result.stderr}"
        )


def export_netlist(cli: str, sch: Path, out: Path, fmt: str) -> None:
    run([cli, "sch", "export", "netlist", "--format", fmt, "-o", str(out), str(sch)])


def export_png(cli: str, sch: Path, out: Path, dpi: int, tmp: Path) -> None:
    import pymupdf

    pdf = tmp / f"{sch.stem}.pdf"
    # --pages 1: nur das Blatt der Datei selbst, keine UnterblÃ¤tter
    run([cli, "sch", "export", "pdf", "--pages", "1", "-o", str(pdf), str(sch)])

    with pymupdf.open(pdf) as doc:
        pix = doc[0].get_pixmap(dpi=dpi, alpha=False)
        pix.save(out)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sch_dir", nargs="?", type=Path, default=DEFAULT_SCH_DIR,
                        help=f"Ordner mit *.kicad_sch (Standard: {DEFAULT_SCH_DIR})")
    parser.add_argument("-o", "--output", type=Path, default=None,
                        help="Zielordner (Standard: <sch_dir>/netlist)")
    parser.add_argument("--format", default="kicadsexpr",
                        choices=["kicadsexpr", "kicadxml", "cadstar", "orcadpcb2", "spice",
                                 "spicemodel", "pads", "allegro"],
                        help="Netzlistenformat (Standard: kicadsexpr)")
    parser.add_argument("--dpi", type=int, default=150, help="PNG-AuflÃ¶sung (Standard: 150)")
    parser.add_argument("--no-png", action="store_true", help="Nur Netzlisten exportieren")
    args = parser.parse_args()

    sch_dir: Path = args.sch_dir.resolve()
    out_dir: Path = (args.output or sch_dir / "netlist").resolve()

    schematics = sorted(sch_dir.glob("*.kicad_sch"))
    if not schematics:
        print(f"Keine *.kicad_sch in {sch_dir} gefunden.", file=sys.stderr)
        return 1

    if not args.no_png:
        try:
            import pymupdf  # noqa: F401
        except ImportError:
            sys.exit("Fehler: PyMuPDF fehlt. Installieren mit: pip install pymupdf")

    cli = find_kicad_cli()
    out_dir.mkdir(parents=True, exist_ok=True)
    ext = {"kicadxml": "xml", "spice": "cir", "spicemodel": "cir"}.get(args.format, "net")

    print(f"kicad-cli: {cli}")
    print(f"Ziel:      {out_dir}\n")

    errors = 0
    with tempfile.TemporaryDirectory() as tmp_str:
        tmp = Path(tmp_str)
        for sch in schematics:
            print(f"  {sch.name:<32}", end="", flush=True)
            try:
                export_netlist(cli, sch, out_dir / f"{sch.stem}.{ext}", args.format)
                print(f" {ext}", end="", flush=True)
                if not args.no_png:
                    export_png(cli, sch, out_dir / f"{sch.stem}.png", args.dpi, tmp)
                    print(" png", end="")
                print("  OK")
            except Exception as e:  # noqa: BLE001
                errors += 1
                print("  FEHLER")
                print(f"    {e}", file=sys.stderr)

    print(f"\n{len(schematics) - errors}/{len(schematics)} Dateien exportiert.")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
