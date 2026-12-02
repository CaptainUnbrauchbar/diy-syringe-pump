#include "Indicators.h"
#include <math.h>
#include "../Config.h"
#include "../Pins.h"

// The duo LED hangs on two lines: GP1 (1 kOhm, PWM) and P17 of the expander (22 kOhm, on/off, through
// the RedWriter). Which colour sits on which line: setColorsSwapped() (service, default
// cfg::LED_COLORS_SWAPPED). PWM duty cycles on GP1 live in Config.h (cfg::LED_PWM_GP1_*).
static constexpr uint16_t BLINK_MS = 500;

namespace {
struct TonePattern {
  uint16_t onMs;
  uint8_t count;
  uint16_t gapMs;
  uint16_t cycleMs;  // 0 = play once
};
// Indexed by AlarmTone (CompleteJingle plays a pitched PWM melody in startTone()).
constexpr TonePattern TONES[7] = {{0, 0, 0, 0},      {70, 3, 50, 0},  {200, 2, 150, 6000},
                                  {160, 3, 110, 2000}, {1200, 1, 0, 0}, {900, 3, 900, 0}, {0, 0, 0, 0}};

constexpr uint16_t NOTE_C5 = 523, NOTE_D5 = 587, NOTE_E5 = 659, NOTE_F5 = 698,
                   NOTE_G5 = 784, NOTE_A5 = 880, NOTE_B5 = 988, NOTE_C6 = 1047, NOTE_D6 = 1175;
}  // namespace

void Indicators::begin() {
  pinMode(pins::LED_GREEN, OUTPUT);
  pinMode(pins::BUZZER, OUTPUT);
  swapped_ = cfg::LED_COLORS_SWAPPED;
  writeLed(false, false);
  writeBuzzer(false);
}

void Indicators::writeLed(bool g, bool r) {
  const bool gp1Was = swapped_ ? red_ : green_;
  const bool xpWas = swapped_ ? green_ : red_;
  green_ = g;
  red_ = r;
  const bool gp1 = swapped_ ? r : g;
  if (gp1 != gp1Was) writeGp1();
  if ((swapped_ ? g : r) != xpWas) writeRed();
}

// GP1 (PWM): green, or red when swapped; the duty cycle follows the colour.
void Indicators::writeGp1() {
  const bool on = swapped_ ? red_ : green_;
  analogWrite(pins::LED_GREEN, on ? (swapped_ ? cfg::LED_PWM_GP1_RED : cfg::LED_PWM_GP1_GREEN) : 0);
}

// The expander line (P17): red, or green when swapped.
void Indicators::writeRed() {
  if (redWriter_) redWriter_(swapped_ ? green_ : red_);
}

// "Rot/Grün tauschen" (service, 2026-11-28): both lines are written again with the new assignment, so
// the colour that is on stays on.
void Indicators::setColorsSwapped(bool on) {
  if (on == swapped_) return;
  swapped_ = on;
  writeGp1();
  writeRed();
}

void Indicators::setLed(Led mode) { mode_ = mode; }

void Indicators::setGreen(bool on) {
  mode_ = Led::Manual;
  writeLed(on, red_);
}

void Indicators::setRed(bool on) {
  mode_ = Led::Manual;
  writeLed(green_, on);
}

void Indicators::setToneVolume(uint8_t pct) {
  if (pct < cfg::TONE_VOLUME_MIN_PCT) pct = cfg::TONE_VOLUME_MIN_PCT;
  if (pct > cfg::TONE_VOLUME_MAX_PCT) pct = cfg::TONE_VOLUME_MAX_PCT;
  toneVolumePct_ = pct;
}

void Indicators::setClickVolume(uint8_t pct) {
  if (pct < cfg::CLICK_VOLUME_MIN_PCT) pct = cfg::CLICK_VOLUME_MIN_PCT;
  if (pct > cfg::CLICK_VOLUME_MAX_PCT) pct = cfg::CLICK_VOLUME_MAX_PCT;
  clickVolumePct_ = pct;
}

void Indicators::setClickFreq(uint16_t hz) {
  if (hz < cfg::CLICK_FREQ_MIN_HZ) hz = cfg::CLICK_FREQ_MIN_HZ;
  if (hz > cfg::CLICK_FREQ_MAX_HZ) hz = cfg::CLICK_FREQ_MAX_HZ;
  clickFreqHz_ = hz;
}

uint8_t Indicators::pwmDutyFor(float pct) {
  // Square-wave fundamental peaks at 50 % duty (sin(pi * D)) and falls symmetrically above 50 %.
  // Map effective volume (0..100 %) strictly onto 1..128 (0.4..50 %) with a perceptual curve (x^2.2)
  // so low values are genuinely quiet and 100 % is maximum pitched PWM loudness.
  const float x = pct <= 0.0f ? 0.0f : (pct >= 100.0f ? 1.0f : pct / 100.0f);
  const long d = lroundf(1.0f + 127.0f * powf(x, 2.2f));
  return static_cast<uint8_t>(d < 1 ? 1 : (d > 128 ? 128 : d));
}

uint8_t Indicators::pwmDuty(uint8_t scalePct) const {
  return pwmDutyFor(static_cast<float>(toneVolumePct_) * scalePct / 100.0f);
}

void Indicators::stopPwm() {
  if (!pwmActive_) return;
  pwmActive_ = false;
  analogWrite(pins::BUZZER, 0);
  pinMode(pins::BUZZER, OUTPUT);  // from PWM back to plain GPIO output
  digitalWrite(pins::BUZZER, LOW);
}

void Indicators::writeBuzzer(bool on, uint16_t freqHz, bool pwm, uint8_t duty) {
  endMelody();  // every other sound takes the line back
  if (pwm) {
    if (on && freqHz) {
      pwmActive_ = true;
      analogWriteFreq(freqHz);
      analogWrite(pins::BUZZER, duty);  // PWM duty scales volume while keeping pitched notes
    } else if (pwmActive_) {
      analogWrite(pins::BUZZER, 0);
    }
    return;
  }
  stopPwm();
  if (on) analogWriteFreq(freqHz ? freqHz : cfg::BUZZER_FREQ_HZ);
  digitalWrite(pins::BUZZER, on);
}

void Indicators::setBuzzer(bool on) {
  beepIdx_ = beepCount_ = 0;
  beepOn_ = false;
  beepPwm_ = false;
  buzzer_ = on;
  writeBuzzer(on, cfg::BUZZER_FREQ_HZ, false);
}

void Indicators::startSequence(const uint16_t* onMs, const uint16_t* freqHz, uint8_t count, uint16_t gapMs,
                               bool pwm, const uint16_t* gapsMs, uint8_t scalePct, uint8_t dutyOverride) {
  if (buzzer_ || count == 0) return;
  if (count > MAX_BEEPS) count = MAX_BEEPS;
  for (uint8_t i = 0; i < count; i++) {
    beepSeq_[i] = onMs[i];
    beepFreq_[i] = freqHz ? freqHz[i] : cfg::BUZZER_FREQ_HZ;
    beepGaps_[i] = gapsMs ? gapsMs[i] : gapMs;
  }
  beepIdx_ = 0;
  beepCount_ = count;
  beepOn_ = true;
  beepPwm_ = pwm;
  beepDuty_ = pwm ? (dutyOverride ? dutyOverride : pwmDuty(scalePct)) : 255;
  beepT_ = millis();
  writeBuzzer(true, beepFreq_[0], pwm, beepDuty_);
}

void Indicators::startPattern(uint16_t onMs, uint8_t count, uint16_t gapMs, bool pwm, uint16_t freqHz,
                              uint8_t scalePct) {
  if (buzzer_ || count == 0) return;
  if (count > MAX_BEEPS) count = MAX_BEEPS;
  uint16_t seq[MAX_BEEPS];
  uint16_t hz[MAX_BEEPS];
  for (uint8_t i = 0; i < count; i++) {
    seq[i] = onMs;
    hz[i] = freqHz ? freqHz : cfg::BUZZER_FREQ_HZ;
  }
  startSequence(seq, freqHz ? hz : nullptr, count, gapMs, pwm, nullptr, scalePct);
}

void Indicators::setEndMelody(EndMelody m) {
  endMelody_ = static_cast<uint8_t>(m) < static_cast<uint8_t>(EndMelody::Count) ? m : EndMelody::Fanfare;
}

void Indicators::startEndMelody(EndMelody m) {
  switch (m) {
    case EndMelody::Nachtmusik: {
      // Mozart "Eine kleine Nachtmusik" opening motif (~1.45 s)
      static constexpr uint16_t ON[7] = {190, 100, 190, 100, 115, 115, 360};
      static constexpr uint16_t HZ[7] = {NOTE_G5, NOTE_D5, NOTE_G5, NOTE_D5, NOTE_G5, NOTE_B5, NOTE_D6};
      static constexpr uint16_t GAP[7] = {40, 35, 40, 35, 30, 30, 0};
      startSequence(ON, HZ, 7, 0, true, GAP);
      break;
    }
    case EndMelody::Victory: {
      // Compact rising lab/victory cadence (~0.95 s)
      static constexpr uint16_t ON[5] = {95, 95, 95, 135, 350};
      static constexpr uint16_t HZ[5] = {NOTE_C5, NOTE_D5, NOTE_E5, NOTE_G5, NOTE_C6};
      static constexpr uint16_t GAP[5] = {25, 25, 25, 35, 0};
      startSequence(ON, HZ, 5, 0, true, GAP);
      break;
    }
    case EndMelody::Fanfare:
    default: {
      // Cheerful rising major triad fanfare (~1.1 s)
      static constexpr uint16_t ON[6] = {105, 105, 105, 90, 105, 350};
      static constexpr uint16_t HZ[6] = {NOTE_C5, NOTE_E5, NOTE_G5, NOTE_E5, NOTE_G5, NOTE_C6};
      static constexpr uint16_t GAP[6] = {30, 30, 30, 30, 35, 0};
      startSequence(ON, HZ, 6, 0, true, GAP);
      break;
    }
  }
}

void Indicators::clampedTone(bool always) {
  if (melody_ || buzzer_) return;
  if (!always) {
    if (!optionalTones_ || !infoBeeps_) return;
    if (tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
    if (tone_ != AlarmTone::Off && playing()) return;
  }
  static constexpr uint16_t ON[2] = {75, 110};
  static constexpr uint16_t HZ[2] = {NOTE_C5, NOTE_G5};
  static constexpr uint16_t GAP[2] = {35, 0};
  startSequence(ON, HZ, 2, 0, true, GAP);
}

void Indicators::readyTone(bool always) {
  if (melody_ || buzzer_) return;
  if (!always) {
    if (!optionalTones_ || !infoBeeps_) return;
    if (tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
    if (tone_ != AlarmTone::Off && playing()) return;
  }
  static constexpr uint16_t ON[2] = {85, 120};
  static constexpr uint16_t HZ[2] = {NOTE_F5, NOTE_A5};
  static constexpr uint16_t GAP[2] = {50, 0};
  startSequence(ON, HZ, 2, 0, true, GAP);
}

void Indicators::previewEndMelody(EndMelody m) {
  if (melody_ || buzzer_ || tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
  startEndMelody(m);
}

void Indicators::melodyNote(uint16_t freqHz) {
  if (tone_ != AlarmTone::Off || buzzer_) return;
  if (!melody_) {
    beepIdx_ = beepCount_ = 0;  // a beep still playing ends here
    beepOn_ = false;
    beepPwm_ = false;
    melody_ = true;
  }
  if (freqHz) {
    pwmActive_ = true;
    analogWriteFreq(freqHz);
    analogWrite(pins::BUZZER, pwmDuty(100));
  } else {
    analogWrite(pins::BUZZER, 0);
  }
}

void Indicators::endMelody() {
  if (!melody_) return;
  melody_ = false;
  stopPwm();
}

void Indicators::beep(uint16_t onMs, uint8_t count, uint16_t gapMs) {
  if (melody_) return;
  if (!infoBeeps_ || tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
  if (tone_ != AlarmTone::Off && playing()) return;  // a long alarm tone is still playing
  startPattern(onMs, count, gapMs, true, NOTE_A5, 70);
}

void Indicators::beepAlways(uint16_t onMs, uint8_t count, uint16_t gapMs, bool pwm) {
  startPattern(onMs, count, gapMs, pwm, pwm ? NOTE_A5 : 0, pwm ? 70 : 100);
}

void Indicators::selfTestBeep() { startPattern(cfg::SELF_TEST_BEEP_MS, 1, 0); }

void Indicators::startupTune() {
  const uint16_t seq[3] = {cfg::TUNE_SHORT_MS, cfg::TUNE_SHORT_MS, cfg::TUNE_LONG_MS};
  const uint16_t freq[3] = {cfg::TUNE_FREQ_LOW, cfg::TUNE_FREQ_MID, cfg::TUNE_FREQ_HIGH};
  startSequence(seq, freq, 3, cfg::TUNE_GAP_MS, true);
}

void Indicators::shutdownTune() {
  tone_ = AlarmTone::Off;
  if (buzzer_) setBuzzer(false);
  const uint16_t seq[3] = {cfg::TUNE_SHORT_MS, cfg::TUNE_SHORT_MS, cfg::TUNE_LONG_MS};
  const uint16_t freq[3] = {cfg::TUNE_FREQ_HIGH, cfg::TUNE_FREQ_MID, cfg::TUNE_FREQ_LOW};
  startSequence(seq, freq, 3, cfg::TUNE_GAP_MS, true);
}

void Indicators::plugBeep() {
  if (melody_ || (playing() && (beepCount_ > 1 || tone_ != AlarmTone::Off))) return;
  startPattern(cfg::PLUG_BEEP_MS, 1, 0, true, NOTE_A5, 70);
}

// Own setting, independent of the info beeps; silent while a High/Medium alarm tone plays.
void Indicators::click() {
  if (melody_ || !keyClick_ || playing() || tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
  static constexpr uint16_t ON = 8;
  const uint16_t hz = clickFreqHz_;
  startSequence(&ON, &hz, 1, 0, true, nullptr, 100, pwmDutyFor(clickVolumePct_));
}

void Indicators::previewClick(uint8_t pct, uint16_t freqHz) {
  if (melody_ || buzzer_ || tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
  static constexpr uint16_t ON = 8;
  const uint16_t hz = freqHz ? freqHz : clickFreqHz_;
  startSequence(&ON, &hz, 1, 0, true, nullptr, 100, pwmDutyFor(pct));
}

void Indicators::previewToneVolume(uint8_t pct) {
  if (melody_ || buzzer_ || tone_ == AlarmTone::High || tone_ == AlarmTone::Medium) return;
  static constexpr uint16_t ON[2] = {85, 120};
  static constexpr uint16_t HZ[2] = {NOTE_F5, NOTE_A5};
  static constexpr uint16_t GAP[2] = {50, 0};
  startSequence(ON, HZ, 2, 0, true, GAP, 100, pwmDutyFor(pct));
}

void Indicators::startTone() {
  alarmCycle_ = millis();
  if (tone_ == AlarmTone::CompleteJingle) {
    if (buzzer_) setBuzzer(false);
    startEndMelody(endMelody_);
    return;
  }
  const TonePattern& p = TONES[static_cast<uint8_t>(tone_)];
  if (p.count == 0) return;
  if (buzzer_) setBuzzer(false);  // an alarm overrides the steady test tone
  startPattern(p.onMs, p.count, p.gapMs);
}

void Indicators::setAlarmTone(AlarmTone t, bool restart) {
  if (t == tone_ && !restart) return;
  tone_ = t;
  if (t == AlarmTone::Off) {
    beepIdx_ = beepCount_ = 0;
    beepOn_ = false;
    beepPwm_ = false;
    writeBuzzer(buzzer_);
    return;
  }
  startTone();
}

void Indicators::update() {
  const uint32_t now = millis();

  // LED
  const bool phase = (now / BLINK_MS) % 2 == 0;
  switch (mode_) {
    case Led::Off: writeLed(false, false); break;
    case Led::Green: writeLed(true, false); break;
    case Led::Red: writeLed(false, true); break;
    case Led::Amber: writeLed(true, true); break;
    case Led::GreenBlink: writeLed(phase, false); break;
    case Led::GreenNight: writeLed((now % 5000u) < 80u, false); break;  // discreet 80 ms flash every 5 s (I6)
    case Led::RedBlink: writeLed(false, phase); break;
    case Led::AmberBlink: writeLed(phase, phase); break;
    case Led::Manual: break;
  }

  // Repeating alarm tones restart every cycle
  const TonePattern& tp = TONES[static_cast<uint8_t>(tone_)];
  if (tp.cycleMs > 0 && !playing() && now - alarmCycle_ >= tp.cycleMs) {
    alarmCycle_ = now;
    startPattern(tp.onMs, tp.count, tp.gapMs);
  }

  // Beep / PWM note sequence
  if (!playing()) return;
  if (beepOn_ && now - beepT_ >= beepSeq_[beepIdx_]) {
    beepOn_ = false;
    beepT_ = now;
    const uint8_t done = beepIdx_;
    beepIdx_++;
    if (beepIdx_ >= beepCount_) {
      const bool wasPwm = beepPwm_;
      beepPwm_ = false;
      if (wasPwm) stopPwm();
      else writeBuzzer(false);
    } else {
      writeBuzzer(false, 0, beepPwm_);
      (void)done;
    }
  } else if (!beepOn_ && now - beepT_ >= beepGaps_[beepIdx_ - 1]) {
    beepOn_ = true;
    beepT_ = now;
    writeBuzzer(true, beepFreq_[beepIdx_], beepPwm_, beepDuty_);
  }
}
