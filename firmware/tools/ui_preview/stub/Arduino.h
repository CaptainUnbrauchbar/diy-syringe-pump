#pragma once
// Minimal Arduino API for compiling the firmware on the PC. The behaviour behind these functions
// (time, pin levels, key matrix, interrupts) is simulated in arduino_stub.cpp, see sim.h.
#ifndef ARDUINO
#define ARDUINO 100
#endif
#define _USE_MATH_DEFINES
#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <cmath>
#include "sim_dll.h"
using std::min;
using std::max;
using std::isnan;
using std::isinf;

#ifdef _MSC_VER
#include <stdlib.h>
#define __builtin_bswap16 _byteswap_ushort
#define __builtin_bswap32 _byteswap_ulong
#endif

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define INPUT_PULLDOWN 3
#define CHANGE 1
#define FALLING 2
#define RISING 3
#define NOPIN 0xff
#define LED_BUILTIN 64
#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif
#define HALF_PI 1.5707963267948966192313216916398
#define TWO_PI 6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define radians(d) ((d) * 0.017453292519943295f)
#define degrees(r) ((r) * 57.29577951308232f)
#define PROGMEM
#define F(s) (s)
typedef uint8_t byte;
typedef bool boolean;

uint32_t millis();
uint32_t micros();
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);
void yield();
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);
void analogWrite(uint8_t pin, int value);
void analogReadResolution(int bits);
void analogWriteRange(uint32_t range);
void analogWriteFreq(uint32_t freq);
float analogReadTemp(float vref = 3.3f);
inline int digitalPinToInterrupt(int p) { return p; }
void attachInterrupt(int pin, void (*isr)(), int mode);
void detachInterrupt(int pin);
long map(long x, long inMin, long inMax, long outMin, long outMax);
long random(long max);
long random(long min, long max);
inline void noInterrupts() {}
inline void interrupts() {}

class String {
public:
  String(const char* s = "") : s_(s ? s : "") {}
  const char* c_str() const { return s_; }
  unsigned length() const { return static_cast<unsigned>(strlen(s_)); }
private:
  const char* s_;
};
class __FlashStringHelper;

#include "Print.h"

struct RP2040Stub {
  // As in the core (RP2040Support.h); the simulated value comes from sim::setResetReason().
  enum resetReason_t { UNKNOWN_RESET, PWRON_RESET, RUN_PIN_RESET, SOFT_RESET, WDT_RESET, DEBUG_RESET, GLITCH_RESET,
                       BROWNOUT_RESET };
  resetReason_t getResetReason();
  uint32_t f_cpu() { return 150000000; }
  int getFreeHeap() { return 389000; }
  int getTotalHeap() { return 520000; }
  void wdt_begin(uint32_t ms);
  void wdt_reset();
  void reboot();                                        // counted, see sim::rebootRequests()
  void rebootToBootloader() { bootloaderRequests++; }  // real core: reboots into the USB bootloader
  uint32_t bootloaderRequests = 0;
  uint32_t getCycleCount() { return micros() * 150; }
  void idleOtherCore() {}    // flash writes (hw/LogFlash): one core only here
  void resumeOtherCore() {}
};
typedef RP2040Stub RP2040;
extern SIM_DATA RP2040Stub rp2040;

struct SerialStub {
  void begin(long) {}
  explicit operator bool() const { return true; }
  template <class... A> void printf(const char* fmt, A... a);
  void println(const char* s = "");
  void print(const char* s);
  void setTX(int) {}
  void setRX(int) {}
  int available();                              // Serial: the text of sim::serialInput(), the others none
  int read();
  int availableForWrite() { return 4096; }
  size_t write(const uint8_t* b, size_t n);
  void flush() {}
};
extern SIM_DATA SerialStub Serial, Serial1, Serial2;
bool simSerialEcho();
void simSerialOut(const char* text);  // log of the simulator, stdout when echoed (sim::setSerialEcho)
template <class... A> void SerialStub::printf(const char* fmt, A... a) {
  char buf[512];
  snprintf(buf, sizeof buf, fmt, a...);
  simSerialOut(buf);
}
