#pragma once
#include <stdint.h>

class LoadCell;

namespace diag {

class DiagLog;

// The load cell in the diagnostic log (decided by the user 2026-10-28, after an E10 that was gone
// when acknowledged):
//   - E10 (AlarmId::SensorFault) appearing: which check tripped (no sample, saturated, DOUT stuck
//     low, the same value repeated), the time since the last sample, the last value read, the
//     measured and the nominal rate, the force (Ev::LoadCell);
//   - gaps: a sample after more than LoadCell::gapMs() without one (Ev::LoadCellGap). The first at
//     once, further ones summed up at most every GAP_LOG_MS (count and longest), so a slow loop
//     cannot fill the log.
class LoadCellWatch {
public:
  static constexpr uint32_t GAP_LOG_MS = 10000;

  // Every loop pass after the pump (the alarm of this pass with the state that raised it).
  void update(DiagLog& log, const LoadCell& lc, bool sensorAlarm, bool motorMoving, uint32_t now);

private:
  bool alarm_ = false;
  uint32_t seenGaps_ = 0;
  uint32_t pending_ = 0;         // gaps not logged yet
  uint32_t pendingLastMs_ = 0;
  uint32_t pendingLongestMs_ = 0;
  bool pendingMoving_ = false;
  bool logged_ = false;
  uint32_t loggedMs_ = 0;
};

}  // namespace diag
