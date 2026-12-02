#pragma once
// Helpers of the scripted UI tour (python build.py): the real app::begin()/app::loop() run on the
// simulated board (stub/sim.h) with the world model of fake_hw.h. Keys go through the real pins
// and the real debouncing; time only moves inside run()/waitFor()/press()/hold().
//
// The tour is split into parts, called from preview_main.cpp in this order:
//   tourInfusion()  preview_infusion.cpp  loading wizard, prime, program, infusion, every alarm
//   tourSyringe()   preview_syringe.cpp   unloading, loading errors, SYR during motion, fault
//   tourSafety()    preview_safety.cpp    driver failure, no 12 V while unloading, wrong direction
//   tourService()   preview_service.cpp   settings menus and editors, service menus and screens
// Frames are numbered in the order they are taken, so a part can add frames without renumbering.
// Nothing can hang: every wait has a timeout, and every failed wait or check is printed and makes
// the preview exit with code 1.
#include <functional>
#include <stdint.h>
#include "hw/Buttons.h"

struct Context;
class Screen;
namespace app {
struct Screens;
}

namespace pv {

Context& ctx();
const app::Screens& scr();

// --- Running the firmware ---
void boot();                                      // fresh board and world, app::begin(), tour setup
void run(uint32_t ms, uint32_t slice = 2);        // app::loop() while the clock moves in slices
// Runs until done() is true. False (and a printed failure) after timeoutMs.
bool waitFor(const char* what, const std::function<bool()>& done, uint32_t timeoutMs, uint32_t slice = 2);
// S/S in Ready: the summary "Überprüfen" opens, S/S there starts.
void startFromReady();
// Up + Down held in the main menu (on top): the service warning opens.
void serviceChord();
// From anywhere: main screen, menu, the key chord, OK: the service menu.
void openServiceMenu();
bool waitScreen(const Screen* s, const char* what, uint32_t timeoutMs = 2000);

// --- Keys ---
void press(Key k, uint32_t holdMs = 80);          // down, hold, up, 60 ms to settle
void pressN(Key k, int n);
void hold(Key k, uint32_t ms);                    // long press: Long after KEY_LONG_MS, then Repeat
void cancelEdit();  // the value editor: hold Left
void keyDown(Key k);                              // hold-to-run: keyDown, run, snap, keyUp
void keyUp(Key k);
void home();                                      // hold Left: back to the main screen

// --- Checks and navigation ---
bool expect(bool ok, const char* what);           // counts a failure when !ok
bool expectScreen(const Screen* s, const char* what);
// In menu: start at the top (as when opened fresh), Down x downs, OK; then expect the screen.
bool openItem(Screen* menu, int downs, const Screen* expected, const char* what);
int failures();

// --- Frames ---
void snap(const char* name);                      // out/frames/NN_name.png (current screen, toast included)

// --- World ---
void insertSyringe(double plungerMm = -70.0, double emptyMm = -140.0);
void removeSyringe();
void setFlange(bool inHolder);                    // flange switch only, the plunger stays gripped
void setBlocked(bool blocked);                    // occlusion: the fluid cannot leave
void setExtraForce(double n);                     // added force while the head touches the plunger
void setSupply(float volts);                      // 12 V input (0 = USB only)
void setSensorOffline(bool offline);
void setDriveStalled(bool stalled);               // steps are counted, the head does not move
void calibrateForce(bool calibrated);             // force sensor calibration in the settings
void calibrateEmpty(bool calibrated, float emptyMm = -140.0f);

// --- Pump shortcuts without frames ---
bool loadSyringe(double plungerMm = -70.0);       // NoSyringe -> Ready via SYR and the wizard
bool unloadSyringe();                             // Ready -> NoSyringe via SYR, dialog, removal

}  // namespace pv

// Tour parts (preview_infusion.cpp, preview_syringe.cpp, preview_safety.cpp, preview_service.cpp).
void tourInfusion();
void tourSyringe();
void tourSafety();
void tourService();
void tourPower();   // preview_power.cpp: charge display, switching off (last: the pump is off afterwards)
