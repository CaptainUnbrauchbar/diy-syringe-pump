// UI preview: runs the whole firmware (app::begin()/app::loop()) on the PC with simulated hardware
// and a scripted tour, and writes a PNG of every step. Build and run: python build.py
// The helpers are in preview_sim.h, the tour parts in preview_infusion.cpp, preview_syringe.cpp
// and preview_service.cpp (called in this order).
#include <stdio.h>
#include "Config.h"
#include "app/App.h"
#include "app/Context.h"
#include "fake_hw.h"
#include "fake_power.h"
#include "preview_sim.h"
#include "sim.h"
#include "ui/Painter.h"
#include "ui/ScreenManager.h"

using pv::ctx;
using pv::scr;

namespace {

// Power on with the adapter plugged. With JP_AUTOON (cfg::AUTO_ON_FITTED) the charge display comes
// first (the key and the plug cannot be told apart, Plan 4) and only the power key starts the pump;
// without it only the key can have switched on and the pump starts at once. Then the splash with the
// self check, then the main screen while the pump homes.
void tourBoot() {
  printf("boot\n");
  pv::boot();
  pv::run(300);
  if (cfg::AUTO_ON_FITTED) {
    pv::expectScreen(scr().charge, "charge display after a cold start with the adapter");
    pv::expect(!ctx().pump.started() && simworld::world().moveStarts == 0, "charge display: nothing moves");
    pv::snap("charge_display");
    pv::press(Key::Ok);
    pv::expectScreen(scr().charge, "charge display: OK does not switch on");
    simpower::setPowerKey(true);
    pv::run(80);
    simpower::setPowerKey(false);
    pv::run(300);
  }
  pv::expectScreen(scr().splash, "splash");
  pv::snap("splash");
  pv::waitScreen(scr().main, "main screen after the splash", 4000);
  pv::waitFor("homing", [] { return ctx().pump.state() == PumpState::Homing; }, 3000);
  pv::run(1500);
  pv::snap("homing");
  pv::waitFor("pump without a syringe", [] { return ctx().pump.state() == PumpState::NoSyringe; }, 120000, 5);
  pv::run(300);
  pv::snap("no_syringe");
}

}  // namespace

int main(int argc, char** argv) {
  if (argc > 1) sim::setOutDir(argv[1]);
  tourBoot();
  printf("infusion\n");
  tourInfusion();
  printf("syringe\n");
  tourSyringe();
  printf("safety\n");
  tourSafety();
  printf("service\n");
  tourService();
  printf("power\n");
  tourPower();
  printf("preview: %u frames rendered, %u nested shapes, %d failures, %.0f s simulated\n",
         static_cast<unsigned>(ctx().ui.frames()), static_cast<unsigned>(Shape::nestingErrors()), pv::failures(),
         sim::now() / 1000.0);
  return pv::failures() || Shape::nestingErrors() ? 1 : 0;
}
