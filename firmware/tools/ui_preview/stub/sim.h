#pragma once
// Test hooks of the simulated board (implemented in arduino_stub.cpp). Used by fake_hw.cpp,
// preview_main.cpp and sim_tests.cpp. Time only moves when the harness calls advance() (or the
// firmware calls delay()); the repeating timers (stub/pico/time.h) fire inside it at their due time.
#include <stddef.h>
#include <stdint.h>
#include "hw/Buttons.h"

struct repeating_timer;

// A device on the simulated I2C bus (stub/Wire.h). The bus calls it only after the address was
// acknowledged; a repeated start between a write and a read keeps the device's register pointer.
struct I2cDevice {
  virtual ~I2cDevice() {}
  virtual bool i2cWrite(const uint8_t* data, size_t n) = 0;  // false = NACK on a data byte
  virtual bool i2cRead(uint8_t* data, size_t n) = 0;         // fills n bytes, false = NACK
};

namespace sim {

// --- Time ---
uint32_t now();                  // simulated millis()
uint64_t nowUs();                // simulated time_us_64(), 64 bit: no wrap (micros() wraps like on the chip)
void advance(uint32_t ms);       // move the clock and run the timers that fall due (not the firmware loop)
void advanceUs(uint64_t us);
void setNowUs(uint64_t us);      // jump ahead (only forward, only while no timer runs)
void clearTimers();              // drop all repeating timers (a new rig, the old Motor is gone)
uint32_t activeTimers();

// --- Pins ---
// Level an input pin reads (default HIGH = pulled up). Fires an attached interrupt on a change.
void setPin(uint8_t pin, int level);
int pinLevel(uint8_t pin);       // what digitalRead() returns
int outputLevel(uint8_t pin);    // last digitalWrite()/analogWrite() value of an output
uint32_t pwmFreq();              // last analogWriteFreq() value in Hz
int pinMode(uint8_t pin);
// Device models (fake_hw.cpp): the output hook sees every digitalWrite()/gpio_put(), the input
// hook may answer a digitalRead()/gpio_get() (return -1 = not mine, use the pin level).
void setOutputHook(void (*hook)(uint8_t pin, int level));
void setInputHook(int (*hook)(uint8_t pin));
void setTimerAddHook(void (*hook)(repeating_timer* t));  // after every add_repeating_timer_us()

// --- Keys (front panel) ---
// Down/up through the real pins: matrix keys via the row/column scan, Start/Stop via its own pin
// (with the interrupt). The firmware still has to scan and debounce.
void keyDown(Key k);
void keyUp(Key k);
bool keyIsDown(Key k);

// --- Analog ---
// Supply of the drive as the tests of firmware 0.3 knew it: 0 = the board runs from USB only
// (no adapter, no battery: motor driver and servos without power), 12.1 = supplied. The power model
// (fake_power.cpp) installs a hook that maps it to the adapter and battery of the carrier v2.
void setSupplyVolts(float v);
float supplyVolts();
void setSupplyHook(void (*hook)(float volts));
void setAnalog(uint8_t pin, int raw);   // fixed raw value (overrides the hook), -1 = back to the model
void setAnalogHook(int (*hook)(uint8_t pin));  // raw 12-bit value of a pin, -1 = not mine
// RP2350 erratum E9: the digital input buffer of the ADC pins must be off. adc_gpio_init() and
// gpio_set_input_enabled(pin, false) switch it off, pinMode() switches it on again.
bool inputBufferEnabled(uint8_t pin);
// The core switched the pad to the ADC (first analogRead() or adc_gpio_init()): its reset pull-down is
// off since sinceUs. false = still at the pull-down (since the last reset).
bool adcPadReleased(uint8_t pin, uint64_t& sinceUs);

// --- I2C (stub/Wire.h) ---
void i2cAttach(uint8_t address, I2cDevice* dev);  // nullptr = nothing at this address
void i2cSetAbsent(uint8_t address, bool absent);  // the device stops answering (NACK)
// SDA held low by a device: every transaction runs into the timeout. transient = released by the
// 9 clock pulses of a bus recovery (Wire with resetWithTimeout), otherwise stuck until cleared.
void i2cSetStuck(bool stuck, bool transient = false);
bool i2cAbsent(uint8_t address);
bool i2cStuck();
struct I2cStats {
  uint32_t transactions = 0, bytes = 0, nacks = 0, timeouts = 0, recoveries = 0;
  uint64_t busUs = 0;  // time the bus was busy
};
const I2cStats& i2cStats();
void i2cResetStats();

// --- GPIO reset ---
// What a reset of the Pico does to its pins: every pin an input again, no interrupts attached.
// Levels driven from outside (switches, keys) stay.
void resetGpio();

// --- EEPROM (flash emulation) ---
uint8_t* eepromData();           // 4096 bytes, erased = 0xFF
uint32_t eepromCommits();
void eepromErase();

// --- Reset (BootInfo) ---
void setResetReason(int reason);  // RP2040::resetReason_t of the next boot
void powerOnReset();              // clears the watchdog scratch registers (a real power cycle)

// --- Display ---
const uint16_t* frame();         // last frame pushed to the panel (280 x 240 RGB565), or nullptr
uint32_t framesPushed();
bool saveFrame(const char* name);  // writes <outDir>/<name>.rgb565 from the last pushed frame
void setOutDir(const char* dir);

// --- Misc ---
void setSerialEcho(bool on);     // print the firmware's Serial output to stdout
uint32_t watchdogFeeds();
// Serial log of the firmware: everything written since the start; read from a cursor (bytes written
// before), returns the number of bytes copied and moves the cursor (older text is dropped after 64 KB).
size_t serialRead(uint64_t& cursor, char* out, size_t max);
void serialInput(const char* text);  // typed into the serial monitor (Serial.read())

// --- Flash of the diagnostic log (stub/hardware/flash.h) ---
void logFlashReset();                      // all erased (0xFF), counters 0
uint32_t logFlashPrograms();
uint32_t logFlashErases();
void logFlashCutNextProgram(uint32_t bytes);  // a power loss: the next program writes only this many bytes
// Internal watchdog (rp2040.wdt_begin/wdt_reset): armed timeout (0 = not started), time of the last feed.
uint32_t watchdogTimeoutMs();
uint32_t lastWatchdogFeedMs();
void watchdogStop();             // a reset stops the internal watchdog until the firmware starts it again
uint32_t rebootRequests();       // rp2040.reboot() calls

}  // namespace sim
