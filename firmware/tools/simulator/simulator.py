"""Interactive PC simulator of the DIY Perfusor on the carrier board v2.

The real firmware (diy_perfusor/src) runs against the simulated board of tools/ui_preview (stubs and
device models: battery, charger, on/off controller, watchdog, port expander, INA226, FRAM, drive,
syringe, load cell, servos). The browser shows the display, the keys, LEDs and buzzer, and controls
for everything around the pump: adapter, battery, syringe, faults, jumpers, resets, time lapse.

  python simulator.py              build if needed, start, open the browser (http://127.0.0.1:8765)
  python simulator.py --rebuild    build everything again
  python simulator.py --fresh      start with an empty pump memory (FRAM and flash erased)
  python simulator.py --port 9000 --no-browser

Windows with Visual Studio (MSVC) only. Needs nothing beyond the Python standard library.

Build: world.dll (stubs, device models, world_api.cpp) and fw.dll (firmware, Adafruit GFX,
fw_api.cpp). A reboot of the simulated Pico unloads fw.dll and loads it again, so the firmware starts
from scratch while the world carries on. The pump memory (FRAM, flash) is kept in out/memory.bin.
"""
import argparse
import collections
import ctypes
import glob
import importlib.util
import json
import os
import queue
import re
import shutil
import subprocess
import sys
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

HERE = os.path.dirname(os.path.abspath(__file__))
PREVIEW = os.path.normpath(os.path.join(HERE, "..", "ui_preview"))
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "diy_perfusor", "src"))
STUB = os.path.join(PREVIEW, "stub")
OUT = os.path.join(HERE, "out")
WEB = os.path.join(HERE, "web")
MEMORY = os.path.join(OUT, "memory.bin")
def panel_size():
    """Landscape size of the display chosen in Config.h (DISPLAY_PANEL 1 = 280 x 240, 2 = 320 x 240)."""
    import re as _re
    cfg = open(os.path.join(SRC, "Config.h"), encoding="utf-8").read()
    m = _re.search(r"DISPLAY_PANEL\s*=\s*(\d+)", cfg)
    return (320 if m and m.group(1) == "2" else 280), 240


W, H = panel_size()

FLAGS = ("/nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DARDUINO=100 /D_CRT_SECURE_NO_WARNINGS /W3 "
         "/wd4244 /wd4267 /wd4305 /wd4018 /wd4996").split()


def load_preview_build():
    spec = importlib.util.spec_from_file_location("preview_build", os.path.join(PREVIEW, "build.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


# --- Build -------------------------------------------------------------------------------------

def msvc_env(vcvars):
    out = subprocess.run(f'cmd /c call "{vcvars}" >nul 2>&1 && set', capture_output=True, text=True,
                         shell=False).stdout
    env = {k.upper(): v for k, v in os.environ.items()}
    for line in out.splitlines():
        if "=" in line:
            k, v = line.split("=", 1)
            env[k.upper()] = v
    return env


def tool(env, name):
    # CreateProcess searches the PATH of this process, not the one of env: resolve it here.
    path = shutil.which(name, path=env.get("PATH", ""))
    if not path:
        sys.exit(f"{name} not found in the MSVC environment")
    return path


def compile_group(env, sources, objdir, defines, includes):
    """Compile sources into objdir; files with the same name in different folders get own subdirs."""
    groups = {}
    for s in sources:
        groups.setdefault(os.path.dirname(os.path.abspath(s)), []).append(os.path.abspath(s))
    objs = []
    for i, (folder, files) in enumerate(sorted(groups.items())):
        d = os.path.join(objdir, f"g{i:02d}")
        os.makedirs(d, exist_ok=True)
        cmd = [tool(env, "cl"), "/c", "/MP"] + FLAGS + [f"/D{x}" for x in defines] + [f"/I{x}" for x in includes] + files
        r = subprocess.run(cmd, cwd=d, env=env, capture_output=True, text=True)
        noisy = [l for l in r.stdout.splitlines() if l.strip() and not l.strip().endswith(".cpp")]
        if noisy:
            print("\n".join(noisy))
        if r.returncode != 0:
            sys.exit("compile FAILED")
        objs += [os.path.join(d, os.path.splitext(os.path.basename(f))[0] + ".obj") for f in files]
    return objs


SYM = re.compile(r"^\S+\s+\S+\s+(SECT\w+|UNDEF)\s+notype( \(\))?\s+External\s+\|\s+(\S+)")


def symbols(env, objs):
    """(defined functions, undefined symbols) of the objects (dumpbin /symbols)."""
    defined, undefined = set(), set()
    for k in range(0, len(objs), 40):
        r = subprocess.run([tool(env, "dumpbin"), "/nologo", "/symbols"] + objs[k:k + 40], env=env, capture_output=True,
                           text=True, errors="replace")
        for line in r.stdout.splitlines():
            m = SYM.match(line)
            if not m:
                continue
            sect, func, name = m.groups()
            if sect == "UNDEF":
                undefined.add(name)
            elif func:
                defined.add(name)
    return defined, undefined


def sources_newer_than(target):
    if not os.path.isfile(target):
        return True
    t = os.path.getmtime(target)
    patterns = [os.path.join(SRC, "**", "*.*"), os.path.join(STUB, "**", "*.*"), os.path.join(PREVIEW, "fake_*.*"),
                os.path.join(HERE, "*.cpp"), os.path.join(HERE, "*.h")]
    for p in patterns:
        for f in glob.glob(p, recursive=True):
            if os.path.isfile(f) and os.path.getmtime(f) > t:
                return True
    return False


def build(force):
    world_dll, fw_dll = os.path.join(OUT, "world.dll"), os.path.join(OUT, "fw.dll")
    if not force and not sources_newer_than(fw_dll) and os.path.isfile(world_dll):
        return world_dll, fw_dll
    pb = load_preview_build()
    vcvars = pb.find_vcvars()
    if not vcvars:
        sys.exit("MSVC (vcvars64.bat) not found: the simulator needs Visual Studio with C++")
    gfx = pb.find_gfx(None)
    print("building the simulator (MSVC) ...")
    t0 = time.time()
    env = msvc_env(vcvars)
    includes = [STUB, gfx, SRC, PREVIEW, HERE]
    world_src = [os.path.join(STUB, "arduino_stub.cpp"), os.path.join(STUB, "wire_stub.cpp")] + \
                [os.path.join(PREVIEW, f) for f in ("fake_hw.cpp", "fake_power.cpp", "fake_i2c.cpp")] + \
                [os.path.join(HERE, "world_api.cpp"), os.path.join(HERE, "dll_loader.cpp")]
    fw_src = pb.firmware_sources() + [os.path.join(gfx, "Adafruit_GFX.cpp"), os.path.join(HERE, "fw_api.cpp")]
    objdir = os.path.join(OUT, "obj")
    world_objs = compile_group(env, world_src, os.path.join(objdir, "world"), ["SIM_WORLD_DLL"], includes)
    fw_objs = compile_group(env, fw_src, os.path.join(objdir, "fw"), ["SIM_FW_DLL"], includes)
    # world.dll exports every function of the world the firmware calls (data: dllexport in the stubs).
    world_defined, _ = symbols(env, world_objs)
    fw_defined, fw_undef = symbols(env, fw_objs)
    exports = sorted(s for s in fw_undef if s in world_defined and s not in fw_defined)
    deffile = os.path.join(OUT, "world.def")
    with open(deffile, "w") as fh:
        fh.write("LIBRARY world\nEXPORTS\n" + "".join(f"  {s}\n" for s in exports))
    for dll in (world_dll, fw_dll):
        if os.path.isfile(dll):
            try:
                os.remove(dll)
            except PermissionError:
                sys.exit(f"{dll} is in use: is the simulator still running? Stop it first (Ctrl+C).")
    r = subprocess.run([tool(env, "link"), "/nologo", "/DLL", f"/OUT:{world_dll}", f"/DEF:{deffile}",
                        f"/IMPLIB:{os.path.join(OUT, 'world.lib')}"] + world_objs, env=env, capture_output=True,
                       text=True)
    if r.returncode != 0:
        print(r.stdout)
        sys.exit("link world.dll FAILED")
    r = subprocess.run([tool(env, "link"), "/nologo", "/DLL", f"/OUT:{fw_dll}", os.path.join(OUT, "world.lib")] + fw_objs,
                       env=env, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout)
        sys.exit("link fw.dll FAILED")
    print(f"built in {time.time() - t0:.0f} s ({len(exports)} functions shared)")
    return world_dll, fw_dll


# --- Simulation thread -------------------------------------------------------------------------

class Simulation(threading.Thread):
    """Owns world.dll: every call into it happens in this thread. The HTTP handlers read the cached
    frame, status and log and queue commands."""

    def __init__(self, world_dll, fw_dll, fresh):
        super().__init__(daemon=True)
        self.lib = ctypes.CDLL(world_dll)
        lib = self.lib
        lib.sim_init.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
        lib.sim_run.argtypes = [ctypes.c_uint32, ctypes.c_uint32]
        lib.sim_frame.restype = ctypes.c_uint32
        lib.sim_status.argtypes = [ctypes.c_char_p, ctypes.c_int]
        lib.sim_set.argtypes = [ctypes.c_char_p, ctypes.c_double]
        lib.sim_key.argtypes = [ctypes.c_int, ctypes.c_int]
        lib.sim_fw_action.argtypes = [ctypes.c_char_p]
        lib.sim_serial.argtypes = [ctypes.c_char_p, ctypes.c_int]
        lib.sim_memory.argtypes = [ctypes.c_char_p, ctypes.c_int]
        self.fw_dll = fw_dll
        self.fresh = fresh
        self.commands = queue.Queue()
        self.speed = 1.0          # 0 = as fast as possible
        self.paused = False
        self.jump_ms = 0
        self.keys_down = set()
        self.frame = bytes(W * H * 2)
        self.frame_no = 0
        self.fast = [0] * 10
        self.status = "{}"
        self.effective = 0.0
        self.log = collections.deque(maxlen=4000)
        self.log_total = 0
        self.partial = ""
        self.ready = threading.Event()
        self.stopped = False

    # -- called from the HTTP threads --
    def command(self, c):
        self.commands.put(c)

    # -- simulation thread --
    def apply(self, c):
        kind = c.get("type")
        lib = self.lib
        if kind == "key":
            k, down = int(c["key"]), bool(c["down"])
            lib.sim_key(k, 1 if down else 0)
            if down:
                self.keys_down.add(k)
            else:
                self.keys_down.discard(k)
        elif kind == "set":
            lib.sim_set(str(c["name"]).encode(), float(c.get("value", 1)))
        elif kind == "action":
            lib.sim_fw_action(str(c["name"]).encode())
        elif kind == "speed":
            self.speed = float(c["value"])
            self.paused = False
        elif kind == "pause":
            self.paused = bool(c["value"])
        elif kind == "jump":
            self.jump_ms += int(c["ms"])
        elif kind == "release":
            for k in list(self.keys_down):
                lib.sim_key(k, 0)
            self.keys_down.clear()

    def drain_serial(self, buf):
        while True:
            n = self.lib.sim_serial(buf, len(buf))
            if n <= 0:
                return
            text = self.partial + buf.raw[:n].decode("utf-8", "replace")
            lines = text.split("\n")
            self.partial = lines.pop()
            t = self.fast[7]
            for line in lines:
                self.log.append(f"{t // 3600}:{t // 60 % 60:02d}:{t % 60:02d}  {line}")
                self.log_total += 1

    def run(self):
        lib = self.lib
        os.makedirs(OUT, exist_ok=True)
        if self.fresh and os.path.isfile(MEMORY):
            os.remove(MEMORY)
        lib.sim_init(self.fw_dll.encode(), MEMORY.encode() if os.path.isfile(MEMORY) else b"")
        frame = (ctypes.c_uint16 * (W * H))()
        fast = (ctypes.c_uint32 * 10)()
        sbuf = ctypes.create_string_buffer(256 * 1024)
        serial = ctypes.create_string_buffer(16384)
        last = time.perf_counter()
        acc = 0.0
        last_status = 0.0
        last_save = time.time()
        rate_t, rate_sim = time.perf_counter(), 0
        self.ready.set()
        while not self.stopped:
            t_start = time.perf_counter()
            try:
                while True:
                    self.apply(self.commands.get_nowait())
            except queue.Empty:
                pass
            now = time.perf_counter()
            dt, last = now - last, now
            ms = 0
            if self.jump_ms > 0:
                ms = min(self.jump_ms, 1000)
                self.jump_ms -= ms
            elif not self.paused:
                # A held key runs at real time, so a short press stays short in a time lapse.
                speed = self.speed if not self.keys_down else min(self.speed or 1.0, 1.0)
                if speed <= 0:
                    ms = 250
                else:
                    acc += dt * 1000.0 * speed
                    ms = int(min(acc, 2000))
                    acc -= ms
            if ms > 0:
                slice_ms = 2 if (self.speed and self.speed <= 5) or self.keys_down else 5
                lib.sim_run(ms, slice_ms)
                rate_sim += ms
            n = lib.sim_frame(frame)
            if n != self.frame_no:
                self.frame = bytes(frame)
                self.frame_no = n
            lib.sim_fast(fast)
            self.fast = list(fast)
            self.drain_serial(serial)
            if now - last_status > 0.15:
                last_status = now
                if lib.sim_status(sbuf, len(sbuf)) > 0:
                    self.status = sbuf.value.decode("utf-8", "replace")
            if now - rate_t >= 1.0:
                self.effective = rate_sim / 1000.0 / (now - rate_t)
                rate_t, rate_sim = now, 0
            if time.time() - last_save > 10:
                last_save = time.time()
                lib.sim_memory(MEMORY.encode(), 1)
            busy = time.perf_counter() - t_start
            if busy < 0.01 and (self.speed > 0 or self.paused):
                time.sleep(0.01 - busy)
        lib.sim_memory(MEMORY.encode(), 1)


# --- HTTP ----------------------------------------------------------------------------------------

STATIC = {"/": ("index.html", "text/html; charset=utf-8"), "/app.js": ("app.js", "text/javascript; charset=utf-8"),
          "/style.css": ("style.css", "text/css; charset=utf-8")}


def make_handler(sim):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"  # keep-alive: the frame poll reuses its connection

        def log_message(self, *args):
            pass

        def send(self, code, body=b"", ctype="application/octet-stream", headers=None):
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            for k, v in (headers or {}).items():
                self.send_header(k, str(v))
            self.end_headers()
            if body:
                self.wfile.write(body)

        def do_GET(self):
            url = urlparse(self.path)
            q = parse_qs(url.query)
            if url.path in STATIC:
                name, ctype = STATIC[url.path]
                with open(os.path.join(WEB, name), "rb") as fh:
                    self.send(200, fh.read(), ctype)
            elif url.path == "/frame":
                f = sim.fast
                chime = ctypes.c_int32(f[9]).value
                headers = {"X-Frame": sim.frame_no, "X-Pico": f[1], "X-Buzzer": f[2], "X-Beeps": f[3],
                           "X-Led-Green": f[4], "X-Led-Red": f[5], "X-Alarm": f[6], "X-Time": f[7],
                           "X-Beep-Ms": f[8], "X-Chime": chime}
                have = int(q.get("n", ["-1"])[0])
                if have == sim.frame_no:
                    self.send(204, headers=headers)
                else:
                    self.send(200, sim.frame, headers=headers)
            elif url.path == "/state":
                extra = json.dumps({"speed": sim.speed, "paused": sim.paused, "effective": round(sim.effective, 1),
                                    "jumping": sim.jump_ms > 0})
                self.send(200, ('{"sim":' + sim.status + ',"run":' + extra + "}").encode(), "application/json")
            elif url.path == "/log":
                since = int(q.get("since", ["0"])[0])
                total = sim.log_total
                lines = list(sim.log)
                first = total - len(lines)
                new = lines[max(0, since - first):] if since < total else []
                self.send(200, json.dumps({"total": total, "lines": new}).encode(), "application/json")
            else:
                self.send(404, b"not found", "text/plain")

        def do_POST(self):
            if urlparse(self.path).path != "/cmd":
                self.send(404, b"not found", "text/plain")
                return
            n = int(self.headers.get("Content-Length", "0"))
            try:
                c = json.loads(self.rfile.read(n) or b"{}")
            except ValueError:
                self.send(400, b"bad json", "text/plain")
                return
            for one in (c if isinstance(c, list) else [c]):  # a list keeps its order
                sim.command(one)
            self.send(200, b"ok", "text/plain")

    return Handler


def main():
    ap = argparse.ArgumentParser(description="DIY Perfusor simulator")
    ap.add_argument("--rebuild", action="store_true", help="build everything again")
    ap.add_argument("--fresh", action="store_true", help="erase the pump memory (FRAM, flash) first")
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--no-browser", action="store_true")
    args = ap.parse_args()
    if os.name != "nt":
        sys.exit("The simulator runs on Windows (MSVC, DLLs).")
    os.makedirs(OUT, exist_ok=True)
    world_dll, fw_dll = build(args.rebuild)
    sim = Simulation(world_dll, fw_dll, args.fresh)
    sim.start()
    sim.ready.wait(30)
    server = None
    for port in range(args.port, args.port + 10):
        try:
            server = ThreadingHTTPServer(("127.0.0.1", port), make_handler(sim))
            break
        except OSError:
            continue
    if not server:
        sys.exit("no free port")
    # 127.0.0.1, not localhost: Windows tries IPv6 first and waits for it to fail on every connection.
    url = f"http://127.0.0.1:{server.server_address[1]}/"
    print(f"Simulator läuft: {url}  (Strg+C beendet, der Speicher der Pumpe bleibt in out/memory.bin)")
    if not args.no_browser:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    sim.stopped = True
    sim.join(5)
    print("beendet")


if __name__ == "__main__":
    main()
