#pragma once
#include <Arduino.h>
#include "../Config.h"

// HX711 load cell amplifier (channel A, gain 128, 10 Hz or 80 Hz by the RATE jumper, see
// setRate80()). Own bit-banged reader:
// non-blocking (only reads when DOUT signals a sample). Interrupts are blocked only during each
// clock high (about 1 us, 25 per sample): SCK high for more than 60 us powers the HX711 down, it
// restarts at the next low and needs 4 periods (10 Hz 400 ms) for its first sample again. An
// interrupt there (the USB service of the core every 1 ms) caused a sporadic E10 (2026-10-28). In
// the clock low phases the step timer and USB run as before.
//
// Signal chain: raw sample -> median of the last 3 (removes single-sample spikes, which used to
// trip the old occlusion check) -> exponential smoothing with time constant LOAD_CELL_TAU_S.
// Force = (value - offset) / countsPerN. Positive force = push in delivery direction once
// calibrated that way.
//
// Wiring faults: DOUT has the internal pull-up, so an open data line reads high and no sample
// arrives (offline). A data line stuck low (HX711 without supply, DOUT shorted to GND) would read
// raw 0 as a valid sample every loop: such samples are dropped (stuck()), so the sensor also reads
// as offline and every check that needs it (start, alarms, force limit) sees the fault.
class LoadCell {
public:
  void begin();
  void update();  // call every loop

  bool online() const;                // a sample arrived recently
  bool saturated() const { return saturated_; }  // amplifier at its rail: wiring or overload
  bool stuck() const { return stuck_; }          // data line stuck low: samples are dropped
  int32_t raw() const { return raw_; }           // last raw sample, unfiltered
  int32_t lastRead() const { return lastRead_; } // last value read, also a dropped one

  // Why the sensor fails right now (for the diagnostic log, app/DiagLoadCell): no sample for
  // offlineMs(), at the rail, DOUT still low after the 25th clock, the same value repeated.
  static constexpr uint8_t FAULT_NO_SAMPLE = 1, FAULT_SATURATED = 2, FAULT_DOUT_LOW = 4, FAULT_SAME_VALUE = 8;
  uint8_t faultBits() const;
  uint32_t msSinceSample() const;  // UINT32_MAX = none yet

  // Gaps: a valid sample after more than gapMs() without one (counted since the start).
  uint32_t gapMs() const;          // LOAD_CELL_GAP_MS, at least LOAD_CELL_GAP_PERIODS periods
  uint32_t gapCount() const { return gaps_; }
  uint32_t lastGapMs() const { return lastGapMs_; }
  float filtered() const { return smooth_; }     // spike filtered and smoothed counts
  float rateHz() const { return rate_; }  // measured over the last second (0 = not yet)

  // Selected sample rate (setting loadCellRate80, must match the RATE jumper). The timing helpers
  // below follow it.
  void setRate80(bool on) { rate80_ = on; }
  bool rate80() const { return rate80_; }
  float nominalRateHz() const { return rate80_ ? 80.0f : 10.0f; }
  float samplePeriodS() const { return 1.0f / nominalRateHz(); }
  uint32_t offlineMs() const;                 // LOAD_CELL_OFFLINE_MS, at least LOAD_CELL_OFFLINE_PERIODS periods
  uint32_t confirmMs(uint32_t minMs) const;   // minMs, at least 2 sample periods
  uint8_t tareSamples() const { return rate80_ ? 16 : 5; }      // 0.2 s / 0.5 s
  uint8_t averageSamples() const { return rate80_ ? 32 : 12; }  // calibration: 0.4 s / 1.2 s
  float contactLatencyS() const;              // contact to detection: 2.5 periods + one slow loop pass
  // The measured rate does not fit the setting (jumper and setting disagree). Slower = the board
  // runs at 10 Hz while 80 Hz is set (unsafe for the plunger search).
  bool rateMismatch() const { return rate_ > 0.0f && (rate_ >= cfg::LOAD_CELL_RATE_SPLIT_HZ) != rate80_; }
  bool slowerThanSet() const { return rate80_ && rate_ > 0.0f && rate_ < cfg::LOAD_CELL_RATE_SPLIT_HZ; }
  uint32_t sampleCount() const { return samples_; }

  void setCalibration(int32_t offset, float countsPerN);
  int32_t offset() const { return offset_; }
  float countsPerN() const { return countsPerN_; }
  bool calibrated() const { return countsPerN_ != 0.0f; }
  float forceN() const;      // smoothed: alarms and display
  float forceFastN() const;  // spike filtered only: contact detection and the hard limit

  void tare(uint8_t samples = 0);     // async, sets the offset when done (0 = tareSamples())
  bool taring() const { return tarePending_; }

  void startAverage(uint8_t samples); // async mean of the next (median filtered) samples
  bool averaging() const { return avgRemaining_ > 0; }
  float average() const { return average_; }

private:
  int32_t readSample(bool& released);

  int32_t raw_ = 0;
  int32_t hist_[3] = {0, 0, 0};
  uint8_t histN_ = 0;
  int32_t median_ = 0;
  float smooth_ = 0.0f;
  bool saturated_ = false;
  bool rate80_ = false;
  bool stuck_ = false;
  int32_t lastRead_ = 0;   // last value read, also when it was dropped
  uint8_t sameRun_ = 0;    // identical values in a row
  uint8_t lowReads_ = 0;   // reads in a row with DOUT still low after the 25th clock
  int32_t offset_ = 0;
  float countsPerN_ = 0.0f;
  uint32_t samples_ = 0;
  uint32_t lastSample_ = 0;
  uint32_t gaps_ = 0;
  uint32_t lastGapMs_ = 0;

  uint32_t rateWindowStart_ = 0;
  uint16_t rateWindowCount_ = 0;
  float rate_ = 0.0f;

  uint8_t avgRemaining_ = 0;
  uint8_t avgN_ = 0;
  int64_t avgSum_ = 0;
  float average_ = 0.0f;
  bool tarePending_ = false;
};
