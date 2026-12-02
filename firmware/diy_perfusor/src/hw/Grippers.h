#pragma once
#include <Arduino.h>
#include <Servo.h>

// The two MG90S servos in the drive head that move the gripper arms (D09).
//
// Closing approaches the closed angle from beyond (2026-10-30): first SERVO_SETTLE_DEG further, after
// SERVO_SETTLE_HOLD_MS back. Coming straight from the open side, a servo stops at the edge of its dead band
// with the gear play and the arm loaded in the closing direction; it then corrects back and forth and
// grinds. The last small move backwards relieves the arm and leaves the servo inside its dead band (tried
// on the first board: 152 degrees, then 150, stays quiet).
class Grippers {
public:
  enum Id : uint8_t { Front = 0, Rear = 1, Count = 2 };

  void begin();
  void setAngle(uint8_t id, int16_t deg);  // straight to deg; attaches the servo if needed
  // To the closed angle deg from beyond (away from openDeg). angle() is deg at once; the way back
  // follows in update(). Nothing happens when the arm is already closed this way.
  void close(uint8_t id, int16_t deg, int16_t openDeg);
  void update(uint32_t now);               // the way back of close()
  // The servo supply returned: arms closed by close() approach their angle from beyond again (the
  // unpowered servo stood still, it would now come straight from where it was).
  void resettle(uint32_t now);
  int16_t angle(uint8_t id) const { return angle_[id]; }
  int16_t outputDeg(uint8_t id) const { return out_[id]; }  // the angle sent right now
  bool settling(uint8_t id) const { return settleSince_[id] != 0; }
  uint16_t pulseUs(uint8_t id) const;
  void attach(uint8_t id);
  void detach(uint8_t id);                 // no pulses: servo goes limp
  bool attached(uint8_t id) const { return attached_[id]; }
  static const char* name(uint8_t id);

private:
  void write(uint8_t id, int16_t deg);
  void startSettle(uint8_t id, uint32_t now);

  Servo servo_[Count];
  int16_t angle_[Count] = {90, 90};
  int16_t out_[Count] = {90, 90};
  int8_t closeDir_[Count] = {0, 0};        // +1 / -1: closed by close() in this direction; 0: setAngle()
  uint32_t settleSince_[Count] = {0, 0};   // start of the overshoot, 0 = none
  bool attached_[Count] = {false, false};
};
