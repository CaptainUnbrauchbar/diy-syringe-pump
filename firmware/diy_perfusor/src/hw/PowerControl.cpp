#include "PowerControl.h"
#include "../Config.h"
#include "../Pins.h"

namespace {
constexpr uint32_t LATCH_RETRY_MS = 1000;
constexpr uint32_t STAT_STEADY_MS = 2500;  // longer than a blink phase
constexpr uint32_t BLINK_MIN_MS = 600, BLINK_MAX_MS = 1400;
constexpr uint8_t BLINK_PHASES = 3;
}  // namespace

// --- PowerSwitch -----------------------------------------------------------------------------

void PowerSwitch::begin() {
  digitalWrite(pins::PWR_KILL, HIGH);
  pinMode(pins::PWR_KILL, OUTPUT);
  digitalWrite(pins::PWR_KILL, HIGH);
}

void PowerSwitch::off() {
  if (offAt_) return;
  digitalWrite(pins::PWR_KILL, LOW);
  offAt_ = millis();
  if (offAt_ == 0) offAt_ = 1;
  released_ = false;
}

void PowerSwitch::update() {
  if (!offAt_ || released_ || millis() - offAt_ < cfg::KILL_HOLD_MS) return;
  digitalWrite(pins::PWR_KILL, HIGH);  // still running: on USB
  released_ = true;
}

// --- ExtWatchdog ------------------------------------------------------------------------------

void ExtWatchdog::begin() {
  pinMode(pins::WDT_KICK, OUTPUT);
  kick();
}

void ExtWatchdog::kick() {
  level_ = !level_;
  digitalWrite(pins::WDT_KICK, level_ ? HIGH : LOW);
  kicks_++;
}

void ExtWatchdog::enable(PortExpander& xp) {
  kick();
  xp.setOutput(pins::xp::WDT_EN, false);
}

void ExtWatchdog::disable(PortExpander& xp) {
  xp.setOutput(pins::xp::WDT_EN, true);
  kick();
}

// --- AlarmLatch -------------------------------------------------------------------------------

void AlarmLatch::begin(PortExpander& xp) {
  xp_ = &xp;
  want_ = armed();  // a warm start takes over the state the latch is in
}

bool AlarmLatch::armed() const { return xp_ && !xp_->input(pins::xp::ALM_STATE); }

void AlarmLatch::pulse(uint8_t bit) {
  pulseBit_ = bit;
  pulseAt_ = millis();
  lastTry_ = pulseAt_;
  xp_->setOutput(bit, true);
}

void AlarmLatch::setWanted(bool armed) {
  if (armed == want_) return;
  want_ = armed;
  if (!xp_) return;
  if (pulseBit_) xp_->setOutput(pulseBit_, false);  // a pulse of the other kind ends at once
  pulse(armed ? pins::xp::ALM_SET : pins::xp::ALM_CLR);
}

void AlarmLatch::update() {
  if (!xp_) return;
  const uint32_t now = millis();
  if (pulseBit_ && now - pulseAt_ >= cfg::ALM_PULSE_MS) {
    xp_->setOutput(pulseBit_, false);
    pulseBit_ = 0;
    checkAt_ = now + cfg::ALM_VERIFY_MS;
    if (checkAt_ == 0) checkAt_ = 1;
  }
  if (pulseBit_) return;
  if (checkAt_ && static_cast<int32_t>(now - checkAt_) >= 0) {
    checkAt_ = 0;
    const bool ok = armed() == want_;
    if (!ok && !fault_) faults_++;
    fault_ = !ok;
  }
  if (!checkAt_ && armed() != want_ && now - lastTry_ >= LATCH_RETRY_MS) {
    pulse(want_ ? pins::xp::ALM_SET : pins::xp::ALM_CLR);
  }
}

// --- ChargeStatus -----------------------------------------------------------------------------

void ChargeStatus::update(const PortExpander& xp) {
  if (!xp.ok()) {
    state_ = ChargeStat::Unknown;
    return;
  }
  const uint32_t now = millis();
  const bool high = xp.input(pins::xp::CHG_STAT);
  if (!init_) {
    init_ = true;
    level_ = high;
    edgeAt_ = now;
  }
  if (high != level_) {
    const uint32_t phase = now - edgeAt_;
    blinkPhases_ = phase >= BLINK_MIN_MS && phase <= BLINK_MAX_MS ? static_cast<uint8_t>(blinkPhases_ + 1) : 0;
    if (blinkPhases_ >= BLINK_PHASES) state_ = ChargeStat::Fault;
    level_ = high;
    edgeAt_ = now;
    return;
  }
  if (now - edgeAt_ >= STAT_STEADY_MS) {
    blinkPhases_ = 0;
    state_ = high ? ChargeStat::NotCharging : ChargeStat::Charging;
  }
}
