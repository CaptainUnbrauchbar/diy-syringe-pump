// world.dll of the interactive simulator: the simulated carrier v2 (stubs and device models of
// tools/ui_preview) for a whole session, and the Pico around the firmware. The firmware is fw.dll;
// a reboot of the Pico (watchdog, power cycle, software reset) unloads it and loads it again, so every
// global object starts fresh while the world (FRAM, flash, expander, battery, mechanics) carries on,
// as on the real board. simulator.py drives it through the C API below (ctypes).
#include <Arduino.h>
#include <stdio.h>
#include <string>
#include "Config.h"
#include "Pins.h"
#include "dll_loader.h"
#include "fake_hw.h"
#include "fake_i2c.h"
#include "fake_power.h"
#include "sim.h"

#define API extern "C" __declspec(dllexport)

namespace {

constexpr int FRAME_W = cfg::DISPLAY_NATIVE_H, FRAME_H = cfg::DISPLAY_NATIVE_W;  // landscape (Config.h DISPLAY_PANEL)
constexpr int KEY_POWER = 7;  // after the seven Key values: the power key at J_PWR1
constexpr float DEFAULT_ML_PER_CM = 50.0f / 8.08f;  // the 50 ml syringe of the firmware defaults

enum class Pico : uint8_t { Off, Running, Hung, Bootloader };

struct Firmware {
  void* dll = nullptr;
  void (*begin)() = nullptr;
  void (*loop)() = nullptr;
  void (*detach)() = nullptr;
  int (*status)(char*, int) = nullptr;
  int (*action)(const char*) = nullptr;
};

Firmware g_fw;
std::string g_fwPath;
std::string g_error;
Pico g_pico = Pico::Off;
int g_reason = RP2040::PWRON_RESET;
uint32_t g_boots = 0;
uint32_t g_reboots = 0;      // rp2040.reboot() calls seen
uint32_t g_bootloaders = 0;  // rp2040.rebootToBootloader() calls seen
uint64_t g_serialCursor = 0;
double g_scaleTareMm = 0.0;  // plunger position at the last tare of the scale (volume calibration)
bool g_scaleTared = false;
float g_trueMlPerCm = DEFAULT_ML_PER_CM;

const char* reasonName(int r) {
  switch (r) {
    case RP2040::PWRON_RESET: return "Einschalten";
    case RP2040::RUN_PIN_RESET: return "RUN (externer Watchdog)";
    case RP2040::SOFT_RESET: return "Software";
    case RP2040::WDT_RESET: return "interner Watchdog";
    default: return "?";
  }
}

const char* picoName(Pico p) {
  switch (p) {
    case Pico::Off: return "off";
    case Pico::Running: return "run";
    case Pico::Hung: return "hung";
    case Pico::Bootloader: return "bootloader";
  }
  return "?";
}

const char* chargerName(simpower::Charger c) {
  switch (c) {
    case simpower::Charger::Sleep: return "aus";
    case simpower::Charger::Charging: return "lädt";
    case simpower::Charger::Done: return "voll";
    case simpower::Charger::Fault: return "Fehler (STAT blinkt)";
  }
  return "?";
}

// --- Firmware module -------------------------------------------------------------------------

template <class F> bool symbol(F& f, const char* name) {
  f = reinterpret_cast<F>(dllSymbol(g_fw.dll, name));
  return f != nullptr;
}

bool loadFirmware() {
  g_fw.dll = dllLoad(g_fwPath.c_str());
  if (!g_fw.dll) {
    g_error = dllError();
    return false;
  }
  if (!symbol(g_fw.begin, "fw_begin") || !symbol(g_fw.loop, "fw_loop") || !symbol(g_fw.detach, "fw_detach") ||
      !symbol(g_fw.status, "fw_status") || !symbol(g_fw.action, "fw_action")) {
    g_error = "fw.dll: entry points missing";
    dllFree(g_fw.dll);
    g_fw = Firmware();
    return false;
  }
  return true;
}

// The Pico stops: its memory is gone. Nothing of the firmware may stay referenced by the world
// (step timer, interrupts, the servo and settings pointers of the clamp model).
void unloadFirmware() {
  if (!g_fw.dll) return;
  g_fw.detach();
  simpower::onOutput(pins::BUZZER, 0);
  sim::clearTimers();
  sim::resetGpio();
  sim::watchdogStop();
  dllFree(g_fw.dll);
  g_fw = Firmware();
}

void halt(Pico next) {
  unloadFirmware();
  g_pico = next;
}

// A power cycle of the 3.3 V devices without a visible supply loss (the "cold start" button): the
// expander and the INA226 at their power-on state, the TMC2209 reset; the FRAM keeps its content.
void devicesPowerOn() {
  const bool diodes = simi2c::expander().panelDiodes;
  simi2c::expander() = simi2c::Expander();
  simi2c::expander().panelDiodes = diodes;
  simi2c::inaPowerOnReset();
  simworld::resetDriver();
}

void boot(int reason) {
  unloadFirmware();
  if (reason == RP2040::PWRON_RESET) sim::powerOnReset();  // clears the watchdog scratch registers
  sim::setResetReason(reason);
  g_reason = reason;
  g_boots++;
  g_reboots = sim::rebootRequests();
  g_bootloaders = rp2040.bootloaderRequests;
  if (!loadFirmware()) {
    g_pico = Pico::Off;
    return;
  }
  g_pico = Pico::Running;
  g_fw.begin();
}

// One pass: the world moves on by sliceMs, then the Pico does what the board lets it do.
void step(uint32_t sliceMs) {
  simworld::tick();
  sim::advance(sliceMs);
  if (!simpower::boardPowered()) {  // neither +5 V nor USB
    if (g_pico != Pico::Off) halt(Pico::Off);
    return;
  }
  if (g_pico == Pico::Off) {  // power back: a cold start
    boot(RP2040::PWRON_RESET);
    return;
  }
  if (simpower::takeRunReset()) {  // the STWD100 pulled RUN
    boot(RP2040::RUN_PIN_RESET);
    return;
  }
  if (g_pico == Pico::Bootloader) return;
  if (sim::rebootRequests() != g_reboots) {
    boot(RP2040::SOFT_RESET);
    return;
  }
  if (rp2040.bootloaderRequests != g_bootloaders) {  // the USB drive RP2350 appears
    halt(Pico::Bootloader);
    return;
  }
  const uint32_t wdt = sim::watchdogTimeoutMs();
  if (wdt && sim::now() - sim::lastWatchdogFeedMs() > wdt) {
    boot(RP2040::WDT_RESET);
    return;
  }
  if (g_pico == Pico::Hung) return;  // the main loop hangs; the step timer IRQ goes on
  g_fw.loop();
}

// --- JSON ------------------------------------------------------------------------------------

struct Json {
  std::string s = "{";
  void next() {
    if (s.back() != '{') s += ',';
  }
  void key(const char* k) {
    next();
    s += '"';
    s += k;
    s += "\":";
  }
  void num(const char* k, double v, int decimals = 3) {
    char b[48];
    snprintf(b, sizeof b, "%.*f", decimals, v);
    key(k);
    s += b;
  }
  void integer(const char* k, long long v) {
    key(k);
    s += std::to_string(v);
  }
  void flag(const char* k, bool v) {
    key(k);
    s += v ? "true" : "false";
  }
  void str(const char* k, const char* v) {
    key(k);
    s += '"';
    for (const char* p = v; *p; p++) {
      if (*p == '"' || *p == '\\') s += '\\';
      if (static_cast<unsigned char>(*p) >= 0x20) s += *p;
    }
    s += '"';
  }
  void raw(const char* k, const std::string& json) {
    key(k);
    s += json;
  }
  std::string done() { return s + "}"; }
};

std::string powerJson() {
  const simpower::Power& p = simpower::power();
  Json j;
  j.num("adapterV", p.adapterV, 1);
  j.flag("usb", p.usb);
  j.flag("battery", p.batteryConnected);
  j.num("soc", p.socPct, 2);
  j.num("capacity", p.capacityMah, 0);
  j.num("packV", simpower::batPosV(), 3);
  j.num("currentA", p.batteryA, 3);
  j.str("charger", chargerName(p.charger));
  j.flag("ltcOn", p.on);
  j.flag("fiveVolt", p.fiveVolt);
  j.flag("wdtEnabled", p.wdtEnabled);
  j.flag("wdtJumper", p.wdtJumper);
  j.integer("wdtTimeout", p.wdtTimeoutMs);
  j.flag("autoOn", p.autoOn);
  j.flag("alarmArmed", p.alarmArmed);
  j.flag("latchBroken", p.latchBroken);
  j.num("capV", p.capV, 2);
  j.flag("alarmSounding", simpower::alarmSounding());
  j.flag("chargerFault", p.chargerFault);
  j.flag("fuse", p.fuseBlown);
  j.flag("bms", p.bmsTripped);
  j.num("load", p.baseLoadW, 1);
  j.integer("runResets", p.runResets);
  return j.done();
}

double scaleGrams() {
  if (!g_scaleTared) return 0.0;
  return (g_scaleTareMm - simworld::world().plungerMm) / 10.0 * g_trueMlPerCm;  // water: 1 g per ml
}

std::string worldJson() {
  const simworld::World& w = simworld::world();
  Json j;
  j.num("headMm", simworld::headMm(), 2);
  j.num("plungerMm", w.plungerMm, 2);
  j.num("emptyMm", w.emptyMm, 1);
  j.num("contentMl", simworld::contentMm() / 10.0 * g_trueMlPerCm, 2);
  j.flag("inserted", w.inserted);
  j.flag("gripped", w.gripped);
  j.flag("blocked", w.blocked);
  j.num("extraForceN", w.extraForceN, 1);
  j.num("forkLoadN", w.forkLoadN, 2);
  j.num("frictionN", w.frictionN, 1);
  j.num("forceN", simworld::forceN(), 2);
  j.num("servoFront", w.servoDeg[0], 0);
  j.num("servoRear", w.servoDeg[1], 0);
  j.flag("motorOn", w.enabled);
  j.flag("driverConnected", w.driverConnected);
  j.flag("driverError", w.driverError);
  j.flag("driverOvertemp", w.driverOvertemp);
  j.flag("driverShort", w.driverShort);
  j.flag("driverWarm", w.driverWarm);
  j.flag("motorReversed", w.motorReversed);
  j.flag("stalled", w.driveStalled);
  j.flag("sensorOffline", w.sensorOffline);
  j.flag("sensorStuck", w.sensorStuckLow);
  j.flag("sensorSaturated", w.sensorSaturated);
  j.num("hxRate", w.hxRateHz, 0);
  j.num("aspiratedMm", w.aspiratedMm, 2);
  j.num("scaleG", scaleGrams(), 2);
  j.num("trueMlPerCm", g_trueMlPerCm, 3);
  j.flag("panelDiodes", simi2c::expander().panelDiodes);
  j.integer("shorts", simi2c::expander().shorts);
  return j.done();
}

void setFlag(bool& f, double v) {
  simpower::update();
  f = v != 0.0;
  simpower::update();
}

}  // namespace

// --- C API -----------------------------------------------------------------------------------

// A new world: the board switched on, adapter plugged (15 V), battery at 60 %, no syringe, the head
// somewhere in the middle; then the firmware boots cold (with the adapter: the charge display).
API int sim_init(const char* fwPath, const char* memoryPath);
API int sim_memory(const char* path, int save);

API int sim_init(const char* fwPath, const char* memoryPath) {
  g_fwPath = fwPath;
  sim::setSerialEcho(false);
  for (uint8_t k = 0; k < KEY_COUNT; k++) sim::keyUp(static_cast<Key>(k));
  sim::setPin(pins::START_STOP, HIGH);
  sim::setSupplyVolts(12.1f);
  simworld::reset();
  simpower::setAdapter(15.0f);
  simpower::power().socPct = 60.0;
  simworld::world().hxRateHz = 10.0f;  // RATE jumper as the firmware default (10 Hz)
  if (memoryPath && *memoryPath) sim_memory(memoryPath, 0);  // a pump used before
  boot(RP2040::PWRON_RESET);
  return g_pico == Pico::Running ? 1 : 0;
}

API void sim_run(uint32_t ms, uint32_t sliceMs) {
  if (sliceMs == 0) sliceMs = 2;
  for (uint32_t t = 0; t < ms; t += sliceMs) step(sliceMs < ms - t ? sliceMs : ms - t);
}

API uint32_t sim_frame(uint16_t* out) {
  const uint16_t* f = sim::frame();
  if (!f) return 0;
  memcpy(out, f, FRAME_W * FRAME_H * 2);
  return sim::framesPushed();
}

// Fast-changing values for every frame poll: frames, Pico state, buzzer on, buzzer pulses, green LED,
// red LED, power-fail alarm sounding, simulated seconds, last buzzer pulse length in ms.
API void sim_fast(uint32_t* out) {
  out[0] = sim::framesPushed();
  out[1] = static_cast<uint32_t>(g_pico);
  out[2] = simpower::power().buzzerOn ? 1 : 0;
  out[3] = simpower::power().buzzerPulses;
  // The simulated panel is wired like the real one (cfg::LED_COLORS_SWAPPED).
  const uint32_t gp1Led = sim::outputLevel(pins::LED_GREEN) ? 1 : 0;
  const uint32_t xpLed = simi2c::redLedOn() ? 1 : 0;
  out[4] = cfg::LED_COLORS_SWAPPED ? xpLed : gp1Led;
  out[5] = cfg::LED_COLORS_SWAPPED ? gp1Led : xpLed;
  out[6] = simpower::alarmSounding() ? 1 : 0;
  out[7] = sim::now() / 1000;
  out[8] = simpower::power().buzzerLastLenMs;
  out[9] = static_cast<uint32_t>(simpower::power().buzzerChime);
}

API int sim_status(char* out, int max) {
  Json j;
  j.integer("t", sim::now());
  j.str("pico", picoName(g_pico));
  j.str("reason", reasonName(g_reason));
  j.integer("boots", g_boots);
  j.str("error", g_error.c_str());
  j.flag("internalWdt", sim::watchdogTimeoutMs() != 0);
  j.integer("keys", [] {
    int m = 0;
    for (uint8_t k = 0; k < KEY_COUNT; k++)
      if (sim::keyIsDown(static_cast<Key>(k))) m |= 1 << k;
    return m;
  }());
  j.flag("expanderAbsent", sim::i2cAbsent(simi2c::ADDR_EXPANDER));
  j.flag("inaAbsent", sim::i2cAbsent(simi2c::ADDR_INA));
  j.flag("framAbsent", sim::i2cAbsent(simi2c::ADDR_FRAM));
  j.flag("i2cStuck", sim::i2cStuck());
  j.flag("hung", g_pico == Pico::Hung);
  j.raw("power", powerJson());
  j.raw("world", worldJson());
  if (g_fw.dll && g_pico == Pico::Running) {
    static char fw[2048];
    if (g_fw.status(fw, sizeof fw) > 0) j.raw("fw", fw);
  }
  const std::string s = j.done();
  if (static_cast<int>(s.size()) + 1 > max) return -1;
  memcpy(out, s.c_str(), s.size() + 1);
  return static_cast<int>(s.size());
}

// Keys 0..6 = Key (Up, Down, Left, Right, Ok, Syringe, StartStop), 7 = power key.
API void sim_key(int key, int down) {
  if (key == KEY_POWER) {
    simpower::setPowerKey(down != 0);
    return;
  }
  if (key < 0 || key >= KEY_COUNT) return;
  if (down) sim::keyDown(static_cast<Key>(key));
  else sim::keyUp(static_cast<Key>(key));
}

// Changes of the world by name; returns 0 for an unknown name.
API int sim_set(const char* name, double v) {
  const std::string n = name;
  simpower::Power& p = simpower::power();
  simworld::World& w = simworld::world();
  // --- Power ---
  if (n == "adapter") simpower::setAdapter(static_cast<float>(v));
  else if (n == "usb") simpower::setUsb(v != 0.0);
  else if (n == "battery") simpower::setBatteryConnected(v != 0.0);
  else if (n == "soc") p.socPct = v < 0 ? 0 : v > 100 ? 100 : v;
  else if (n == "capacity") p.capacityMah = v < 100 ? 100 : v;
  else if (n == "load") p.baseLoadW = v;
  else if (n == "chargerFault") setFlag(p.chargerFault, v);
  else if (n == "fuse") setFlag(p.fuseBlown, v);
  else if (n == "bms") setFlag(p.bmsTripped, v);
  else if (n == "autoOn") p.autoOn = v != 0.0;
  else if (n == "wdtJumper") p.wdtJumper = v != 0.0;
  else if (n == "wdtTimeout") p.wdtTimeoutMs = static_cast<uint32_t>(v);
  else if (n == "latchBroken") p.latchBroken = v != 0.0;
  // --- Syringe and mechanics ---
  else if (n == "insert") simworld::insertSyringe(w.emptyMm + v, w.emptyMm);  // v = content in mm of travel
  else if (n == "insertMl") simworld::insertSyringe(w.emptyMm + v / g_trueMlPerCm * 10.0, w.emptyMm);
  else if (n == "remove") simworld::removeSyringe();
  else if (n == "flange") {
    w.inserted = v != 0.0;
    simworld::syncPins();
  } else if (n == "blocked") w.blocked = v != 0.0;
  else if (n == "extraForce") w.extraForceN = v;
  else if (n == "forkLoadG") w.forkLoadN = v * 0.00980665;
  else if (n == "friction") w.frictionN = v;
  else if (n == "scaleTare") {
    g_scaleTareMm = w.plungerMm;
    g_scaleTared = true;
  } else if (n == "trueMlPerCm") g_trueMlPerCm = static_cast<float>(v);
  // --- Faults ---
  else if (n == "sensorOffline") w.sensorOffline = v != 0.0;
  else if (n == "sensorStuck") w.sensorStuckLow = v != 0.0;
  else if (n == "sensorSaturated") w.sensorSaturated = v != 0.0;
  else if (n == "hxRate") w.hxRateHz = static_cast<float>(v);
  else if (n == "driverConnected") w.driverConnected = v != 0.0;
  else if (n == "driverError") w.driverError = v != 0.0;
  else if (n == "driverOvertemp") w.driverOvertemp = v != 0.0;
  else if (n == "driverShort") w.driverShort = v != 0.0;
  else if (n == "driverWarm") w.driverWarm = v != 0.0;
  else if (n == "driverReset") simworld::resetDriver();
  else if (n == "motorReversed") w.motorReversed = v != 0.0;
  else if (n == "stalled") w.driveStalled = v != 0.0;
  else if (n == "expanderAbsent") sim::i2cSetAbsent(simi2c::ADDR_EXPANDER, v != 0.0);
  else if (n == "inaAbsent") sim::i2cSetAbsent(simi2c::ADDR_INA, v != 0.0);
  else if (n == "framAbsent") sim::i2cSetAbsent(simi2c::ADDR_FRAM, v != 0.0);
  else if (n == "i2cStuck") sim::i2cSetStuck(v != 0.0);
  else if (n == "inaReset") simi2c::inaPowerOnReset();
  else if (n == "panelDiodes") simi2c::expander().panelDiodes = v != 0.0;
  // --- Pico ---
  else if (n == "hang") {
    if (g_pico == Pico::Running) g_pico = Pico::Hung;
  } else if (n == "runReset") {
    if (simpower::boardPowered()) boot(RP2040::RUN_PIN_RESET);
  } else if (n == "coldStart") {
    if (!simpower::boardPowered()) return 1;
    devicesPowerOn();
    boot(RP2040::PWRON_RESET);
  } else if (n == "bootloaderDone") {
    if (g_pico == Pico::Bootloader) boot(RP2040::SOFT_RESET);  // the new .uf2 was copied
  } else if (n == "eraseMemory") {
    simi2c::framErase();
    sim::eepromErase();
    if (!simpower::boardPowered()) return 1;
    devicesPowerOn();
    boot(RP2040::PWRON_RESET);
  } else {
    return 0;
  }
  simworld::syncPins();
  return 1;
}

// Actions inside the firmware (fw_action), e.g. "calibrate". 0 = not running or unknown.
API int sim_fw_action(const char* name) {
  if (!g_fw.dll || g_pico != Pico::Running) return 0;
  return g_fw.action(name);
}

// New serial output of the firmware since the last call.
API int sim_serial(char* out, int max) {
  return static_cast<int>(sim::serialRead(g_serialCursor, out, static_cast<size_t>(max)));
}

// The non-volatile memory of the pump (FRAM 8 KB, flash settings 4 KB) to or from a file, so settings,
// calibration and the event log survive a restart of the simulator.
API int sim_memory(const char* path, int save) {
  FILE* f = fopen(path, save ? "wb" : "rb");
  if (!f) return 0;
  const char magic[4] = {'P', 'S', 'M', '1'};
  bool ok;
  if (save) {
    ok = fwrite(magic, 1, 4, f) == 4 && fwrite(simi2c::fram(), 1, simi2c::FRAM_SIZE, f) == simi2c::FRAM_SIZE &&
         fwrite(sim::eepromData(), 1, 4096, f) == 4096;
  } else {
    char m[4];
    static uint8_t fram[simi2c::FRAM_SIZE], flash[4096];
    ok = fread(m, 1, 4, f) == 4 && memcmp(m, magic, 4) == 0 && fread(fram, 1, sizeof fram, f) == sizeof fram &&
         fread(flash, 1, sizeof flash, f) == sizeof flash;
    if (ok) {
      memcpy(simi2c::fram(), fram, sizeof fram);
      memcpy(sim::eepromData(), flash, sizeof flash);
    }
  }
  fclose(f);
  return ok ? 1 : 0;
}
