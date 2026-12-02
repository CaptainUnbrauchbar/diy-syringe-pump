// Board bring-up for the DIY Perfusor carrier v2 - Raspberry Pi Pico 2 W.
//
// Checks the carrier block by block, independent of the pump firmware (own small drivers, nothing from
// diy_perfusor/src). Use it on a new board before the firmware: every block can be tested alone, and
// "a" runs the automatic checks and prints a table.
//
// Board: Raspberry Pi Pico 2W (arduino-pico). Libraries: TMCStepper, Servo (in the core).
// Serial monitor: 115200 baud, line ending any. The sketch waits up to 10 s for the monitor.
//
// Safe start (pcb/Plan_Carrier_v2.md 3.10): KILL high at once (else the LTC2955 switches off), the
// external watchdog fed from the first line and then switched off (after a watchdog reset the expander
// keeps WDT_EN), motor driver off (EN high), servos without pulses, buzzer off. The expander is set up
// output register first, then the configuration (no ALM_SET spike). GP26/GP27 are read with
// analogRead only (no pinMode: erratum E9).
//
// Things to measure and note in the firmware (Config.h, Settings): TMC_R_SENSE (marking on the module),
// the buzzer current at 4 V, the ADC trims printed by "5", whether the TMC2209 answers without motor
// supply ("t" on USB only), how the servos behave during a reset ("s" -> "r").

#include <Servo.h>
#include <TMCStepper.h>
#include <Wire.h>

// --- Pins (diy_perfusor/src/Pins.h) -------------------------------------------------------------
constexpr uint8_t PIN_SERVO_REAR = 0, PIN_SERVO_FRONT = 5;
constexpr uint8_t PIN_LED_GREEN = 1;
constexpr uint8_t PIN_STEP = 2, PIN_DIR = 3, PIN_EN = 4;
constexpr uint8_t PIN_HX_SCK = 6, PIN_HX_DOUT = 7;
constexpr uint8_t PIN_TMC_TX = 8, PIN_TMC_RX = 9;
constexpr uint8_t PIN_KILL = 12;
constexpr uint8_t PIN_START_STOP = 13;
constexpr uint8_t PIN_FLANGE = 14, PIN_LIMIT_RIGHT = 15, PIN_LIMIT_LEFT = 21;
constexpr uint8_t PIN_SDA = 16, PIN_SCL = 17;
constexpr uint8_t PIN_WDT_KICK = 20;
constexpr uint8_t PIN_VBAT = 26, PIN_VIN = 27;
constexpr uint8_t PIN_BUZZER = 28;

constexpr uint8_t ADDR_XP = 0x20, ADDR_INA = 0x40, ADDR_FRAM = 0x50;

// TCA9555 registers and port 1 bits (P1x = bit x of port 1)
constexpr uint8_t XP_IN0 = 0x00, XP_IN1 = 0x01, XP_OUT0 = 0x02, XP_OUT1 = 0x03, XP_CFG0 = 0x06, XP_CFG1 = 0x07;
constexpr uint8_t P1_CHG_STAT = 0, P1_PWR_INT = 1, P1_WDT_EN = 2, P1_ALM_SET = 3, P1_ALM_CLR = 4, P1_ALM_STATE = 5,
                  P1_INA_ALERT = 6, P1_LED_RED = 7;
constexpr uint8_t OUT1_START = 0x04;  // WDT_EN high (watchdog off), alarm pulses low, LED off
constexpr uint8_t CFG1 = 0x63;        // inputs P10, P11, P15, P16; outputs P12, P13, P14, P17
constexpr uint8_t CFG0_IDLE = 0xF8;   // P00-P02 key columns driven (low), P03-P07 inputs

// INA226: 20 mOhm shunt, current LSB 125 uA (CAL 2048), averaging 128
constexpr uint8_t INA_CONFIG = 0x00, INA_SHUNT = 0x01, INA_BUS = 0x02, INA_CURRENT = 0x04, INA_CAL = 0x05,
                  INA_MANUF = 0xFE, INA_DIE = 0xFF;
constexpr uint16_t INA_CONFIG_VALUE = 0x4927, INA_CAL_VALUE = 2048;
constexpr float INA_CURRENT_LSB_A = 0.000125f;

constexpr float SENSE_DIVIDER = 1220.0f / 220.0f;  // 1 M / 220 k at VBAT_SENSE and VIN_SENSE
constexpr float TMC_R_SENSE = 0.11f;               // TO CHECK on the module (marking R110)
constexpr uint16_t FRAM_TEST_ADDR = 0x1FF0;        // 16 free bytes behind the event ring of the firmware
constexpr uint32_t WDT_MAGIC = 0x57445431;         // "WDT1"

const char* const KEY_NAMES[6] = {"Up", "Down", "Left", "Right", "OK", "Syringe"};  // bit row * 3 + column

TMC2209Stepper tmc(&Serial2, TMC_R_SENSE, 0);
Servo servoRear, servoFront;
uint8_t out1 = OUT1_START;
bool wdtKicks = true;  // false only during the watchdog test

// --- Small helpers --------------------------------------------------------------------------------

void kick() {
  static bool level = false;
  if (!wdtKicks) return;
  level = !level;
  digitalWrite(PIN_WDT_KICK, level);
}

// delay() that keeps feeding the watchdog
void wait(uint32_t ms) {
  const uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    kick();
    delay(1);
  }
}

bool keyWaiting() { return Serial.available() > 0; }

char readKey() {
  while (!Serial.available()) kick();
  const char c = static_cast<char>(Serial.read());
  delay(5);
  while (Serial.available()) {  // drop the line ending
    const int n = Serial.peek();
    if (n == '\r' || n == '\n') Serial.read();
    else break;
  }
  return c;
}

void flushInput() {
  while (Serial.available()) Serial.read();
}

const char* bits8(uint8_t v) {
  static char s[9];
  for (int i = 0; i < 8; i++) s[i] = (v & (0x80 >> i)) ? '1' : '0';
  s[8] = '\0';
  return s;
}

// --- I2C ------------------------------------------------------------------------------------------

bool i2cProbe(uint8_t a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}

bool regWrite8(uint8_t a, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

bool regRead8(uint8_t a, uint8_t reg, uint8_t& v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(a, static_cast<uint8_t>(1)) != 1) return false;
  v = static_cast<uint8_t>(Wire.read());
  return true;
}

bool regWrite16(uint8_t a, uint8_t reg, uint16_t v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  Wire.write(static_cast<uint8_t>(v >> 8));
  Wire.write(static_cast<uint8_t>(v));
  return Wire.endTransmission() == 0;
}

bool regRead16(uint8_t a, uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(a, static_cast<uint8_t>(2)) != 2) return false;
  v = static_cast<uint16_t>(Wire.read() << 8);
  v = static_cast<uint16_t>(v | Wire.read());
  return true;
}

bool framWrite(uint16_t addr, const uint8_t* d, uint8_t n) {
  Wire.beginTransmission(ADDR_FRAM);
  Wire.write(static_cast<uint8_t>(addr >> 8));
  Wire.write(static_cast<uint8_t>(addr));
  for (uint8_t i = 0; i < n; i++) Wire.write(d[i]);
  return Wire.endTransmission() == 0;
}

bool framRead(uint16_t addr, uint8_t* d, uint8_t n) {
  Wire.beginTransmission(ADDR_FRAM);
  Wire.write(static_cast<uint8_t>(addr >> 8));
  Wire.write(static_cast<uint8_t>(addr));
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(ADDR_FRAM, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) d[i] = static_cast<uint8_t>(Wire.read());
  return true;
}

// --- Port expander --------------------------------------------------------------------------------

bool xpSetup() {
  // Output register before the configuration: the outputs start at their intended level.
  return regWrite8(ADDR_XP, XP_OUT0, 0x00) && regWrite8(ADDR_XP, XP_OUT1, out1) &&
         regWrite8(ADDR_XP, XP_CFG1, CFG1) && regWrite8(ADDR_XP, XP_CFG0, CFG0_IDLE);
}

bool xpOut1(uint8_t bit, bool high) {
  out1 = high ? static_cast<uint8_t>(out1 | (1u << bit)) : static_cast<uint8_t>(out1 & ~(1u << bit));
  return regWrite8(ADDR_XP, XP_OUT1, out1);
}

bool xpIn1(uint8_t& v) { return regRead8(ADDR_XP, XP_IN1, v); }

bool xpIn1Bit(uint8_t bit, bool& high) {
  uint8_t v = 0;
  if (!xpIn1(v)) return false;
  high = (v >> bit) & 1u;
  return true;
}

// Key matrix: one column driven low at a time (the others high impedance), rows read. rowsDrive =
// the other way round (diodes in v1 direction on the key carrier, see the plan: KEY_SCAN_ROWS).
bool scanKeys(uint8_t& mask, bool rowsDrive) {
  mask = 0;
  for (uint8_t d = 0; d < (rowsDrive ? 2 : 3); d++) {
    const uint8_t drive = rowsDrive ? static_cast<uint8_t>(1u << (3 + d)) : static_cast<uint8_t>(1u << d);
    uint8_t in = 0xFF;
    if (!regWrite8(ADDR_XP, XP_CFG0, static_cast<uint8_t>(0xFF & ~drive))) return false;
    if (!regRead8(ADDR_XP, XP_IN0, in)) return false;
    for (uint8_t s = 0; s < (rowsDrive ? 3 : 2); s++) {
      const uint8_t sense = rowsDrive ? s : static_cast<uint8_t>(3 + s);
      if (in & (1u << sense)) continue;
      const uint8_t row = rowsDrive ? d : s, col = rowsDrive ? s : d;
      mask = static_cast<uint8_t>(mask | (1u << (row * 3 + col)));
    }
  }
  return regWrite8(ADDR_XP, XP_CFG0, CFG0_IDLE);
}

// --- INA226 / ADC ---------------------------------------------------------------------------------

bool inaSetup() { return regWrite16(ADDR_INA, INA_CONFIG, INA_CONFIG_VALUE) && regWrite16(ADDR_INA, INA_CAL, INA_CAL_VALUE); }

bool inaRead(float& busV, float& currentA, float& shuntMv) {
  uint16_t b = 0, c = 0, s = 0;
  if (!regRead16(ADDR_INA, INA_BUS, b) || !regRead16(ADDR_INA, INA_CURRENT, c) || !regRead16(ADDR_INA, INA_SHUNT, s))
    return false;
  busV = b * 0.00125f;
  currentA = static_cast<int16_t>(c) * INA_CURRENT_LSB_A;
  shuntMv = static_cast<int16_t>(s) * 0.0025f;
  return true;
}

float adcVolts(uint8_t pin) {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(pin);
  return sum / 16.0f / 4095.0f * 3.3f * SENSE_DIVIDER;
}

// --- HX711 ----------------------------------------------------------------------------------------

// One sample (channel A, gain 128), false when DOUT does not go low within timeoutMs.
bool hxRead(int32_t& v, uint32_t timeoutMs) {
  const uint32_t t0 = millis();
  while (digitalRead(PIN_HX_DOUT)) {
    kick();
    if (millis() - t0 > timeoutMs) return false;
  }
  uint32_t raw = 0;
  noInterrupts();
  for (int i = 0; i < 24; i++) {
    digitalWrite(PIN_HX_SCK, HIGH);
    delayMicroseconds(1);
    raw = (raw << 1) | (digitalRead(PIN_HX_DOUT) ? 1u : 0u);
    digitalWrite(PIN_HX_SCK, LOW);
    delayMicroseconds(1);
  }
  digitalWrite(PIN_HX_SCK, HIGH);  // 25th pulse: channel A, gain 128 next
  delayMicroseconds(1);
  digitalWrite(PIN_HX_SCK, LOW);
  interrupts();
  if (raw & 0x800000u) raw |= 0xFF000000u;
  v = static_cast<int32_t>(raw);
  return true;
}

// --- Switches -------------------------------------------------------------------------------------

void printSwitches() {
  Serial.printf("flange %s | right limit %s | left limit %s | Start/Stop %s\n",
                digitalRead(PIN_FLANGE) ? "free" : "SYRINGE", digitalRead(PIN_LIMIT_RIGHT) ? "HIT/open wire" : "ok",
                digitalRead(PIN_LIMIT_LEFT) ? "HIT/open wire" : "ok", digitalRead(PIN_START_STOP) ? "-" : "PRESSED");
}

// --- Tests ----------------------------------------------------------------------------------------

void testI2cScan() {
  Serial.println("\n[1] I2C scan (GP16/GP17, 400 kHz)");
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    kick();
    if (!i2cProbe(a)) continue;
    found++;
    const char* name = a == ADDR_XP ? "TCA9555 port expander" : a == ADDR_INA ? "INA226 battery current"
                       : a == ADDR_FRAM                       ? "FM24CL64B FRAM"
                                                              : "unexpected";
    Serial.printf("  0x%02X  %s\n", a, name);
  }
  Serial.printf("  %d device(s); expected 0x20, 0x40, 0x50\n", found);
}

void testExpander() {
  Serial.println("\n[2] Port expander: registers, inputs live. r = red LED on/off, any other key = back");
  uint8_t c0 = 0, c1 = 0, o1 = 0;
  if (!regRead8(ADDR_XP, XP_CFG0, c0) || !regRead8(ADDR_XP, XP_CFG1, c1) || !regRead8(ADDR_XP, XP_OUT1, o1)) {
    Serial.println("  NO REPLY from 0x20");
    return;
  }
  Serial.printf("  CFG0 0x%02X (expect 0xF8)  CFG1 0x%02X (expect 0x63)  OUT1 0x%02X\n", c0, c1, o1);
  Serial.println("  IN1 = P17..P10: LED ALERT ALM_STATE ALM_CLR ALM_SET WDT_EN PWR_INT CHG_STAT");
  flushInput();
  uint32_t last = 0;
  while (true) {
    kick();
    if (keyWaiting()) {
      const char k = readKey();
      if (k != 'r') break;
      xpOut1(P1_LED_RED, !(out1 & (1u << P1_LED_RED)));
      Serial.printf("  red LED %s\n", (out1 & (1u << P1_LED_RED)) ? "on" : "off");
    }
    if (millis() - last < 300) continue;
    last = millis();
    uint8_t in0 = 0, in1 = 0;
    if (!regRead8(ADDR_XP, XP_IN0, in0) || !regRead8(ADDR_XP, XP_IN1, in1)) {
      Serial.println("  read failed");
      continue;
    }
    Serial.printf("  IN0 %s  IN1 %s  | CHG_STAT %d  ~INT %d  ALM_STATE %d (low = armed)  ~ALERT %d\n", bits8(in0),
                  bits8(in1), (in1 >> P1_CHG_STAT) & 1, (in1 >> P1_PWR_INT) & 1, (in1 >> P1_ALM_STATE) & 1,
                  (in1 >> P1_INA_ALERT) & 1);
  }
  xpOut1(P1_LED_RED, false);
}

void testKeys() {
  Serial.println("\n[3] Keys: press each key; both scan directions are shown. Any serial key = back");
  Serial.println("  columns driven (firmware default) | rows driven (KEY_SCAN_ROWS = true)");
  flushInput();
  uint8_t lastA = 0xFF, lastB = 0xFF;
  while (!keyWaiting()) {
    kick();
    uint8_t a = 0, b = 0;
    if (!scanKeys(a, false) || !scanKeys(b, true)) {
      Serial.println("  expander: no reply");
      wait(500);
      continue;
    }
    if (a != lastA || b != lastB) {
      lastA = a;
      lastB = b;
      Serial.print("  cols:");
      for (uint8_t i = 0; i < 6; i++)
        if (a & (1u << i)) Serial.printf(" R%uC%u=%s", i / 3, i % 3, KEY_NAMES[i]);
      Serial.print("  | rows:");
      for (uint8_t i = 0; i < 6; i++)
        if (b & (1u << i)) Serial.printf(" R%uC%u=%s", i / 3, i % 3, KEY_NAMES[i]);
      Serial.println(a || b ? "" : " (none)");
    }
    wait(20);
  }
  flushInput();
}

void testIna() {
  Serial.println("\n[4] INA226: ID, voltage, current (+ = battery discharging), 5 s");
  uint16_t m = 0, d = 0;
  if (!regRead16(ADDR_INA, INA_MANUF, m) || !regRead16(ADDR_INA, INA_DIE, d)) {
    Serial.println("  NO REPLY from 0x40");
    return;
  }
  Serial.printf("  manufacturer 0x%04X (expect 0x5449)  die 0x%04X (expect 0x2260)\n", m, d);
  if (!inaSetup()) Serial.println("  setup failed");
  for (int i = 0; i < 10; i++) {
    wait(500);
    float v, a, s;
    if (inaRead(v, a, s)) Serial.printf("  bus %.3f V  current %+.4f A  shunt %+.3f mV\n", v, a, s);
  }
  Serial.println("  On the adapter while charging the current must be negative, on the battery positive.");
}

void testAdc() {
  Serial.println("\n[5] ADC (VBAT_SENSE GP26, VIN_SENSE GP27) against the INA226 and a multimeter");
  inaSetup();
  wait(600);
  for (int i = 0; i < 5; i++) {
    float v = 0, a = 0, s = 0;
    const bool ina = inaRead(v, a, s);
    const float vb = adcVolts(PIN_VBAT), vi = adcVolts(PIN_VIN);
    Serial.printf("  VBAT_SENSE %.3f V  VIN_SENSE %.3f V  INA226 bus %s", vb, vi, ina ? "" : "no reply");
    if (ina) Serial.printf("%.3f V (VBAT gain %.4f)", v, vb > 1.0f ? v / vb : 0.0f);
    Serial.println();
    wait(500);
  }
  Serial.println("  Gains for the firmware: measured voltage / shown voltage (Service > Energie, 0.9 ... 1.1).");
  Serial.println("  VBAT_SENSE sits before the fuse, the INA226 behind it: a few mV apart under load.");
}

void testCharge() {
  Serial.println("\n[6] Charge status CHG_STAT (P10), 10 s");
  uint32_t lowMs = 0, highMs = 0, edges = 0, t0 = millis(), last = t0;
  bool prev = true, first = true;
  while (millis() - t0 < 10000) {
    kick();
    bool h = true;
    if (!xpIn1Bit(P1_CHG_STAT, h)) {
      Serial.println("  expander: no reply");
      return;
    }
    const uint32_t now = millis();
    if (h) highMs += now - last;
    else lowMs += now - last;
    last = now;
    if (!first && h != prev) edges++;
    first = false;
    prev = h;
    delay(10);
  }
  Serial.printf("  low %lu ms, high %lu ms, %lu edges -> ", lowMs, highMs, edges);
  if (edges >= 6) Serial.println("BLINKING: charger fault (0.5 Hz)");
  else if (lowMs > 9000) Serial.println("charging");
  else if (highMs > 9000) Serial.println("not charging (full, or no adapter)");
  else Serial.println("changing (try again)");
}

void testBuzzerLeds() {
  Serial.println("\n[7] Buzzer 100 ms, green LED 1 s, red LED 1 s, both 1 s");
  digitalWrite(PIN_BUZZER, HIGH);
  wait(100);
  digitalWrite(PIN_BUZZER, LOW);
  wait(300);
  digitalWrite(PIN_LED_GREEN, HIGH);
  wait(1000);
  digitalWrite(PIN_LED_GREEN, LOW);
  xpOut1(P1_LED_RED, true);
  wait(1000);
  digitalWrite(PIN_LED_GREEN, HIGH);
  wait(1000);
  digitalWrite(PIN_LED_GREEN, LOW);
  xpOut1(P1_LED_RED, false);
  Serial.println("  done. Note the buzzer current at 4 V for the plan (R_BZ1).");
}

void testWatchdog() {
  Serial.println("\n[8] External watchdog STWD100");
  Serial.println("  Needs JP_WDT fitted. The watchdog is switched on and fed for 3 s (no reset may come), then");
  Serial.println("  feeding stops: it must restart the Pico through RUN after 1.12 ... 2.24 s. The time goes to");
  Serial.println("  the FRAM and is printed after the restart. Send y to start, any other key = back.");
  if (readKey() != 'y') return;
  if (!xpOut1(P1_WDT_EN, false)) {
    Serial.println("  expander: no reply");
    return;
  }
  Serial.println("  watchdog on, fed for 3 s ...");
  wait(3000);
  Serial.println("  feeding stops now");
  Serial.flush();
  uint8_t rec[8];
  const uint32_t magic = WDT_MAGIC;
  memcpy(rec, &magic, 4);
  wdtKicks = false;
  const uint32_t t0 = millis();
  while (millis() - t0 < 4000) {
    const uint32_t ms = millis() - t0;
    memcpy(rec + 4, &ms, 4);
    framWrite(FRAM_TEST_ADDR, rec, 8);
    delay(5);
  }
  wdtKicks = true;
  xpOut1(P1_WDT_EN, true);
  Serial.println("  NO RESET within 4 s: is JP_WDT fitted, does WDT_EN reach the STWD100?");
}

// After a reset: did the watchdog test run?
void reportWatchdogTest() {
  uint8_t rec[8];
  if (!framRead(FRAM_TEST_ADDR, rec, 8)) return;
  uint32_t magic, ms;
  memcpy(&magic, rec, 4);
  memcpy(&ms, rec + 4, 4);
  if (magic != WDT_MAGIC) return;
  Serial.printf("\nWatchdog test: reset after about %lu ms (expected 1120 ... 2240 ms) -> %s\n", ms,
                ms >= 1050 && ms <= 2300 ? "PASS" : "CHECK");
  const uint8_t zero[8] = {0};
  framWrite(FRAM_TEST_ADDR, zero, 8);
}

void testAlarmLatch() {
  Serial.println("\n[9] Power-fail alarm (needs JP_ALM fitted)");
  bool st = true;
  xpOut1(P1_ALM_SET, true);
  wait(20);
  xpOut1(P1_ALM_SET, false);
  wait(50);
  if (!xpIn1Bit(P1_ALM_STATE, st)) {
    Serial.println("  expander: no reply");
    return;
  }
  Serial.printf("  ALM_SET pulse -> ALM_STATE %s\n", st ? "high: NOT armed (FAIL)" : "low: armed (PASS)");
  Serial.println("  Now cut the supply (adapter out, battery out, or hold the power key until it goes off): the buzzer must");
  Serial.println("  sound for several seconds. Or send d to disarm.");
  if (readKey() != 'd') return;
  xpOut1(P1_ALM_CLR, true);
  wait(20);
  xpOut1(P1_ALM_CLR, false);
  wait(50);
  xpIn1Bit(P1_ALM_STATE, st);
  Serial.printf("  ALM_CLR pulse -> ALM_STATE %s\n", st ? "high: disarmed (PASS)" : "low: still armed (FAIL)");
}

void testPowerSwitch() {
  Serial.println("\n[k] LTC2955: the power key (~INT on P11) live for 10 s; press it briefly (no 5 s hold!)");
  const uint32_t t0 = millis();
  bool last = true;
  uint32_t lowAt = 0;
  while (millis() - t0 < 10000) {
    kick();
    bool h = true;
    if (!xpIn1Bit(P1_PWR_INT, h)) break;
    if (!h && last) {
      lowAt = millis();
      Serial.println("  ~INT low (pressed)");
    }
    if (h && !last) Serial.printf("  ~INT high again after %lu ms (at least 19 ... 45 ms)\n", millis() - lowAt);
    last = h;
    delay(2);
  }
  Serial.println("  Send K (capital) to switch off through KILL (on USB the Pico stays alive), any other = back.");
  if (readKey() != 'K') return;
  Serial.println("  KILL low for 1 s ...");
  Serial.flush();
  digitalWrite(PIN_KILL, LOW);
  wait(1000);
  digitalWrite(PIN_KILL, HIGH);  // still running: on USB; KILL released again
  Serial.println("  still alive (USB). The pump would be off now; the adapter or the key switches on again.");
}

void testServos() {
  Serial.println("\n[s] Servos (GP0 rear, GP5 front): o = open (120 deg), c = closed (0 deg), x = no pulses,");
  Serial.println("    r = closed, then restart the Pico (watch the arms during the reset), any other = back");
  servoRear.attach(PIN_SERVO_REAR, 500, 2400);
  servoFront.attach(PIN_SERVO_FRONT, 500, 2400);
  while (true) {
    const char k = readKey();
    if (k == 'o') {
      servoRear.write(120);
      servoFront.write(120);
      Serial.println("  open");
    } else if (k == 'c') {
      servoRear.write(0);
      servoFront.write(0);
      Serial.println("  closed");
    } else if (k == 'x') {
      servoRear.detach();
      servoFront.detach();
      Serial.println("  no pulses (do the arms hold?)");
    } else if (k == 'r') {
      servoRear.write(0);
      servoFront.write(0);
      wait(800);
      Serial.println("  restarting now ...");
      Serial.flush();
      rp2040.reboot();
    } else {
      break;
    }
  }
  servoRear.detach();
  servoFront.detach();
}

void testTmc() {
  Serial.println("\n[t] TMC2209 (BTT v1.3) over UART (GP8/GP9, address 0)");
  const uint8_t v = tmc.version();
  Serial.printf("  version 0x%02X (expect 0x21) -> %s\n", v, v == 0x21 ? "PASS" : "NO ANSWER");
  if (v != 0x21) {
    Serial.println("  Without motor supply (USB only) the module may not answer: try with the adapter.");
    return;
  }
  const uint8_t c0 = tmc.IFCNT();
  tmc.toff(4);
  tmc.rms_current(400);
  tmc.microsteps(64);
  tmc.pdn_disable(true);
  tmc.mstep_reg_select(true);
  const uint8_t c1 = tmc.IFCNT();
  Serial.printf("  IFCNT %u -> %u (writes counted: %s)\n", c0, c1, c1 != c0 ? "PASS" : "FAIL");
  const uint8_t g = tmc.GSTAT();
  Serial.printf("  GSTAT 0x%02X (reset %u, drv_err %u, uv_cp %u)\n", g, g & 1, (g >> 1) & 1, (g >> 2) & 1);
  Serial.printf("  rms_current(400) -> CS %u, vsense %u: with R_SENSE %.2f ohm about %u mA\n", tmc.irun(),
                tmc.vsense(), TMC_R_SENSE, tmc.rms_current());
  Serial.println("  Hold current 2 s (EN low); with the INA226 on the battery the current rises:");
  float v0 = 0, a0 = 0, s0 = 0, v1 = 0, a1 = 0, s1 = 0;
  inaSetup();
  wait(600);
  inaRead(v0, a0, s0);
  digitalWrite(PIN_EN, LOW);
  wait(2000);
  inaRead(v1, a1, s1);
  digitalWrite(PIN_EN, HIGH);
  const uint32_t ds = tmc.DRV_STATUS();
  Serial.printf("  battery current %+.3f A -> %+.3f A; DRV_STATUS 0x%08lX\n", a0, a1, ds);
  Serial.println("  Check the marking of the sense resistors (R110 = 0.11 ohm) and note it in Config.h.");
}

void testSwitches() {
  Serial.println("\n[w] Switches live; pull J6 (limit switches): both must read HIT/open wire. Any key = back");
  flushInput();
  int lastState = -1;
  while (!keyWaiting()) {
    kick();
    const int st = digitalRead(PIN_FLANGE) | (digitalRead(PIN_LIMIT_RIGHT) << 1) | (digitalRead(PIN_LIMIT_LEFT) << 2) |
                   (digitalRead(PIN_START_STOP) << 3);
    if (st != lastState) {
      lastState = st;
      Serial.print("  ");
      printSwitches();
    }
    delay(10);
  }
  flushInput();
}

void testHx711() {
  Serial.println("\n[h] HX711: raw values for 5 s (rate jumper: 10 or 80 samples/s)");
  const uint32_t t0 = millis();
  uint32_t n = 0, lastPrint = 0;
  int32_t v = 0;
  while (millis() - t0 < 5000) {
    if (!hxRead(v, 500)) {
      Serial.println("  no sample (DOUT stays high): supply, wiring?");
      return;
    }
    n++;
    if (millis() - lastPrint >= 250) {
      lastPrint = millis();
      Serial.printf("  %ld\n", static_cast<long>(v));
    }
  }
  Serial.printf("  %lu samples in 5 s = %.0f /s\n", n, n / 5.0f);
}

void testFram() {
  Serial.println("\n[f] FRAM: write and read 16 bytes at 0x1FF0 (restored afterwards)");
  uint8_t keep[16], pat[16], back[16];
  if (!framRead(FRAM_TEST_ADDR, keep, 16)) {
    Serial.println("  NO REPLY from 0x50");
    return;
  }
  for (uint8_t i = 0; i < 16; i++) pat[i] = static_cast<uint8_t>(0xA5 ^ (i * 37));
  const bool ok = framWrite(FRAM_TEST_ADDR, pat, 16) && framRead(FRAM_TEST_ADDR, back, 16) &&
                  memcmp(pat, back, 16) == 0;
  framWrite(FRAM_TEST_ADDR, keep, 16);
  Serial.printf("  %s\n", ok ? "PASS" : "FAIL");
}

// --- Automatic table ------------------------------------------------------------------------------

void row(const char* what, bool pass, const char* detail) {
  Serial.printf("  %-28s %-5s %s\n", what, pass ? "PASS" : "FAIL", detail);
}

void autoTest() {
  char d[64];
  Serial.println("\n[a] Automatic checks");
  row("I2C 0x20 TCA9555", i2cProbe(ADDR_XP), "");
  row("I2C 0x40 INA226", i2cProbe(ADDR_INA), "");
  row("I2C 0x50 FRAM", i2cProbe(ADDR_FRAM), "");
  uint8_t c0 = 0, c1 = 0;
  const bool xp = regRead8(ADDR_XP, XP_CFG0, c0) && regRead8(ADDR_XP, XP_CFG1, c1);
  snprintf(d, sizeof d, "CFG0 0x%02X CFG1 0x%02X", c0, c1);
  row("Expander set up", xp && c0 == CFG0_IDLE && c1 == CFG1, d);
  uint16_t m = 0;
  regRead16(ADDR_INA, INA_MANUF, m);
  inaSetup();
  wait(600);
  float v = 0, a = 0, s = 0;
  const bool ina = inaRead(v, a, s);
  snprintf(d, sizeof d, "%.3f V %+.3f A", v, a);
  row("INA226 ID and values", m == 0x5449 && ina && v > 5.0f, d);
  const float vb = adcVolts(PIN_VBAT), vi = adcVolts(PIN_VIN);
  snprintf(d, sizeof d, "VBAT %.2f V, INA %.2f V", vb, v);
  row("VBAT_SENSE near INA226", ina && fabsf(vb - v) < 0.4f, d);
  snprintf(d, sizeof d, "%.2f V", vi);
  row("VIN_SENSE (adapter)", true, d);
  uint8_t keep[4], pat[4] = {0x5A, 0xA5, 0x3C, 0xC3}, back[4] = {0};
  const bool fr = framRead(FRAM_TEST_ADDR + 12, keep, 4) && framWrite(FRAM_TEST_ADDR + 12, pat, 4) &&
                  framRead(FRAM_TEST_ADDR + 12, back, 4) && memcmp(pat, back, 4) == 0;
  framWrite(FRAM_TEST_ADDR + 12, keep, 4);
  row("FRAM write/read", fr, "");
  const uint8_t ver = tmc.version();
  snprintf(d, sizeof d, "version 0x%02X", ver);
  row("TMC2209 UART", ver == 0x21, d);
  int32_t hx = 0;
  const bool hxOk = hxRead(hx, 500);
  snprintf(d, sizeof d, "raw %ld", static_cast<long>(hx));
  row("HX711 sample", hxOk, d);
  snprintf(d, sizeof d, "flange %s", digitalRead(PIN_FLANGE) ? "free" : "syringe");
  row("Limit switches closed", !digitalRead(PIN_LIMIT_RIGHT) && !digitalRead(PIN_LIMIT_LEFT), d);
  bool alm = false;
  xpIn1Bit(P1_ALM_STATE, alm);
  row("Power-fail alarm disarmed", alm, "");
  Serial.println("  Not automatic: keys (3), buzzer/LEDs (7), watchdog (8), alarm (9), KILL (k), servos (s).");
}

// --- Menu -----------------------------------------------------------------------------------------

void menu() {
  Serial.println("\nDIY Perfusor - carrier v2 bring-up");
  Serial.println("  a  automatic checks (table)");
  Serial.println("  1  I2C scan           2  expander live, red LED   3  key matrix");
  Serial.println("  4  INA226             5  ADC against INA226       6  charge status");
  Serial.println("  7  buzzer and LEDs    8  external watchdog        9  power-fail alarm");
  Serial.println("  k  power key / KILL   s  servos                   t  TMC2209 UART");
  Serial.println("  w  switches live      h  HX711                    f  FRAM");
  Serial.println("  ?  this menu");
}

void setup() {
  // First lines: stay switched on, keep the watchdog fed (a watchdog reset leaves it on).
  pinMode(PIN_KILL, OUTPUT);
  digitalWrite(PIN_KILL, HIGH);
  pinMode(PIN_WDT_KICK, OUTPUT);
  kick();
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, HIGH);  // motor driver off
  pinMode(PIN_STEP, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_LED_GREEN, OUTPUT);
  digitalWrite(PIN_LED_GREEN, LOW);
  pinMode(PIN_HX_SCK, OUTPUT);
  digitalWrite(PIN_HX_SCK, LOW);
  pinMode(PIN_HX_DOUT, INPUT_PULLUP);
  pinMode(PIN_FLANGE, INPUT_PULLUP);
  pinMode(PIN_LIMIT_RIGHT, INPUT_PULLUP);
  pinMode(PIN_LIMIT_LEFT, INPUT_PULLUP);
  pinMode(PIN_START_STOP, INPUT_PULLUP);
  analogReadResolution(12);

  Wire.setSDA(PIN_SDA);
  Wire.setSCL(PIN_SCL);
  Wire.setClock(400000);
  Wire.begin();
  Wire.setTimeout(5, true);
  kick();
  const bool xp = xpSetup();  // watchdog off (WDT_EN high), alarm pulses low
  kick();

  Serial2.setTX(PIN_TMC_TX);
  Serial2.setRX(PIN_TMC_RX);
  Serial2.begin(115200);
  tmc.begin();

  const uint32_t t0 = millis();
  Serial.begin(115200);
  while (!Serial && millis() - t0 < 10000) wait(10);
  Serial.printf("\nreset reason %d, expander %s\n", static_cast<int>(rp2040.getResetReason()), xp ? "set up" : "NO REPLY");
  reportWatchdogTest();
  menu();
}

void loop() {
  kick();
  if (!keyWaiting()) return;
  switch (readKey()) {
    case 'a': autoTest(); break;
    case '1': testI2cScan(); break;
    case '2': testExpander(); break;
    case '3': testKeys(); break;
    case '4': testIna(); break;
    case '5': testAdc(); break;
    case '6': testCharge(); break;
    case '7': testBuzzerLeds(); break;
    case '8': testWatchdog(); break;
    case '9': testAlarmLatch(); break;
    case 'k': testPowerSwitch(); break;
    case 's': testServos(); break;
    case 't': testTmc(); break;
    case 'w': testSwitches(); break;
    case 'h': testHx711(); break;
    case 'f': testFram(); break;
    case '\r':
    case '\n': return;
    default: menu(); return;
  }
  Serial.println("\n(? = menu)");
}
