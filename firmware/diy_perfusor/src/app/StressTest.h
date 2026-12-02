#pragma once
#include <stdint.h>

struct Devices;
class Pump;
class Settings;

// Load test (service > Tests > "Belastungstest" and Energie > "Akku entladen", 2026-11-28, wish of the
// user): drains the battery as fast as the pump can and is the manual stress test of motor, driver,
// limit switches and arms. Without a syringe the head shuttles between the end switches (Config,
// STRESS_*) until it is stopped, a fault shows, or the battery is empty (the "empty" anchor follows, the
// pump switches itself off as always; a whole discharge from "full" teaches the capacity).
//   Quiet: StealthChop at 80 % of "Leise bis", the arms stay open.
//   Loud:  SpreadCycle at the speed cap, the arms close and open at every right turn.
// Order: arms open, homing (when not homed), once to the left switch (its place gives the travel),
// then the shuttle; every STRESS_CHECK_EVERY cycles a run to the right switch measures the step loss.
// Stops at once: syringe in the holder, no drive supply, driver silent, over-temperature or a short
// (DRV_STATUS), a switch hit inside the travel (lost steps), wrong direction, Start/Stop.
// The motor current is the one set (Motor & Antrieb); nothing is saved.
class StressTest {
public:
  enum class Variant : uint8_t { Quiet, Loud };
  enum class Phase : uint8_t { Idle, Arms, Homing, FindLeft, Shuttle, Check, ArmsCycle, Stopped, Failed, Empty };
  enum class Fail : uint8_t { None, Syringe, Supply, Driver, DriverHot, DriverShort, Homing, NoLeftSwitch,
                              ShortTravel, SwitchEarly, WrongDirection, StepLoss, Motor };

  struct Stats {
    uint32_t runMs = 0;
    uint32_t cycles = 0;       // left and right once
    float travelMm = 0.0f;
    uint32_t armCycles = 0;    // loud: arms closed and opened
    uint32_t checks = 0;       // runs to the right switch
    float lastLossMm = 0.0f;   // position at the right switch at the last check (0 = no loss)
    float maxLossMm = 0.0f;    // largest |loss|
    float mah = 0.0f;          // taken from the battery (on the battery only)
    float wh = 0.0f;
    float minV = 0.0f;         // lowest pack voltage on the battery (0 = none yet)
    float maxA = 0.0f;         // highest battery current
    uint32_t otpwS = 0;        // seconds with the over-temperature pre-warning of the driver
  };

  StressTest(Devices& dev, Pump& pump, Settings& settings) : dev_(dev), pump_(pump), settings_(settings) {}

  Fail refusal() const;                 // why start() would refuse now (None = it starts)
  bool start(Variant v, uint32_t now);  // false: refused (refusal())
  void stop();                          // by the user (also on leaving the screen): halt, restore
  void setVariant(Variant v);           // also while it runs
  void update(uint32_t now);            // every loop while the screen is shown

  bool active() const { return phase_ != Phase::Idle && phase_ != Phase::Stopped && phase_ != Phase::Failed &&
                               phase_ != Phase::Empty; }
  Phase phase() const { return phase_; }
  Fail fail() const { return fail_; }
  Variant variant() const { return variant_; }
  const Stats& stats() const { return stats_; }
  float speedMmS() const;               // shuttle speed of the variant
  bool travelKnown() const { return leftKnown_; }
  float leftSwitchMm() const { return leftMm_; }
  uint32_t driverStatus() const { return drv_; }
  static constexpr uint32_t DRV_OTPW = 1u << 0, DRV_OT = 1u << 1, DRV_SHORTS = 0x3Cu, DRV_OPEN = 0xC0u;

private:
  void applyDriverMode();
  void restore();
  void halt();
  void failNow(Fail f);
  void unexpectedStop();
  void beginFindLeft();
  void beginShuttle(int8_t dir);
  void openArms(uint32_t now);
  bool armsDone(uint32_t now) const;
  float rightEndMm() const;
  float leftEndMm() const;
  static float brakeMm(float v);

  Devices& dev_;
  Pump& pump_;
  Settings& settings_;
  Phase phase_ = Phase::Idle;
  Fail fail_ = Fail::None;
  Variant variant_ = Variant::Quiet;
  Stats stats_;
  int8_t dir_ = 0;            // shuttle direction: +1 to the right switch
  bool leftKnown_ = false;
  float leftMm_ = 0.0f;       // where the left switch stopped the head
  float lastPosMm_ = 0.0f;    // travel counting
  uint32_t lastMs_ = 0;
  uint32_t pollMs_ = 0;
  uint32_t otpwMs_ = 0;       // pre-warning time not yet a whole second
  uint32_t drv_ = 0;
  uint32_t lastCheckCycle_ = 0;
  uint8_t armsStep_ = 0;      // ArmsCycle: 0 stopping, 1 closing, 2 opening
  uint32_t armsMs_ = 0;
  bool wasEnabled_ = false;
};
