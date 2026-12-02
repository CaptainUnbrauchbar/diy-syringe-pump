// fw.dll of the interactive simulator: the real firmware (diy_perfusor/src) with this small C API.
// world.dll loads this module at every boot of the simulated Pico and unloads it when the Pico stops
// or resets, so all global objects of the firmware start from scratch as after a real reset.
#include <stdio.h>
#include <string>
#include "Config.h"
#include "app/App.h"
#include "app/Context.h"
#include "fake_hw.h"
#include "fake_power.h"
#include "ui/ScreenManager.h"

#define API extern "C" __declspec(dllexport)

namespace {

const char* chargeName(ChargeUi c) {
  switch (c) {
    case ChargeUi::None: return "Akkubetrieb";
    case ChargeUi::Charging: return "lädt";
    case ChargeUi::Full: return "voll";
    case ChargeUi::Idle: return "lädt gerade nicht";
    case ChargeUi::NoBattery: return "kein Akku";
  }
  return "?";
}

const char* levelName(BatteryLevel l) {
  switch (l) {
    case BatteryLevel::Ok: return "ok";
    case BatteryLevel::Low: return "schwach";
    case BatteryLevel::Critical: return "fast leer";
    case BatteryLevel::Empty: return "leer";
  }
  return "?";
}

void addStr(std::string& s, const char* k, const char* v) {
  if (s.back() != '{') s += ',';
  s += '"';
  s += k;
  s += "\":\"";
  for (const char* p = v ? v : ""; *p; p++) {
    if (*p == '"' || *p == '\\') s += '\\';
    if (static_cast<unsigned char>(*p) >= 0x20) s += *p;
  }
  s += '"';
}

void addNum(std::string& s, const char* k, double v, int decimals = 2) {
  char b[64];
  snprintf(b, sizeof b, "%s\"%s\":%.*f", s.back() == '{' ? "" : ",", k, decimals, v);
  s += b;
}

void addFlag(std::string& s, const char* k, bool v) {
  if (s.back() != '{') s += ',';
  s += '"';
  s += k;
  s += v ? "\":true" : "\":false";
}

}  // namespace

API void fw_begin() {
  app::begin();
  Context& c = app::context();
  simworld::attach(&c.grippers, &c.settings.data());  // the clamp model follows the real servo commands
}

API void fw_loop() { app::loop(); }

API void fw_detach() { simworld::attach(nullptr, nullptr); }

// What the firmware knows, for the status panel of the simulator.
API int fw_status(char* out, int max) {
  Context& c = app::context();
  const Pump& pump = c.pump;
  const PowerManager& pm = c.power;
  const SettingsData& s = c.settings.data();
  const Screen* scr = c.ui.current();
  std::string j = "{";
  addStr(j, "version", cfg::FW_VERSION);
  addStr(j, "state", Pump::stateName(pump.state()));
  addStr(j, "screen", scr ? scr->title() : "");
  const AlarmId a = c.alarms.current();
  addStr(j, "alarm", a == AlarmId::None ? "" : Alarms::text(a).title);
  addNum(j, "delivered", pump.deliveredMl(), 3);
  addNum(j, "rate", pump.rateMlH(), 2);
  addFlag(j, "infusing", pump.infusing());
  addFlag(j, "contentKnown", pump.contentKnown());
  addNum(j, "content", pump.contentKnown() ? pump.contentMl() : -1.0, 2);
  addNum(j, "timeLeft", pump.infusing() ? pump.secondsLeft() : 0, 0);
  addNum(j, "mlPerCm", s.mlPerCm, 3);
  addFlag(j, "forceCalibrated", c.loadCell.calibrated());
  addFlag(j, "emptyCalibrated", s.emptyPosValid != 0);
  addNum(j, "forceN", c.loadCell.forceN(), 2);
  addNum(j, "percent", pm.percent(), 0);
  addFlag(j, "mains", pm.mains());
  addStr(j, "charge", chargeName(pm.charge()));
  addStr(j, "level", levelName(pm.level()));
  addNum(j, "runtimeMin", pm.onBattery() ? pm.runtimeS() / 60.0 : 0.0, 0);
  addNum(j, "capacity", pm.battery().capacityMah(), 0);
  addNum(j, "faults", pm.faults(), 0);
  j += "}";
  if (static_cast<int>(j.size()) + 1 > max) return -1;
  memcpy(out, j.c_str(), j.size() + 1);
  return static_cast<int>(j.size());
}

// "calibrate": the shortcut of the tour, a pump as after the service calibration: force sensor with
// the true zero and sensitivity of the simulated load cell, the empty position of the simulated
// syringe; saved like a menu change.
// "syncBattery": the charge counter of the firmware takes the true state of charge of the simulated
// pack (its open-circuit voltage), as if it had counted right all along; for jumps of the charge
// made in the simulator.
API int fw_action(const char* name) {
  Context& c = app::context();
  const std::string n = name;
  if (n == "calibrate") {
    SettingsData& s = c.settings.data();
    s.loadCellCountsPerN = simworld::world().countsPerN;
    s.loadCellOffset = simworld::world().rawZero;
    c.loadCell.setCalibration(s.loadCellOffset, s.loadCellCountsPerN);
    s.loadCellRate80 = simworld::world().hxRateHz > 40.0f ? 1 : 0;
    c.loadCell.setRate80(s.loadCellRate80 != 0);
    s.emptyPosMm = static_cast<float>(simworld::world().emptyMm);
    s.emptyPosValid = 1;
    c.settings.validate();
    c.saveSettings();
    return 1;
  }
  if (n == "syncBattery") {
    c.power.battery().estimateFromVoltage(static_cast<float>(simpower::ocvPack()), 0.0f, false);
    return 1;
  }
  return 0;
}
