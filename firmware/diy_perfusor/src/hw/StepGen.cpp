#include "StepGen.h"

#if defined(ARDUINO_ARCH_RP2040) && STEPGEN_PIO
// --- RP2350: two PIO state machines (hw/stepgen.pio), polled from a repeating timer -----------------
#include <Arduino.h>
#include <PIOProgram.h>
#include <hardware/clocks.h>
#include <hardware/pio.h>
#include <hardware/sync.h>
#include <pico/time.h>
#include "stepgen.pio.h"

namespace stepgen {
namespace {

constexpr uint HALT_PC = 9;  // stepgen.pio: the "halt" label
constexpr uint STEP_FIXED_TICKS = 13;
constexpr int64_t POLL_US = 500;  // the queue holds 2 segments (about 2 ms at speed)
constexpr int READ_SPINS = 2000;  // the forced push arrives within a few system clocks

PIOProgram genProgram(&stepgen_program);
PIOProgram countProgram(&stepcount_program);
PIO gen = nullptr, cnt = nullptr;
int genSm = -1, cntSm = -1, genOff = 0, cntOff = 0;
Handler handler_ = nullptr;
void* ctx_ = nullptr;
bool ok_ = false;
volatile bool running_ = false;
uint32_t lastPulses_ = 0;
volatile uint32_t readFails_ = 0;
repeating_timer_t poll_{};

// Every POLL_US while running: the generator stopped at the switch, or room in the queue (the motor plans).
// Boot trace (2026-10-29: the PIO version hung at the start): each step reaches the PC before the next.
void trace(const char* what) {
  Serial.println(what);
  Serial.flush();
}

bool onPoll(repeating_timer_t*) {
  if (!running_ || !handler_) return true;
  const bool halted = pio_sm_get_pc(gen, genSm) - static_cast<uint>(genOff) == HALT_PC;
  if (halted) {
    pio_sm_set_enabled(gen, genSm, false);
    running_ = false;
  }
  handler_(ctx_, halted);
  return true;
}

}  // namespace

bool begin(uint8_t stepPin, Handler handler, void* ctx) {
  handler_ = handler;
  ctx_ = ctx;
  if (ok_) {
    stop();
    return true;
  }
  trace("stepgen: prepare generator");
  if (!genProgram.prepare(&gen, &genSm, &genOff, stepPin, 1)) return false;
  trace("stepgen: prepare counter");
  if (!countProgram.prepare(&cnt, &cntSm, &cntOff, stepPin, 1)) return false;
  trace("stepgen: init counter");

  // Counter: system clock, JMP_PIN = STEP, X = 0.
  pio_sm_config cc = stepcount_program_get_default_config(cntOff);
  sm_config_set_jmp_pin(&cc, stepPin);
  pio_sm_init(cnt, cntSm, cntOff, &cc);
  pio_sm_exec(cnt, cntSm, pio_encode_set(pio_x, 0));
  pio_sm_set_enabled(cnt, cntSm, true);

  // Generator: TICK_HZ, SET drives STEP (low at the start), disabled until run().
  trace("stepgen: init generator");
  pio_gpio_init(gen, stepPin);
  pio_sm_set_consecutive_pindirs(gen, genSm, stepPin, 1, true);
  pio_sm_config gc = stepgen_program_get_default_config(genOff);
  sm_config_set_set_pins(&gc, stepPin, 1);
  sm_config_set_jmp_pin(&gc, stepPin);  // replaced by setLimitPin() before the first run
  sm_config_set_clkdiv(&gc, static_cast<float>(clock_get_hz(clk_sys)) / static_cast<float>(TICK_HZ));
  pio_sm_init(gen, genSm, genOff, &gc);
  pio_sm_exec(gen, genSm, pio_encode_set(pio_pins, 0));

  ok_ = true;
  readFails_ = 0;
  trace("stepgen: read counter");
  (void)pulses();  // the counter must answer, else no motion (position unknown)
  trace("stepgen: start poll timer");
  if (readFails_) {
    ok_ = false;
    return false;
  }
  return add_repeating_timer_us(-POLL_US, onPoll, nullptr, &poll_);
}

bool ready() { return ok_; }

Info info() {
  Info i;
  i.ok = ok_;
  i.genPio = gen ? static_cast<int>(pio_get_index(gen)) : -1;
  i.genSm = genSm;
  i.cntPio = cnt ? static_cast<int>(pio_get_index(cnt)) : -1;
  i.cntSm = cntSm;
  i.readFails = readFails_;
  return i;
}

void setLimitPin(uint8_t pin) {
  if (!ok_) return;
  hw_write_masked(&gen->sm[genSm].execctrl, static_cast<uint32_t>(pin) << PIO_SM0_EXECCTRL_JMP_PIN_LSB,
                  PIO_SM0_EXECCTRL_JMP_PIN_BITS);
}

bool canPush() { return ok_ && pio_sm_get_tx_fifo_level(gen, genSm) <= 2; }

bool push(uint32_t n, uint32_t stepTicks) {
  if (!canPush() || n == 0) return false;
  if (stepTicks < STEP_MIN_TICKS) stepTicks = STEP_MIN_TICKS;
  pio_sm_put(gen, genSm, n - 1);
  pio_sm_put(gen, genSm, stepTicks - STEP_FIXED_TICKS);
  return true;
}

void run() {
  if (!ok_) return;
  running_ = true;
  pio_sm_set_enabled(gen, genSm, true);
}

// Register writes only (also from the Start/Stop interrupt): disable, drop the FIFO, back to the start,
// STEP low (a pulse cut short was already counted at its rising edge, the driver took it there too).
void stop() {
  if (!ok_) return;
  running_ = false;
  pio_sm_set_enabled(gen, genSm, false);
  pio_sm_clear_fifos(gen, genSm);
  pio_sm_restart(gen, genSm);
  pio_sm_exec(gen, genSm, pio_encode_jmp(static_cast<uint>(genOff)));
  pio_sm_exec(gen, genSm, pio_encode_set(pio_pins, 0));
}

// X of the counter by forced instructions (the counter loop never stalls, so they run at once). Never
// waits for long: without an answer the last value stays and readFails counts (Motor reports it).
uint32_t pulses() {
  if (!ok_) return lastPulses_;
  const uint32_t irq = save_and_disable_interrupts();
  while (!pio_sm_is_rx_fifo_empty(cnt, cntSm)) (void)pio_sm_get(cnt, cntSm);
  pio_sm_exec(cnt, cntSm, pio_encode_mov(pio_isr, pio_x));
  pio_sm_exec(cnt, cntSm, pio_encode_push(false, false));
  bool got = false;
  for (int i = 0; i < READ_SPINS; i++) {
    if (!pio_sm_is_rx_fifo_empty(cnt, cntSm)) {
      got = true;
      break;
    }
  }
  if (got) lastPulses_ = 0u - pio_sm_get(cnt, cntSm);
  else readFails_ = readFails_ + 1;
  restore_interrupts(irq);
  return lastPulses_;
}

}  // namespace stepgen

#else
// --- Timer variant: the same timing on the repeating timer, one interrupt per step. The PC simulation, and
// the Pico with STEPGEN_PIO 0 (StepGen.h): the fallback, not the default since 2026-10-31. ---------
#include <Arduino.h>
#include <hardware/gpio.h>
#include <hardware/timer.h>
#include <pico/time.h>

namespace stepgen {
namespace {

struct Segment {
  uint32_t n, ticks;
};
Segment fifo[2];               // the TX FIFO: two segments
uint8_t queued = 0;
Segment cur{};
uint32_t left = 0;             // steps left in the running segment
bool running = false;          // run() until stop()
bool active = false;           // a timer is armed
repeating_timer_t timers[2]{}; // a re-arm inside the callback uses the other one
uint8_t timerIdx = 0;
uint8_t stepPin_ = 0xFF, limitPin_ = 0xFF;
uint32_t count = 0;
double carryUs = 0.0;
Handler handler_ = nullptr;
void* ctx_ = nullptr;
bool ok_ = false;

int64_t dueUs(uint32_t ticks) {
  const double us = ticks / (TICK_HZ / 1e6) + carryUs;
  const int64_t whole = static_cast<int64_t>(us);
  carryUs = us - static_cast<double>(whole);
  return whole > 0 ? whole : 1;
}

bool load() {
  if (!queued) return false;
  cur = fifo[0];
  fifo[0] = fifo[1];
  queued--;
  left = cur.n;
  return true;
}

bool onTimer(repeating_timer_t* t) {
  if (limitPin_ != 0xFF && gpio_get(limitPin_)) {  // as "jmp pin halt": no step
    active = false;
    if (handler_) handler_(ctx_, true);
    return false;
  }
  gpio_put(stepPin_, true);
  busy_wait_us_32(1);  // TMC2209: STEP high at least 100 ns
  gpio_put(stepPin_, false);
  count++;
  if (--left > 0) {
    t->delay_us = -dueUs(cur.ticks);
    return true;
  }
  if (handler_) handler_(ctx_, false);  // may push, stop, or stop and start again (other timer)
  if (t != &timers[timerIdx] || !active) return false;
  if (!load()) {  // waits at the pull
    active = false;
    return false;
  }
  t->delay_us = -dueUs(cur.ticks + SEGMENT_TICKS);
  return true;
}

void arm() {
  if (active || !running || !load()) return;
  active = true;
  timerIdx ^= 1;
  add_repeating_timer_us(-dueUs(cur.ticks + SEGMENT_TICKS), onTimer, nullptr, &timers[timerIdx]);
}

}  // namespace

bool begin(uint8_t stepPin, Handler handler, void* ctx) {
  stop();
  stepPin_ = stepPin;
  handler_ = handler;
  ctx_ = ctx;
  ok_ = true;
  return true;
}

bool ready() { return ok_; }
Info info() {
  Info i;
  i.ok = ok_;
  return i;
}
void setLimitPin(uint8_t pin) { limitPin_ = pin; }
bool canPush() { return ok_ && queued < 2; }

bool push(uint32_t n, uint32_t stepTicks) {
  if (!canPush() || n == 0) return false;
  fifo[queued++] = {n, stepTicks < STEP_MIN_TICKS ? STEP_MIN_TICKS : stepTicks};
  if (running && !active) arm();
  return true;
}

void run() {
  running = true;
  arm();
}

void stop() {
  if (active) cancel_repeating_timer(&timers[timerIdx]);
  active = false;
  running = false;
  queued = 0;
  left = 0;
  carryUs = 0.0;
}

uint32_t pulses() { return count; }

}  // namespace stepgen
#endif
