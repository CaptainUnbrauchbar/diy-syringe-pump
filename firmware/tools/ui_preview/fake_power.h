#pragma once
// Power model of the carrier v2 (fake_power.cpp), behind the pins and the I2C models (fake_i2c.cpp):
//   - adapter at J3, LiPo 3S pack with BMS (BQ77915) and fuse F_BAT1;
//   - charger BQ24133 with power path: adapter -> system, else battery -> system; CC 0.58 A, CV
//     12.6 V, termination at 1/10 of the charge current, recharge below 4.1 V per cell; STAT low =
//     charging, high = done / sleep, blinking at 0.5 Hz = fault, no battery or input over-voltage
//     (above 17.6 V the input is cut off, the system runs from the battery; Plan 3.3);
//   - on/off controller LTC2955-2 with the P-FET switch: push button (32 ms debounce), INT low at
//     least 32 ms and while the button is held, hard off after 64 ms + 5.2 s, KILL ignored 512 ms
//     after turn-on, 1 s lockout after turn-off, auto-on on the rising edge of the adapter (3.7);
//   - 5 V step-down TPS54302 with its EN divider: starts at 7.0 V, stops at 6.0 V on VSYS_SW;
//   - external watchdog STWD100: on while WDT_EN (expander P12) is low, any edge on GP20 restarts
//     it, on expiry a reset pulse on RUN (3.9);
//   - power-fail alarm: storage capacitors charged from +5 V, latch armed by ALM_SET, cleared by
//     ALM_CLR held >= 10 ms, ALM_STATE low = armed; +5 V lost while armed = the piezo sounds (3.10);
//   - recorder of the normal buzzer path on GP28.
// Times and thresholds from the datasheets in pcb/datasheets and pcb/Plan_Carrier_v2.md (section
// numbers above). Rails are ideal (no capacitor discharge times).
#include <stdint.h>

namespace simpower {

enum class Charger : uint8_t { Sleep, Charging, Done, Fault };
enum class OffReason : uint8_t { None, Kill, HardOff, NoInput };

struct Power {
  // --- Inputs (set by the tests) ---
  float adapterV = 15.0f;          // at J3 (Mean Well 15 V); 0 = unplugged
  bool usb = false;                // Pico on a USB cable: it runs (and the expander, INA226, FRAM) without +5 V
  bool batteryConnected = true;    // XT30 plugged
  double socPct = 80.0;            // true state of charge of the pack
  double capacityMah = 1050.0;     // true usable capacity
  double rIntOhm = 0.15;           // pack internal resistance
  bool fuseBlown = false;          // F_BAT1 (5 A)
  bool bmsTripped = false;         // BQ77915 opened its FETs (UV, OCD, SCD): only the adapter brings it back
  bool chargerFault = false;       // BQ24133 fault (TS, timer, OVP): STAT blinks, no charging
  // BQ77915 keeps its charge FET off: it assumes an overvoltage after a reset and releases it only when
  // every cell is below 4.05 V (BQ7791501). Discharging works; with the adapter the BQ24133 sees no
  // battery (STAT blinks) and BAT_POS swings between the pack minus the body diode and 12.3 V.
  bool bmsChargeHold = false;
  bool autoOn = true;              // JP_AUTOON fitted: plugging the adapter switches on
  bool wdtJumper = true;           // JP_WDT fitted: WDO of the STWD100 reaches RUN
  uint32_t wdtTimeoutMs = 1600;    // STWD100: 1.12 ... 2.24 s
  double baseLoadW = 1.5;          // Pico, display, logic (5 V step-down)
  double driverLoadW = 2.0;        // TMC2209 enabled (hold current)
  double servoLoadW = 2.5;         // servos moving
  uint32_t intMinMs = 32;          // LTC2955 minimum ~INT pulse: 32 ms typical, 19 ms worst case
  bool latchBroken = false;        // fault injection: ALM_SET does not arm the latch

  // --- Model state (outputs) ---
  bool on = true;                  // LTC2955 enable: VSYS_SW switched on
  bool fiveVolt = true;            // +5 V of the step-down
  Charger charger = Charger::Charging;
  double batteryA = 0.0;           // current out of the pack, + = discharge, - = charge
  double capV = 4.6;               // storage capacitors of the power-fail alarm
  bool alarmArmed = false;         // latch (Q_HOLD)
  uint32_t almSetRises = 0;        // rising edges of ALM_SET (a start-up glitch would show here)
  uint32_t powerFailBeepMs = 0;    // piezo time fed from the storage capacitors
  uint32_t onEvents = 0;
  uint32_t offEvents = 0;
  OffReason lastOff = OffReason::None;
  bool wdtEnabled = false;
  uint32_t runResets = 0;          // reset pulses of the STWD100 on RUN
  uint32_t buzzerPulses = 0;       // pulses on GP28 since reset()
  uint32_t buzzerFirstOnMs = 0;    // sim time of the first pulse
  uint32_t buzzerFirstLenMs = 0;
  uint32_t buzzerLastLenMs = 0;
  uint32_t buzzerFreqHz = 2700;
  uint32_t buzzerFirstFreqHz = 0;
  uint32_t buzzerLastFreqHz = 0;
  int32_t buzzerChime = 0;         // signed counter: > 0 ascending startup chime, < 0 descending shutdown chime
  bool buzzerOn = false;
};

Power& power();
void reset();               // board switched on: adapter 15 V, battery 80 %, latch off, watchdog off
void update();              // moves the model to sim::now(); called by simworld::tick() and the getters

// Rails and signals
double ocvPack();           // open-circuit voltage of the pack
double batPosV();           // BAT_POS: VBAT_SENSE divider, before the fuse
double vbatChgV();          // VBAT_CHG: INA226 VBUS, behind fuse and shunt
double vsysSwV();
bool adapterOk();           // 5.5 ... 17.6 V (UVLO, OVPSET of the BQ24133)
bool driveSupply();         // +5 V on: motor driver (VSYS_SW) and servos (+5 V) have their supply
bool boardPowered();        // the Pico runs (+5 V or USB)
uint32_t powerGeneration(); // counts board power losses: the 3.3 V devices restart from their POR state
bool statHigh();            // CHG_STAT (expander P10)
bool intHigh();             // LTC2955 ~INT (expander P11), high = idle
bool almStateHigh();        // ALM_STATE (expander P15), high = not armed
bool alarmSounding();       // the piezo runs from the storage capacitors (power lost while armed)
double shuntA();            // current through the INA226 shunt (= battery current, + = discharge)

// Inputs (update the model before and after the change, so edges are seen)
void setAdapter(float volts);
void setBatteryConnected(bool connected);
void setUsb(bool usb);
// sim::setSupplyVolts() of the 0.3 tests: < 5 V = the board on USB only (no adapter, no battery: the
// drive has no supply), otherwise an adapter of that voltage and the battery connected (switched on
// by the auto-on).
void compatSupply(float volts);
void setPowerKey(bool down);                         // push button at J_PWR1
void expanderOutputs(bool wdtEnHigh, bool almSetHigh, bool almClrHigh);  // P12, P13, P14 levels
bool takeRunReset();        // true once after the watchdog pulsed RUN: the harness reboots the firmware warm

// Pin hooks (installed through fake_hw.cpp)
void onOutput(uint8_t pin, int level);  // GP20 watchdog kick, GP28 buzzer
int onInput(uint8_t pin);               // VBUS sense (WL_GPIO2 = pin 66), -1 = not mine
int analog(uint8_t pin);                // GP26 VBAT_SENSE, GP27 VIN_SENSE (12 bit), -1 = not mine

// LiPo open-circuit voltage per cell over the state of charge (0 ... 100 %), the table the firmware
// uses as well (app/Battery).
double ocvCell(double socPct);

}  // namespace simpower
