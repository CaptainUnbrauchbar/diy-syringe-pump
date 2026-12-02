#pragma once
#include "../hw/Fram.h"
#include "../hw/I2cBus.h"
#include "../hw/Ina226.h"
#include "../hw/PortExpander.h"
#include "../hw/PowerControl.h"
#include "../hw/PowerMonitor.h"

// The parts of the carrier v2 on the I2C bus and around the power path (pcb/Plan_Carrier_v2.md
// 3.7-3.12): port expander, battery current, FRAM, on/off controller, external watchdog, power-fail
// alarm latch, charge status and the voltage sensing (VIN_SENSE, VBAT_SENSE).
struct Board {
  I2cBus& i2c;
  PortExpander& expander;
  Ina226& ina;
  Fram& fram;
  PowerSwitch& powerSwitch;
  ExtWatchdog& watchdog;
  AlarmLatch& alarmLatch;
  ChargeStatus& charge;
  PowerMonitor& analog;
};
