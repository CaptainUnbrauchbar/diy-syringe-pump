#pragma once
#include <stddef.h>
#include "../../ui/Screen.h"

struct Context;

namespace service {

// Service readouts of the carrier v2 (DESIGN 3.8). The user screens only show a code (app/ErrorCodes.h);
// these pages name the cause.

// Energie > Messwerte: adapter and battery voltages (ADC), INA226 voltage and current, charge,
// capacity and cycles, charger state, plausibility faults as codes.
class EnergyScreen : public Screen {
public:
  explicit EnergyScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Energie"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 500; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  Context& ctx_;
};

// Tests > Geräte: port expander, INA226, FRAM, I2C bus counters, motor driver, force sensor, external
// watchdog and the power-fail alarm latch.
class DevicesScreen : public Screen {
public:
  explicit DevicesScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Geräte"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 500; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  const char* driverText(char* buf, size_t n, uint16_t& color) const;
  Context& ctx_;
};

// Zähler: starts, watchdog resets, brownouts, orderly offs, infusions, recoveries (FRAM).
class CountersScreen : public Screen {
public:
  explicit CountersScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Zähler"; }
  bool onKey(const KeyEvent& e) override;  // OK: "Zähler zurücksetzen?" (2026-10-31)
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  Context& ctx_;
};

// Diagnose-Log: the log in the flash (app/DiagLog): size, records, numbers, queue, lost records. It
// is read out over the USB serial port (tools/log_reader); cleared from the menu.
class DiagLogScreen : public Screen {
public:
  explicit DiagLogScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Diagnose-Log"; }
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  Context& ctx_;
};

// Protokoll: the event ring of the FRAM, newest first, with the time since the start of its run
// ("S12" = start number of an earlier run); Up/Down scroll.
class LogScreen : public Screen {
public:
  explicit LogScreen(Context& ctx) : ctx_(ctx) {}
  const char* title() const override { return "Protokoll"; }
  void onEnter() override;
  bool onKey(const KeyEvent& e) override;
  void draw(Painter& p, const Rect& body) override;
  uint16_t refreshMs() const override { return 1000; }
  uint8_t softkeys(Softkey* out, uint8_t max) const override;
  void statusOverride(StatusInfo& s) const override;

private:
  static constexpr uint8_t VISIBLE = 8;
  Context& ctx_;
  uint16_t first_ = 0;  // newest shown (0 = the newest event)
};

// "E31 E33" for the plausibility faults of the power management (pwrfault bits), "keine" without.
const char* powerFaultCodes(char* buf, size_t n, uint16_t faults);

}  // namespace service
