#pragma once
#include <Arduino.h>

// Duo LED (green/red) and the piezo on the carrier board. Everything is non-blocking. The green LED is
// dimmed by PWM on its GPIO; the red one sits on the port expander (on/off only), written through the
// RedWriter. With setColorsSwapped(true) (legs the other way round at the panel; service setting
// "Rot/Grün tauschen", default cfg::LED_COLORS_SWAPPED) the two lines swap colours: red by PWM on the
// GPIO, green through the RedWriter. The piezo on GP28 is also the one of the power-fail alarm (Plan 3.10): selfTestBeep() at
// power-on shows that it works, whatever the sound settings say.
//
// The LED either follows a mode (steady or blinking green/red/amber, set by the pump logic) or is
// switched manually by the service screen. beep() respects the "info beeps" setting; the alarm
// tones are always audible.
enum class Led : uint8_t { Off, Green, Red, Amber, GreenBlink, GreenNight, RedBlink, AmberBlink, Manual };

// Alarm tone patterns: High = 3 beeps every 2 s, Medium = 2 beeps every 6 s (both until switched
// off), Info = one short 3-beep chord, LongOnce = one long tone, LongThree = three long tones (both
// once: alarms that must be seen but should not stress, decided by the user 2026-10-22),
// CompleteJingle = cheerful end-of-infusion PWM melody (once, when optional tones are enabled).
enum class AlarmTone : uint8_t { Off, Info, Medium, High, LongOnce, LongThree, CompleteJingle };

// Selectable melodies played at the end of a regularly finished infusion (Settings > Töne).
enum class EndMelody : uint8_t { Fanfare = 0, Nachtmusik = 1, Victory = 2, Count = 3 };

class Indicators {
public:
  // Writes the red LED (on/off), e.g. to the port expander. Without a writer the red LED stays dark.
  using RedWriter = void (*)(bool on);

  void begin();
  void setRedWriter(RedWriter w) { redWriter_ = w; }
  void update();  // call every loop

  void setLed(Led mode);
  Led led() const { return mode_; }
  void setGreen(bool on);  // manual control, switches the mode to Manual
  void setRed(bool on);
  bool green() const { return green_; }
  bool red() const { return red_; }
  void setColorsSwapped(bool on);  // red and green lines swapped (service), keeps the lit colour
  bool colorsSwapped() const { return swapped_; }

  void setBuzzer(bool on);  // steady tone, cancels a running beep pattern
  bool buzzer() const { return buzzer_; }
  // Info beep: silent when info beeps are off or a High/Medium alarm tone is on.
  void beep(uint16_t onMs = 60, uint8_t count = 1, uint16_t gapMs = 90);
  void beepAlways(uint16_t onMs = 60, uint8_t count = 1, uint16_t gapMs = 90, bool pwm = false);  // sound test
  void selfTestBeep();      // SELF_TEST_BEEP_MS at power-on, independent of the settings
  void startupTune();       // short-short-long when switched on with the power key (also piezo self test)
  void shutdownTune();      // long-short-short when switched off with the power key
  void plugBeep();          // very short beep when the power cable is plugged in
  // Optional lab feedback tones (2026-11-29): pitched via PWM on GP28 like the easter egg.
  // Respect both "Optionale Töne" and "Hinweistöne"; silent during High/Medium alarms or melodies.
  void clampedTone(bool always = false);  // syringe successfully clamped (positive rising fifth)
  void readyTone(bool always = false);    // head extended / ready for user interaction (soft rising third)
  void previewEndMelody(EndMelody m);  // live preview in Settings > Töne (ignores optionalTones_)
  bool playing() const { return beepIdx_ < beepCount_; }
  void click();             // short key click if enabled (independent of the info beeps)
  void setInfoBeeps(bool on) { infoBeeps_ = on; }
  bool infoBeeps() const { return infoBeeps_; }
  void setKeyClick(bool on) { keyClick_ = on; }
  bool keyClick() const { return keyClick_; }
  void setOptionalTones(bool on) { optionalTones_ = on; }
  bool optionalTones() const { return optionalTones_; }
  void setToneVolume(uint8_t pct);        // 10..100 % for all non-alarm PWM tones; alarms stay at 100 % DC
  uint8_t toneVolume() const { return toneVolumePct_; }
  void setClickVolume(uint8_t pct);       // 10..100 % independent volume for the key click
  uint8_t clickVolume() const { return clickVolumePct_; }
  void setClickFreq(uint16_t hz);         // 200..3000 Hz PWM frequency for the key click
  uint16_t clickFreq() const { return clickFreqHz_; }
  void previewClick(uint8_t pct, uint16_t freqHz = 0);  // live preview (0 = current clickFreqHz_)
  void previewToneVolume(uint8_t pct);    // live preview of readyTone at pct %
  void setEndMelody(EndMelody m);
  EndMelody completeMelody() const { return endMelody_; }

  // Notes for the easter egg (Geräteinfo, 2026-10-30): the active piezo switched at the note frequency
  // (PWM, 50 %) gives a rough pitch. 0 = a rest. Refused while an alarm tone or the steady test tone is
  // on; an alarm tone, a beep pattern or the test tone ends the melody. Info beeps and clicks stay silent
  // meanwhile.
  void melodyNote(uint16_t freqHz);
  void endMelody();
  bool melody() const { return melody_; }

  // A new tone starts at once, the same tone keeps its rhythm; restart = play it again (a new alarm
  // with a tone that is played once).
  void setAlarmTone(AlarmTone t, bool restart = false);
  AlarmTone alarmTone() const { return tone_; }

private:
  static constexpr uint8_t MAX_BEEPS = 8;

  void stopPwm();
  static uint8_t pwmDutyFor(float pct);   // perceptual 0..100 % -> 1..128 (0.4..50 % duty)
  uint8_t pwmDuty(uint8_t scalePct = 100) const;
  void writeBuzzer(bool on, uint16_t freqHz = 0, bool pwm = false, uint8_t duty = 128);
  void writeLed(bool g, bool r);
  void writeRed();
  void writeGp1();
  void startPattern(uint16_t onMs, uint8_t count, uint16_t gapMs, bool pwm = false, uint16_t freqHz = 0,
                    uint8_t scalePct = 100);
  void startSequence(const uint16_t* onMs, const uint16_t* freqHz, uint8_t count, uint16_t gapMs,
                     bool pwm = false, const uint16_t* gapsMs = nullptr, uint8_t scalePct = 100,
                     uint8_t dutyOverride = 0);
  void startEndMelody(EndMelody m);
  void startTone();

  Led mode_ = Led::Off;
  bool green_ = false;
  bool red_ = false;
  bool swapped_ = false;  // begin(): cfg::LED_COLORS_SWAPPED, then the setting
  bool buzzer_ = false;
  bool melody_ = false;   // GP28 runs as external PWM (melodyNote / easter egg)
  bool pwmActive_ = false;  // GP28 currently driven by analogWrite() (needs pinMode reset before digitalWrite)
  bool infoBeeps_ = true;
  bool keyClick_ = false;
  bool optionalTones_ = true;
  uint8_t toneVolumePct_ = 80;
  uint8_t clickVolumePct_ = 60;
  uint16_t clickFreqHz_ = 900;
  EndMelody endMelody_ = EndMelody::Fanfare;
  AlarmTone tone_ = AlarmTone::Off;
  uint32_t alarmCycle_ = 0;
  bool beepOn_ = false;
  bool beepPwm_ = false;
  uint8_t beepDuty_ = 128;
  uint8_t beepIdx_ = 0;
  uint8_t beepCount_ = 0;
  uint16_t beepSeq_[MAX_BEEPS] = {};
  uint16_t beepFreq_[MAX_BEEPS] = {};
  uint16_t beepGaps_[MAX_BEEPS] = {};
  uint32_t beepT_ = 0;
  RedWriter redWriter_ = nullptr;
};
