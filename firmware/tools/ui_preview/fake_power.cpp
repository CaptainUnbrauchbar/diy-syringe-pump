// Power model of the carrier v2, see fake_power.h.
#include "fake_power.h"
#include <math.h>
#include <Arduino.h>
#include "fake_hw.h"
#include "sim.h"

namespace {

// Board wiring (Plan 3.12): fixed by the hardware, independent of the firmware's Pins.h.
constexpr uint8_t PIN_KILL = 12, PIN_WDT_KICK = 20, PIN_BUZZER = 28, PIN_VBAT = 26, PIN_VIN = 27, PIN_VBUS = 66;
constexpr double DIVIDER = 1220.0 / 220.0;   // VBAT_SENSE and VIN_SENSE: 1 M / 220 k
// BMS charge hold (Power::bmsChargeHold): released below 4.05 V per cell (BQ7791501: OV 4.25 V, 200 mV
// hysteresis); the swing measured on the first board 2026-10-28 was 11.73 ... 12.29 V at a 12.28 V pack.
constexpr double BMS_RELEASE_CELL_V = 4.05, HOLD_DIODE_V = 0.48, HOLD_RECHARGE_V = 12.3;
constexpr double R_FUSE_SHUNT = 0.030;       // F_BAT1 + R_INA1 20 mOhm (Plan 3.8: VBUS behind both)

// BQ24133 (Plan 3.3)
constexpr double ADAPTER_MIN_V = 5.5, ADAPTER_OVP_V = 17.6;
constexpr double CHARGE_A = 0.58, TERM_A = 0.058, CV_V = 12.6, RECHARGE_V = 12.3;
constexpr uint32_t STAT_BLINK_MS = 1000;     // 0.5 Hz: 1 s low, 1 s high
// LTC2955 (datasheet p. 4, 10-12)
constexpr uint32_t PB_DEBOUNCE_MS = 32, HARD_OFF_MS = 32 + 64 + 5200;
constexpr uint32_t KILL_BLANK_MS = 512, LOCKOUT_MS = 1000;
constexpr double ON_PIN_ADAPTER_V = 5.2;     // ON divider 100 k / 18 k, threshold 0.8 V
// TPS54302 EN divider 330 k / 68 k (Plan 3.7)
constexpr double FIVE_START_V = 7.0, FIVE_STOP_V = 6.0;
// Power-fail alarm (Plan 3.10)
constexpr double CAP_FULL_V = 4.6, CAP_TAU_MS = 700.0, CAP_HOLD_MIN_V = 3.0, PIEZO_MIN_V = 3.4;
constexpr double PIEZO_DROP_V_PER_S = 0.38;  // 2.5 mA from 6.6 mF
constexpr uint32_t ALM_CLR_MS = 10;
// STWD100 reset pulse 140 ... 280 ms
constexpr uint32_t WDT_PULSE_MS = 210;

simpower::Power g_p;

struct State {
  uint32_t lastMs = 0;
  bool init = false;
  // LTC2955
  bool pbDown = false;
  uint32_t pbSince = 0;
  bool pbArmed = true;       // the button was released since turn-on (a held turn-on press does not turn off)
  bool intLow = false;
  uint32_t intSince = 0;
  uint32_t onSinceMs = 0;
  uint32_t lockoutUntil = 0;
  bool adapterOnLevel = true;  // ON pin level as last seen (auto-on on its rising edge)
  bool vinPresent = true;      // the LTC2955 has supply
  // Expander outputs
  bool wdtEnHigh = true, almSetHigh = false, almClrHigh = false;
  uint32_t almClrSince = 0;
  // Watchdog
  uint32_t wdtDeadline = 0;
  bool runResetPending = false;
  int lastKick = -1;
  // Buzzer
  uint32_t buzzerSince = 0;
  // Board
  bool boardPowered = true;
  uint32_t generation = 0;
} g_s;

constexpr double OCV_TABLE[21] = {3.27, 3.61, 3.69, 3.71, 3.73, 3.75, 3.77, 3.79, 3.80, 3.82, 3.84,
                                  3.85, 3.87, 3.91, 3.95, 3.98, 4.02, 4.08, 4.11, 4.15, 4.20};

bool batteryReachable() { return g_p.batteryConnected && !g_p.fuseBlown && !g_p.bmsTripped; }

bool killHigh() {
  return sim::pinMode(PIN_KILL) != OUTPUT || sim::outputLevel(PIN_KILL) != 0;  // 10 k pull-up
}

double terminalV() {
  if (!g_p.batteryConnected || g_p.bmsTripped) return 0.0;
  return simpower::ocvPack() - g_p.batteryA * g_p.rIntOhm;
}

double vsysPPV() {
  if (simpower::adapterOk()) return g_p.adapterV - 0.05;
  return batteryReachable() ? terminalV() : 0.0;
}

double systemLoadW() {
  if (!g_p.on || !g_p.fiveVolt) return 0.0;
  const simworld::World& w = simworld::world();
  double p = g_p.baseLoadW;
  if (w.enabled) p += g_p.driverLoadW;
  if (w.servosMoving) p += g_p.servoLoadW;
  return p;
}

void turnOn(uint32_t now) {
  g_p.on = true;
  g_p.onEvents++;
  g_s.onSinceMs = now;
  g_s.pbArmed = !g_s.pbDown;
  g_s.intLow = false;
}

void turnOff(uint32_t now, simpower::OffReason why) {
  g_p.on = false;
  g_p.offEvents++;
  g_p.lastOff = why;
  g_s.lockoutUntil = now + LOCKOUT_MS;
  g_s.intLow = false;
}

void updateLtc2955(uint32_t now) {
  const bool vin = vsysPPV() > 1.5;
  if (!vin) {  // without supply the controller forgets everything
    if (g_p.on) turnOff(now, simpower::OffReason::NoInput);
    g_s.vinPresent = false;
    g_s.lockoutUntil = 0;
    g_s.adapterOnLevel = g_p.adapterV >= ON_PIN_ADAPTER_V;
    return;
  }
  const bool onLevel = g_p.adapterV >= ON_PIN_ADAPTER_V;
  const bool onRise = onLevel && !g_s.adapterOnLevel;
  g_s.adapterOnLevel = onLevel;
  g_s.vinPresent = true;
  if (!g_p.on) {
    if (static_cast<int32_t>(now - g_s.lockoutUntil) < 0) return;
    if (g_s.pbDown && now - g_s.pbSince >= PB_DEBOUNCE_MS) turnOn(now);
    else if (onRise && g_p.autoOn) turnOn(now);
    return;
  }
  if (!g_s.pbDown) g_s.pbArmed = true;
  if (now - g_s.onSinceMs >= KILL_BLANK_MS && !killHigh()) {
    turnOff(now, simpower::OffReason::Kill);
    return;
  }
  if (g_s.pbDown && g_s.pbArmed && now - g_s.pbSince >= PB_DEBOUNCE_MS) {
    if (!g_s.intLow) {
      g_s.intLow = true;
      g_s.intSince = g_s.pbSince + PB_DEBOUNCE_MS;
    }
    if (now - g_s.pbSince >= HARD_OFF_MS) turnOff(now, simpower::OffReason::HardOff);
  } else if (g_s.intLow && now - g_s.intSince >= g_p.intMinMs) {
    g_s.intLow = false;  // released before the timer ran out: turn-off aborted
  }
}

void updateCharger() {
  if (g_p.adapterV > ADAPTER_OVP_V) {  // OVPSET: input cut off, STAT blinks
    g_p.charger = simpower::Charger::Fault;
    return;
  }
  if (!simpower::adapterOk()) {
    g_p.charger = simpower::Charger::Sleep;
    return;
  }
  if (g_p.bmsTripped) g_p.bmsTripped = false;  // the charger pulls PACK- below BAT_NEG (review 13.10. 5)
  if (g_p.chargerFault || !g_p.batteryConnected || g_p.fuseBlown || g_p.bmsChargeHold) {
    g_p.charger = simpower::Charger::Fault;  // includes "battery absent"
    return;
  }
  const double ocv = simpower::ocvPack();
  switch (g_p.charger) {
    case simpower::Charger::Sleep:
    case simpower::Charger::Fault: g_p.charger = simpower::Charger::Charging; break;
    case simpower::Charger::Done:
      if (ocv < RECHARGE_V) g_p.charger = simpower::Charger::Charging;
      break;
    case simpower::Charger::Charging:
      if (ocv >= CV_V - TERM_A * g_p.rIntOhm) g_p.charger = simpower::Charger::Done;
      break;
  }
}

void updateBattery(uint32_t dtMs) {
  const double ocv = simpower::ocvPack();
  if (g_p.bmsChargeHold && ocv < 3 * BMS_RELEASE_CELL_V) g_p.bmsChargeHold = false;
  double i = 0.0;
  if (simpower::adapterOk()) {
    if (g_p.charger == simpower::Charger::Charging && batteryReachable()) {
      const double cv = (CV_V - ocv) / g_p.rIntOhm;
      i = -(cv < CHARGE_A ? (cv > 0.0 ? cv : 0.0) : CHARGE_A);
    }
  } else if (batteryReachable()) {
    const double pw = systemLoadW();
    if (pw > 0.0 && ocv > 1.0) {
      i = pw / ocv;
      for (int k = 0; k < 3; k++) i = pw / (ocv - i * g_p.rIntOhm);
    }
  }
  g_p.batteryA = i;
  const double dSoc = i * (dtMs / 3600000.0) / (g_p.capacityMah / 1000.0) * 100.0;
  g_p.socPct -= dSoc;
  if (g_p.socPct > 100.0) g_p.socPct = 100.0;
  if (g_p.socPct < 0.0) g_p.socPct = 0.0;
  // BQ77915 undervoltage 2.8 V per cell under load: discharge FETs open until the adapter comes
  if (batteryReachable() && i > 0.0 && (ocv - i * g_p.rIntOhm < 3 * 2.8 || g_p.socPct <= 0.0)) {
    g_p.bmsTripped = true;
    g_p.batteryA = 0.0;
  }
}

void updateRails() {
  const double vsw = simpower::vsysSwV();
  if (!g_p.fiveVolt && vsw >= FIVE_START_V) g_p.fiveVolt = true;
  if (g_p.fiveVolt && vsw < FIVE_STOP_V) g_p.fiveVolt = false;
  const bool powered = g_p.fiveVolt || g_p.usb;
  if (!powered && g_p.buzzerOn) simpower::onOutput(PIN_BUZZER, 0);
  if (!powered && g_s.boardPowered) g_s.generation++;  // 3.3 V gone: expander, INA226 restart at POR
  g_s.boardPowered = powered;
}

void updateLatch(uint32_t now, uint32_t dtMs) {
  if (g_p.fiveVolt) {
    g_p.capV += (CAP_FULL_V - g_p.capV) * (1.0 - exp(-static_cast<double>(dtMs) / CAP_TAU_MS));
  } else if (g_p.alarmArmed && g_p.capV >= PIEZO_MIN_V) {
    g_p.capV -= PIEZO_DROP_V_PER_S * dtMs / 1000.0;  // Q_PF switches the piezo onto the capacitors
    g_p.powerFailBeepMs += dtMs;
  } else {
    g_p.capV -= 0.001 * dtMs / 1000.0;
  }
  if (g_p.capV < 0.0) g_p.capV = 0.0;
  if (g_p.alarmArmed && g_p.capV < CAP_HOLD_MIN_V) g_p.alarmArmed = false;  // the hold loses its supply
  if (g_s.almSetHigh && g_p.capV > CAP_HOLD_MIN_V && !g_p.latchBroken) g_p.alarmArmed = true;
  else if (g_s.almClrHigh && now - g_s.almClrSince >= ALM_CLR_MS) g_p.alarmArmed = false;
}

void updateWatchdog(uint32_t now) {
  const bool en = !g_s.wdtEnHigh && g_s.boardPowered;
  if (en && !g_p.wdtEnabled) g_s.wdtDeadline = now + g_p.wdtTimeoutMs;
  g_p.wdtEnabled = en;
  if (!en || static_cast<int32_t>(now - g_s.wdtDeadline) < 0) return;
  g_p.runResets++;
  if (g_p.wdtJumper) g_s.runResetPending = true;
  g_s.wdtDeadline = now + WDT_PULSE_MS + g_p.wdtTimeoutMs;
}

}  // namespace

namespace simpower {

Power& power() { return g_p; }

void reset() {
  g_p = Power();
  g_s = State();
  g_s.lastMs = sim::now();
  g_s.onSinceMs = sim::now() - KILL_BLANK_MS;  // switched on a while ago
  g_s.init = true;
  g_p.charger = Charger::Charging;
  update();
}

void update() {
  if (!g_s.init) reset();
  const uint32_t now = sim::now();
  const uint32_t dt = now - g_s.lastMs;
  g_s.lastMs = now;
  updateLtc2955(now);
  updateCharger();
  updateBattery(dt);
  updateRails();
  updateLatch(now, dt);
  updateWatchdog(now);
}

double ocvCell(double soc) {
  if (soc <= 0.0) return OCV_TABLE[0];
  if (soc >= 100.0) return OCV_TABLE[20];
  const double x = soc / 5.0;
  const int i = static_cast<int>(x);
  return OCV_TABLE[i] + (OCV_TABLE[i + 1] - OCV_TABLE[i]) * (x - i);
}

double ocvPack() { return 3.0 * ocvCell(g_p.socPct); }

// The battery detection of the BQ24133 against a pack whose BMS holds charging: 1 s of 8 mA discharge
// (the pack minus the body diode of the charge FET), then 125 mA up to its recharge threshold.
double holdNodeV() { return sim::now() % 1500 < 1000 ? terminalV() - HOLD_DIODE_V : HOLD_RECHARGE_V; }
bool holdSwings() { return g_p.bmsChargeHold && adapterOk() && batteryReachable(); }

double batPosV() {
  update();
  if (holdSwings()) return holdNodeV();
  // Without a pack the charger output reaches BAT_POS through the fuse (first board 2026-10-28: 12.5 V).
  if (!g_p.batteryConnected) return adapterOk() && !g_p.fuseBlown ? CV_V : 0.0;
  return terminalV();
}

double vbatChgV() {
  update();
  if (holdSwings()) return holdNodeV();
  if (batteryReachable()) return terminalV() - g_p.batteryA * R_FUSE_SHUNT;
  return adapterOk() ? CV_V : 0.0;  // no battery behind the fuse: the charger output
}

double vsysSwV() { return g_p.on ? vsysPPV() : 0.0; }

bool adapterOk() { return g_p.adapterV >= ADAPTER_MIN_V && g_p.adapterV <= ADAPTER_OVP_V; }

bool driveSupply() {
  update();
  return g_p.fiveVolt;
}

bool boardPowered() {
  update();
  return g_s.boardPowered;
}

uint32_t powerGeneration() {
  update();
  return g_s.generation;
}

bool statHigh() {
  update();
  switch (g_p.charger) {
    case Charger::Charging: return false;
    case Charger::Fault: return (sim::now() / STAT_BLINK_MS) % 2 != 0;
    default: return true;  // done, or sleep (STAT high-Z, pulled up)
  }
}

bool intHigh() {
  update();
  return !g_s.intLow;
}

bool almStateHigh() {
  update();
  return !g_p.alarmArmed;
}

bool alarmSounding() {
  update();
  return !g_p.fiveVolt && g_p.alarmArmed && g_p.capV >= PIEZO_MIN_V;
}

double shuntA() {
  update();
  return g_p.batteryA;
}

void setAdapter(float volts) {
  update();
  g_p.adapterV = volts;
  update();
}

void setBatteryConnected(bool connected) {
  update();
  g_p.batteryConnected = connected;
  update();
}

void setUsb(bool usb) {
  update();
  g_p.usb = usb;
  update();
}

void compatSupply(float volts) {
  update();
  const bool supplied = volts >= 5.0f;
  g_p.usb = !supplied;
  g_p.batteryConnected = supplied;
  g_p.adapterV = supplied ? volts : 0.0f;
  update();
}

void setPowerKey(bool down) {
  update();
  if (down == g_s.pbDown) return;
  g_s.pbDown = down;
  g_s.pbSince = sim::now();
}

void expanderOutputs(bool wdtEnHigh, bool almSetHigh, bool almClrHigh) {
  update();
  const uint32_t now = sim::now();
  if (almSetHigh && !g_s.almSetHigh) {
    g_p.almSetRises++;
    if (g_p.capV > CAP_HOLD_MIN_V && !g_p.latchBroken) g_p.alarmArmed = true;  // the FETs switch within microseconds
  }
  if (almClrHigh && !g_s.almClrHigh) g_s.almClrSince = now;
  g_s.wdtEnHigh = wdtEnHigh;
  g_s.almSetHigh = almSetHigh;
  g_s.almClrHigh = almClrHigh;
  update();
}

bool takeRunReset() {
  update();
  const bool r = g_s.runResetPending;
  g_s.runResetPending = false;
  return r;
}

void onOutput(uint8_t pin, int level) {
  const uint32_t now = sim::now();
  if (pin == PIN_WDT_KICK) {
    const int l = level ? 1 : 0;
    if (l != g_s.lastKick) {
      g_s.lastKick = l;
      update();
      if (g_p.wdtEnabled) g_s.wdtDeadline = now + g_p.wdtTimeoutMs;
    }
  } else if (pin == PIN_BUZZER) {
    const bool on = level != 0;
    if (on == g_p.buzzerOn) return;
    g_p.buzzerOn = on;
    if (on) {
      g_s.buzzerSince = now;
      g_p.buzzerFreqHz = sim::pwmFreq();
      static uint32_t chimeSeq = 0;
      if (g_p.buzzerFreqHz == 880 && g_p.buzzerLastFreqHz != 1109) {
        chimeSeq++;
        g_p.buzzerChime = static_cast<int32_t>(chimeSeq);
      } else if (g_p.buzzerFreqHz == 1319 && g_p.buzzerLastFreqHz != 1109) {
        chimeSeq++;
        g_p.buzzerChime = -static_cast<int32_t>(chimeSeq);
      }
      return;
    }
    const uint32_t len = now - g_s.buzzerSince;
    if (g_p.buzzerPulses == 0) {
      g_p.buzzerFirstOnMs = g_s.buzzerSince;
      g_p.buzzerFirstLenMs = len;
      g_p.buzzerFirstFreqHz = g_p.buzzerFreqHz;
    }
    g_p.buzzerPulses++;
    g_p.buzzerLastLenMs = len;
    g_p.buzzerLastFreqHz = g_p.buzzerFreqHz;
  }
}

int onInput(uint8_t pin) { return pin == PIN_VBUS ? (g_p.usb ? HIGH : LOW) : -1; }

// The sense nodes: 1 M / 220 k (180 kOhm) with 100 nF at the pin. From the reset of the Pico until the
// core switches the pad to the ADC, the pad pull-down (reset default, about 60 kOhm) holds the node at
// a quarter (the boot takes far longer than the 4.5 ms to drain it); then it charges with
// 180 kOhm * 100 nF = 18 ms. Only this start matters: later changes are slower than the firmware
// smoothing anyway.
constexpr double SENSE_PULLED = 60.0 / (60.0 + 180.0);
constexpr double SENSE_TAU_US = 18000.0;

int analog(uint8_t pin) {
  if (pin != PIN_VBAT && pin != PIN_VIN) return -1;
  update();
  double v = pin == PIN_VBAT ? batPosV() : g_p.adapterV;
  uint64_t sinceUs = 0;
  if (!sim::adcPadReleased(pin, sinceUs)) {
    v *= SENSE_PULLED;
  } else if (sinceUs < 20 * SENSE_TAU_US) {
    v -= v * (1.0 - SENSE_PULLED) * exp(-static_cast<double>(sinceUs) / SENSE_TAU_US);
  }
  const double raw = v / DIVIDER / 3.3 * 4095.0;
  return raw < 0.0 ? 0 : raw > 4095.0 ? 4095 : static_cast<int>(raw + 0.5);
}

}  // namespace simpower
