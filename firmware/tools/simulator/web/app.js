// Front end of the Perfusor simulator: display, keys, LEDs, buzzer, controls of the simulated world.
// Talks to simulator.py: GET /frame (RGB565 + indicator headers), GET /state (JSON), GET /log,
// POST /cmd (key, set, action, speed, pause, jump).
"use strict";

const W = 280, H = 240;
const KEYS = { ArrowUp: 0, ArrowDown: 1, ArrowLeft: 2, ArrowRight: 3, Enter: 4, s: 5, S: 5, " ": 6, p: 7, P: 7 };
const PICO = ["off", "run", "hung", "bootloader"];
const STATE_DE = { starting: "Startet", homing: "Referenzfahrt", fault: "Störung", "no syringe": "Keine Spritze",
  loading: "Einlegen", ready: "Bereit", running: "Infusion läuft", paused: "Pausiert", unloading: "Entnehmen" };

let state = {};
let lastFrame = -1;
let pico = 1;

// --- Commands ---------------------------------------------------------------------------------

function cmd(c) {
  return fetch("/cmd", { method: "POST", body: JSON.stringify(c) }).catch(() => {});
}
// A change of the true charge goes with "syncBattery" in one request (in this order), unless switched off.
function setWorld(name, value) {
  const c = { type: "set", name, value: Number(value) };
  const sync = name === "soc" && document.getElementById("syncBattery").checked;
  return cmd(sync ? [c, { type: "action", name: "syncBattery" }] : c);
}

// --- Display ----------------------------------------------------------------------------------

const canvas = document.getElementById("screen");
const ctx2d = canvas.getContext("2d");
const image = ctx2d.createImageData(W, H);
const note = document.getElementById("screenNote");

function drawFrame(buf) {
  const px = new Uint16Array(buf);
  const d = image.data;
  for (let i = 0, j = 0; i < px.length; i++, j += 4) {
    const v = px[i];
    d[j] = ((v >> 11) & 31) * 255 / 31;
    d[j + 1] = ((v >> 5) & 63) * 255 / 63;
    d[j + 2] = (v & 31) * 255 / 31;
    d[j + 3] = 255;
  }
  ctx2d.putImageData(image, 0, 0);
}

function showPico(p) {
  pico = p;
  const name = PICO[p] || "?";
  canvas.style.opacity = name === "off" ? "0" : "1";
  let text = "";
  if (name === "off") text = "aus – keine Versorgung (Netzteil, Akku oder Ein/Aus-Taste)";
  if (name === "hung") text = "Firmware hängt – der Watchdog muss neu starten";
  if (name === "bootloader") text = "USB-Laufwerk RP2350 (Bootloader). „Platine → UF2 kopiert“ startet neu.";
  note.textContent = text;
  note.classList.toggle("hidden", !text);
  document.getElementById("uf2Btn").classList.toggle("hidden", name !== "bootloader");
}

// --- Sound ------------------------------------------------------------------------------------

let audio = null, buzzOsc = null, alarmOsc = null, soundOn = true;
let lastBeeps = -1, lastChime = null, buzzWasOn = false, chimeUntil = 0;

function ensureAudio() {
  if (!audio) {
    try { audio = new AudioContext(); } catch (e) { audio = null; }
  }
  if (audio && audio.state === "suspended") audio.resume();
}

function startTone(freq, gainValue) {
  if (!audio || !soundOn) return null;
  const o = audio.createOscillator(), g = audio.createGain();
  o.type = "square";
  o.frequency.value = freq;
  g.gain.value = gainValue;
  o.connect(g).connect(audio.destination);
  o.start();
  return o;
}

function stopTone(o) {
  if (o) try { o.stop(); } catch (e) {}
  return null;
}

function blip(ms, delay) {
  if (!audio || !soundOn) return;
  setTimeout(() => { const o = startTone(2700, 0.04); setTimeout(() => stopTone(o), ms); }, delay);
}

// Doorbell greeting chime (A5 - C#6 - E6 on startup, E6 - C#6 - A5 in reverse order on shutdown).
function playChimeNote(freq, startDelayMs, durMs) {
  if (!audio || !soundOn) return;
  const t0 = audio.currentTime + startDelayMs / 1000;
  const dur = durMs / 1000;
  const o = audio.createOscillator(), g = audio.createGain();
  o.type = "triangle";
  o.frequency.value = freq;
  g.gain.setValueAtTime(0.001, t0);
  g.gain.linearRampToValueAtTime(0.09, t0 + 0.008);
  g.gain.exponentialRampToValueAtTime(0.012, t0 + dur);
  o.connect(g).connect(audio.destination);
  o.start(t0);
  o.stop(t0 + dur + 0.01);
}

function playChime(ascending) {
  if (!audio || !soundOn) return;
  if (buzzOsc) buzzOsc = stopTone(buzzOsc);
  const freqs = ascending ? [880, 1109, 1319] : [1319, 1109, 880];
  playChimeNote(freqs[0], 0, 85);
  playChimeNote(freqs[1], 105, 85);
  playChimeNote(freqs[2], 210, 165);
  chimeUntil = performance.now() + 420;
}

function updateSound(buzzer, beeps, beepMs, chime, alarm) {
  if (lastChime !== null && chime !== lastChime && chime !== 0) {
    playChime(chime > 0);
  }
  lastChime = chime;
  if (performance.now() < chimeUntil) {
    if (buzzOsc) buzzOsc = stopTone(buzzOsc);
    lastBeeps = beeps;
    buzzWasOn = false;
  } else {
    const finished = lastBeeps >= 0 && beeps > lastBeeps ? beeps - lastBeeps : 0;
    const ms = Math.max(20, Math.min(beepMs || 50, 200));
    if (buzzer) {
      if (buzzWasOn && finished > 0) {
        // A gap between two pulses fell between two polls: insert a short gap so the rhythm stays clear.
        buzzOsc = stopTone(buzzOsc);
        setTimeout(() => { if (buzzWasOn && !buzzOsc) buzzOsc = startTone(2700, 0.04); }, 40);
      } else if (!buzzWasOn && finished > 0) {
        const n = Math.min(finished, 2);
        for (let k = 0; k < n; k++) blip(ms, k * (ms + 45));
        setTimeout(() => { if (buzzWasOn && !buzzOsc) buzzOsc = startTone(2700, 0.04); }, n * (ms + 45));
      } else if (!buzzOsc) {
        buzzOsc = startTone(2700, 0.04);
      }
    } else {
      if (buzzOsc) buzzOsc = stopTone(buzzOsc);
      const missed = buzzWasOn ? finished - 1 : finished;
      if (missed > 0) {
        const delay0 = buzzWasOn ? 45 : 0;
        for (let k = 0; k < Math.min(missed, 3); k++) blip(ms, delay0 + k * (ms + 45));
      }
    }
    lastBeeps = beeps;
    buzzWasOn = buzzer;
  }
  if (alarm && !alarmOsc) alarmOsc = startTone(3200, 0.05);
  if (!alarm && alarmOsc) alarmOsc = stopTone(alarmOsc);
}

document.getElementById("sound").addEventListener("click", (e) => {
  soundOn = !soundOn;
  e.currentTarget.classList.toggle("on", soundOn);
  e.currentTarget.textContent = soundOn ? "🔊" : "🔇";
  if (!soundOn) { buzzOsc = stopTone(buzzOsc); alarmOsc = stopTone(alarmOsc); }
  ensureAudio();
});
document.addEventListener("pointerdown", ensureAudio, { capture: true });
document.addEventListener("keydown", ensureAudio, { capture: true });

// --- Frame loop -------------------------------------------------------------------------------

function fmtClock(s) {
  const h = Math.floor(s / 3600), m = Math.floor(s / 60) % 60, sec = s % 60;
  return `${h}:${String(m).padStart(2, "0")}:${String(sec).padStart(2, "0")}`;
}

async function frameLoop() {
  try {
    const r = await fetch("/frame?n=" + lastFrame);
    const hd = (k) => Number(r.headers.get(k) || 0);
    if (r.status === 200) drawFrame(await r.arrayBuffer());
    lastFrame = hd("X-Frame");
    showPico(hd("X-Pico"));
    document.getElementById("ledG").classList.toggle("on", hd("X-Led-Green") > 0);
    document.getElementById("ledR").classList.toggle("on", hd("X-Led-Red") > 0);
    const buzzer = hd("X-Buzzer") > 0, alarm = hd("X-Alarm") > 0;
    document.getElementById("buzz").classList.toggle("on", buzzer);
    document.getElementById("alarmTone").classList.toggle("hidden", !alarm);
    document.getElementById("simTime").textContent = fmtClock(hd("X-Time"));
    updateSound(buzzer, hd("X-Beeps"), hd("X-Beep-Ms"), hd("X-Chime"), alarm);
  } catch (e) {
    note.textContent = "Keine Verbindung zum Simulator (simulator.py läuft nicht).";
    note.classList.remove("hidden");
    await new Promise((res) => setTimeout(res, 1000));
  }
  setTimeout(frameLoop, 30);
}

// --- Keys -------------------------------------------------------------------------------------

const held = new Set();
function keyDown(k) {
  if (held.has(k)) return;
  held.add(k);
  cmd({ type: "key", key: k, down: true });
  document.querySelectorAll(`.key[data-key="${k}"]`).forEach((b) => b.classList.add("down-held"));
}
function keyUp(k) {
  if (!held.has(k)) return;
  held.delete(k);
  cmd({ type: "key", key: k, down: false });
  document.querySelectorAll(`.key[data-key="${k}"]`).forEach((b) => b.classList.remove("down-held"));
}

document.querySelectorAll(".key").forEach((b) => {
  const k = Number(b.dataset.key);
  b.addEventListener("pointerdown", (e) => { b.setPointerCapture(e.pointerId); keyDown(k); e.preventDefault(); });
  b.addEventListener("pointerup", () => keyUp(k));
  b.addEventListener("pointercancel", () => keyUp(k));
  b.addEventListener("lostpointercapture", () => keyUp(k));
});

function typing(t) {
  return t && (t.tagName === "TEXTAREA" || t.tagName === "SELECT" ||
    (t.tagName === "INPUT" && (t.type === "text" || t.type === "number")));
}
document.addEventListener("keydown", (e) => {
  if (typing(e.target) || e.ctrlKey || e.altKey || e.metaKey) return;
  const k = KEYS[e.key];
  if (k === undefined) return;
  e.preventDefault();
  if (!e.repeat) keyDown(k);
});
document.addEventListener("keyup", (e) => {
  const k = KEYS[e.key];
  if (k !== undefined) keyUp(k);
});
window.addEventListener("blur", () => { [...held].forEach(keyUp); cmd({ type: "release" }); });

// --- Time -------------------------------------------------------------------------------------

document.querySelectorAll("[data-speed]").forEach((b) => b.addEventListener("click", () => {
  const v = b.dataset.speed;
  cmd(v === "pause" ? { type: "pause", value: true } : { type: "speed", value: Number(v) });
  b.blur();
}));
document.querySelectorAll("[data-jump]").forEach((b) => b.addEventListener("click", () => {
  cmd({ type: "jump", ms: Number(b.dataset.jump) });
  b.blur();
}));

// --- Controls ---------------------------------------------------------------------------------

function path(obj, p) {
  return p.split(".").reduce((o, k) => (o == null ? undefined : o[k]), obj);
}

// Changes of the controls go to the world; their state follows the world (unless being edited).
document.querySelectorAll("[data-set]").forEach((el) => {
  const name = el.dataset.set;
  if (el.tagName === "BUTTON") {
    el.addEventListener("click", () => {
      if (el.dataset.confirm && !confirm(el.dataset.confirm)) return;
      setWorld(name, el.dataset.value !== undefined ? el.dataset.value : 1);
      el.blur();
    });
  } else if (el.type === "checkbox") {
    el.addEventListener("change", () => {
      const v = el.checked !== !!el.dataset.invert ? 1 : 0;
      setWorld(name, v);
      el.blur();
    });
  } else {
    el.addEventListener("change", () => { setWorld(name, el.value); if (el.type === "range") el.blur(); });
  }
});
document.querySelectorAll("[data-action]").forEach((b) => b.addEventListener("click", () => {
  cmd({ type: "action", name: b.dataset.action });
  b.blur();
}));

// Adapter: the checkbox plugs the voltage of the number field.
const adapterOn = document.getElementById("adapterOn"), adapterV = document.getElementById("adapterV");
adapterOn.addEventListener("change", () => { setWorld("adapter", adapterOn.checked ? adapterV.value : 0); adapterOn.blur(); });
adapterV.addEventListener("change", () => { if (adapterOn.checked) setWorld("adapter", adapterV.value); });

// Syringe with a chosen content, load on the fork.
const fill = document.getElementById("fillMl"), fillOut = document.getElementById("fillOut");
fill.addEventListener("input", () => { fillOut.textContent = fill.value + " ml"; });
document.getElementById("insertBtn").addEventListener("click", (e) => { setWorld("insertMl", fill.value); e.currentTarget.blur(); });
const fork = document.getElementById("forkG"), forkOut = document.getElementById("forkOut");
function setFork(g) { fork.value = g; forkOut.textContent = g + " g"; setWorld("forkLoadG", g); }
fork.addEventListener("input", () => { forkOut.textContent = fork.value + " g"; });
fork.addEventListener("change", () => { setFork(fork.value); fork.blur(); });
document.querySelectorAll("[data-fork]").forEach((b) => b.addEventListener("click", () => { setFork(b.dataset.fork); b.blur(); }));

// Tabs (also selectable by the address: #power, #syringe, ...)
function openTab(name) {
  const b = document.querySelector(`.tabs button[data-tab="${name}"]`);
  if (!b) return;
  document.querySelectorAll(".tabs button").forEach((x) => x.classList.toggle("on", x === b));
  document.querySelectorAll(".tab").forEach((t) => t.classList.toggle("on", t.id === "tab-" + name));
  history.replaceState(null, "", "#" + name);
}
document.querySelectorAll(".tabs button").forEach((b) => b.addEventListener("click", () => { openTab(b.dataset.tab); b.blur(); }));
if (location.hash) openTab(location.hash.slice(1));

// --- Readouts ---------------------------------------------------------------------------------

const de = (v, d) => Number(v).toLocaleString("de-DE", { minimumFractionDigits: d, maximumFractionDigits: d });
function dur(min) {
  if (min < 1) return "< 1 min";
  const h = Math.floor(min / 60), m = Math.round(min % 60);
  return h ? `${h} h ${String(m).padStart(2, "0")} min` : `${m} min`;
}

const FMT = {
  V: (v) => de(v, 2) + " V",
  A: (v) => (v >= 0 ? "+" : "") + de(v, 3) + " A",
  W: (v) => de(v, 1) + " W",
  N: (v) => de(v, 1) + " N",
  mm: (v) => de(v, 2) + " mm",
  ml: (v) => de(v, 2) + " ml",
  g: (v) => de(v, 1) + " g",
  pct: (v) => de(v, 1) + " %",
  msec: (v) => v + " ms",
  rate: (v) => de(v, 2) + " ml/h",
  dur: (v) => (v > 0 ? dur(v / 60) : "–"),
  onoff: (v) => (v ? "an" : "aus"),
  state: (v) => STATE_DE[v] || v,
  alarm: (v) => (v ? `<span class="alarm-text">${v}</span>` : "–"),
  content: (v) => (v < 0 ? "unbekannt (Leerposition fehlt)" : de(v, 2) + " ml"),
  pico: (v) => ({ off: "aus", run: "läuft", hung: "hängt", bootloader: "Bootloader (USB-Laufwerk)" }[v] || v),
  battery: (f) => {
    const pct = f.percent >= 0 ? f.percent + " %" : "–";
    const lvl = f.level !== "ok" ? `, <span class="warn-text">${f.level}</span>` : "";
    const rt = !f.mains && f.runtimeMin > 0 ? `, reicht ${dur(f.runtimeMin)}` : "";
    return `${pct} (${f.mains ? "Netz, " + f.charge : "Akkubetrieb"}${lvl}${rt}), Kapazität ${f.capacity} mAh`;
  },
  cal: (f) => `Kraftsensor ${f.forceCalibrated ? "✓" : "<span class='warn-text'>✗</span>"}, ` +
    `Leerposition ${f.emptyCalibrated ? "✓" : "<span class='warn-text'>✗</span>"}`,
  latch: (p) => (p.alarmSounding ? "<span class='alarm-text'>TÖNT</span>" : p.alarmArmed ? "scharf" : "aus") +
    (p.latchBroken ? " (defekt)" : ""),
  plunger: (w) => (w.inserted ? de(w.plungerMm, 2) + " mm" + (w.gripped ? " (gegriffen)" : "") : "keine Spritze"),
  arms: (w) => `${w.servoFront}° / ${w.servoRear}°`,
};

function render(s) {
  document.querySelectorAll("[data-show]").forEach((el) => {
    const v = path(s, el.dataset.show);
    if (v === undefined) { el.textContent = "–"; return; }
    const f = FMT[el.dataset.fmt];
    if (f) el.innerHTML = f(v);
    else el.textContent = typeof v === "boolean" ? (v ? "ja" : "nein") : v;
  });
  document.querySelectorAll("[data-get]").forEach((el) => {
    if (el === document.activeElement) return;
    const v = path(s, el.dataset.get);
    if (v === undefined) return;
    if (el.type === "checkbox") {
      let on = el.dataset.test === "gt0.5" ? v > 0.5 : !!v;
      if (el.dataset.invert) on = !on;
      el.checked = on;
    } else if (String(el.value) !== String(v)) {
      el.value = el.tagName === "SELECT" ? String(Math.round(v)) : (typeof v === "number" ? Math.round(v * 100) / 100 : v);
    }
  });
  document.getElementById("fwOff").textContent = s.fw ? "" : "Die Firmware läuft gerade nicht (Pico aus, hängt oder im Bootloader).";
}

async function stateLoop() {
  try {
    const r = await fetch("/state");
    const j = await r.json();
    state = j.sim;
    render(state);
    const run = j.run;
    document.querySelectorAll("[data-speed]").forEach((b) => {
      const v = b.dataset.speed;
      b.classList.toggle("on", v === "pause" ? run.paused : !run.paused && Number(v) === run.speed);
    });
    document.getElementById("effSpeed").textContent = run.paused ? "angehalten" : `${de(run.effective, 1)}×`;
  } catch (e) {}
  setTimeout(stateLoop, 250);
}

// --- Log --------------------------------------------------------------------------------------

let logSince = 0;
const logEl = document.getElementById("log"), logFilter = document.getElementById("logFilter");
const logLines = [];
function renderLog() {
  const f = logFilter.value.toLowerCase();
  logEl.textContent = (f ? logLines.filter((l) => l.toLowerCase().includes(f)) : logLines).join("\n");
  if (document.getElementById("logFollow").checked) logEl.scrollTop = logEl.scrollHeight;
}
logFilter.addEventListener("input", renderLog);
document.getElementById("logClear").addEventListener("click", () => { logLines.length = 0; renderLog(); });

async function logLoop() {
  try {
    const r = await fetch("/log?since=" + logSince);
    const j = await r.json();
    logSince = j.total;
    if (j.lines.length) {
      logLines.push(...j.lines.filter((l) => !l.includes("alive:")));
      if (logLines.length > 3000) logLines.splice(0, logLines.length - 3000);
      renderLog();
    }
  } catch (e) {}
  setTimeout(logLoop, 700);
}

frameLoop();
stateLoop();
logLoop();
