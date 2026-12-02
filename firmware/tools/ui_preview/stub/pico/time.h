#pragma once
#include <stdint.h>
#include <Arduino.h>
// Simulated repeating timers (arduino_stub.cpp): the callbacks run inside sim::advance() (and
// delay()) at their due time, like the hardware alarm IRQ, so the real hw/Motor.cpp steps on the
// simulated clock. As in the pico SDK: the first call comes |delay_us| after the add, a negative
// delay_us schedules the next call |delay_us| after the previous due time (exact rate), 0 counts as 1.
typedef struct repeating_timer repeating_timer_t;
typedef bool (*repeating_timer_callback_t)(repeating_timer_t*);
struct repeating_timer {
  int64_t delay_us;
  void* user_data;
  repeating_timer_callback_t callback;
};
bool add_repeating_timer_us(int64_t delay_us, repeating_timer_callback_t callback, void* user_data,
                            repeating_timer_t* out);
bool cancel_repeating_timer(repeating_timer_t* timer);
inline void busy_wait_us_32(uint32_t) {}  // the simulated clock does not move inside a busy wait
uint64_t time_us_64();                    // 64-bit simulated microseconds (no wrap)
inline uint32_t time_us_32() { return static_cast<uint32_t>(time_us_64()); }
