#pragma once
#include <Arduino.h>
#include "I2cBus.h"

// INA226 at the 20 mOhm shunt in the battery path (0x40, Plan 3.8). Vin+ sits on the battery side:
// positive current = the battery discharges, negative = it is charged. The bus voltage is VBAT_CHG,
// behind the fuse and the shunt. Averaging 128 x (1.1 + 1.1) ms: a new value every 282 ms, read when
// the conversion-ready flag is set (polled every INA_POLL_MS). A restarted device keeps converting
// with its defaults, but with CAL 0 its current reads 0: CAL is read back once a second and the device
// set up again when it differs, as after I2C_FAILS_OFFLINE failed accesses in a row.
class Ina226 {
public:
  bool begin(I2cBus& bus);
  void update();  // every loop pass

  bool online() const { return online_; }
  float currentA() const { return currentA_; }  // + = discharge
  float busV() const { return busV_; }
  uint32_t samples() const { return samples_; }   // counts new values (charge counting)
  uint32_t sampleMs() const { return sampleMs_; } // millis() of the newest value
  // Gain correction from the service calibration (1.0 = nominal shunt).
  void setTrim(float trim) { trim_ = trim; }

private:
  bool setup();
  bool read16(uint8_t reg, uint16_t& v);
  bool write16(uint8_t reg, uint16_t v);
  void failed();

  I2cBus* bus_ = nullptr;
  bool online_ = false;
  uint8_t fails_ = 0;
  float currentA_ = 0.0f;
  float busV_ = 0.0f;
  float trim_ = 1.0f;
  uint32_t samples_ = 0;
  uint32_t sampleMs_ = 0;
  uint32_t lastPoll_ = 0;
  uint32_t lastRetry_ = 0;
  uint32_t lastCheck_ = 0;
};
