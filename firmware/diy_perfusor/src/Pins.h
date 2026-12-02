#pragma once
#include <stdint.h>

// Pin map of the DIY Perfusor on the carrier board v2 (pcb/Plan_Carrier_v2.md 3.12, checked against
// the schematic 2026-10-20), Raspberry Pi Pico 2 W. All 26 header GPIOs are in use; GP23-25 and GP29
// belong to the wireless chip, whose GPIOs the core maps to pin numbers 64 and up.
namespace pins {

constexpr uint8_t SERVO_REAR = 0, SERVO_FRONT = 5;           // gripper servos (1 kOhm in series, +5 V via F_SERVO1)
constexpr uint8_t LED_GREEN = 1;                              // green half of the duo LED (1 kOhm), PWM; red with cfg::LED_COLORS_SWAPPED
constexpr uint8_t STEP = 2, DIR = 3, EN = 4;                  // BTT TMC2209, EN low = driver on (10 kOhm pull-up)
constexpr uint8_t HX_SCK = 6, HX_DOUT = 7;                    // HX711 load cell amplifier (3.3 V)
constexpr uint8_t TMC_TX = 8, TMC_RX = 9;                     // UART1 (Serial2), single wire on PDN_UART, TX via 1 kOhm
constexpr uint8_t TFT_SCK = 10, TFT_MOSI = 11;                // display on SPI1 (backlight fixed at 3.3 V)
constexpr uint8_t TFT_DC = 19;
constexpr int8_t TFT_RST = 18, TFT_CS = 22;
constexpr uint8_t PWR_KILL = 12;                              // LTC2955 KILL, low = power off (10 kOhm pull-up)
constexpr uint8_t START_STOP = 13;                            // Start/Stop key to GND, interrupt (10 k, 1 k / 100 nF)
constexpr uint8_t FLANGE = 14;                                // flange switch C-NO: low = syringe in place
constexpr uint8_t LIMIT_RIGHT = 15;                           // reference limit switch C-NC: HIGH = triggered or broken wire
constexpr uint8_t LIMIT_LEFT = 21;                            // left limit switch C-NC: HIGH = triggered or broken wire
constexpr uint8_t I2C_SDA = 16, I2C_SCL = 17;                 // I2C0 (Wire), 3.9 kOhm pull-ups
constexpr uint8_t WDT_KICK = 20;                              // STWD100 WDI: every edge restarts its 1.6 s
constexpr uint8_t VBAT_SENSE = 26;                            // ADC0, 1 M / 220 k from BAT_POS (before the fuse)
constexpr uint8_t VIN_SENSE = 27;                             // ADC1, 1 M / 220 k from the adapter input (before the power path)
constexpr uint8_t BUZZER = 28;                                // piezo via Q1 / Q_BZ1, high = sound
constexpr uint8_t VBUS_SENSE = 64 + 2;                        // WL_GPIO2: USB cable present (5 V on VBUS)

// I2C addresses (A0-A2 at GND)
constexpr uint8_t I2C_EXPANDER = 0x20;                        // TCA9555
constexpr uint8_t I2C_INA226 = 0x40;
constexpr uint8_t I2C_FRAM = 0x50;                            // FM24CL64B, 8 KB

// Port expander TCA9555: bit i = P0i, bit 8 + i = P1i
namespace xp {
constexpr uint8_t KEY_COL0 = 0;                               // P00-P02 key columns (outputs, 1 kOhm to J8)
constexpr uint8_t KEY_ROW0 = 3;                               // P03-P04 key rows (inputs, 10 kOhm pull-ups)
constexpr uint8_t CHG_STAT = 8;                               // BQ24133 STAT: low = charging, 0.5 Hz = fault
constexpr uint8_t PWR_INT = 9;                                // LTC2955 ~INT: low = power key pressed
constexpr uint8_t WDT_EN = 10;                                // STWD100 ~EN: low = watchdog on (4.7 kOhm pull-up)
constexpr uint8_t ALM_SET = 11;                               // power-fail alarm: high pulse = arm (10 kOhm pull-down)
constexpr uint8_t ALM_CLR = 12;                               // power-fail alarm: high >= 10 ms = disarm (10 kOhm pull-down)
constexpr uint8_t ALM_STATE = 13;                             // power-fail alarm: low = armed
constexpr uint8_t INA_ALERT = 14;                             // INA226 ~ALERT
constexpr uint8_t LED_RED = 15;                               // red half of the duo LED (22 kOhm), on/off only; green with cfg::LED_COLORS_SWAPPED
}  // namespace xp

}  // namespace pins
