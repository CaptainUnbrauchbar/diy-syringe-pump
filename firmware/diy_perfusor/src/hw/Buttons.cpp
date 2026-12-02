#include "Buttons.h"
#include <hardware/gpio.h>
#include <hardware/timer.h>
#include "../Config.h"
#include "../Pins.h"

namespace {

// 64-bit microseconds: time_us_32() wraps every 71.6 min, which could make a long high phase look
// short or an old stop look recent.
constexpr uint64_t GUARD_US = cfg::STOP_KEY_GUARD_MS * 1000u;
constexpr uint64_t ISR_STOP_VALID_US = 1000000u;  // the swallowed Press follows within this time

Buttons::StartStopHandler g_onStartStop = nullptr;
volatile bool g_ssHigh = true;            // last level the interrupt saw
volatile uint64_t g_ssHighSinceUs = 0;    // last rising edge (ISR; begin() before attaching)
volatile bool g_isrStop = false;
volatile uint64_t g_isrStopUs = 0;
volatile uint32_t g_isrEdges = 0;

// Interrupt on CHANGE. Only a falling edge after a stable high phase counts: the press bounce
// gives exactly one edge, the release bounce none.
void startStopIsr() {
  const uint64_t now = time_us_64();
  if (gpio_get(pins::START_STOP)) {
    if (!g_ssHigh) {
      g_ssHigh = true;
      g_ssHighSinceUs = now;
    }
    return;
  }
  const bool clean = g_ssHigh && now - g_ssHighSinceUs >= GUARD_US;
  g_ssHigh = false;
  if (!clean) return;
  g_isrEdges = g_isrEdges + 1;
  if (g_onStartStop && g_onStartStop()) {
    g_isrStopUs = now;
    g_isrStop = true;
  }
}

}  // namespace

const char* keyName(Key k) {
  switch (k) {
    case Key::Up: return "Up";
    case Key::Down: return "Down";
    case Key::Left: return "Left";
    case Key::Right: return "Right";
    case Key::Ok: return "OK";
    case Key::Syringe: return "Syringe";
    case Key::StartStop: return "Start/Stop";
    default: return "?";
  }
}

const char* keyActionName(KeyAction a) {
  switch (a) {
    case KeyAction::Press: return "press";
    case KeyAction::Release: return "release";
    case KeyAction::Long: return "long";
    case KeyAction::Repeat: return "repeat";
    case KeyAction::Chord: return "chord";
    default: return "?";
  }
}

void Buttons::begin(StartStopHandler onStartStop) {
  pinMode(pins::START_STOP, INPUT_PULLUP);
  g_onStartStop = onStartStop;
  g_ssHigh = gpio_get(pins::START_STOP);
  g_ssHighSinceUs = time_us_64() - GUARD_US;  // a press right after boot counts
  g_isrStop = false;
  attachInterrupt(digitalPinToInterrupt(pins::START_STOP), startStopIsr, CHANGE);
}

bool Buttons::takeIsrStop() {
  noInterrupts();
  const bool hit = g_isrStop && time_us_64() - g_isrStopUs < ISR_STOP_VALID_US;
  g_isrStop = false;
  interrupts();
  return hit;
}

uint32_t Buttons::isrEdges() const { return g_isrEdges; }

void Buttons::setChord(Key a, Key b, uint16_t holdMs) {
  chordA_ = a;
  chordB_ = b;
  chordMs_ = holdMs;
}

void Buttons::readRaw(bool* raw) {
  const uint8_t mask = matrixSource_ ? matrixSource_() : 0;
  for (uint8_t i = 0; i < 6; i++) raw[i] = (mask >> i) & 1u;
  raw[idx(Key::StartStop)] = digitalRead(pins::START_STOP) == LOW;
}

void Buttons::scan() {
  const uint32_t now = millis();
  if (now - lastScan_ < cfg::KEY_SCAN_MS) return;
  lastScan_ = now;

  bool raw[KEY_COUNT];
  readRaw(raw);

  for (uint8_t i = 0; i < KEY_COUNT; i++) {
    KeyState& k = keys_[i];
    const Key key = static_cast<Key>(i);
    if (raw[i] != k.raw) {
      k.raw = raw[i];
      k.rawSince = now;
    } else if (k.raw != k.stable && now - k.rawSince >= cfg::KEY_DEBOUNCE_MS) {
      k.stable = k.raw;
      if (k.stable) {
        k.pressedAt = now;
        k.longSent = false;
        push(key, KeyAction::Press);
      } else {
        if (!k.swallow) push(key, KeyAction::Release);
        k.swallow = false;
        k.quiet = false;
      }
    }
  }
  updateChord(now);
  for (uint8_t i = 0; i < KEY_COUNT; i++) {
    KeyState& k = keys_[i];
    const Key key = static_cast<Key>(i);
    if (!k.stable || k.swallow || k.quiet) continue;
    if (!k.longSent && now - k.pressedAt >= cfg::KEY_LONG_MS) {
      k.longSent = true;
      k.lastRepeat = now;
      push(key, KeyAction::Long);
    } else if (k.longSent && now - k.lastRepeat >= cfg::KEY_REPEAT_MS) {
      k.lastRepeat = now;
      push(key, KeyAction::Repeat);
    }
  }
}

void Buttons::updateChord(uint32_t now) {
  if (chordA_ == Key::Count) return;
  const bool both = keys_[idx(chordA_)].stable && keys_[idx(chordB_)].stable;
  if (both && !chordOn_) {
    chordOn_ = true;
    chordFired_ = false;
    chordSince_ = now;
    keys_[idx(chordA_)].quiet = true;
    keys_[idx(chordB_)].quiet = true;
  }
  if (!both) {
    chordOn_ = false;
    return;
  }
  if (chordFired_ || now - chordSince_ < chordMs_) return;
  chordFired_ = true;
  keys_[idx(chordA_)].swallow = true;
  keys_[idx(chordB_)].swallow = true;
  push(chordA_, KeyAction::Chord);
}

void Buttons::push(Key k, KeyAction a) {
  const uint8_t next = (head_ + 1) % QUEUE_SIZE;
  if (next == tail_) return;  // queue full, drop
  queue_[head_] = {k, a};
  head_ = next;
}

bool Buttons::poll(KeyEvent& ev) {
  if (tail_ == head_) return false;
  ev = queue_[tail_];
  tail_ = (tail_ + 1) % QUEUE_SIZE;
  return true;
}
