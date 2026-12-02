// The diagnostic log in the App (app/DiagLog, DiagRecorder): start, the hooks of the FRAM event log and
// the battery estimates, the sampling, the flash writes only while the motor stands or moves slowly,
// and the commands on the USB serial port (tools/log_reader reads them, DESIGN 10):
//   log           all records as CSV lines ("S,..." measured values, "E,..." events), "#end" at the end
//   log ab <nr>   only the records from number <nr> on (also "log from <nr>")
//   log info      size, records, numbers
//   log loeschen  erase the whole log (also "log löschen", "log clear")
//   zaehler loeschen  all counters of the service screen "Zähler" back to 0 (also "counters clear")
//   status        the values of a sample now
//   druck [n]     the force on the plunger live, n lines per second (1-50, default 10), "druck aus" ends
//                 it (tools/log_reader/druck_live.py draws it; decided by the user 2026-10-29)
//   motor         the motor driver: current, StealthChop registers, the learned motor values and a
//                 current recommendation from them (2026-10-29, calibration of a quiet motor)
//   motor live [n]  the StealthChop regulation live, n lines per second (1-20, default 10), "motor aus"
//                 ends it (tools/log_reader/motor_pruefen.py records it during homing and parking)
//   motor neu     forget the learned motor values (a new motor): the next long quiet move learns again
//   summer        the piezo line GP28 (2026-11-15, the buzzer of the first board stayed silent): the steady
//                 tone for a second, the pin read back before, during and after (function, direction,
//                 output latch, level at the pad). Pad high during the tone = the Pico drives the line,
//                 the fault sits behind it (R8, Q1, Q_BZ1, R_BZG1, R_BZ1, D_BZ1)
//   hilfe         this list
#include <hardware/gpio.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "AppInternal.h"
#include "Syringe.h"
#include "../hw/StepGen.h"

namespace app_detail {

namespace {

constexpr uint32_t DUMP_STALL_MS = 5000;  // the PC stopped reading: the dump ends
// A command without a line ending (Arduino serial monitor set to "Kein Zeilenende") runs after this long
// without a new character (found 2026-10-29: "druck" did nothing).
constexpr uint32_t LINE_IDLE_MS = 500;

char line[64];
uint8_t lineLen = 0;
uint32_t lineCharMs = 0;  // the last character of the line
bool dumping = false;
uint32_t dumpCount = 0, dumpProgressMs = 0;
diag::DiagLog::Reader reader;

float readTempC() { return analogReadTemp(); }

// --- "druck": the force live (the line only when the USB buffer takes it, so the pump never waits) ---
uint32_t streamPeriodMs = 0;  // 0 = off
uint32_t streamNextMs = 0;

const char* pressureStateId(OcclusionState s) {
  switch (s) {
    case OcclusionState::Normal: return "normal";
    case OcclusionState::Warning: return "warnung";
    case OcclusionState::Occlusion: return "okklusion";
    case OcclusionState::HardLimit: return "hart";
    case OcclusionState::SensorFault: return "sensor";
  }
  return "?";
}

float hardLimitN() {
  return Settings::hardLimitN(settings.data());  // as OcclusionDetector
}

void startStream(long perSecond) {
  if (perSecond < 1) perSecond = 1;
  if (perSecond > 50) perSecond = 50;
  streamPeriodMs = static_cast<uint32_t>(1000 / perSecond);
  streamNextMs = millis();
  const SettingsData& s = settings.data();
  Serial.printf("#druck an=%ld niedrig=%.1f mittel=%.1f hoch=%.1f gewaehlt=%u hart=%.1f anstieg=%.1f "
                "kalibriert=%d rate_hz=%.0f\n",
                perSecond, static_cast<double>(s.pressureLevelN[0]), static_cast<double>(s.pressureLevelN[1]),
                static_cast<double>(s.pressureLevelN[2]), s.pressureLevel, static_cast<double>(hardLimitN()),
                static_cast<double>(s.riseWarningN), loadCell.calibrated() ? 1 : 0,
                static_cast<double>(loadCell.nominalRateHz()));
  Serial.println("#D,t_s,kraft_n,kraft_schnell_n,grundlinie_n,grenze_n,hart_n,anstieg_ab_n,zustand,pumpe,rate_ml_h,"
                 "pos_mm,roh");
}

void stopStream(const char* why) {
  if (!streamPeriodMs) return;
  streamPeriodMs = 0;
  Serial.printf("#druck aus%s\n", why);
}

void streamSome() {
  if (!streamPeriodMs || dumping) return;
  if (!Serial) {  // the PC closed the port
    streamPeriodMs = 0;
    return;
  }
  const uint32_t now = millis();
  if (static_cast<int32_t>(now - streamNextMs) < 0) return;
  streamNextMs += streamPeriodMs;
  if (static_cast<int32_t>(now - streamNextMs) > 0) streamNextMs = now;  // no burst after a slow pass
  const SettingsData& s = settings.data();
  const float base = pump.pressureBaselineN();
  char baseText[12] = "", riseText[12] = "";
  if (!isnan(base)) {
    snprintf(baseText, sizeof baseText, "%.2f", static_cast<double>(base));
    if (s.riseWarningN > 0.0f) snprintf(riseText, sizeof riseText, "%.2f", static_cast<double>(base + s.riseWarningN));
  }
  const float rate = syringe::rateFromSpeed(s, -motor.speedMmS());  // + = delivering
  char buf[180];
  const int n = snprintf(buf, sizeof buf, "D,%.2f,%.2f,%.2f,%s,%.1f,%.1f,%s,%s,%s,%.2f,%.3f,%ld\n", now / 1000.0,
                         static_cast<double>(loadCell.forceN()), static_cast<double>(loadCell.forceFastN()), baseText,
                         static_cast<double>(pump.pressureLimitN()), static_cast<double>(hardLimitN()), riseText,
                         pressureStateId(pump.pressureState()), Pump::stateName(pump.state()),
                         static_cast<double>(rate), static_cast<double>(motor.positionMm()),
                         static_cast<long>(loadCell.raw()));
  if (n <= 0 || Serial.availableForWrite() < n) return;  // dropped: the PC reads too slowly
  Serial.write(reinterpret_cast<const uint8_t*>(buf), static_cast<size_t>(n));
}

// --- "motor": driver report and the StealthChop regulation live --------------------------------------

uint32_t motorPeriodMs = 0;  // 0 = off
uint32_t motorNextMs = 0;

// PWM_SCALE bits 16-24: PWM_SCALE_AUTO, 9 bits signed.
int scaleAuto(uint32_t pwmScale) {
  const int v = static_cast<int>((pwmScale >> 16) & 0x1FF);
  return v >= 0x100 ? v - 0x200 : v;
}

// StealthChop cannot regulate a current below tBLANK fPWM VM / R (TMC2209 datasheet, StealthChop, lower
// current limit): TBL clocks / fCLK, PWM_FREQ 0..3 = 2/1024, 2/683, 2/512, 2/410 fCLK.
float stealthLowerLimitA(float coilOhm, float vm) {
  static const float freqDiv[4] = {1024.0f, 683.0f, 512.0f, 410.0f};
  const float tBlank = cfg::TMC_TBL_CLOCKS / cfg::TMC_CLOCK_HZ;
  const float fPwm = 2.0f * cfg::TMC_CLOCK_HZ / freqDiv[cfg::TMC_PWM_FREQ & 3];
  return coilOhm > 0.0f ? tBlank * fPwm * vm / coilOhm : 0.0f;
}

// Motor torque for the hard force limit at the plunger: lead screw (efficiency LEADSCREW_EFFICIENCY), belt.
float torqueForForceNm(float forceN) {
  const float screwNm = forceN * (cfg::LEADSCREW_LEAD_MM / 1000.0f) / (6.2831853f * cfg::LEADSCREW_EFFICIENCY);
  return screwNm * cfg::MOTOR_PULLEY_TEETH / cfg::LEADSCREW_PULLEY_TEETH;
}

void printMotor() {
  TMC2209Stepper& d = motor.driver();
  const SettingsData& s = settings.data();
  const Motor::CurrentScale c = Motor::currentScale(s.motorCurrentMa);
  const float vm = motor.supplyV();
  const bool online = motor.driverConnected() && d.test_connection() == 0;
  Serial.printf("#motor online=%d fw=%s vm_v=%.2f strom_soll_ma=%u strom_ist_ma=%.0f cs=%u vsense=%d halt_faktor=%.2f "
                "leise=%d leise_bis_mm_s=%.1f mikroschritte=%u schritte_mm=%.0f\n",
                online ? 1 : 0, cfg::FW_VERSION, static_cast<double>(vm), s.motorCurrentMa,
                static_cast<double>(c.rmsA * 1000.0f), c.cs, c.vsense ? 1 : 0,
                static_cast<double>(cfg::TMC_HOLD_FACTOR), motor.stealthChop() ? 1 : 0,
                static_cast<double>(motor.stealthMaxMmS()), cfg::MICROSTEPS, static_cast<double>(cfg::STEPS_PER_MM));
  {
    const stepgen::Info gi = stepgen::info();
    Serial.printf("#motor pio ok=%d gen=pio%d.sm%d zaehler=pio%d.sm%d lesefehler=%lu impulse=%lu\n", gi.ok ? 1 : 0,
                  gi.genPio, gi.genSm, gi.cntPio, gi.cntSm, static_cast<unsigned long>(gi.readFails),
                  static_cast<unsigned long>(stepgen::pulses()));
  }
  if (motor.releaseSeq()) {  // the last motion that started on a limit switch
    const Motor::ReleaseInfo r = motor.lastRelease();
    Serial.printf("#motor schalter seite=%s frei_nach_mm=%.2f grenze_mm=%.2f frei=%d bewiesen=%d flattern=%u\n",
                  r.dir < 0 ? "rechts" : "links", static_cast<double>(r.steps / cfg::STEPS_PER_MM),
                  static_cast<double>(r.limitSteps / cfg::STEPS_PER_MM), r.freed ? 1 : 0, r.proven ? 1 : 0,
                  static_cast<unsigned>(r.bounces));
  }
  if (online) {
    const uint32_t st = d.DRV_STATUS(), pa = d.PWM_AUTO(), ps = d.PWM_SCALE();
    Serial.printf("#motor register gconf=0x%08lx chopconf=0x%08lx pwmconf=0x%08lx ihold_irun=0x%08lx tpwmthrs=%lu "
                  "drv_status=0x%08lx\n",
                  static_cast<unsigned long>(d.GCONF()), static_cast<unsigned long>(d.CHOPCONF()),
                  static_cast<unsigned long>(d.PWMCONF()), static_cast<unsigned long>(d.IHOLD_IRUN()),
                  static_cast<unsigned long>(motor.tpwmthrs()), static_cast<unsigned long>(st));
    Serial.printf("#motor pwm ofs_start=%u grad_start=%u ofs_auto=%lu grad_auto=%lu scale_sum=%lu scale_auto=%d "
                  "cs_actual=%lu stillstand=%d stealth=%d\n",
                  motor.startOfs(), motor.startGrad(), static_cast<unsigned long>(pa & 0xFF),
                  static_cast<unsigned long>((pa >> 16) & 0xFF), static_cast<unsigned long>(ps & 0xFF),
                  scaleAuto(ps), static_cast<unsigned long>((st >> 16) & 0x1F),
                  (st >> 31) & 1 ? 1 : 0, (st >> 30) & 1 ? 1 : 0);
    // The chip's values right now, converted (valid after a move, see TUNE_*):
    const uint8_t ofs = pa & 0xFF, grad = (pa >> 16) & 0xFF;
    Serial.printf("#motor jetzt spule_ohm=%.2f gegen_emk_vs_rad=%.4f\n",
                  static_cast<double>(Motor::coilFromOfs(ofs, vm, c.rmsA)),
                  static_cast<double>(Motor::bemfFromGrad(grad, vm)));
  }
  const float coil = s.tuneCoilX100 / 100.0f, bemf = s.tuneBemfX10000 / 10000.0f;
  Serial.printf("#motor gelernt=%d spule_ohm=%.2f gegen_emk_vs_rad=%.4f\n", coil > 0.0f ? 1 : 0,
                static_cast<double>(coil), static_cast<double>(bemf));
  if (coil <= 0.0f || bemf <= 0.0f) {
    Serial.println("#motor empfehlung keine (noch nicht gelernt: einmal referenzieren oder parken, "
                   "mindestens 20 mm im leisen Modus)");
    return;
  }
  // Holding torque ~ 2 C_BEMF I (datasheet: C_BEMF = holding torque / (2 I_nominal)).
  const float holdNcm = 2.0f * bemf * c.rmsA * 100.0f;
  const float needNm = torqueForForceNm(hardLimitN()) * cfg::MOTOR_TORQUE_MARGIN;
  const float needA = needNm / (cfg::MOTOR_TORQUE_USABLE * 2.0f * bemf);
  const float lowerA = stealthLowerLimitA(coil, vm);
  const float lowerAdapterA = stealthLowerLimitA(coil, 15.0f);
  const float recA = fmaxf(needA, lowerAdapterA * 1.1f);
  // The scale has 32 steps and truncates: the setting whose real current reaches recA (10 mA steps).
  uint16_t recMa = static_cast<uint16_t>(ceilf(recA * 100.0f) * 10.0f);
  while (recMa < cfg::MOTOR_CURRENT_MAX_MA && Motor::currentScale(recMa).rmsA < recA) recMa += 10;
  const Motor::CurrentScale rc = Motor::currentScale(recMa);
  Serial.printf("#motor schaetzung haltemoment_ncm=%.1f kraftgrenze_n=%.0f moment_noetig_ncm=%.2f strom_noetig_ma=%.0f "
                "untergrenze_leise_ma=%.0f untergrenze_15v_ma=%.0f\n",
                static_cast<double>(holdNcm), static_cast<double>(hardLimitN()), static_cast<double>(needNm * 100.0f),
                static_cast<double>(needA * 1000.0f), static_cast<double>(lowerA * 1000.0f),
                static_cast<double>(lowerAdapterA * 1000.0f));
  Serial.printf("#motor empfehlung strom_ma=%u (ist dann %.0f mA, cs=%u vsense=%d)\n", recMa,
                static_cast<double>(rc.rmsA * 1000.0f), rc.cs, rc.vsense ? 1 : 0);
}

void startMotorStream(long perSecond) {
  if (perSecond < 1) perSecond = 1;
  if (perSecond > 20) perSecond = 20;
  motorPeriodMs = static_cast<uint32_t>(1000 / perSecond);
  motorNextMs = millis();
  Serial.printf("#motor live an=%ld\n", perSecond);
  Serial.println("#M,t_s,pos_mm,v_mm_s,stealth,stillstand,cs_actual,scale_sum,scale_auto,ofs_auto,grad_auto,tstep,vm_v,"
                 "pumpe");
}

void motorStreamSome() {
  if (!motorPeriodMs || dumping) return;
  if (!Serial) {
    motorPeriodMs = 0;
    return;
  }
  const uint32_t now = millis();
  if (static_cast<int32_t>(now - motorNextMs) < 0) return;
  motorNextMs += motorPeriodMs;
  if (static_cast<int32_t>(now - motorNextMs) > 0) motorNextMs = now;
  if (Serial.availableForWrite() < 120) return;  // the PC reads too slowly: skip (no UART reads either)
  TMC2209Stepper& d = motor.driver();
  const uint32_t st = d.DRV_STATUS(), ps = d.PWM_SCALE(), pa = d.PWM_AUTO(), ts = d.TSTEP();
  char buf[160];
  const int n = snprintf(buf, sizeof buf, "M,%.2f,%.3f,%.3f,%d,%d,%lu,%lu,%d,%lu,%lu,%lu,%.2f,%s\n", now / 1000.0,
                         static_cast<double>(motor.positionMm()), static_cast<double>(motor.speedMmS()),
                         (st >> 30) & 1 ? 1 : 0, (st >> 31) & 1 ? 1 : 0, static_cast<unsigned long>((st >> 16) & 0x1F),
                         static_cast<unsigned long>(ps & 0xFF),
                         scaleAuto(ps),
                         static_cast<unsigned long>(pa & 0xFF), static_cast<unsigned long>((pa >> 16) & 0xFF),
                         static_cast<unsigned long>(ts & 0xFFFFF), static_cast<double>(motor.supplyV()),
                         Pump::stateName(pump.state()));
  if (n > 0) Serial.write(reinterpret_cast<const uint8_t*>(buf), static_cast<size_t>(n));
}

int16_t x10(float v) { return static_cast<int16_t>(lroundf(v * 10.0f)); }
int16_t milli(float v) {
  const long r = lroundf(v * 1000.0f);
  return static_cast<int16_t>(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
}

uint8_t chargerCode(ChargeStat s) {
  switch (s) {
    case ChargeStat::Charging: return 1;
    case ChargeStat::NotCharging: return 2;
    case ChargeStat::Fault: return 3;
    default: return 0;
  }
}

diag::Inputs gather() {
  diag::Inputs in;
  in.s.vinV = powerMonitor.vinV();
  in.s.vbatAdcV = powerMonitor.vbatV();
  in.s.inaV = ina.online() ? ina.busV() : 0.0f;
  in.s.inaA = ina.online() ? ina.currentA() : 0.0f;
  in.s.socPct = power.battery().socPct();
  in.s.shownPct = power.percent();
  in.s.remainingMah = power.battery().remainingMah();
  in.s.capacityMah = power.battery().capacityMah();
  in.s.charger = chargerCode(chargeStatus.state());
  in.s.display = static_cast<uint8_t>(power.charge());
  in.s.mains = power.mains();
  in.s.battery = power.batteryPresent();
  in.s.infusing = pump.infusing();
  in.s.rawFaults = power.rawFaults();
  in.pumpState = static_cast<uint8_t>(pump.state());
  in.mode = static_cast<uint8_t>(flow.mode());
  in.offReason = static_cast<uint8_t>(flow.offReason());
  in.faults = power.faults();
  return in;
}

void printInfo() {
  if (!diagLog.enabled()) {
    Serial.println("#info enabled=0 hint=Arduino IDE: Werkzeuge > Flash Size > 4MB (Sketch: 3MB, FS: 1MB)");
    return;
  }
  Serial.printf("#info enabled=1 fw=%s boot=%u size_kb=%lu records=%lu capacity=%lu first=%lu last=%lu queued=%u "
                "dropped=%lu clearing=%d\n",
                cfg::FW_VERSION, storage.bootNumber(), static_cast<unsigned long>(diagLog.capacity() * 32 / 1024),
                static_cast<unsigned long>(diagLog.used()), static_cast<unsigned long>(diagLog.capacity()),
                static_cast<unsigned long>(diagLog.firstSeq()), static_cast<unsigned long>(diagLog.lastSeq()),
                diagLog.queued(), static_cast<unsigned long>(diagLog.dropped()), diagLog.clearing() ? 1 : 0);
}

void printStatus() {
  const diag::Inputs in = gather();
  Serial.printf("#status vin=%.3f vbat_adc=%.3f ina_v=%.3f ina_a=%.3f soc=%.1f shown=%d rest_mah=%.0f cap_mah=%.0f "
                "charger=%u display=%u mains=%d battery=%d faults_raw=0x%03x faults=0x%03x mode=%u pump=%s temp=%.1f\n",
                in.s.vinV, in.s.vbatAdcV, in.s.inaV, in.s.inaA, in.s.socPct, in.s.shownPct, in.s.remainingMah,
                in.s.capacityMah, in.s.charger, in.s.display, in.s.mains ? 1 : 0, in.s.battery ? 1 : 0,
                in.s.rawFaults, in.faults, in.mode, Pump::stateName(pump.state()), readTempC());
}

void startDump(uint32_t from) {
  if (!diagLog.enabled()) {
    printInfo();
    Serial.println("#end count=0");
    return;
  }
  printInfo();
  Serial.print(diag::DiagLog::sampleHeader());
  Serial.print(diag::DiagLog::eventHeader());
  diagLog.hold(true);  // nothing is written or erased while the ring is read
  reader.begin(diagLog, from);
  dumping = true;
  dumpCount = 0;
  dumpProgressMs = millis();
}

void endDump(const char* how) {
  Serial.printf("#end count=%lu%s\n", static_cast<unsigned long>(dumpCount), how);
  dumping = false;
  diagLog.hold(false);
}

// A few lines per loop pass, only as many as the USB buffer takes: the pump keeps running meanwhile.
void dumpSome() {
  char buf[200];
  for (uint8_t k = 0; k < 16; k++) {
    if (!Serial) {
      endDump(" aborted=no_host");
      return;
    }
    if (Serial.availableForWrite() < static_cast<int>(sizeof buf)) break;
    diag::Record r;
    if (!reader.next(r)) {
      endDump("");
      return;
    }
    const size_t n = diag::DiagLog::format(r, buf, sizeof buf);
    Serial.write(reinterpret_cast<const uint8_t*>(buf), n);
    dumpCount++;
    dumpProgressMs = millis();
  }
  if (millis() - dumpProgressMs >= DUMP_STALL_MS) endDump(" aborted=stalled");
}

// "summer": see the list at the top.
uint32_t buzzerTestOffAt = 0;

void buzzerLine(const char* when) {
  const uint8_t pin = pins::BUZZER;
  Serial.printf("#summer %s funktion=%u (5 = SIO, 4 = PWM) ausgang=%d latch=%d pad=%d strom_a=%.3f\n", when,
                static_cast<unsigned>(gpio_get_function(pin)), gpio_is_dir_out(pin) ? 1 : 0,
                gpio_get_out_level(pin) ? 1 : 0, gpio_get(pin) ? 1 : 0, static_cast<double>(ina.currentA()));
}

void buzzerTestUpdate() {
  if (!buzzerTestOffAt || static_cast<int32_t>(millis() - buzzerTestOffAt) < 0) return;
  buzzerTestOffAt = 0;
  buzzerLine("ton");
  indicators.setBuzzer(false);
  buzzerLine("danach");
}

void command(char* s) {
  for (char* p = s; *p; p++) {
    if (*p >= 'A' && *p <= 'Z') *p = static_cast<char>(*p - 'A' + 'a');
  }
  while (*s == ' ') s++;
  if (dumping) {
    Serial.println("#busy dump running");
    return;
  }
  if (!strcmp(s, "log") || !strcmp(s, "log all") || !strcmp(s, "log alles")) {
    startDump(0);
  } else if (!strncmp(s, "log ab ", 7) || !strncmp(s, "log from ", 9)) {
    startDump(static_cast<uint32_t>(strtoul(strchr(s + 4, ' ') + 1, nullptr, 10)));
  } else if (!strcmp(s, "log info")) {
    printInfo();
  } else if (!strcmp(s, "log loeschen") || !strcmp(s, "log l\xc3\xb6schen") || !strcmp(s, "log clear")) {
    diagLog.clear();
    Serial.println("#ok clearing (the log is erased sector by sector while the motor stands)");
  } else if (!strcmp(s, "status")) {
    printStatus();
  } else if (!strcmp(s, "druck aus") || !strcmp(s, "druck off")) {
    if (streamPeriodMs) stopStream("");
    else Serial.println("#druck aus");
  } else if (!strcmp(s, "druck")) {
    startStream(10);
  } else if (!strncmp(s, "druck ", 6)) {
    startStream(strtol(s + 6, nullptr, 10));
  } else if (!strcmp(s, "motor")) {
    printMotor();
  } else if (!strcmp(s, "motor aus") || !strcmp(s, "motor off")) {
    motorPeriodMs = 0;
    Serial.println("#motor live aus");
  } else if (!strcmp(s, "motor neu") || !strcmp(s, "motor reset")) {
    // A new or changed motor, or values learned before the saturation check (2026-10-29): learn again.
    settings.data().tuneCoilX100 = 0;
    settings.data().tuneBemfX10000 = 0;
    motor.setTune(0.0f, 0.0f);
    ctx.saveSettings();
    Serial.println("#motor neu: gelernte Werte geloescht, die naechste lange Fahrt im leisen Modus lernt neu");
  } else if (!strcmp(s, "motor live")) {
    startMotorStream(10);
  } else if (!strncmp(s, "motor live ", 11)) {
    startMotorStream(strtol(s + 11, nullptr, 10));
  } else if (!strcmp(s, "anzeige") || !strcmp(s, "anzeige invert") || !strcmp(s, "anzeige bgr")) {
    // Colours of the panel live (2026-10-29, the 2.4" module): toggle, then the line for Config.h.
    if (!strcmp(s, "anzeige invert")) display.setColours(!display.invert(), display.bgr());
    if (!strcmp(s, "anzeige bgr")) display.setColours(display.invert(), !display.bgr());
    ui.invalidate();
    Serial.printf("#anzeige panel=%u %ux%u invert=%d bgr=%d (Config.h: DISPLAY_INVERT = %s, DISPLAY_BGR = %s)\n",
                  cfg::DISPLAY_PANEL, theme::SCREEN_W, theme::SCREEN_H, display.invert() ? 1 : 0,
                  display.bgr() ? 1 : 0, display.invert() ? "true" : "false", display.bgr() ? "true" : "false");
  } else if (!strcmp(s, "zaehler loeschen") || !strcmp(s, "z\xc3\xa4hler l\xc3\xb6schen") ||
             !strcmp(s, "counters clear")) {
    if (!storage.present()) {
      Serial.println("#zaehler no FRAM");
    } else {
      storage.resetCounters();
      Serial.println("#zaehler geloescht (Starts zaehlen ab dem naechsten Start wieder ab 1)");
    }
  } else if (!strcmp(s, "summer") || !strcmp(s, "buzzer")) {
    buzzerLine("vorher");
    indicators.setBuzzer(true);
    buzzerTestOffAt = millis() + 1000;
    if (!buzzerTestOffAt) buzzerTestOffAt = 1;
  } else if (!strcmp(s, "hilfe") || !strcmp(s, "help") || !strcmp(s, "?")) {
    Serial.println("#help log | log ab <nr> | log info | log loeschen | zaehler loeschen | status | druck [n/s] | "
                   "druck aus | motor | motor live [n/s] | motor aus | motor neu | anzeige [invert|bgr] | summer | hilfe");
  } else {
    Serial.printf("#unknown \"%s\" (hilfe)\n", s);
  }
}

void consoleUpdate() {
  buzzerTestUpdate();
  while (Serial.available() > 0) {
    const int c = Serial.read();
    if (c < 0) break;
    if (c == '\r' || c == '\n') {
      if (lineLen) {
        line[lineLen] = '\0';
        lineLen = 0;
        command(line);
      }
    } else if (lineLen < sizeof(line) - 1) {
      line[lineLen++] = static_cast<char>(c);
      lineCharMs = millis();
    }
  }
  if (lineLen && millis() - lineCharMs >= LINE_IDLE_MS) {
    line[lineLen] = '\0';
    lineLen = 0;
    command(line);
  }
  if (dumping) dumpSome();
  streamSome();
  motorStreamSome();
}

}  // namespace

// After countBoot(): the boot number is known. Hooks before the first power update (boot estimate).
void diagBegin() {
  diagLog.begin(storage.bootNumber());
  storage.setLogHook([](Event e, int32_t arg) {
    const uint32_t a = static_cast<uint32_t>(arg);
    diagLog.event(diag::Ev::Fram, static_cast<int16_t>(e), static_cast<int16_t>(a & 0xFFFF),
                  static_cast<int16_t>(a >> 16));
  });
  power.setNoteHook([](const PowerManager::BatteryNote& n) {
    diagLog.event(diag::Ev::Battery, n.kind, x10(n.socBefore), x10(n.socAfter), milli(n.packV), milli(n.currentA),
                  static_cast<int16_t>(lroundf(n.capBefore)), static_cast<int16_t>(lroundf(n.capAfter)));
  });
  if (diagLog.enabled()) {
    Serial.printf("diag log: %lu records, numbers %lu-%lu (send \"hilfe\")\n",
                  static_cast<unsigned long>(diagLog.used()), static_cast<unsigned long>(diagLog.firstSeq()),
                  static_cast<unsigned long>(diagLog.lastSeq()));
  } else {
    Serial.println("diag log: OFF, no flash region (Flash Size: 4MB (Sketch: 3MB, FS: 1MB))");
  }
}

// After the mode decision.
void diagBootEvent(uint8_t mode, int resetReason, bool warm) {
  int major = 0, minor = 0, patch = 0;
  sscanf(cfg::FW_VERSION, "%d.%d.%d", &major, &minor, &patch);
  const int16_t devices = static_cast<int16_t>((storage.present() ? 1 : 0) | (ina.online() ? 2 : 0) |
                                               (expander.ok() ? 4 : 0));
  diagLog.event(diag::Ev::Boot, static_cast<int16_t>(resetReason), warm ? 1 : 0, mode, static_cast<int16_t>(major),
                static_cast<int16_t>(minor), static_cast<int16_t>(patch), devices);
  logAdcGains();
  diagRecorder.begin(diagLog, millis());
}

void logAdcGains() {
  const SettingsData& s = settings.data();
  diagLog.event(diag::Ev::AdcGain, static_cast<int16_t>(lroundf(s.vinAdcGain * 10000.0f)),
                static_cast<int16_t>(lroundf(s.vbatAdcGain * 10000.0f)));
}

void diagAlarm(AlarmId id, bool raised) { diagLog.event(diag::Ev::Alarm, static_cast<int16_t>(id), raised ? 1 : 0); }

// Every loop pass. Page writes while the motor stands or moves slowly (an infusion), erases only while
// it stands; switching off: everything queued now (the motor was stopped first).
// A motion that started on a limit switch: how far it took to free (or WrongDirection), in the log and on Serial.
void releaseUpdate() {
  static uint32_t seen = 0;
  const uint32_t seq = motor.releaseSeq();
  if (seq == seen) return;
  seen = seq;
  const Motor::ReleaseInfo r = motor.lastRelease();
  const float mm = r.steps / cfg::STEPS_PER_MM, limit = r.limitSteps / cfg::STEPS_PER_MM;
  const bool right = r.dir < 0;  // moving left: the right switch is behind
  diagLog.event(diag::Ev::SwitchRelease, right ? 1 : -1, static_cast<int16_t>(lroundf(fminf(mm, 300.0f) * 100.0f)),
                static_cast<int16_t>(lroundf(limit * 100.0f)), r.freed ? 1 : 0, r.proven ? 1 : 0,
                static_cast<int16_t>(r.bounces > 32767 ? 32767 : r.bounces));
  Serial.printf("motor: %s switch %s after %.2f mm (limit %.2f mm%s, pressed again %u times)\n",
                right ? "right" : "left", r.freed ? "freed" : "still pressed: wrong direction",
                static_cast<double>(mm), static_cast<double>(limit), r.proven ? ", direction proven" : "",
                static_cast<unsigned>(r.bounces));
}

// Plunger search: every phase change into the log (2026-11-28: where the fast phase saw a contact, false contacts).
void approachUpdate() {
  static uint32_t seen = 0;
  const PlungerApproach& a = pump.approach();
  if (a.eventSeq() == seen) return;
  seen = a.eventSeq();
  const PlungerApproach::Event& e = a.lastEvent();
  auto x100 = [](float v) { return static_cast<int16_t>(lroundf(fmaxf(-327.0f, fminf(327.0f, v)) * 100.0f)); };
  diagLog.event(diag::Ev::Approach, static_cast<int16_t>(e.phase), x100(e.posMm), x100(e.forceN), x100(e.travelMm),
                static_cast<int16_t>(e.result), static_cast<int16_t>(e.falseContacts));
}

void diagUpdate() {
  consoleUpdate();
  releaseUpdate();
  approachUpdate();
  diagRecorder.update(gather(), millis(), readTempC);
  const bool moving = motor.moving();
  diagLoadCell.update(diagLog, loadCell, alarms.active(AlarmId::SensorFault), moving, millis());
  const bool slow = !moving || fabsf(motor.speedMmS()) <= cfg::DIAG_FLASH_MAX_MM_S;
  if (flow.mode() == AppMode::ShuttingDown && !moving) diagLog.flush();
  diagLog.update(slow, !moving);
}

void diagFlush() {
  if (!motor.moving()) diagLog.flush();
}

bool diagDumping() { return dumping || streamPeriodMs != 0 || motorPeriodMs != 0; }  // the heartbeat stays quiet meanwhile

}  // namespace app_detail
