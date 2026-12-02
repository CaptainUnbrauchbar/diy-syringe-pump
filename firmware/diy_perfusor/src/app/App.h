#pragma once

struct Context;
class Screen;

// Owns all modules, builds the screens and the menu tree (DESIGN 3.1, 3.7, 3.8), applies the
// global keys (SYR, S/S), the global safety checks and the alarm presentation, and runs the main
// loop.
namespace app {

void begin();
void loop();

// For the PC preview harness (tools/ui_preview): the wiring and every screen and menu, so a
// scripted tour can drive keys and check where it ended up.
Context& context();

struct Screens {
  Screen* splash;
  Screen* charge;        // charge display (switched on by the adapter)
  Screen* shutdown;      // "Wird ausgeschaltet"
  Screen* park;          // "Wird ausgeschaltet", the head drives to the park position
  Screen* offUsb;        // switched off, still on USB
  Screen* safeMode;
  Screen* main;
  Screen* program;
  Screen* review;        // "Überprüfen" before every new start
  Screen* bolus;
  Screen* bolusCheck;    // "Bolus prüfen", bolus mode "Menge und Zeit"
  Screen* prime;
  Screen* infusionInfo;
  Screen* syringe;
  Screen* alarm;
  Screen* about;
  Screen* battery;       // "Akku" in the main menu
  // Service screens
  Screen* forceCal;
  Screen* volumeCal;
  Screen* volumeFill;    // volume per cm from the weighed filling
  Screen* emptyCal;
  Screen* gripper;
  Screen* keysTest;
  Screen* motorTest;
  Screen* stress;        // Belastungstest / Akku entladen (Tests and Energie)
  Screen* driver;
  Screen* forceLive;
  Screen* systemInfo;
  Screen* energy;
  Screen* devices;
  Screen* counters;
  Screen* log;
  Screen* diagLog;       // Diagnose-Log > Übersicht
  // Menus
  Screen* menu;          // main menu, adapts to the pump state
  Screen* settingsMenu;
  Screen* soundMenu;
  Screen* serviceMenu;
  Screen* calMenu;
  Screen* syringeMenu;
  Screen* pressureMenu;
  Screen* motorMenu;
  Screen* testsMenu;
  Screen* ledMenu;
  Screen* energyMenu;
  Screen* diagMenu;
  // Shared editors
  Screen* valueEdit;
  Screen* choice;
  Screen* dialog;
};
const Screens& screens();
bool nightDimmed();  // Nachtmodus: the display is dimmed right now
bool chargeDark();   // the charge display is dark (the pump counts the charge while off)

}  // namespace app
