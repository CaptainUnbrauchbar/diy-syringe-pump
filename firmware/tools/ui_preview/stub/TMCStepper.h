#pragma once
#include <stdint.h>
// The calls of hw/Motor.cpp and the pump (GSTAT through Motor::driver()). Each register access goes
// to the simulated TMC2209 in fake_hw.cpp (namespace simtmc): it answers only with 12 V and a
// connected UART (no answer reads as 0), loses its configuration with the 12 V or a reset, and
// models the GSTAT flags (reset, drv_err) with write-1-to-clear.
namespace simtmc {
bool online();                       // the UART answers
void setMicrosteps(uint16_t ms);     // CHOPCONF.mres (with GCONF.mstep_reg_select from begin())
void setToff(uint8_t toff);          // re-enables the outputs after drv_err once the error is gone
uint8_t gstat();
void clearGstat(uint8_t mask);
uint32_t drvStatus();
void setChopper(bool spreadCycle, uint32_t tpwmthrs);  // DRV_STATUS.stealth follows the step rate
void setCurrent(uint16_t mA);        // IRUN as TMCStepper::rms_current() sets it (DRV_STATUS.cs_actual)
}  // namespace simtmc

class TMC2209Stepper {
public:
  template <class T> TMC2209Stepper(T*, float, unsigned char) {}
  void begin() {}
  void I_scale_analog(bool) {}
  void toff(uint8_t t) { simtmc::setToff(t); }
  void blank_time(uint8_t) {}
  void intpol(bool) {}
  void microsteps(uint16_t ms) { simtmc::setMicrosteps(ms); }
  void iholddelay(uint8_t) {}
  void TPOWERDOWN(uint8_t) {}
  void rms_current(uint16_t mA) { simtmc::setCurrent(mA); }
  void rms_current(uint16_t mA, float) { simtmc::setCurrent(mA); }
  void pwm_autoscale(bool) {}
  // StealthChop set-up; the simulated chip has "learned" PWM_OFS_AUTO 30 / PWM_GRAD_AUTO 20.
  void pwm_autograd(bool) {}
  void pwm_lim(uint8_t) {}
  void pwm_reg(uint8_t) {}
  void pwm_freq(uint8_t) {}
  void pwm_ofs(uint8_t v) { pwmOfs = v; }
  void pwm_grad(uint8_t v) { pwmGrad = v; }
  uint8_t pwmOfs = 0, pwmGrad = 0;  // last written start values (tests)
  uint32_t PWM_AUTO() { return simtmc::online() ? (30u | (20u << 16)) : 0; }
  uint32_t pwmScaleSum = 40;  // PWM_SCALE_SUM (tests: 255 = out of voltage)
  uint32_t PWM_SCALE() { return simtmc::online() ? pwmScaleSum : 0; }
  uint32_t TSTEP() { return simtmc::online() ? 0xFFFFF : 0; }
  uint32_t GCONF() { return simtmc::online() ? 0x1C0 : 0; }
  uint32_t CHOPCONF() { return simtmc::online() ? 0x12020053 : 0; }
  uint32_t PWMCONF() { return simtmc::online() ? 0xC81D0E24 : 0; }
  uint32_t IHOLD_IRUN() { return 0x80C06; }
  void en_spreadCycle(bool on) {
    spreadCycle = on;
    simtmc::setChopper(spreadCycle, tpwmthrs);
  }
  void TPWMTHRS(uint32_t v) {
    tpwmthrs = v;
    simtmc::setChopper(spreadCycle, tpwmthrs);
  }
  bool spreadCycle = false;  // last written (tests)
  uint32_t tpwmthrs = 0;
  void TCOOLTHRS(uint32_t) {}
  void SGTHRS(uint8_t) {}
  uint8_t test_connection() { return simtmc::online() ? 0 : 1; }
  uint8_t version() { return simtmc::online() ? 0x21 : 0; }
  uint32_t DRV_STATUS() { return simtmc::drvStatus(); }
  uint16_t SG_RESULT() { return 0; }
  uint8_t GSTAT() { return simtmc::gstat(); }
  void GSTAT(uint8_t clear) { simtmc::clearGstat(clear); }
};
