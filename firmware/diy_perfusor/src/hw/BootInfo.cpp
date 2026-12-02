#include "BootInfo.h"
#include <Arduino.h>
#include <hardware/structs/watchdog.h>

namespace {
constexpr uint32_t INFUSING_MAGIC = 0x494E4655;     // "INFU"
constexpr uint32_t CHARGE_PLUG_MAGIC = 0x43485250;  // "CHRP": adapter plugged in OffUsb
constexpr uint8_t SCRATCH = 0;
constexpr uint8_t SCRATCH_CHARGE = 1;

bool g_interrupted = false;
bool g_marker = false;
bool g_charge = false;
const char* g_reason = "?";

const char* reasonName(RP2040::resetReason_t r) {
  switch (r) {
    case RP2040::PWRON_RESET: return "power on";
    case RP2040::RUN_PIN_RESET: return "run pin";
    case RP2040::SOFT_RESET: return "software";
    case RP2040::WDT_RESET: return "watchdog";
    case RP2040::DEBUG_RESET: return "debug";
    case RP2040::GLITCH_RESET: return "supply glitch";
    case RP2040::BROWNOUT_RESET: return "brown-out";
    default: return "unknown";
  }
}
}  // namespace

namespace bootinfo {

void begin() {
  const RP2040::resetReason_t r = rp2040.getResetReason();
  g_reason = reasonName(r);
  const bool marker = watchdog_hw->scratch[SCRATCH] == INFUSING_MAGIC;
  g_interrupted = marker || r == RP2040::BROWNOUT_RESET || r == RP2040::GLITCH_RESET;
  watchdog_hw->scratch[SCRATCH] = 0;
  g_marker = false;
  g_charge = watchdog_hw->scratch[SCRATCH_CHARGE] == CHARGE_PLUG_MAGIC;
  watchdog_hw->scratch[SCRATCH_CHARGE] = 0;
}

bool infusionInterrupted() { return g_interrupted; }

int resetReason() { return static_cast<int>(rp2040.getResetReason()); }

bool warmStart() {
  const RP2040::resetReason_t r = rp2040.getResetReason();
  return r == RP2040::RUN_PIN_RESET || r == RP2040::SOFT_RESET || r == RP2040::WDT_RESET;
}

const char* resetReasonName() { return g_reason; }

void requestChargeDisplay() { watchdog_hw->scratch[SCRATCH_CHARGE] = CHARGE_PLUG_MAGIC; }

bool chargeDisplayRequested() { return g_charge; }

void setInfusing(bool on) {
  if (on == g_marker) return;
  g_marker = on;
  watchdog_hw->scratch[SCRATCH] = on ? INFUSING_MAGIC : 0;
}

}  // namespace bootinfo
