#pragma once
#include <stdint.h>

// Why the previous run ended. While an infusion runs (or is paused) a marker sits in watchdog
// scratch register 0, which survives a watchdog or software reboot but not a power-on reset (the
// pico SDK only uses scratch 4-7). At boot the marker of the previous run is read and cleared.
// A brown-out or supply-glitch reset also clears the scratch registers, so it counts as a possibly
// interrupted infusion as well.
namespace bootinfo {

void begin();                     // call first in setup()
bool infusionInterrupted();       // the previous run rebooted during an infusion, or a brown-out
const char* resetReasonName();    // short English id for the serial log
int resetReason();                // RP2040::resetReason_t
// The Pico restarted without a power cycle: watchdog (internal or external on RUN), RUN, software.
// The TMC2209 and the expander kept their supply.
bool warmStart();
void setInfusing(bool on);        // every loop: keeps the marker up to date
// The adapter plugged while off on USB with JP_AUTOON: the pump reboots into the charge display, as the
// real pump would switch on (scratch register 1).
void requestChargeDisplay();     // just before rp2040.reboot()
bool chargeDisplayRequested();   // this boot was such a reboot

}  // namespace bootinfo
