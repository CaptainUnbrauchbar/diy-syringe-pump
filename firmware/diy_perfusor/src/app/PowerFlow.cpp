#include "PowerFlow.h"
#include <Arduino.h>
#include "../Config.h"
#include "../hw/Indicators.h"
#include "../hw/Motor.h"
#include "../hw/PortExpander.h"
#include "../hw/PowerControl.h"
#include "PowerManager.h"
#include "Pump.h"
#include "Settings.h"
#include "Storage.h"

void PowerFlow::begin(AppMode initial) {
  mode_ = initial;
  reason_ = OffReason::None;
  step_ = 0;
  beginMs_ = millis();
  chargeShownMs_ = beginMs_;
  chargeStartMs_ = beginMs_;
  notChargingSince_ = 0;
  chargeDark_ = false;
  chargeAfterOff_ = false;
}

bool PowerFlow::powerKey() {
  switch (mode_) {
    case AppMode::SafeMode:
      requestOff(OffReason::PowerKey);
      return false;
    case AppMode::Normal:
      if (d_.pump.infusing()) return true;  // ask first
      requestOff(OffReason::PowerKey);
      return false;
    case AppMode::ShuttingDown:
      if (parking_) {  // the key again: switch off where the head is now
        Serial.println("power: park skipped by the power key");
        skipPark_ = true;
        d_.motor.stopNow(StopReason::User);
      }
      return false;
    default:
      return false;
  }
}

void PowerFlow::requestOff(OffReason why) {
  if (mode_ == AppMode::ShuttingDown || mode_ == AppMode::OffUsb) return;
  // From the charge display after a switch-off: stopped and saved already, only KILL is left. The battery
  // state is saved again: the charge counted in the charge display (powerUpdate saves it every minute).
  const bool saved = mode_ == AppMode::ChargeOnly && chargeAfterOff_;
  Serial.printf("power: switching off (reason %u)\n", static_cast<unsigned>(why));
  if (saved) d_.storage.saveBattery(d_.power.battery().nv());
  if (saved && why == OffReason::ChargeDone) d_.storage.log(Event::PowerOff, static_cast<int32_t>(why));
  chargeDark_ = false;
  parkWanted_ = byUser(why) && mode_ == AppMode::Normal && d_.settings.data().parkOff == 0;
  parking_ = false;
  skipPark_ = false;
  mode_ = AppMode::ShuttingDown;
  reason_ = why;
  step_ = saved ? 1 : 0;
  stepMs_ = millis();
  // An empty battery during an infusion: the power-fail alarm stays armed, its tone is the last one.
  keepLatch_ = why == OffReason::BatteryEmpty && d_.latch.wanted();
  if (byUser(why)) d_.indicators.shutdownTune();
}

bool PowerFlow::leaveCharge() {
  if (mode_ != AppMode::ChargeOnly) return false;
  if (chargeAfterOff_) {
    Serial.println("power: key in the charge display after the off: restart");
    Serial.flush();
    d_.watchdog.disable(d_.expander);  // the new boot switches it on again
    rp2040.reboot();                   // does not return on the hardware
    return false;
  }
  mode_ = AppMode::Normal;
  d_.indicators.startupTune();
  return true;
}

void PowerFlow::chargeKey() {
  if (mode_ != AppMode::ChargeOnly) return;
  chargeShownMs_ = millis();
  chargeDark_ = false;
  Serial.println("power: key, charge display shown longer");
}

// The charge display: shown for CHARGE_SHOW_MS, then dark while the charger charges (the charge is counted
// by PowerManager and saved by the App); off when the charger is full, does not charge or after the limit.
void PowerFlow::chargeUpdate(uint32_t now) {
  const ChargeUi ch = d_.power.charge();
  if (ch == ChargeUi::Charging) notChargingSince_ = 0;
  else if (!notChargingSince_) notChargingSince_ = now ? now : 1;
  if (now - chargeShownMs_ < cfg::CHARGE_SHOW_MS) {
    chargeDark_ = false;
    return;
  }
  if (ch == ChargeUi::Full) {
    Serial.println("power: charger full, off");
    requestOff(OffReason::ChargeDone);
  } else if (notChargingSince_ && now - notChargingSince_ >= cfg::CHARGE_IDLE_OFF_MS) {
    Serial.println("power: not charging, off");
    requestOff(OffReason::ChargeTimeout);
  } else if (now - chargeStartMs_ >= cfg::CHARGE_MAX_MS) {
    Serial.println("power: charge display limit, off");
    requestOff(OffReason::ChargeTimeout);
  } else if (!chargeDark_) {
    chargeDark_ = true;
    Serial.println("power: charging, display dark, counting");
  }
}

bool PowerFlow::resetLoop(Storage& storage, bool watchdogReset) {
  Counters& c = storage.counters();
  c.resetsInRow = watchdogReset ? static_cast<uint8_t>(c.resetsInRow < 255 ? c.resetsInRow + 1 : 255) : 0;
  storage.saveCounters();
  return c.resetsInRow >= RESET_LOOP_COUNT;
}

void PowerFlow::clearResetLoop() {
  if (loopCleared_) return;
  loopCleared_ = true;
  Counters& c = d_.storage.counters();
  if (c.resetsInRow == 0) return;
  c.resetsInRow = 0;
  d_.storage.saveCounters();
}

void PowerFlow::update(uint32_t now) {
  if (mode_ == AppMode::Normal && now - beginMs_ >= RESET_LOOP_UPTIME_MS) clearResetLoop();
  // "OK Ausschalten" on the empty-syringe screen: the syringe is out, off with the park move.
  if (d_.pump.takeOffRequest() && mode_ == AppMode::Normal) requestOff(OffReason::AfterUnload);

  // Key held: the hard off of the LTC2955 follows at 5.3 s; the journal is saved before.
  if (d_.expander.powerKeyDown()) {
    if (!keyDownSince_) keyDownSince_ = now ? now : 1;
    if (!keyNoted_ && now - keyDownSince_ >= HARD_OFF_NOTE_MS) {
      keyNoted_ = true;
      d_.storage.writeJournalNow(d_.pump.journalState(), d_.pump.journalProgress());
      d_.storage.log(Event::PowerOff, 9);  // key held: hard off expected
    }
  } else {
    keyDownSince_ = 0;
    keyNoted_ = false;
  }

  if (mode_ == AppMode::ChargeOnly) {
    if (!d_.power.adapterPlugged()) {  // a wrong adapter (over-voltage) counts as plugged here
      if (!unplugSince_) unplugSince_ = now ? now : 1;
      if (now - unplugSince_ >= CHARGE_UNPLUG_MS) requestOff(OffReason::ChargeUnplugged);
    } else {
      unplugSince_ = 0;
    }
    if (mode_ == AppMode::ChargeOnly) chargeUpdate(now);
  }

  if (mode_ != AppMode::ShuttingDown) return;
  switch (step_) {
    case 0: {  // stop, save
      if (d_.motor.moving()) d_.motor.stopNow(StopReason::User);
      if (d_.pump.state() == PumpState::Running) d_.pump.pause();
      d_.storage.markCleanOff(d_.pump.journalState(), d_.pump.journalProgress());
      d_.storage.saveBattery(d_.power.battery().nv());
      d_.storage.counters().orderlyOffs++;
      d_.storage.saveCounters();
      d_.storage.log(Event::PowerOff, static_cast<int32_t>(reason_));
      d_.settings.save();  // the motor stands: the flash copy too
      d_.latch.setWanted(keepLatch_);
      parking_ = parkWanted_ && d_.pump.park();  // after the saving: the flash write needs the motor standing
      if (parking_) Serial.println("power: driving to the park position");
      step_ = parking_ ? 3 : 1;
      stepMs_ = now;
      break;
    }
    case 3:  // park position: until the motor stops (left end switch, the power key, Start/Stop) or the timeout
      if (d_.motor.moving() && now - stepMs_ < cfg::PARK_TIMEOUT_MS) break;
      if (d_.motor.moving()) d_.motor.stopNow(StopReason::Halt);
      Serial.printf("power: park ended (%s)\n", stopReasonName(d_.motor.lastStop()));
      // At the end switch: off it again, then the arms close (compact); skipped by the key or a
      // timeout: off at once.
      if (!skipPark_ && d_.motor.lastStop() == StopReason::LimitLeft) {
        if (d_.pump.parkBackOff()) {
          step_ = 5;
        } else if (d_.pump.closeGrippersParked()) {
          step_ = 4;
        } else {
          parking_ = false;
          step_ = 1;
        }
      } else {
        parking_ = false;
        step_ = 1;
      }
      stepMs_ = now;
      break;
    case 5: {  // back off the left end switch until it is free plus PARK_CLEAR_MM
      const uint32_t limitMs =
          static_cast<uint32_t>(cfg::PARK_BACKOFF_MAX_MM / cfg::PARK_BACKOFF_SPEED_MM_S * 1000.0f) + 2000u;
      bool done = d_.pump.parkBackOffDone();
      if (!done && now - stepMs_ < limitMs) break;
      if (!done) {
        d_.motor.stopNow(StopReason::Halt);
        done = d_.pump.parkBackOffDone();
      }
      Serial.printf("power: off the end switch (%s)\n", stopReasonName(d_.motor.lastStop()));
      if (!skipPark_ && d_.pump.closeGrippersParked()) {
        step_ = 4;
      } else {
        parking_ = false;
        step_ = 1;
      }
      stepMs_ = now;
      break;
    }
    case 4:  // the arms close at the park position
      if (now - stepMs_ < cfg::SERVO_MOVE_MS) break;
      parking_ = false;
      step_ = 1;
      stepMs_ = now;
      break;
    case 1:  // the power-fail alarm disarmed (ALM_STATE follows) and the shutdown tune finished
      if (d_.latch.armed() != keepLatch_ && now - stepMs_ < LATCH_WAIT_MS) break;
      if (byUser(reason_) && d_.indicators.playing() && now - stepMs_ < cfg::SHUTDOWN_TUNE_WAIT_MS) break;
      d_.indicators.setBuzzer(false);
      if (byUser(reason_) && d_.power.adapterPlugged()) {
        // Off with the adapter: the battery state for CHARGE_SHOW_MS first, then KILL (a timeout or the
        // adapter pulled call requestOff() again, which continues here). The pump stays as it stopped.
        if (d_.motor.moving()) d_.motor.stopNow(StopReason::User);
        d_.indicators.setAlarmTone(AlarmTone::Off);
        d_.indicators.setLed(Led::Off);
        Serial.printf("power: adapter plugged, charge display for %lu ms, then off\n",
                      static_cast<unsigned long>(cfg::CHARGE_SHOW_MS));
        mode_ = AppMode::ChargeOnly;
        chargeAfterOff_ = true;
        chargeShownMs_ = now;
        chargeStartMs_ = now;
        notChargingSince_ = 0;
        chargeDark_ = false;
        unplugSince_ = 0;
        step_ = 0;
        break;
      }
      Serial.println("power: KILL");
      Serial.flush();
      d_.watchdog.disable(d_.expander);
      d_.powerSwitch.off();
      step_ = 2;
      stepMs_ = now;
      break;
    case 2:  // still running after KILL: on USB
      if (d_.powerSwitch.stillAlive()) {
        Serial.println("power: still running after KILL (USB)");
        mode_ = AppMode::OffUsb;
      }
      break;
  }
}
