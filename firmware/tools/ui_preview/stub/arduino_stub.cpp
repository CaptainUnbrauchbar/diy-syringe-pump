// Simulated board behind the Arduino stubs: clock and repeating timers, pin levels, key matrix,
// interrupts, ADC, EEPROM storage, watchdog scratch registers and the display frame capture.
// Hooks for the harness are declared in sim.h.
#include <Arduino.h>
#include <EEPROM.h>
#include <SPI.h>
#include <Adafruit_ST7789.h>
#include <hardware/flash.h>
#include <hardware/structs/watchdog.h>
#include <pico/time.h>
#include <algorithm>
#include <string.h>
#include <string>
#include <vector>
#include "Pins.h"
#include "Config.h"
#include "sim.h"

RP2040Stub rp2040;
SerialStub Serial, Serial1, Serial2;
EEPROMStub EEPROM;
SPIClass SPI, SPI1;

namespace {

constexpr int PIN_SLOTS = 80;  // GP0..GP29 plus LED_BUILTIN (64)

uint64_t g_us = 1000000;  // 64-bit simulated microseconds, starts at 1 s
int g_mode[PIN_SLOTS];
int g_out[PIN_SLOTS] = {};
int g_level[PIN_SLOTS];
int g_analog[PIN_SLOTS];
bool g_inputEnabled[PIN_SLOTS];
bool g_adcInit[PIN_SLOTS];  // the core ran adc_gpio_init() for this pin (first analogRead())
uint64_t g_adcInitUs[PIN_SLOTS];  // ... at this time (the pad pull-down off from then on)
void (*g_isr[PIN_SLOTS])() = {};
int g_isrMode[PIN_SLOTS] = {};
bool g_init = false;
bool g_keyDown[KEY_COUNT] = {};
float g_supplyV = 12.1f;
const uint16_t* g_frame = nullptr;
uint32_t g_frames = 0;
std::string g_outDir = ".";
bool g_echo = false;
uint32_t g_wdtFeeds = 0;
uint32_t g_wdtMs = 0, g_wdtLastFeed = 0;
uint32_t g_reboots = 0;
std::string g_log;          // newest serial output, at most LOG_KEEP bytes
uint64_t g_logTotal = 0;    // bytes written since the start
constexpr size_t LOG_KEEP = 65536;
uint32_t g_commits = 0;
uint32_t g_pwmFreq = 2700;
int g_resetReason = RP2040::PWRON_RESET;
watchdog_hw_t g_watchdog = {};

void (*g_outputHook)(uint8_t, int) = nullptr;
int (*g_inputHook)(uint8_t) = nullptr;
void (*g_timerAddHook)(repeating_timer*) = nullptr;
void (*g_supplyHook)(float) = nullptr;
int (*g_analogHook)(uint8_t) = nullptr;

struct SimTimer {
  repeating_timer_t* t;
  uint64_t due;
};
std::vector<SimTimer> g_timers;

void initPins() {
  if (g_init) return;
  g_init = true;
  for (int i = 0; i < PIN_SLOTS; i++) {
    g_mode[i] = -1;
    g_level[i] = HIGH;
    g_analog[i] = -1;
    g_inputEnabled[i] = true;
    g_adcInit[i] = false;
    g_adcInitUs[i] = 0;
  }
}

bool validPin(int p) { return p >= 0 && p < PIN_SLOTS; }

int levelOf(int pin) {
  initPins();
  return validPin(pin) ? g_level[pin] : HIGH;
}

void setLevel(int pin, int level) {
  initPins();
  if (!validPin(pin)) return;
  const int old = g_level[pin];
  g_level[pin] = level;
  if (old == level || !g_isr[pin]) return;
  const int mode = g_isrMode[pin];
  const bool fire = mode == CHANGE || (mode == FALLING && level == LOW) || (mode == RISING && level == HIGH);
  if (fire) g_isr[pin]();
}

int findTimer(const repeating_timer_t* t) {
  for (size_t i = 0; i < g_timers.size(); i++) {
    if (g_timers[i].t == t) return static_cast<int>(i);
  }
  return -1;
}

uint64_t stepOf(int64_t d) { return d < 0 ? static_cast<uint64_t>(-d) : d > 0 ? static_cast<uint64_t>(d) : 1u; }

// Moves the clock to end; every timer due on the way runs at its own time (in time order), like
// the alarm IRQ that interrupts the main loop.
void runUntil(uint64_t end) {
  for (;;) {
    int best = -1;
    for (size_t i = 0; i < g_timers.size(); i++) {
      if (g_timers[i].due <= end && (best < 0 || g_timers[i].due < g_timers[best].due)) best = static_cast<int>(i);
    }
    if (best < 0) break;
    const SimTimer st = g_timers[best];
    if (st.due > g_us) g_us = st.due;
    const bool again = st.t->callback(st.t);
    const int idx = findTimer(st.t);
    if (idx < 0) continue;  // cancelled inside the callback
    if (!again) {
      g_timers.erase(g_timers.begin() + idx);
      continue;
    }
    const int64_t d = st.t->delay_us;
    g_timers[idx].due = (d < 0 ? st.due : g_us) + stepOf(d);
  }
  if (end > g_us) g_us = end;
}

}  // namespace

// --- pico SDK time ---------------------------------------------------------------------------

bool add_repeating_timer_us(int64_t delay_us, repeating_timer_callback_t callback, void* user_data,
                            repeating_timer_t* out) {
  if (!out || !callback) return false;
  out->delay_us = delay_us;
  out->user_data = user_data;
  out->callback = callback;
  const int idx = findTimer(out);
  if (idx >= 0) g_timers.erase(g_timers.begin() + idx);
  g_timers.push_back({out, g_us + stepOf(delay_us)});
  if (g_timerAddHook) g_timerAddHook(out);
  return true;
}

bool cancel_repeating_timer(repeating_timer_t* timer) {
  const int idx = findTimer(timer);
  if (idx < 0) return false;
  g_timers.erase(g_timers.begin() + idx);
  return true;
}

uint64_t time_us_64() { return g_us; }

watchdog_hw_t* simWatchdogHw() { return &g_watchdog; }

// --- Arduino API ---------------------------------------------------------------------------

uint32_t millis() { return static_cast<uint32_t>(g_us / 1000u); }
uint32_t micros() { return static_cast<uint32_t>(g_us); }
void delay(uint32_t ms) { runUntil(g_us + static_cast<uint64_t>(ms) * 1000u); }
void delayMicroseconds(uint32_t us) { runUntil(g_us + us); }
void yield() {}
void pinMode(uint8_t p, uint8_t m) {
  initPins();
  if (!validPin(p)) return;
  g_mode[p] = m;
  g_inputEnabled[p] = true;  // the core's pinMode() enables the input buffer
}
void digitalWrite(uint8_t p, uint8_t v) {
  initPins();
  if (!validPin(p)) return;
  g_out[p] = v;
  if (g_outputHook) g_outputHook(p, v);
}
void analogWrite(uint8_t p, int v) {
  initPins();
  if (validPin(p)) g_out[p] = v;
  if (g_outputHook) g_outputHook(p, v ? HIGH : LOW);
}
void analogReadResolution(int) {}
void analogWriteRange(uint32_t) {}
void analogWriteFreq(uint32_t f) { g_pwmFreq = f; }
float analogReadTemp(float) { return 31.4f; }
void attachInterrupt(int p, void (*isr)(), int mode) {
  initPins();
  if (!validPin(p)) return;
  g_isr[p] = isr;
  g_isrMode[p] = mode;
}
void detachInterrupt(int p) {
  if (validPin(p)) g_isr[p] = nullptr;
}
long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
long random(long mx) { return mx > 0 ? static_cast<long>((millis() * 2654435761u) % static_cast<uint32_t>(mx)) : 0; }
long random(long mn, long mx) { return mn + random(mx - mn); }

int digitalRead(uint8_t p) {
  initPins();
  if (g_inputHook) {
    const int v = g_inputHook(p);
    if (v >= 0) return v;
  }
  return levelOf(p);
}

int analogRead(uint8_t p) {
  initPins();
  // arduino-pico: the first analogRead() of a pin runs adc_gpio_init() (input buffer off). A later
  // pinMode() switches the buffer on again and analogRead() does not repeat the init (erratum E9).
  if (p >= 26 && p <= 29 && !g_adcInit[p]) {
    g_adcInit[p] = true;
    g_adcInitUs[p] = g_us;
    g_inputEnabled[p] = false;
  }
  if (validPin(p) && g_analog[p] >= 0) return g_analog[p];
  if (g_analogHook) {
    const int v = g_analogHook(p);
    if (v >= 0) return v;
  }
  return 0;
}

// --- pico SDK GPIO and ADC (stub/hardware/gpio.h, stub/hardware/adc.h) ------------------------

namespace {
uint8_t g_adcInput = 0;
}

void gpio_set_input_enabled(uint8_t pin, bool enabled) {
  initPins();
  if (validPin(pin)) g_inputEnabled[pin] = enabled;
}
void gpio_disable_pulls(uint8_t) {}
void adc_init() {}
void adc_gpio_init(uint8_t pin) {
  initPins();
  if (!validPin(pin)) return;
  g_mode[pin] = -1;  // GPIO_FUNC_NULL
  g_inputEnabled[pin] = false;
  if (!g_adcInit[pin]) {
    g_adcInit[pin] = true;
    g_adcInitUs[pin] = g_us;
  }
}
void adc_select_input(uint8_t input) { g_adcInput = input; }
uint16_t adc_read() { return static_cast<uint16_t>(analogRead(static_cast<uint8_t>(26 + g_adcInput))); }

void RP2040Stub::wdt_begin(uint32_t ms) {
  g_wdtMs = ms;
  g_wdtLastFeed = millis();
}
void RP2040Stub::wdt_reset() {
  g_wdtFeeds++;
  g_wdtLastFeed = millis();
}
void RP2040Stub::reboot() { g_reboots++; }
RP2040Stub::resetReason_t RP2040Stub::getResetReason() { return static_cast<resetReason_t>(g_resetReason); }

bool simSerialEcho() { return g_echo; }
void simSerialOut(const char* text) {
  if (g_echo) ::printf("%s", text);
  const size_t n = strlen(text);
  g_log.append(text, n);
  g_logTotal += n;
  if (g_log.size() > LOG_KEEP + LOG_KEEP / 4) g_log.erase(0, g_log.size() - LOG_KEEP);
}
void SerialStub::println(const char* s) {
  simSerialOut(s);
  simSerialOut("\n");
}
void SerialStub::print(const char* s) { simSerialOut(s); }
size_t SerialStub::write(const uint8_t* b, size_t n) {
  const std::string s(reinterpret_cast<const char*>(b), n);
  simSerialOut(s.c_str());
  return n;
}

namespace {
std::string g_serialIn;  // typed into the serial monitor (sim::serialInput), read by Serial only
size_t g_serialInPos = 0;
}  // namespace
int SerialStub::available() {
  return this == &Serial ? static_cast<int>(g_serialIn.size() - g_serialInPos) : 0;
}
int SerialStub::read() {
  if (this != &Serial || g_serialInPos >= g_serialIn.size()) return -1;
  return static_cast<unsigned char>(g_serialIn[g_serialInPos++]);
}

// --- Flash: the region of the diagnostic log (stub/hardware/flash.h) -----------------------------

namespace {
std::vector<uint8_t> g_logFlash(1u << 20, 0xFF);
uint32_t g_flashPrograms = 0, g_flashErases = 0, g_flashCut = 0;
}  // namespace
uint8_t* simLogFlashRegion() { return g_logFlash.data(); }
uint32_t simLogFlashSize() { return static_cast<uint32_t>(g_logFlash.size()); }
void flash_range_erase(uint32_t off, size_t count) {
  if (off + count > g_logFlash.size()) return;
  memset(&g_logFlash[off], 0xFF, count);
  g_flashErases++;
}
void flash_range_program(uint32_t off, const uint8_t* data, size_t count) {
  if (off + count > g_logFlash.size()) return;
  g_flashPrograms++;
  size_t from = 0, to = count;
  if (g_flashCut) {  // a power loss while programming: only the first bytes of the new data land
    while (from < count && data[from] == 0xFF) from++;
    to = from + g_flashCut < count ? from + g_flashCut : count;
    g_flashCut = 0;
  }
  for (size_t i = from; i < to; i++) g_logFlash[off + i] &= data[i];  // NOR: bits only go to 0
}

// --- Library stubs -------------------------------------------------------------------------

// The panel keeps its own picture: a window lands at its rows. A push (full frame in bands or the
// status bar alone) starts at row 0 and counts once.
void Adafruit_ST7789::drawRGBBitmap(int16_t x, int16_t y, uint16_t* b, int16_t w, int16_t h) {
  constexpr int16_t PW = cfg::DISPLAY_NATIVE_H, PH = cfg::DISPLAY_NATIVE_W;  // landscape
  static uint16_t panel[PW * PH];
  for (int16_t r = 0; r < h; r++) {
    const int16_t py = static_cast<int16_t>(y + r);
    if (py < 0 || py >= PH) continue;
    for (int16_t c = 0; c < w; c++) {
      const int16_t px = static_cast<int16_t>(x + c);
      if (px >= 0 && px < PW) panel[py * PW + px] = b[r * w + c];
    }
  }
  g_frame = panel;
  if (y == 0) g_frames++;
}

uint8_t* EEPROMStub::data() {
  static uint8_t bytes[EEPROMStub::CAPACITY];
  static bool init = false;
  if (!init) {
    memset(bytes, 0xFF, sizeof bytes);
    init = true;
  }
  return bytes;
}

bool EEPROMStub::commit() {
  g_commits++;
  return true;
}

// --- Harness hooks -------------------------------------------------------------------------

namespace sim {

void serialInput(const char* text) {
  if (g_serialInPos >= g_serialIn.size()) {
    g_serialIn.clear();
    g_serialInPos = 0;
  }
  g_serialIn += text;
}
void logFlashReset() {
  std::fill(g_logFlash.begin(), g_logFlash.end(), static_cast<uint8_t>(0xFF));
  g_flashPrograms = g_flashErases = g_flashCut = 0;
}
uint32_t logFlashPrograms() { return g_flashPrograms; }
uint32_t logFlashErases() { return g_flashErases; }
void logFlashCutNextProgram(uint32_t bytes) { g_flashCut = bytes; }

uint32_t now() { return millis(); }
uint64_t nowUs() { return g_us; }
void advance(uint32_t ms) { runUntil(g_us + static_cast<uint64_t>(ms) * 1000u); }
void advanceUs(uint64_t us) { runUntil(g_us + us); }
void setNowUs(uint64_t us) {
  if (us > g_us && g_timers.empty()) g_us = us;
}
void clearTimers() { g_timers.clear(); }
uint32_t activeTimers() { return static_cast<uint32_t>(g_timers.size()); }

void setPin(uint8_t pin, int level) { setLevel(pin, level ? HIGH : LOW); }
int pinLevel(uint8_t pin) { return digitalRead(pin); }
int outputLevel(uint8_t pin) { return validPin(pin) ? g_out[pin] : 0; }
uint32_t pwmFreq() { return g_pwmFreq; }
int pinMode(uint8_t pin) {
  initPins();
  return validPin(pin) ? g_mode[pin] : -1;
}
void setOutputHook(void (*hook)(uint8_t, int)) { g_outputHook = hook; }
void setInputHook(int (*hook)(uint8_t)) { g_inputHook = hook; }
void setTimerAddHook(void (*hook)(repeating_timer*)) { g_timerAddHook = hook; }

void keyDown(Key k) {
  const uint8_t i = static_cast<uint8_t>(k);
  if (i >= KEY_COUNT) return;
  g_keyDown[i] = true;
  if (k == Key::StartStop) setLevel(pins::START_STOP, LOW);
}

void keyUp(Key k) {
  const uint8_t i = static_cast<uint8_t>(k);
  if (i >= KEY_COUNT) return;
  g_keyDown[i] = false;
  if (k == Key::StartStop) setLevel(pins::START_STOP, HIGH);
}

bool keyIsDown(Key k) {
  const uint8_t i = static_cast<uint8_t>(k);
  return i < KEY_COUNT && g_keyDown[i];
}

void setSupplyVolts(float v) {
  g_supplyV = v;
  if (g_supplyHook) g_supplyHook(v);
}
float supplyVolts() { return g_supplyV; }
void setSupplyHook(void (*hook)(float)) { g_supplyHook = hook; }
void setAnalog(uint8_t pin, int raw) {
  initPins();
  if (validPin(pin)) g_analog[pin] = raw;
}
void setAnalogHook(int (*hook)(uint8_t)) { g_analogHook = hook; }
bool inputBufferEnabled(uint8_t pin) {
  initPins();
  return validPin(pin) && g_inputEnabled[pin];
}
bool adcPadReleased(uint8_t pin, uint64_t& sinceUs) {
  initPins();
  if (!validPin(pin) || !g_adcInit[pin]) return false;
  sinceUs = g_us - g_adcInitUs[pin];
  return true;
}

void resetGpio() {
  initPins();
  for (int i = 0; i < PIN_SLOTS; i++) {
    g_mode[i] = -1;
    g_out[i] = 0;
    g_isr[i] = nullptr;
    g_isrMode[i] = 0;
    g_inputEnabled[i] = true;
    g_adcInit[i] = false;
    g_adcInitUs[i] = 0;
  }
}

uint8_t* eepromData() { return EEPROMStub::data(); }
uint32_t eepromCommits() { return g_commits; }
void eepromErase() { memset(EEPROMStub::data(), 0xFF, EEPROMStub::CAPACITY); }

void setResetReason(int reason) { g_resetReason = reason; }
void powerOnReset() {
  for (auto& s : g_watchdog.scratch) s = 0;
  g_resetReason = RP2040::PWRON_RESET;
}

const uint16_t* frame() { return g_frame; }
uint32_t framesPushed() { return g_frames; }
void setOutDir(const char* dir) { g_outDir = dir; }

bool saveFrame(const char* name) {
  if (!g_frame) return false;
  const std::string path = g_outDir + "/" + name + ".rgb565";
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) return false;
  fwrite(g_frame, 2, cfg::DISPLAY_NATIVE_H * cfg::DISPLAY_NATIVE_W, f);
  fclose(f);
  return true;
}

void setSerialEcho(bool on) { g_echo = on; }
uint32_t watchdogFeeds() { return g_wdtFeeds; }

size_t serialRead(uint64_t& cursor, char* out, size_t max) {
  const uint64_t first = g_logTotal - g_log.size();  // total offset of g_log[0]
  if (cursor < first) cursor = first;
  if (cursor >= g_logTotal || max == 0) return 0;
  size_t n = static_cast<size_t>(g_logTotal - cursor);
  if (n > max) n = max;
  memcpy(out, g_log.data() + (cursor - first), n);
  cursor += n;
  return n;
}

uint32_t watchdogTimeoutMs() { return g_wdtMs; }
uint32_t lastWatchdogFeedMs() { return g_wdtLastFeed; }
void watchdogStop() { g_wdtMs = 0; }
uint32_t rebootRequests() { return g_reboots; }

}  // namespace sim
