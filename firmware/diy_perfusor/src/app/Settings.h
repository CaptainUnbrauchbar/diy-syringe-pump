#pragma once
#include <Arduino.h>

// Persistent settings, version 8 (firmware 0.4, carrier v2): in the FRAM (two copies, see app/NvStore)
// and as a backup in the flash-emulated EEPROM. A v7 block (firmware 0.3) or a v4 block (0.2.0) in the
// flash is migrated once. The 0.3 development formats v5 and v6 are no longer read.
struct SettingsData {
  uint32_t magic;
  uint16_t version;
  uint16_t size;

  // Syringe
  float mlPerCm;                // volume per cm of travel = plunger area in cm^2
  float capacityMl;             // nominal syringe volume
  float emptyPosMm;             // head position at the empty syringe (plunger at the bottom)
  uint8_t emptyPosValid;        // 1 = emptyPosMm was calibrated
  float contactForceN;          // plunger contact while clamping

  // Program defaults
  float defaultRateMlH;
  float defaultVolumeMl;        // 0 = whole syringe

  // Bolus
  float bolusRateMlH;
  float bolusMaxMl;             // cap per bolus

  // Alarms
  uint8_t pressureLevel;        // 0 Low, 1 Medium, 2 High, 3 Off (PressureLevel)
  float pressureLevelN[3];      // occlusion alarm force per level
  float occlusionConfirmS;      // force must stay above the level this long
  float riseWarningN;           // early warning above the running baseline, 0 = off
  float hardLimitN;             // immediate stop during any motion
  uint8_t nearEndMin;           // pre-alarm time before the end, 1 ... NEAR_END_MAX_MIN

  // Motor
  uint16_t motorCurrentMa;
  uint8_t stealthChop;          // 1 = StealthChop (silent), 0 = SpreadCycle
  uint8_t invertDir;
  float approachFastMmS;        // plunger search, fast phase
  float approachSlowMmS;        // plunger search, gentle touch

  // Load cell
  int32_t loadCellOffset;       // tare offset, raw counts
  float loadCellCountsPerN;     // 0 = not calibrated

  // Grippers
  uint8_t servoClosed[2];       // [Front, Rear] in deg
  uint8_t servoOpen[2];

  // Sound
  uint8_t keyClick;
  uint8_t infoBeeps;            // alarms are always audible

  // Load cell amplifier (v6)
  uint8_t loadCellRate80;       // 1 = HX711 at 80 Hz, 0 = 10 Hz (RATE jumper on the HX711 board)

  // Pre-alarm (v7)
  uint8_t nearEndOn;            // 1 = "Infusion fast beendet" nearEndMin before the end, 0 = off

  // Carrier v2 (v8): corrections from the service calibration, battery
  float vbatAdcGain;            // VBAT_SENSE, 1.0 = nominal divider
  float vinAdcGain;             // VIN_SENSE
  float shuntTrim;              // INA226 current
  uint16_t batteryNominalMah;
  // "Hinweis mit Ton" (2026-10-28, a former reserved byte: 0 in every older v8 block = with tone)
  uint8_t nearEndSilent;        // 1 = "Infusion fast beendet" without a tone (screen only), 0 = with tone
  // Drive ratio the mm values were stored with (2026-10-29, a former reserved byte): MM_PER_MOTOR_REV x 100,
  // 0 = an older firmware (1.00 mm). validate() converts the empty position when it differs.
  uint8_t mmPerRevX100;
  // "Parken beim Ausschalten" (2026-10-29, a former reserved byte: 0 in older v8 blocks = park)
  uint8_t parkOff;              // 1 = switch off where the head stands, 0 = to the left end switch first
  // "Leise bis" (2026-10-29, a former reserved byte): StealthChop up to this speed x 0.1 mm/s, SpreadCycle
  // above; 0 in older v8 blocks = DEF_STEALTH_MAX_MM_S (validate() sets it)
  uint8_t stealthMaxX10;
  // Learned StealthChop tuning of the motor (2026-10-29, former reserved bytes: 0 in older v8 blocks = not
  // measured yet). Motor::takeTune() after a long move; the start values of every driver set-up.
  uint16_t tuneCoilX100;        // coil resistance, ohm x 100
  uint16_t tuneBemfX10000;      // back-EMF constant, V s/rad x 10000
  // "Nachtmodus" (2026-10-30, a former reserved byte: 0 in older v8 blocks = off)
  uint8_t nightMode;            // 1 = during an infusion LED dark while all is well, display dimmed after 10 s
  // "Rot/Grün tauschen" (2026-11-28, a former reserved byte: 0 in older v8 blocks = as in Config.h)
  uint8_t ledWiring;            // 0 = cfg::LED_COLORS_SWAPPED, 1 = as drawn (green on GP1), 2 = swapped
  // "Bolusmodus" (2026-11-28, a former reserved byte: 0 in older v8 blocks = hold)
  uint8_t bolusMode;            // 0 = hold the key ("Gedrückt halten"), 1 = amount and time ("Menge und Zeit")
  // "Kraft Leerpos." (2026-11-28, a former reserved byte: 0 in older v8 blocks = DEF_EMPTY_PRESS_N)
  uint8_t emptyPressX10;        // empty-position calibration presses the plunger with this force, N x 10
  // "Endmelodie" + "Optionale Töne" + "Tastenton Freq." (2026-11-29, former reserved byte: 0 in older v8 blocks).
  // Bits 0..1: endMelody (0 = Fanfare, 1 = Nachtmusik, 2 = Victory); bit 2: optionalTonesOff (1 = off);
  // bits 3..7: clickFreqCode (0 = default 900 Hz, 1..29 = 200..3000 Hz in 100 Hz steps: 100 + code * 100).
  uint8_t toneOptions;
  // "Lautstärke Töne" + "Tastenton" (2026-11-29, former reserved byte: 0 in older v8 blocks = defaults).
  // Low nibble (0..3): toneVolume / 10 (0 = 80 %, 1..10 = 10..100 %);
  // High nibble (4..7): clickVolume / 10 (0 = 60 %, 1..10 = 10..100 %).
  uint8_t toneVolumes;

  uint32_t checksum;

  uint8_t endMelody() const { return static_cast<uint8_t>(toneOptions & 0x03u); }
  void setEndMelody(uint8_t m) { toneOptions = static_cast<uint8_t>((toneOptions & ~0x03u) | (m & 0x03u)); }
  bool optionalTonesOn() const { return (toneOptions & 0x04u) == 0; }
  void setOptionalTonesOn(bool on) {
    toneOptions = on ? static_cast<uint8_t>(toneOptions & ~0x04u) : static_cast<uint8_t>(toneOptions | 0x04u);
  }
  uint16_t clickFreqHz() const {
    const uint8_t c = static_cast<uint8_t>((toneOptions >> 3) & 0x1Fu);
    return c == 0 || c > 29u ? 900u : static_cast<uint16_t>(100u + c * 100u);
  }
  void setClickFreqHz(uint16_t hz) {
    uint16_t h = hz < 200u ? 200u : (hz > 3000u ? 3000u : hz);
    const uint8_t c = static_cast<uint8_t>((h - 100u + 50u) / 100u);
    toneOptions = static_cast<uint8_t>((toneOptions & 0x07u) | ((c & 0x1Fu) << 3));
  }
  uint8_t toneVolumePct() const {
    const uint8_t v = static_cast<uint8_t>(toneVolumes & 0x0Fu);
    return v == 0 || v > 10u ? 80u : static_cast<uint8_t>(v * 10u);
  }
  void setToneVolumePct(uint8_t pct) {
    uint8_t v = static_cast<uint8_t>((pct + 5u) / 10u);
    if (v < 1u) v = 1u;
    if (v > 10u) v = 10u;
    toneVolumes = static_cast<uint8_t>((toneVolumes & 0xF0u) | v);
  }
  uint8_t clickVolumePct() const {
    const uint8_t v = static_cast<uint8_t>((toneVolumes >> 4) & 0x0Fu);
    return v == 0 || v > 10u ? 60u : static_cast<uint8_t>(v * 10u);
  }
  void setClickVolumePct(uint8_t pct) {
    uint8_t v = static_cast<uint8_t>((pct + 5u) / 10u);
    if (v < 1u) v = 1u;
    if (v > 10u) v = 10u;
    toneVolumes = static_cast<uint8_t>((toneVolumes & 0x0Fu) | (v << 4));
  }
};

// Version 7 (firmware 0.3), kept verbatim for the migration. Do not change.
struct SettingsDataV7 {
  uint32_t magic;
  uint16_t version;
  uint16_t size;

  // Syringe
  float mlPerCm;                // volume per cm of travel = plunger area in cm^2
  float capacityMl;             // nominal syringe volume
  float emptyPosMm;             // head position at the empty syringe (plunger at the bottom)
  uint8_t emptyPosValid;        // 1 = emptyPosMm was calibrated
  float contactForceN;          // plunger contact while clamping

  // Program defaults
  float defaultRateMlH;
  float defaultVolumeMl;        // 0 = whole syringe

  // Bolus
  float bolusRateMlH;
  float bolusMaxMl;             // cap per bolus

  // Alarms
  uint8_t pressureLevel;        // 0 Low, 1 Medium, 2 High
  float pressureLevelN[3];      // occlusion alarm force per level
  float occlusionConfirmS;      // force must stay above the level this long
  float riseWarningN;           // early warning above the running baseline, 0 = off
  float hardLimitN;             // immediate stop during any motion
  uint8_t nearEndMin;           // pre-alarm time before the end, 1 ... NEAR_END_MAX_MIN

  // Motor
  uint16_t motorCurrentMa;
  uint8_t stealthChop;          // 1 = StealthChop (silent), 0 = SpreadCycle
  uint8_t invertDir;
  float approachFastMmS;        // plunger search, fast phase
  float approachSlowMmS;        // plunger search, gentle touch

  // Load cell
  int32_t loadCellOffset;       // tare offset, raw counts
  float loadCellCountsPerN;     // 0 = not calibrated

  // Grippers
  uint8_t servoClosed[2];       // [Front, Rear] in deg
  uint8_t servoOpen[2];

  // Sound
  uint8_t keyClick;
  uint8_t infoBeeps;            // alarms are always audible

  // Load cell amplifier (v6)
  uint8_t loadCellRate80;       // 1 = HX711 at 80 Hz, 0 = 10 Hz (RATE jumper on the HX711 board)

  // Pre-alarm (v7)
  uint8_t nearEndOn;            // 1 = "Infusion fast beendet" nearEndMin before the end, 0 = off

  uint32_t checksum;
};

// Version 4 (firmware 0.2.0), kept verbatim for the migration. Do not change.
struct SettingsDataV4 {
  uint32_t magic;
  uint16_t version;
  uint16_t size;

  // Syringe & Travel Calibration
  float mlPerCm;               // Calibrated volume per cm travel (default ~6.188 mL/cm)
  float syringeCapacityMl;     // Maximum syringe capacity (e.g. 50.0 mL)
  float defaultVolumeMl;       // Wizard default target volume (e.g. 20.0 mL)
  uint16_t defaultDurationMin; // Wizard default duration (e.g. 60 min)

  // Occlusion & Force Limits (Newtons)
  float occlusionLimitN;       // Occlusion alarm threshold (default 35.0 N)
  float occlusionConfirmS;     // Confirmation duration before alarm (default 2.0 s)
  float riseWarningN;          // Early warning above running baseline (default 8.0 N, 0=off)
  float hardLimitN;            // Immediate emergency stop force (default 80.0 N)
  float contactForceN;         // Plunger contact sensing force (default 2.0 N)

  // Motor & Motion Settings
  uint16_t motorCurrentMa;     // Motor RMS current in mA (default 400)
  uint8_t stealthChop;         // 1 = StealthChop (silent), 0 = SpreadCycle
  uint8_t invertDir;           // 1 = Invert direction, 0 = Normal
  float approachFastMmS;       // Fast approach speed towards plunger (default 3.5 mm/s)
  float approachSlowMmS;       // Slow precision contact touch speed (default 0.3 mm/s)

  // Load Cell Sensor Calibration
  int32_t loadCellOffset;      // Tare offset raw counts
  float loadCellCountsPerN;    // Calibration scale (counts per Newton, 0 = uncalibrated)

  // Grippers (Servos)
  uint8_t servoClosed[2];      // Plunger lock angles in deg [Front, Rear]
  uint8_t servoOpen[2];        // Plunger release angles in deg [Front, Rear]

  // Audio Preferences
  uint8_t soundMuted;          // 1 = Mute informational beeps, 0 = Audible
  uint8_t keyClick;            // 1 = Audible key click, 0 = Silent

  uint32_t checksum;
};

// Where the settings in RAM came from at boot. Migrated = from an older version (v7 of firmware 0.3,
// v4 of 0.2.0).
enum class SettingsSource : uint8_t { Defaults, Flash, Migrated, Fram };

class Fram;

// Off (2026-11-28, wish of the user): a fallback when the force sensor is calibrated wrong but the infusion
// has to finish: no occlusion alarm, no rise warning; the gauge spans 0 ... hardLimitN and only the force
// limit stops (as an emergency stop).
enum class PressureLevel : uint8_t { Low, Medium, High, Off };

class Settings {
public:
  static constexpr uint32_t MAGIC = 0x50455246;  // "PERF"
  static constexpr uint16_t VERSION = 8;
  static constexpr uint16_t VERSION_V7 = 7;
  static constexpr uint16_t VERSION_V4 = 4;

  // fram == nullptr or not present: the flash alone, as in firmware 0.3.
  void begin(Fram* fram = nullptr);
  // FRAM v8: loaded. Else the flash: v8 loaded, v7 or v4 migrated (calibration kept); a migrated or a
  // flash block is written to the FRAM (and the flash) at once. Otherwise defaults (nothing is written
  // until the next save). Every path ends with validate(). False = defaults.
  bool load();
  void save();                  // FRAM and flash: the flash write pauses the interrupts, motor stopped only
  bool saveFram();              // at any time (no write delay), false = no FRAM
  void saveFlash();             // interrupts pause briefly: call only when the motor stands still
  bool hasFram() const;

  // Both only change RAM; save afterwards (Context::saveSettings).
  // keeps force sensor (calibration and 10/80 Hz), volume per cm, empty position, gripper angles, direction
  void resetKeepCalibration();
  void factoryReset();          // everything to defaults (10 Hz), except the motor direction (wiring)

  // Clamps every field into its range (pressure levels at least PRESSURE_HARD_GAP_N below the hard
  // limit, open and closed gripper angle at least SERVO_MIN_SPAN_DEG apart), true = something was changed.
  bool validate();

  SettingsData& data() { return data_; }
  const SettingsData& data() const { return data_; }
  bool loadedFromFlash() const { return source_ != SettingsSource::Defaults; }
  SettingsSource source() const { return source_; }
  static const char* sourceName(SettingsSource s);  // display text (German)

  // Occlusion alarm force of the selected pressure level.
  float pressureLimitN() const { return pressureLimitN(data_); }
  static float pressureLimitN(const SettingsData& d);  // Off: the force limit (hardLimitN)
  static bool pressureAlarmOff(const SettingsData& d) { return d.pressureLevel == static_cast<uint8_t>(PressureLevel::Off); }
  static float hardLimitN(const SettingsData& d);     // hardLimitN, DEF_HARD_LIMIT_N when not set

  static SettingsData defaults();
  static SettingsData fromV4(const SettingsDataV4& v4);  // migration, without checksum
  static SettingsData fromV7(const SettingsDataV7& v7);  // migration, without checksum
  static bool validate(SettingsData& d);
  static uint32_t checksum(const uint8_t* data, size_t len);  // FNV-1a

private:
  void seal();                  // magic, version, size, checksum

  SettingsData data_{};
  Fram* fram_ = nullptr;
  SettingsSource source_ = SettingsSource::Defaults;
};
