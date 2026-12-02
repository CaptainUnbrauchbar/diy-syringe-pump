#pragma once

class Switches;
class Motor;
class LoadCell;
class Grippers;
class Indicators;
class PowerManager;

// The hardware the pump logic drives. Owned by App, handed to Pump::begin().
struct Devices {
  Switches& switches;
  Motor& motor;
  LoadCell& loadCell;
  Grippers& grippers;
  Indicators& indicators;
  PowerManager& power;  // mains / battery, drive supply (app/PowerManager)
};
