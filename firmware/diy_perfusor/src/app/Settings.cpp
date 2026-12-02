#include "Settings.h"
#include <EEPROM.h>
#include "../Config.h"
#include "../hw/Fram.h"
#include "NvStore.h"

namespace {
constexpr size_t EEPROM_SIZE = 512;
static_assert(sizeof(SettingsData) <= EEPROM_SIZE, "SettingsData too large");
static_assert(sizeof(SettingsDataV4) <= EEPROM_SIZE, "SettingsDataV4 too large");
static_assert(sizeof(SettingsDataV7) <= EEPROM_SIZE, "SettingsDataV7 too large");
// v8 = v7 plus the carrier fields before the checksum: everything up to nearEndOn has the v7 offsets.
static_assert(offsetof(SettingsData, nearEndOn) == offsetof(SettingsDataV7, nearEndOn), "SettingsData v8 keeps v7");
static_assert(sizeof(SettingsData) + nv::HEADER + 4 <= nv::SETTINGS_SLOT, "SettingsData too large for the FRAM slot");
// The tuning took 4 of the 10 reserved bytes without padding: the v8 layout (and the checksum offset) stays.
static_assert(offsetof(SettingsData, tuneCoilX100) == offsetof(SettingsData, stealthMaxX10) + 1 &&
                  offsetof(SettingsData, nightMode) == offsetof(SettingsData, stealthMaxX10) + 5 &&
                  offsetof(SettingsData, ledWiring) == offsetof(SettingsData, stealthMaxX10) + 6 &&
                  offsetof(SettingsData, bolusMode) == offsetof(SettingsData, stealthMaxX10) + 7 &&
                  offsetof(SettingsData, emptyPressX10) == offsetof(SettingsData, stealthMaxX10) + 8 &&
                  offsetof(SettingsData, toneOptions) == offsetof(SettingsData, stealthMaxX10) + 9 &&
                  offsetof(SettingsData, toneVolumes) == offsetof(SettingsData, stealthMaxX10) + 10,
              "SettingsData v8 tuning bytes");
// The 0.2.0 layout (ARM GCC): 76 bytes, checksum over the first 72. A change here breaks the migration.
static_assert(sizeof(SettingsDataV4) == 76 && offsetof(SettingsDataV4, checksum) == 72, "SettingsDataV4 layout");
static_assert(cfg::HARD_LIMIT_MIN_N - cfg::PRESSURE_HARD_GAP_N >= cfg::PRESSURE_MIN_N, "pressure level cap");
constexpr size_t BUF_SIZE = sizeof(SettingsData);
static_assert(sizeof(SettingsDataV4) <= BUF_SIZE && sizeof(SettingsDataV7) <= BUF_SIZE, "buffer");
nv::Record g_record(nv::SETTINGS, nv::SETTINGS_SLOT, nv::Type::Settings, Settings::VERSION);

struct Header {
  uint32_t magic;
  uint16_t version;
  uint16_t size;
};

// No NaN, no infinity (portable, without <cmath> classification macros).
bool isFiniteF(float v) { return v == v && v - v == 0.0f; }

bool fix(float& v, float lo, float hi, float def) {
  const float old = v;
  if (!isFiniteF(v)) {
    v = def;
    return true;
  }
  v = constrain(v, lo, hi);
  return v != old;
}

bool fixBool(uint8_t& v) {
  const uint8_t old = v;
  v = v ? 1 : 0;
  return v != old;
}

bool fixMax(uint8_t& v, uint8_t hi, uint8_t def) {
  if (v <= hi) return false;
  v = def;
  return true;
}

// True if the block in buf has this version, the expected size and a matching checksum.
bool blockValid(const uint8_t* buf, uint16_t version, size_t size, size_t checksumOffset) {
  Header h;
  memcpy(&h, buf, sizeof h);
  if (h.magic != Settings::MAGIC || h.version != version || h.size != size) return false;
  uint32_t stored = 0;
  memcpy(&stored, buf + checksumOffset, sizeof stored);
  return stored == Settings::checksum(buf, checksumOffset);
}
}  // namespace

namespace {
uint8_t mmPerRevX100() { return static_cast<uint8_t>(lroundf(cfg::MM_PER_MOTOR_REV * 100.0f)); }
}  // namespace

SettingsData Settings::defaults() {
  SettingsData d{};
  d.magic = MAGIC;
  d.version = VERSION;
  d.size = sizeof(SettingsData);

  d.mlPerCm = cfg::DEF_ML_PER_CM;
  d.capacityMl = cfg::DEF_CAPACITY_ML;
  d.emptyPosMm = 0.0f;
  d.emptyPosValid = 0;
  d.contactForceN = cfg::DEF_CONTACT_N;

  d.defaultRateMlH = cfg::DEF_RATE_ML_H;
  d.defaultVolumeMl = cfg::DEF_VOLUME_ML;

  d.bolusRateMlH = cfg::DEF_BOLUS_RATE_ML_H;
  d.bolusMaxMl = cfg::DEF_BOLUS_MAX_ML;

  d.pressureLevel = cfg::DEF_PRESSURE_LEVEL;
  d.pressureLevelN[0] = cfg::DEF_PRESSURE_LOW_N;
  d.pressureLevelN[1] = cfg::DEF_PRESSURE_MEDIUM_N;
  d.pressureLevelN[2] = cfg::DEF_PRESSURE_HIGH_N;
  d.occlusionConfirmS = cfg::DEF_OCCLUSION_CONFIRM_S;
  d.riseWarningN = cfg::DEF_RISE_WARN_N;
  d.hardLimitN = cfg::DEF_HARD_LIMIT_N;
  d.nearEndMin = cfg::DEF_NEAR_END_MIN;
  d.nearEndOn = cfg::DEF_NEAR_END_ON ? 1 : 0;

  d.motorCurrentMa = cfg::DEF_MOTOR_CURRENT_MA;
  d.stealthChop = 1;
  d.invertDir = cfg::MOTOR_INVERT_DIR ? 1 : 0;
  d.approachFastMmS = cfg::DEF_APPROACH_FAST_MM_S;
  d.approachSlowMmS = cfg::DEF_APPROACH_SLOW_MM_S;

  d.loadCellOffset = 0;
  d.loadCellCountsPerN = 0.0f;

  d.servoClosed[0] = d.servoClosed[1] = static_cast<uint8_t>(cfg::DEF_SERVO_CLOSED_DEG);
  d.servoOpen[0] = d.servoOpen[1] = static_cast<uint8_t>(cfg::DEF_SERVO_OPEN_DEG);

  d.keyClick = cfg::DEF_KEY_CLICK ? 1 : 0;
  d.infoBeeps = cfg::DEF_INFO_BEEPS ? 1 : 0;
  d.loadCellRate80 = cfg::DEF_LOAD_CELL_80HZ ? 1 : 0;
  d.vbatAdcGain = 1.0f;
  d.vinAdcGain = 1.0f;
  d.shuntTrim = 1.0f;
  d.batteryNominalMah = cfg::DEF_BATTERY_MAH;
  d.mmPerRevX100 = mmPerRevX100();
  d.stealthMaxX10 = static_cast<uint8_t>(lroundf(cfg::DEF_STEALTH_MAX_MM_S * 10.0f));
  d.emptyPressX10 = static_cast<uint8_t>(lroundf(cfg::DEF_EMPTY_PRESS_N * 10.0f));
  d.setClickFreqHz(cfg::DEF_CLICK_FREQ_HZ);
  d.setToneVolumePct(cfg::DEF_TONE_VOLUME_PCT);
  d.setClickVolumePct(cfg::DEF_CLICK_VOLUME_PCT);
  return d;
}

SettingsData Settings::fromV7(const SettingsDataV7& v7) {
  SettingsData d = defaults();
  memcpy(&d, &v7, offsetof(SettingsDataV7, nearEndOn) + 1);  // every v7 field (same layout)
  d.version = VERSION;
  d.size = sizeof(SettingsData);
  d.mmPerRevX100 = 0;  // stored by firmware 0.3 with 1 mm per revolution
  return d;
}

SettingsData Settings::fromV4(const SettingsDataV4& v4) {
  SettingsData d = defaults();
  d.mlPerCm = v4.mlPerCm;
  d.capacityMl = v4.syringeCapacityMl;
  d.contactForceN = v4.contactForceN;
  d.defaultVolumeMl = v4.defaultVolumeMl;
  if (v4.defaultDurationMin > 0 && v4.defaultVolumeMl > 0.0f) {
    d.defaultRateMlH = v4.defaultVolumeMl / (v4.defaultDurationMin / 60.0f);
  }
  d.pressureLevel = static_cast<uint8_t>(PressureLevel::Medium);
  d.pressureLevelN[1] = v4.occlusionLimitN;
  d.occlusionConfirmS = v4.occlusionConfirmS;
  d.riseWarningN = v4.riseWarningN;
  d.hardLimitN = v4.hardLimitN;
  d.motorCurrentMa = v4.motorCurrentMa;
  d.stealthChop = v4.stealthChop;
  d.invertDir = v4.invertDir;
  d.approachFastMmS = v4.approachFastMmS;
  d.approachSlowMmS = v4.approachSlowMmS;
  d.loadCellOffset = v4.loadCellOffset;
  d.loadCellCountsPerN = v4.loadCellCountsPerN;
  for (uint8_t i = 0; i < 2; i++) {
    d.servoClosed[i] = v4.servoClosed[i];
    d.servoOpen[i] = v4.servoOpen[i];
  }
  d.keyClick = v4.keyClick;
  d.infoBeeps = v4.soundMuted ? 0 : 1;
  d.mmPerRevX100 = 0;  // stored by firmware 0.2 with 1 mm per revolution
  return d;
}

bool Settings::validate(SettingsData& d) {
  bool changed = false;
  // The empty position is stored in mm: when the drive ratio changed since (the 16-tooth pulley,
  // 2026-10-29) it is converted, so it stays at the same place of the head (the same steps).
  const uint8_t rev = mmPerRevX100();
  if (d.mmPerRevX100 != rev) {
    const float was = d.mmPerRevX100 ? static_cast<float>(d.mmPerRevX100) : 100.0f;  // 0 = 1.00 mm
    if (d.emptyPosValid && isFiniteF(d.emptyPosMm)) d.emptyPosMm *= rev / was;
    d.mmPerRevX100 = rev;
    changed = true;
  }
  changed |= fix(d.mlPerCm, cfg::ML_PER_CM_MIN, cfg::ML_PER_CM_MAX, cfg::DEF_ML_PER_CM);
  changed |= fix(d.capacityMl, cfg::CAPACITY_MIN_ML, cfg::CAPACITY_MAX_ML, cfg::DEF_CAPACITY_ML);
  changed |= fixBool(d.emptyPosValid);
  if (!isFiniteF(d.emptyPosMm) || d.emptyPosMm > 0.0f || d.emptyPosMm < -cfg::TRAVEL_MAX_MM) {
    changed |= d.emptyPosValid != 0 || d.emptyPosMm != 0.0f;
    d.emptyPosMm = 0.0f;
    d.emptyPosValid = 0;
  }
  changed |= fix(d.contactForceN, cfg::CONTACT_MIN_N, cfg::CONTACT_MAX_N, cfg::DEF_CONTACT_N);

  changed |= fix(d.defaultRateMlH, cfg::RATE_MIN_ML_H, cfg::RATE_MAX_ML_H, cfg::DEF_RATE_ML_H);
  if (!(d.defaultVolumeMl == 0.0f)) {  // 0 = whole syringe
    changed |= fix(d.defaultVolumeMl, cfg::VOLUME_MIN_ML, d.capacityMl, cfg::DEF_VOLUME_ML);
  }

  changed |= fix(d.bolusRateMlH, cfg::BOLUS_RATE_MIN_ML_H, cfg::BOLUS_RATE_MAX_ML_H, cfg::DEF_BOLUS_RATE_ML_H);
  changed |= fix(d.bolusMaxMl, cfg::BOLUS_MAX_MIN_ML, cfg::BOLUS_MAX_MAX_ML, cfg::DEF_BOLUS_MAX_ML);

  changed |= fixMax(d.pressureLevel, 3, cfg::DEF_PRESSURE_LEVEL);  // 3 = Off
  changed |= fix(d.hardLimitN, cfg::HARD_LIMIT_MIN_N, cfg::HARD_LIMIT_MAX_N, cfg::DEF_HARD_LIMIT_N);
  // A level at or above the hard limit would never raise the occlusion alarm.
  float levelMax = d.hardLimitN - cfg::PRESSURE_HARD_GAP_N;
  if (levelMax > cfg::PRESSURE_MAX_N) levelMax = cfg::PRESSURE_MAX_N;
  const float levelDef[3] = {cfg::DEF_PRESSURE_LOW_N, cfg::DEF_PRESSURE_MEDIUM_N, cfg::DEF_PRESSURE_HIGH_N};
  for (uint8_t i = 0; i < 3; i++) {
    const float def = levelDef[i] < levelMax ? levelDef[i] : levelMax;
    changed |= fix(d.pressureLevelN[i], cfg::PRESSURE_MIN_N, levelMax, def);
  }
  changed |= fix(d.occlusionConfirmS, cfg::OCCLUSION_CONFIRM_MIN_S, cfg::OCCLUSION_CONFIRM_MAX_S,
                 cfg::DEF_OCCLUSION_CONFIRM_S);
  changed |= fix(d.riseWarningN, 0.0f, cfg::RISE_WARN_MAX_N, cfg::DEF_RISE_WARN_N);
  if (d.nearEndMin < 1 || d.nearEndMin > cfg::NEAR_END_MAX_MIN) {
    d.nearEndMin = cfg::DEF_NEAR_END_MIN;
    changed = true;
  }
  changed |= fixBool(d.nearEndOn);
  if (d.nearEndSilent > 1) {  // unknown: with tone (the safe side)
    d.nearEndSilent = 0;
    changed = true;
  }
  if (d.nightMode > 1) {
    d.nightMode = 0;
    changed = true;
  }
  {
    const uint8_t lo = static_cast<uint8_t>(lroundf(cfg::EMPTY_PRESS_MIN_N * 10.0f));
    const uint8_t hi = static_cast<uint8_t>(lroundf(cfg::EMPTY_PRESS_MAX_N * 10.0f));
    const uint8_t v = d.emptyPressX10 == 0 ? static_cast<uint8_t>(lroundf(cfg::DEF_EMPTY_PRESS_N * 10.0f))
                      : d.emptyPressX10 < lo ? lo
                      : d.emptyPressX10 > hi ? hi
                                             : d.emptyPressX10;
    changed |= v != d.emptyPressX10;
    d.emptyPressX10 = v;
  }
  if (d.bolusMode > 1) {  // unknown: hold the key
    d.bolusMode = 0;
    changed = true;
  }
  {
    const uint8_t oldOpt = d.toneOptions;
    const uint8_t oldVol = d.toneVolumes;
    if ((d.toneOptions & 0x03u) > 2u) d.setEndMelody(0);
    const uint8_t fc = static_cast<uint8_t>((d.toneOptions >> 3) & 0x1Fu);
    if (fc == 0 || fc > 29u) d.setClickFreqHz(cfg::DEF_CLICK_FREQ_HZ);
    const uint8_t tv = static_cast<uint8_t>(d.toneVolumes & 0x0Fu);
    if (tv == 0 || tv > 10u) d.setToneVolumePct(cfg::DEF_TONE_VOLUME_PCT);
    const uint8_t cv = static_cast<uint8_t>((d.toneVolumes >> 4) & 0x0Fu);
    if (cv == 0 || cv > 10u) d.setClickVolumePct(cfg::DEF_CLICK_VOLUME_PCT);
    if (d.toneOptions != oldOpt || d.toneVolumes != oldVol) changed = true;
  }
  if (d.ledWiring > 2) {  // unknown: as in Config.h
    d.ledWiring = 0;
    changed = true;
  }
  if (d.parkOff > 1) {  // unknown: the default (park)
    d.parkOff = 0;
    changed = true;
  }
  {
    const uint8_t lo = static_cast<uint8_t>(lroundf(cfg::STEALTH_MAX_MIN_MM_S * 10.0f));
    const uint8_t hi = static_cast<uint8_t>(lroundf(cfg::STEALTH_MAX_MAX_MM_S * 10.0f));
    const uint8_t v = d.stealthMaxX10 == 0 ? static_cast<uint8_t>(lroundf(cfg::DEF_STEALTH_MAX_MM_S * 10.0f))
                      : d.stealthMaxX10 < lo ? lo
                      : d.stealthMaxX10 > hi ? hi
                                             : d.stealthMaxX10;
    changed |= v != d.stealthMaxX10;
    d.stealthMaxX10 = v;
  }
  {  // StealthChop tuning: both or none, within what a NEMA17 can have
    const bool ok = d.tuneCoilX100 >= cfg::TUNE_COIL_MIN_X100 && d.tuneCoilX100 <= cfg::TUNE_COIL_MAX_X100 &&
                    d.tuneBemfX10000 >= cfg::TUNE_BEMF_MIN_X10000 && d.tuneBemfX10000 <= cfg::TUNE_BEMF_MAX_X10000;
    if (!ok && (d.tuneCoilX100 || d.tuneBemfX10000)) {
      d.tuneCoilX100 = 0;
      d.tuneBemfX10000 = 0;
      changed = true;
    }
  }

  const uint16_t current = static_cast<uint16_t>(
      constrain(d.motorCurrentMa, cfg::MOTOR_CURRENT_MIN_MA, cfg::MOTOR_CURRENT_MAX_MA));
  changed |= current != d.motorCurrentMa;
  d.motorCurrentMa = current;
  changed |= fixBool(d.stealthChop);
  changed |= fixBool(d.invertDir);
  changed |= fix(d.approachFastMmS, cfg::APPROACH_FAST_MIN_MM_S, cfg::APPROACH_FAST_MAX_MM_S,
                 cfg::DEF_APPROACH_FAST_MM_S);
  changed |= fix(d.approachSlowMmS, cfg::APPROACH_SLOW_MIN_MM_S, cfg::APPROACH_SLOW_MAX_MM_S,
                 cfg::DEF_APPROACH_SLOW_MM_S);

  if (!isFiniteF(d.loadCellCountsPerN)) {
    d.loadCellCountsPerN = 0.0f;
    changed = true;
  }

  for (uint8_t i = 0; i < 2; i++) {
    changed |= fixMax(d.servoClosed[i], 180, static_cast<uint8_t>(cfg::DEF_SERVO_CLOSED_DEG));
    changed |= fixMax(d.servoOpen[i], 180, static_cast<uint8_t>(cfg::DEF_SERVO_OPEN_DEG));
    // An arm whose open and closed angle (almost) agree would never release the plunger.
    const int span = d.servoOpen[i] - d.servoClosed[i];
    if (span < cfg::SERVO_MIN_SPAN_DEG && span > -cfg::SERVO_MIN_SPAN_DEG) {
      d.servoClosed[i] = static_cast<uint8_t>(cfg::DEF_SERVO_CLOSED_DEG);
      d.servoOpen[i] = static_cast<uint8_t>(cfg::DEF_SERVO_OPEN_DEG);
      changed = true;
    }
  }

  changed |= fixBool(d.keyClick);
  changed |= fixBool(d.infoBeeps);
  changed |= fixBool(d.loadCellRate80);
  changed |= fix(d.vbatAdcGain, cfg::ADC_GAIN_MIN, cfg::ADC_GAIN_MAX, 1.0f);
  changed |= fix(d.vinAdcGain, cfg::ADC_GAIN_MIN, cfg::ADC_GAIN_MAX, 1.0f);
  changed |= fix(d.shuntTrim, cfg::ADC_GAIN_MIN, cfg::ADC_GAIN_MAX, 1.0f);
  if (d.batteryNominalMah < cfg::BATTERY_MAH_MIN || d.batteryNominalMah > cfg::BATTERY_MAH_MAX) {
    d.batteryNominalMah = cfg::DEF_BATTERY_MAH;
    changed = true;
  }
  return changed;
}

bool Settings::validate() { return validate(data_); }

uint32_t Settings::checksum(const uint8_t* p, size_t len) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < len; i++) h = (h ^ p[i]) * 16777619u;
  return h;
}

float Settings::hardLimitN(const SettingsData& d) { return d.hardLimitN > 10.0f ? d.hardLimitN : cfg::DEF_HARD_LIMIT_N; }

float Settings::pressureLimitN(const SettingsData& d) {
  if (pressureAlarmOff(d)) return hardLimitN(d);
  const uint8_t level = d.pressureLevel <= 2 ? d.pressureLevel : cfg::DEF_PRESSURE_LEVEL;
  return d.pressureLevelN[level];
}

const char* Settings::sourceName(SettingsSource s) {
  switch (s) {
    case SettingsSource::Flash:
    case SettingsSource::Fram: return "gespeichert";
    case SettingsSource::Migrated: return "übernommen";
    default: return "Standardwerte";
  }
}

void Settings::begin(Fram* fram) {
  fram_ = fram;
  EEPROM.begin(EEPROM_SIZE);
  load();
}

bool Settings::hasFram() const { return fram_ && fram_->present(); }

bool Settings::load() {
  if (hasFram()) {
    SettingsData d;
    if (g_record.load(*fram_, &d, sizeof d) && d.magic == MAGIC && d.version == VERSION) {
      data_ = d;
      if (validate()) saveFram();  // a value corrected or converted (drive ratio) is kept
      source_ = SettingsSource::Fram;
      return true;
    }
  }

  uint8_t buf[BUF_SIZE];
  EEPROM.get(0, buf);

  if (blockValid(buf, VERSION, sizeof(SettingsData), offsetof(SettingsData, checksum))) {
    memcpy(&data_, buf, sizeof(SettingsData));
    validate();
    saveFram();  // FRAM empty or new: it gets the flash copy
    source_ = SettingsSource::Flash;
    return true;
  }

  if (blockValid(buf, VERSION_V7, sizeof(SettingsDataV7), offsetof(SettingsDataV7, checksum))) {
    SettingsDataV7 v7;
    memcpy(&v7, buf, sizeof v7);
    data_ = fromV7(v7);
    validate();
    save();
    source_ = SettingsSource::Migrated;
    return true;
  }

  if (blockValid(buf, VERSION_V4, sizeof(SettingsDataV4), offsetof(SettingsDataV4, checksum))) {
    // The whole v4 block is in RAM now; only then the flash is overwritten with v8.
    SettingsDataV4 v4;
    memcpy(&v4, buf, sizeof v4);
    data_ = fromV4(v4);
    validate();
    save();
    source_ = SettingsSource::Migrated;
    return true;
  }

  // Blank, corrupt or unknown: defaults in RAM, nothing is written until the next save.
  data_ = defaults();
  source_ = SettingsSource::Defaults;
  return false;
}

void Settings::seal() {
  data_.magic = MAGIC;
  data_.version = VERSION;
  data_.size = sizeof(SettingsData);
  data_.checksum = checksum(reinterpret_cast<const uint8_t*>(&data_), offsetof(SettingsData, checksum));
}

bool Settings::saveFram() {
  if (!hasFram()) return false;
  seal();
  return g_record.save(*fram_, &data_, sizeof data_);
}

void Settings::saveFlash() {
  seal();
  EEPROM.put(0, data_);
  EEPROM.commit();
}

void Settings::save() {
  saveFram();
  saveFlash();
}

void Settings::resetKeepCalibration() {
  const SettingsData keep = data_;
  data_ = defaults();
  data_.mlPerCm = keep.mlPerCm;
  data_.emptyPosMm = keep.emptyPosMm;
  data_.emptyPosValid = keep.emptyPosValid;
  data_.loadCellOffset = keep.loadCellOffset;
  data_.loadCellCountsPerN = keep.loadCellCountsPerN;
  data_.invertDir = keep.invertDir;  // wiring, not a preference
  data_.ledWiring = keep.ledWiring;  // legs of the duo LED
  data_.loadCellRate80 = keep.loadCellRate80;  // jumper on the HX711 board
  data_.vbatAdcGain = keep.vbatAdcGain;          // calibration of the carrier
  data_.vinAdcGain = keep.vinAdcGain;
  data_.shuntTrim = keep.shuntTrim;
  data_.batteryNominalMah = keep.batteryNominalMah;
  data_.tuneCoilX100 = keep.tuneCoilX100;      // measured motor
  data_.tuneBemfX10000 = keep.tuneBemfX10000;
  for (uint8_t i = 0; i < 2; i++) {
    data_.servoClosed[i] = keep.servoClosed[i];
    data_.servoOpen[i] = keep.servoOpen[i];
  }
}

void Settings::factoryReset() {
  const uint8_t invertDir = data_.invertDir;  // motor wiring, not a setting: a wrong value retracts on delivery
  const uint8_t ledWiring = data_.ledWiring;  // legs of the duo LED: a wrong value shows red for green
  data_ = defaults();
  data_.invertDir = invertDir;
  data_.ledWiring = ledWiring;
}
