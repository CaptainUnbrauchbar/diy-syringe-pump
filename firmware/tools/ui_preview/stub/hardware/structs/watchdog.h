#pragma once
#include <stdint.h>
// Watchdog scratch registers of the simulated board: they survive a simulated reboot (a new
// app::begin()/Rig) until sim::powerOnReset().
struct watchdog_hw_t {
  volatile uint32_t scratch[8];
};
watchdog_hw_t* simWatchdogHw();
#define watchdog_hw (simWatchdogHw())
