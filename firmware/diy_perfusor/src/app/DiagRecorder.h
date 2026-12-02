#pragma once
#include <stdint.h>
#include "DiagLog.h"

namespace diag {

// What the recorder looks at every loop pass (cheap values; the temperature is read only for a sample).
struct Inputs {
  Sample s;               // all but tempC
  uint8_t pumpState = 0;  // PumpState
  uint8_t mode = 0;       // AppMode
  uint8_t offReason = 0;  // OffReason while switching off
  uint16_t faults = 0;    // reported (kept until the restart)
};

// When to sample, and the changes that become events (the other events come from the App):
//   - a sample every SLOW_MS; every FAST_MS for FAST_FOR_MS after the boot, after the adapter was
//     plugged or pulled and after the charger status changed, with one sample at once at such a
//     change (decided by the user 2026-10-28: 60 s, 10 s in transitions);
//   - events: adapter, charger status (STAT), display state, pump state, mode, newly reported faults.
class Recorder {
public:
  static constexpr uint32_t SLOW_MS = 60000, FAST_MS = 10000, FAST_FOR_MS = 300000;

  void begin(DiagLog& log, uint32_t now);
  void update(const Inputs& in, uint32_t now, float (*readTempC)());
  bool fast(uint32_t now) const { return static_cast<int32_t>(fastUntil_ - now) > 0; }

private:
  DiagLog* log_ = nullptr;
  bool first_ = true;
  Inputs last_;
  uint32_t lastSampleMs_ = 0, fastUntil_ = 0;
};

}  // namespace diag
