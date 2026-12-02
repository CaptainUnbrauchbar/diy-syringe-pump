#include "PowerMonitor.h"
#include "../Config.h"
#include "../Pins.h"

namespace {
float volts(uint8_t pin) { return analogRead(pin) * 3.3f / 4095.0f * cfg::SENSE_DIVIDER; }
}  // namespace

bool PowerMonitor::driveSupply() const { return mains() || vbat_ >= cfg::VBAT_DRIVE_MIN_V; }

void PowerMonitor::prepare() {
  if (prepared_) return;
  analogReadResolution(12);
  // The first analogRead() of each pin runs adc_gpio_init() in the core: pull-down and input buffer
  // off (E9). These values are not used, the nodes are still charging.
  (void)analogRead(pins::VIN_SENSE);
  (void)analogRead(pins::VBAT_SENSE);
  prepared_ = true;
  preparedMs_ = millis();
}

void PowerMonitor::begin() {
  prepare();
  while (millis() - preparedMs_ < cfg::SENSE_SETTLE_MS) delay(1);
  vin_ = volts(pins::VIN_SENSE) * vinGain_;
  vbat_ = volts(pins::VBAT_SENSE) * vbatGain_;
  plugged_ = vin_ >= cfg::VIN_PRESENT_V;
  over_ = vin_ >= cfg::VIN_MAX_V;
  first_ = false;
  last_ = millis();
}

// Time constant about 90 ms (0.2 per 20 ms sample): with a slow loop (a frame drawn per pass) a change
// is still seen within about 80 ms.
void PowerMonitor::update() {
  const uint32_t now = millis();
  const uint32_t dt = now - last_;
  if (dt < cfg::ANALOG_SAMPLE_MS && !first_) return;
  last_ = now;
  const float vin = volts(pins::VIN_SENSE) * vinGain_;
  const float vbat = volts(pins::VBAT_SENSE) * vbatGain_;
  const float a = dt >= 400 ? 1.0f : 1.0f - expf(-static_cast<float>(dt) / 89.6f);
  vin_ = first_ ? vin : vin_ + a * (vin - vin_);
  vbat_ = first_ ? vbat : vbat_ + a * (vbat - vbat_);
  first_ = false;
  if (!plugged_ && vin_ >= cfg::VIN_PRESENT_V) plugged_ = true;
  if (plugged_ && vin_ < cfg::VIN_GONE_V) plugged_ = false;
  if (!over_ && vin_ >= cfg::VIN_MAX_V) over_ = true;
  if (over_ && vin_ < cfg::VIN_MAX_BACK_V) over_ = false;
}

bool PowerMonitor::low() const { return !mains() && vbat_ < cfg::VBAT_LOW_V; }
