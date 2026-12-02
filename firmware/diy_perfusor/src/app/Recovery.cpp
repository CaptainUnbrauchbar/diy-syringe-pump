#include "Recovery.h"
#include <math.h>
#include "../Config.h"
#include "../hw/Grippers.h"
#include "Alarms.h"
#include "Pump.h"
#include "Settings.h"
#include "Storage.h"
#include "Syringe.h"

namespace recovery {

Plan plan(const JournalState& j, const JournalProgress& p, const BootFacts& f, const SettingsData& s) {
  Plan r;
  if (!f.haveJournal || !j.gripped || j.cleanOff || !f.flange) return r;
  const PumpState was = static_cast<PumpState>(j.pumpState);
  r.restore = true;
  r.infusion = was == PumpState::Running || was == PumpState::Paused;
  // Worst end: the head moved on at the recorded speed for the whole window (delivery = negative).
  const float extraMm = p.moving ? fabsf(p.speedMmS) * RESUME_WINDOW_S : 0.0f;
  const int32_t extraSteps = static_cast<int32_t>(ceilf(extraMm * cfg::STEPS_PER_MM));
  r.posSteps = p.posSteps - (p.speedMmS <= 0.0f ? extraSteps : 0);
  r.extraMl = syringe::mlFromSteps(s, p.posSteps - r.posSteps);
  if (!cfg::RESUME_AFTER_RESET) r.refusal |= DISABLED;
  if (!f.warm) r.refusal |= COLD;
  if (f.driverReset) r.refusal |= DRIVER_RESET;
  if (!f.driverOnline) r.refusal |= DRIVER_OFFLINE;
  if (j.fingerprint != Pump::fingerprint(s)) r.refusal |= SETTINGS_CHANGED;
  if (r.extraMl > RESUME_MAX_ML) r.refusal |= UNCERTAIN;
  if (j.positionLost) r.refusal |= LOST_BEFORE;
  r.trusted = r.refusal == 0;
  return r;
}

void holdEarly(Grippers& g, const SettingsData& s, const JournalState& j, bool haveJournal) {
  if (!haveJournal || !j.gripped || j.cleanOff) return;
  g.close(Grippers::Front, s.servoClosed[0], s.servoOpen[0]);
  g.close(Grippers::Rear, s.servoClosed[1], s.servoOpen[1]);
}

void apply(Pump& pump, Alarms& alarms, Storage& storage, const Plan& plan, const JournalState& j,
           const JournalProgress& p, bool warm) {
  pump.restore(j, p, plan.posSteps, plan.trusted);
  if (!plan.infusion) {
    if (!plan.trusted) storage.log(Event::RecoveryRefused, plan.refusal);
    return;  // a gripped syringe without an infusion: kept, nothing to report
  }
  if (plan.trusted) {
    alarms.raise(AlarmId::RestartResume, pump.deliveredMl());
    storage.log(Event::Recovered, static_cast<int32_t>(pump.deliveredMl() * 100.0f + 0.5f));
    storage.counters().recoveries++;
    storage.saveCounters();
  } else {
    alarms.raise(warm ? AlarmId::RestartLost : AlarmId::PowerFailure, pump.deliveredMl());
    storage.log(Event::RecoveryRefused, plan.refusal);
  }
}

}  // namespace recovery
