#include "LoadCell.h"
#include <hardware/gpio.h>
#include <hardware/sync.h>
#include <hardware/timer.h>
#include "../Config.h"
#include "../Pins.h"

namespace {
int32_t median3(int32_t a, int32_t b, int32_t c) {
  return max(min(a, b), min(max(a, b), c));
}
}  // namespace

void LoadCell::begin() {
  pinMode(pins::HX_SCK, OUTPUT);
  digitalWrite(pins::HX_SCK, LOW);  // SCK high > 60 us would power the HX711 down
  pinMode(pins::HX_DOUT, INPUT_PULLUP);  // open wire = high = no sample (offline)
  rateWindowStart_ = millis();
}

bool LoadCell::online() const { return samples_ > 0 && millis() - lastSample_ < offlineMs(); }

uint32_t LoadCell::offlineMs() const {
  const uint32_t periods = static_cast<uint32_t>(cfg::LOAD_CELL_OFFLINE_PERIODS * 1000.0f / nominalRateHz());
  return periods > cfg::LOAD_CELL_OFFLINE_MS ? periods : cfg::LOAD_CELL_OFFLINE_MS;
}

uint32_t LoadCell::gapMs() const {
  const uint32_t periods = static_cast<uint32_t>(cfg::LOAD_CELL_GAP_PERIODS * 1000.0f / nominalRateHz());
  return periods > cfg::LOAD_CELL_GAP_MS ? periods : cfg::LOAD_CELL_GAP_MS;
}

uint32_t LoadCell::msSinceSample() const { return samples_ ? millis() - lastSample_ : UINT32_MAX; }

uint8_t LoadCell::faultBits() const {
  uint8_t b = 0;
  if (!online()) b |= FAULT_NO_SAMPLE;
  if (saturated_) b |= FAULT_SATURATED;
  if (lowReads_ >= cfg::LOAD_CELL_STUCK_READS) b |= FAULT_DOUT_LOW;
  if (sameRun_ >= cfg::LOAD_CELL_STUCK_SAMPLES) b |= FAULT_SAME_VALUE;
  return b;
}

uint32_t LoadCell::confirmMs(uint32_t minMs) const {
  const uint32_t two = static_cast<uint32_t>(2000.0f / nominalRateHz());
  return two > minMs ? two : minMs;
}

float LoadCell::contactLatencyS() const { return 2.5f * samplePeriodS() + cfg::LOAD_CELL_LOOP_ALLOWANCE_S; }

void LoadCell::setCalibration(int32_t offset, float countsPerN) {
  offset_ = offset;
  countsPerN_ = countsPerN;
}

float LoadCell::forceN() const {
  if (!calibrated()) return 0.0f;
  return (smooth_ - offset_) / countsPerN_;
}

float LoadCell::forceFastN() const {
  if (!calibrated()) return 0.0f;
  return (median_ - offset_) / countsPerN_;
}

void LoadCell::tare(uint8_t samples) {
  startAverage(samples ? samples : tareSamples());
  tarePending_ = true;
}

void LoadCell::startAverage(uint8_t samples) {
  avgN_ = samples ? samples : 1;
  avgRemaining_ = avgN_;
  avgSum_ = 0;
  tarePending_ = false;
}

int32_t LoadCell::readSample(bool& released) {
  // Each clock high with interrupts blocked (header: above 60 us the HX711 powers down).
  uint32_t v = 0;
  for (uint8_t i = 0; i < 24; i++) {
    const uint32_t irq = save_and_disable_interrupts();
    gpio_put(pins::HX_SCK, 1);
    busy_wait_us_32(1);
    v = (v << 1) | (gpio_get(pins::HX_DOUT) ? 1u : 0u);
    gpio_put(pins::HX_SCK, 0);
    restore_interrupts(irq);
    busy_wait_us_32(1);
  }
  // 25th pulse: next conversion on channel A with gain 128. It also pulls DOUT high until the next
  // conversion is ready; a line that stays low is stuck.
  const uint32_t irq = save_and_disable_interrupts();
  gpio_put(pins::HX_SCK, 1);
  busy_wait_us_32(1);
  gpio_put(pins::HX_SCK, 0);
  restore_interrupts(irq);
  busy_wait_us_32(1);
  released = gpio_get(pins::HX_DOUT);
  if (v & 0x800000u) v |= 0xFF000000u;  // sign-extend 24 bit
  return static_cast<int32_t>(v);
}

void LoadCell::update() {
  const uint32_t now = millis();
  if (now - rateWindowStart_ >= 1000) {
    rate_ = rateWindowCount_ * 1000.0f / (now - rateWindowStart_);
    rateWindowStart_ = now;
    rateWindowCount_ = 0;
  }
  if (gpio_get(pins::HX_DOUT)) return;  // no new sample yet

  bool released = true;
  const int32_t v = readSample(released);
  const bool rail = v >= 0x7FFFFF || v <= -0x800000;
  lowReads_ = released ? 0 : static_cast<uint8_t>(lowReads_ < 255 ? lowReads_ + 1 : 255);
  sameRun_ = v == lastRead_ && !rail ? static_cast<uint8_t>(sameRun_ < 255 ? sameRun_ + 1 : 255) : 1;
  lastRead_ = v;
  stuck_ = lowReads_ >= cfg::LOAD_CELL_STUCK_READS || sameRun_ >= cfg::LOAD_CELL_STUCK_SAMPLES;
  if (stuck_) return;  // dropped: no valid sample, online() turns false after LOAD_CELL_OFFLINE_MS
  raw_ = v;
  saturated_ = rail;

  // Median of the last three samples: one outlier can never reach the force signals.
  hist_[0] = hist_[1];
  hist_[1] = hist_[2];
  hist_[2] = v;
  if (histN_ < 3) histN_++;
  median_ = histN_ < 3 ? v : median3(hist_[0], hist_[1], hist_[2]);

  if (samples_ == 0) {
    smooth_ = static_cast<float>(median_);
  } else {
    const float dt = (now - lastSample_) / 1000.0f;
    const float twoPeriods = 2.0f * samplePeriodS();
    const float tau = cfg::LOAD_CELL_TAU_S > twoPeriods ? cfg::LOAD_CELL_TAU_S : twoPeriods;
    const float a = 1.0f - expf(-dt / tau);
    smooth_ += a * (median_ - smooth_);
    const uint32_t gap = now - lastSample_;
    if (gap >= gapMs()) {
      gaps_++;
      lastGapMs_ = gap;
    }
  }
  samples_++;
  rateWindowCount_++;
  lastSample_ = now;

  if (avgRemaining_ > 0) {
    avgSum_ += median_;
    if (--avgRemaining_ == 0) {
      average_ = static_cast<float>(avgSum_) / avgN_;
      if (tarePending_) {
        offset_ = lroundf(average_);
        tarePending_ = false;
      }
    }
  }
}
