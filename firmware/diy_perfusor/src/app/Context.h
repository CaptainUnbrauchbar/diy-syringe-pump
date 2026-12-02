#pragma once
#include <stdint.h>
#include "../hw/Buttons.h"
#include "../hw/Grippers.h"
#include "../hw/Indicators.h"
#include "../hw/LoadCell.h"
#include "../hw/Motor.h"
#include "../hw/PowerMonitor.h"
#include "PowerManager.h"
#include "Storage.h"
#include "../hw/Switches.h"
#include "Alarms.h"
#include "Board.h"
#include "DiagLog.h"
#include "Devices.h"
#include "Pump.h"
#include "Settings.h"

// UI types: screens include the UI headers they use.
class ScreenManager;
class ValueEditScreen;
class ChoiceScreen;
class DialogScreen;

struct LoopStats {
  float loopHz = 0.0f;
  uint32_t count = 0;
  uint32_t windowStart = 0;
  void tick();
};

// Everything a screen may touch. Screens get a reference in their constructor, so new screens
// need no globals and the hardware modules stay independent of the UI.
struct Context {
  Buttons& buttons;
  Switches& switches;
  Motor& motor;
  LoadCell& loadCell;
  Grippers& grippers;
  Indicators& indicators;
  PowerManager& power;
  Settings& settings;
  ScreenManager& ui;
  ValueEditScreen& valueEdit;
  ChoiceScreen& choice;
  DialogScreen& dialog;
  LoopStats& stats;
  Devices& devices;
  Pump& pump;
  Alarms& alarms;
  Board& board;
  Storage& storage;
  diag::DiagLog& diag;  // diagnostic log in the flash (service: Diagnose-Log)

  // Settings to the FRAM at once; the flash copy now or as soon as the motor stands still (the flash
  // write pauses the interrupts). Without a FRAM only the flash, deferred the same way.

  bool saveSettings();
};
