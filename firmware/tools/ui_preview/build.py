"""PC tools for the DIY Perfusor firmware: screen preview, logic tests, widget gallery, syntax check.

Usage:
  python build.py                 # build the whole app with simulated hardware, run the scripted
                                  # tour (preview_main.cpp + preview_*.cpp, helpers in preview_sim.h),
                                  # write out/frames/*.png + out/frames/overview.png
  python build.py --docs          # same, and copy the overview to ../../docs/ui_preview.png
  python build.py --test          # logic tests (sim_tests.cpp): no app/App*.cpp, no ui/, no screens/
  python build.py --gallery       # widget gallery (gallery_main.cpp): ui/ only, PNGs in out/gallery
  python build.py --check FILE..  # compile-only check of single files (paths relative to src/ or absolute)
Options:
  --cxx "g++" | "clang++" | "zig c++" | msvc     compiler (default: first one found, MSVC last)
  --gfx PATH                                     Adafruit_GFX_Library folder

The real firmware sources from ../../diy_perfusor/src are compiled against the stub headers in
./stub (Arduino API, pins, 64-bit time with repeating timers, EEPROM, watchdog scratch, display are
simulated in stub/arduino_stub.cpp). All drivers are the real ones, hw/Motor.cpp (step timer IRQ on
the simulated timer) and hw/LoadCell.cpp (HX711 bit by bit) included; fake_hw.cpp models the devices
behind the pins (head and syringe, TMC2209, HX711, servos). Needs Pillow for the PNGs.
"""
import argparse
import glob
import os
import shlex
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "diy_perfusor", "src"))
STUB = os.path.join(HERE, "stub")
OUT = os.path.join(HERE, "out")
DOCS = os.path.normpath(os.path.join(HERE, "..", "..", "docs"))
def panel_size():
    """Landscape size of the display chosen in Config.h (DISPLAY_PANEL 1 = 280 x 240, 2 = 320 x 240)."""
    import re as _re
    cfg = open(os.path.join(SRC, "Config.h"), encoding="utf-8").read()
    m = _re.search(r"DISPLAY_PANEL\s*=\s*(\d+)", cfg)
    return (320 if m and m.group(1) == "2" else 280), 240


W, H = panel_size()

def rel(path):
    return os.path.relpath(path, SRC).replace("\\", "/")


def firmware_sources():
    return sorted(glob.glob(os.path.join(SRC, "**", "*.cpp"), recursive=True))


def sources_for(mode, gfx):
    common = [os.path.join(STUB, "arduino_stub.cpp"), os.path.join(STUB, "wire_stub.cpp"),
              os.path.join(gfx, "Adafruit_GFX.cpp")]
    models = [os.path.join(HERE, f) for f in ("fake_hw.cpp", "fake_power.cpp", "fake_i2c.cpp")]
    fw = firmware_sources()
    if mode == "preview":
        # preview_main.cpp, the harness preview_sim.cpp and the tour parts preview_*.cpp
        files = list(fw)
        tour = sorted(glob.glob(os.path.join(HERE, "preview_*.cpp")))
        return files + common + models + tour
    if mode == "test":
        # Logic only: the pump modules must not depend on the UI, so ui/ and screens/ stay out.
        files = [f for f in fw if not rel(f).startswith(("app/App", "screens/", "ui/"))]
        return files + common + models + [os.path.join(HERE, "sim_tests.cpp")]
    if mode == "gallery":
        files = [f for f in fw if rel(f).startswith("ui/") or rel(f) == "hw/Buttons.cpp"]
        return files + common + [os.path.join(HERE, "gallery_main.cpp")]
    raise ValueError(mode)


# --- Compilers ---------------------------------------------------------------------------------

def find_vcvars():
    vswhere = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"),
                           "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if os.path.isfile(vswhere):
        try:
            path = subprocess.run([vswhere, "-latest", "-products", "*", "-property", "installationPath"],
                                  capture_output=True, text=True).stdout.strip()
            bat = os.path.join(path, "VC", "Auxiliary", "Build", "vcvars64.bat")
            if os.path.isfile(bat):
                return bat
        except OSError:
            pass
    for pattern in (r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Auxiliary\Build\vcvars64.bat",
                    r"C:\Program Files (x86)\Microsoft Visual Studio\*\*\VC\Auxiliary\Build\vcvars64.bat"):
        hits = sorted(glob.glob(pattern))
        if hits:
            return hits[-1]
    return None


def find_cxx(choice):
    if choice:
        if choice.lower() == "msvc":
            bat = find_vcvars()
            if not bat:
                sys.exit("MSVC (vcvars64.bat) not found")
            return ("msvc", bat)
        return ("gcc", shlex.split(choice, posix=(os.name != "nt")))
    for c in ("g++", "clang++"):
        if shutil.which(c):
            return ("gcc", [c])
    if shutil.which("zig"):
        return ("gcc", ["zig", "c++"])
    bat = find_vcvars()
    if bat:
        return ("msvc", bat)
    sys.exit("No C++ compiler found (g++, clang++, zig or MSVC), pass --cxx")


def find_gfx(path):
    if path:
        for cand in (path, os.path.join(path, "src")):
            if os.path.isfile(os.path.join(cand, "Adafruit_GFX.cpp")):
                return cand
        sys.exit(f"Adafruit_GFX.cpp not found in {path} (or {os.path.join(path, 'src')})")
    home = os.path.expanduser("~")
    for base in (os.path.join(home, "Documents", "Arduino"), os.path.join(home, "OneDrive", "Documents", "Arduino"),
                 os.path.join(home, "OneDrive", "Dokumente", "Arduino")):
        p = os.path.join(base, "libraries", "Adafruit_GFX_Library")
        for cand in (p, os.path.join(p, "src")):
            if os.path.isfile(os.path.join(cand, "Adafruit_GFX.cpp")):
                return cand
    sys.exit("Adafruit_GFX_Library not found, pass --gfx")


def include_dirs(gfx):
    return [STUB, gfx, SRC, HERE]


def compile_gcc(cxx, sources, exe, gfx, check_only):
    flags = ["-std=c++17", "-O1", "-DARDUINO=100", "-Wall", "-Wno-unused-function"]
    incs = []
    for d in include_dirs(gfx):
        incs += ["-I", d]
    if check_only:
        ok = True
        for s in sources:
            r = subprocess.run(cxx + flags + incs + ["-fsyntax-only", s])
            ok = ok and r.returncode == 0
        return ok
    r = subprocess.run(cxx + flags + ["-w"] + incs + ["-o", exe] + sources)
    return r.returncode == 0


def compile_msvc(bat_vcvars, sources, exe, gfx, check_only, workdir):
    os.makedirs(workdir, exist_ok=True)
    flags = "/nologo /std:c++17 /EHsc /O1 /utf-8 /DARDUINO=100 /D_CRT_SECURE_NO_WARNINGS /W3 /wd4244 /wd4267 /wd4305 /wd4018 /wd4996"
    incs = " ".join(f'/I "{d}"' for d in include_dirs(gfx))
    lines = ["@echo off", f'call "{bat_vcvars}" >nul 2>&1']
    # One compile call per source folder: equal file names in different folders get their own obj dir.
    groups = {}
    for s in sources:
        groups.setdefault(os.path.dirname(os.path.abspath(s)), []).append(os.path.abspath(s))
    objs = []
    for i, (folder, files) in enumerate(sorted(groups.items())):
        objdir = os.path.join(workdir, f"obj{i:02d}")
        os.makedirs(objdir, exist_ok=True)
        lines.append(f'cd /d "{objdir}"')
        quoted = " ".join(f'"{f}"' for f in files)
        if check_only:
            lines.append(f"cl /c /Zs {flags} {incs} {quoted} || set FAILED=1")
        else:
            lines.append(f"cl /c /MP {flags} {incs} {quoted} || set FAILED=1")
            objs += [os.path.join(objdir, os.path.splitext(os.path.basename(f))[0] + ".obj") for f in files]
    if not check_only:
        rsp = os.path.join(workdir, "link.rsp")
        with open(rsp, "w") as fh:
            fh.write("\n".join(f'"{o}"' for o in objs))
        lines.append(f'cd /d "{workdir}"')
        lines.append(f'if not defined FAILED link /nologo /OUT:"{exe}" @"{rsp}" || set FAILED=1')
    lines.append("if defined FAILED exit /b 1")
    lines.append("exit /b 0")
    bat = os.path.join(workdir, "build.bat")
    with open(bat, "w") as fh:
        fh.write("\r\n".join(lines) + "\r\n")
    r = subprocess.run(["cmd.exe", "/c", bat])
    return r.returncode == 0


def build(kind_cxx, sources, exe, gfx, check_only=False):
    kind, cxx = kind_cxx
    if kind == "msvc":
        return compile_msvc(cxx, sources, exe, gfx, check_only, os.path.join(OUT, "msvc"))
    return compile_gcc(cxx, sources, exe, gfx, check_only)


# --- Frames ------------------------------------------------------------------------------------

def to_png(path):
    from PIL import Image
    data = open(path, "rb").read()
    img = Image.new("RGB", (W, H))
    px = img.load()
    for i in range(W * H):
        v = data[2 * i] | (data[2 * i + 1] << 8)
        r = (v >> 11) & 0x1F
        g = (v >> 5) & 0x3F
        b = v & 0x1F
        px[i % W, i // W] = ((r * 527 + 23) >> 6, (g * 259 + 33) >> 6, (b * 527 + 23) >> 6)
    return img


def convert_frames(folder, sheet_name="overview.png"):
    from PIL import Image, ImageDraw
    frames = []
    for raw in sorted(glob.glob(os.path.join(folder, "*.rgb565"))):
        img = to_png(raw)
        img.save(raw[:-7] + ".png")
        os.remove(raw)
        frames.append((os.path.basename(raw)[:-7], img))
    if not frames:
        return 0
    cols, gap = 4, 12
    rows = (len(frames) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (W + gap) + gap, rows * (H + gap + 14) + gap), (200, 200, 200))
    draw = ImageDraw.Draw(sheet)
    for k, (name, img) in enumerate(frames):
        x = gap + (k % cols) * (W + gap)
        y = gap + (k // cols) * (H + gap + 14)
        draw.text((x, y), name, fill=(0, 0, 0))
        sheet.paste(img, (x, y + 14))
    sheet.save(os.path.join(folder, sheet_name))
    return len(frames)


def clean(folder):
    os.makedirs(folder, exist_ok=True)
    for f in glob.glob(os.path.join(folder, "*")):
        if os.path.isfile(f):
            os.remove(f)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cxx", help='compiler: "g++", "clang++", "zig c++" or msvc')
    ap.add_argument("--gfx", help="path to Adafruit_GFX_Library")
    ap.add_argument("--test", action="store_true", help="build and run the logic tests")
    ap.add_argument("--gallery", action="store_true", help="build and run the widget gallery")
    ap.add_argument("--docs", action="store_true", help="copy the overview to docs/ui_preview.png")
    ap.add_argument("--check", nargs="+", metavar="FILE", help="compile-only check of these files")
    args = ap.parse_args()
    cxx = find_cxx(args.cxx)
    gfx = find_gfx(args.gfx)
    os.makedirs(OUT, exist_ok=True)

    if args.check:
        files = [f if os.path.isabs(f) else os.path.join(SRC, f) for f in args.check]
        missing = [f for f in files if not os.path.isfile(f)]
        if missing:
            sys.exit("not found: " + ", ".join(missing))
        ok = build(cxx, files, None, gfx, check_only=True)
        print("check ok" if ok else "check FAILED")
        sys.exit(0 if ok else 1)

    mode = "test" if args.test else "gallery" if args.gallery else "preview"
    exe = os.path.join(OUT, f"{mode}.exe" if os.name == "nt" else mode)
    if not build(cxx, sources_for(mode, gfx), exe, gfx):
        sys.exit("build FAILED")

    if mode == "test":
        r = subprocess.run([exe])
        sys.exit(r.returncode)

    frames_dir = os.path.join(OUT, "gallery") if mode == "gallery" else os.path.join(OUT, "frames")
    clean(frames_dir)
    r = subprocess.run([exe, frames_dir])
    if r.returncode != 0:
        print(f"{mode} run returned {r.returncode}")
    n = convert_frames(frames_dir)
    print(f"{n} screens written to {frames_dir}")
    if args.docs and mode == "preview" and n:
        os.makedirs(DOCS, exist_ok=True)
        shutil.copy(os.path.join(frames_dir, "overview.png"), os.path.join(DOCS, "ui_preview.png"))
        print("overview copied to", os.path.join(DOCS, "ui_preview.png"))
    sys.exit(r.returncode)


if __name__ == "__main__":
    main()
