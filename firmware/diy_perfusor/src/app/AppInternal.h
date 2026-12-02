#pragma once
// Shared by the app/App*.cpp files only: the modules, screens and menus the App owns, and the
// functions the parts call on each other. Screens and other modules use Context instead.
#include <Arduino.h>
#include "../Config.h"
#include "../screens/AboutScreen.h"
#include "../screens/AlarmScreen.h"
#include "../screens/BolusScreen.h"
#include "../screens/InfusionInfoScreen.h"
#include "../screens/MainScreen.h"
#include "../screens/PrimeScreen.h"
#include "../screens/ProgramScreen.h"
#include "../screens/ReviewScreen.h"
#include "../screens/SplashScreen.h"
#include "../screens/PowerScreens.h"
#include "../screens/SyringeScreen.h"
#include "../screens/service/BoardScreens.h"
#include "../screens/service/DriverScreen.h"
#include "../screens/service/EmptyCalScreen.h"
#include "../screens/service/ForceCalScreen.h"
#include "../screens/service/ForceLiveScreen.h"
#include "../screens/service/GripperScreen.h"
#include "../screens/service/KeysTestScreen.h"
#include "../screens/service/MotorTestScreen.h"
#include "../screens/service/StressScreen.h"
#include "../screens/service/SystemInfoScreen.h"
#include "../screens/service/VolumeCalScreen.h"
#include "../ui/ChoiceScreen.h"
#include "../ui/DialogScreen.h"
#include "../ui/Display.h"
#include "../ui/MenuScreen.h"
#include "../ui/ScreenManager.h"
#include "../ui/ValueEditScreen.h"
#include "App.h"
#include "Context.h"
#include "DiagLoadCell.h"
#include "DiagLog.h"
#include "DiagRecorder.h"
#include "PowerAlarms.h"
#include "PowerFlow.h"
#include "Recovery.h"
#include "Storage.h"

namespace app_detail {

// --- Modules (App.cpp) -----------------------------------------------------------------------
extern Buttons buttons;
extern Switches switches;
extern Motor motor;
extern LoadCell loadCell;
extern Grippers grippers;
extern Indicators indicators;
extern PowerMonitor powerMonitor;  // analog VIN / VBAT
extern PowerManager power;         // mains / battery, charge state, levels
extern PowerAlarms powerAlarms;
extern Settings settings;
extern Display display;
extern ScreenManager ui;
extern ValueEditScreen valueEdit;
extern ChoiceScreen choice;
extern DialogScreen dialog;
extern LoopStats stats;
extern Alarms alarms;
extern Pump pump;
extern Devices devices;
extern I2cBus i2c;
extern PortExpander expander;
extern Ina226 ina;
extern Fram fram;
extern PowerSwitch powerSwitch;
extern ExtWatchdog extWatchdog;
extern AlarmLatch alarmLatch;
extern ChargeStatus chargeStatus;
extern Board board;
extern Storage storage;
extern PowerFlow flow;
extern diag::DiagLog diagLog;       // diagnostic log in the flash (AppDiag.cpp)
extern diag::Recorder diagRecorder;
extern diag::LoadCellWatch diagLoadCell;  // E10 cause and gaps of the load cell
extern Context ctx;

extern bool settingsDirty;     // a save waits for the motor to stand still
extern uint32_t bootloaderAt;  // millis() of the reboot into the USB bootloader, 0 = none pending

// LED & buzzer test: manual LED while it is open, the pump's LED pattern again afterwards.
class LedTestMenu : public MenuScreen {
public:
  LedTestMenu() : MenuScreen("LED/Summer") {}
  void onEnter() override {
    MenuScreen::onEnter();
    pump.setLedAuto(false);  // also when uncovered (e.g. after an alarm)
    if (!enteredFresh()) return;
    indicators.setGreen(false);  // start from a defined state
    indicators.setRed(false);
  }
  void onExit() override {
    indicators.setBuzzer(false);
    pump.setLedAuto(true);
  }
};

// --- Menus and screens (App.cpp) ------------------------------------------------------------
extern MenuScreen mainMenu;
extern MenuScreen settingsMenu;
extern MenuScreen soundMenu;
extern MenuScreen serviceMenu;
extern MenuScreen calMenu;
extern MenuScreen syringeMenu;
extern MenuScreen pressureMenu;
extern MenuScreen motorMenu;
extern MenuScreen testsMenu;
extern MenuScreen energyMenu;
extern MenuScreen diagMenu;
extern LedTestMenu ledMenu;
extern SplashScreen splashScreen;
extern ChargeScreen chargeScreen;
extern BolusScreen bolusScreen;
extern BolusCheckScreen bolusCheckScreen;
extern ProgramScreen programScreen;
extern ReviewScreen reviewScreen;
extern MainScreen mainScreen;
extern PrimeScreen primeScreen;
extern InfusionInfoScreen infoScreen;
extern SyringeScreen syringeScreen;
extern AlarmScreen alarmScreen;
extern AboutScreen aboutScreen;
extern BatteryScreen batteryScreen;
extern service::ForceCalScreen forceCalScreen;
extern service::VolumeCalScreen volumeCalScreen;
extern service::VolumeCalScreen volumeFillScreen;
extern service::EmptyCalScreen emptyCalScreen;
extern service::GripperScreen gripperScreen;
extern service::KeysTestScreen keysTestScreen;
extern service::MotorTestScreen motorTestScreen;
extern service::StressScreen stressScreen;
extern service::DriverScreen driverScreen;
extern service::ForceLiveScreen forceLiveScreen;
extern service::EnergyScreen energyScreen;
extern service::DevicesScreen devicesScreen;
extern service::CountersScreen countersScreen;
extern service::LogScreen logScreen;
extern service::DiagLogScreen diagLogScreen;
extern bool latchTest;           // service: the power-fail alarm armed for a test
extern uint32_t watchdogTestAt;  // service: millis() since the external watchdog is not fed, 0 = no test
extern service::SystemInfoScreen systemInfoScreen;

// --- App.cpp ---------------------------------------------------------------------------------
bool infusing();
bool inState(PumpState s);

// --- AppDiag.cpp: the diagnostic log and the serial commands (DESIGN 10) --------------------------
void diagBegin();                                             // after countBoot()
void diagBootEvent(uint8_t mode, int resetReason, bool warm);  // after the mode decision
void diagAlarm(AlarmId id, bool raised);
void logAdcGains();  // after a calibration of the ADC
void diagUpdate();  // every loop pass
void diagFlush();   // before a reboot
bool diagDumping();

void leaveChargeDisplay();  // the power key in the charge display: the pump starts (after a switch-off by a reboot)

// --- AppKeys.cpp: syringe key, Start/Stop and the key dispatch (DESIGN 1.3, 1.4) ---------------
void startLoading();
void askRemove();
void askOffAfterInfusion();  // OK on the empty-syringe screen
void openReview();
void serviceChord();
void startWatchdogTest();  // App.cpp
// ignoreWarnings: an uncalibrated force sensor accepted; batteryAccepted: the battery warnings
// (runtime shorter than the infusion, no battery) accepted.
void startInfusion(bool ignoreWarnings, bool batteryAccepted = false);
bool onStartStopIsr();
void handleKey(const KeyEvent& e);
// Nachtmodus (AppKeys.cpp): dims the display NIGHT_DIM_AFTER_MS after the last key during an infusion;
// every loop before ui.update(). nightDimmed() for the tests.
void nightUpdate();
bool nightDimmed();
bool nightWake();  // wakes a dimmed display and swallows the wake press (power key, I6)

// --- AppStatus.cpp: status bar data (DESIGN 2.1) ---------------------------------------------
void fillStatus(StatusInfo& st);

// --- AppMenus.cpp: menu tree (DESIGN 3.1, 3.7, 3.8) --------------------------------------------
void buildMainMenu();
void buildSettingsMenus();
void buildServiceMenus();

// Bolus (Right on the main screen, "Bolus" in the menu): the hold screen, or with the bolus mode
// "Menge und Zeit" the amount and time editors and the summary; stops a running timed bolus.
void openBolus();
void bolusDoneUpdate();  // every loop: the toast when a timed bolus gave its amount

// Duo LED: red and green lines swapped? The setting "Rot/Grün tauschen", 0 = cfg::LED_COLORS_SWAPPED.
inline bool ledColorsSwapped(const SettingsData& s) {
  return s.ledWiring == 0 ? cfg::LED_COLORS_SWAPPED : s.ledWiring == 2;
}

}  // namespace app_detail
