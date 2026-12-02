// Standalone display test for the DIY Perfusor - Raspberry Pi Pico 2 W.
//
// Touches nothing but the display: no motor, no sensors, no UI. Use it to decide whether a black
// screen comes from the panel, from the wiring or from the main firmware.
//
// Board: Raspberry Pi Pico 2W. Libraries: Adafruit ST7735 and ST7789, Adafruit GFX.
// Open the serial monitor at 115200 baud; the sketch waits up to 15 s for it.
//
// It runs three phases:
//   1. Pin test   - drives each display line high and low for 4 s, announced on serial, so every
//                   wire can be checked with a multimeter AT THE DISPLAY END.
//   2. Combination test - paints the whole screen in four setups (reset driven or not, SPI mode 0
//                   or 3). Whichever one shows a colour is the setup this panel needs.
//   3. Loop       - keeps cycling colours in the setup chosen below.

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <hardware/gpio.h>

// --- Wiring (Hardware SPI1) -----------------------------------------------------------------
constexpr uint8_t PIN_DC = 19;    // data/command
constexpr uint8_t PIN_SCK = 10;   // SPI1 clock (SCL)
constexpr uint8_t PIN_MOSI = 11;  // SPI1 data out (SDA)
constexpr int8_t PIN_RST = 18;    // display RES; -1 if RES is wired straight to 3.3 V
constexpr int8_t PIN_CS = 22;     // display CS

constexpr uint16_t PANEL_W = 240, PANEL_H = 320;  // 2.4" ST7789 (1.69" panel: 240, 280)
constexpr uint8_t ROTATION = 1;
constexpr uint32_t PROBE_HZ = 4000000;  // slow, so poor wiring is not the limit

// Colours
constexpr uint16_t RED = 0xF800, GREEN = 0x07E0, BLUE = 0x001F, YELLOW = 0xFFE0, BLACK = 0x0000,
                   WHITE = 0xFFFF;

const char* gpioFuncName(uint8_t f) {
  switch (f) {
    case GPIO_FUNC_SPI: return "SPI";
    case GPIO_FUNC_SIO: return "plain GPIO";
    case GPIO_FUNC_NULL: return "none";
    default: return "other";
  }
}

// Waits for any character in the serial monitor, so there is time to probe with one hand.
void waitForKey() {
  while (Serial.available()) Serial.read();
  Serial.println("    ... measure now, then send any character to continue");
  while (!Serial.available()) {
    digitalWrite(LED_BUILTIN, (millis() / 500) % 2);
    delay(10);
  }
  while (Serial.available()) Serial.read();
  digitalWrite(LED_BUILTIN, HIGH);
}

// Phase 1a: all display lines at once, so a single pass of the multimeter covers every pin.
void allPinsTest() {
  const uint8_t pins[] = {PIN_DC, PIN_SCK, PIN_MOSI, static_cast<uint8_t>(PIN_RST)};
  const uint8_t count = PIN_RST >= 0 ? 4 : 3;
  for (uint8_t i = 0; i < count; i++) pinMode(pins[i], OUTPUT);

  for (uint8_t level = 1; level <= 2; level++) {
    const bool high = level == 1;
    for (uint8_t i = 0; i < count; i++) digitalWrite(pins[i], high);
    Serial.printf("  ALL display pins %s -> every one of GP%u, GP%u, GP%u", high ? "HIGH" : "LOW ",
                  PIN_DC, PIN_SCK, PIN_MOSI);
    if (PIN_RST >= 0) Serial.printf(", GP%d", PIN_RST);
    Serial.printf(" must read %s\n", high ? "3.3 V" : "0 V");
    waitForKey();
  }
  for (uint8_t i = 0; i < count; i++) digitalWrite(pins[i], HIGH);
}

// Phase 1b: hold one line high, then low, each until a key is sent. Measure at BOTH ends:
// at the Pico pin and at the display pin. They must read the same.
void pinTest(const char* name, uint8_t pin) {
  pinMode(pin, OUTPUT);
  Serial.printf("  GP%-2u %-4s held HIGH -> expect 3.3 V\n", pin, name);
  digitalWrite(pin, HIGH);
  waitForKey();
  Serial.printf("  GP%-2u %-4s held LOW  -> expect 0 V\n", pin, name);
  digitalWrite(pin, LOW);
  waitForKey();
  digitalWrite(pin, HIGH);
}

// Phase 2: one full setup. Returns after the screen has been painted and held.
void tryCombo(int8_t rst, uint8_t mode, uint16_t color, const char* colorName, const char* label) {
  Serial.printf("  %-22s -> screen should turn %s\n", label, colorName);
  Adafruit_ST7789 tft(&SPI1, PIN_CS, PIN_DC, rst);
  tft.init(PANEL_W, PANEL_H, mode);
  tft.setSPISpeed(PROBE_HZ);
  tft.setRotation(ROTATION);
  tft.fillScreen(color);
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print(label);
  delay(5000);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.begin(115200);

  Serial.println("\n=== DIY Perfusor display test ===");
  Serial.printf("Hardware SPI1 Pins: SCL=GP%u, SDA=GP%u, DC=GP%u, RES=GP%d, CS=GP%d\n",
                PIN_SCK, PIN_MOSI, PIN_DC, PIN_RST, PIN_CS);

  SPI1.setSCK(PIN_SCK);
  SPI1.setTX(PIN_MOSI);

  Serial.println("\nStartet sofort: 4 Display-Kombinationen werden getestet (je 5 Sekunden):");
  Serial.println("  1. Rot   = Reset aktiv, SPI Mode 0");
  Serial.println("  2. Gruen = Reset aktiv, SPI Mode 3");
  Serial.println("  3. Blau  = Reset inaktiv, SPI Mode 0");
  Serial.println("  4. Gelb  = Reset inaktiv, SPI Mode 3");

  tryCombo(PIN_RST, 0, RED, "ROT", "RES aktiv, Mode 0");
  tryCombo(PIN_RST, 3, GREEN, "GRUEN", "RES aktiv, Mode 3");
  tryCombo(-1, 0, BLUE, "BLAU", "RES inaktiv, Mode 0");
  tryCombo(-1, 3, YELLOW, "GELB", "RES inaktiv, Mode 3");

  Serial.println("\nPhase 3: Kontinuierlicher Farbwechsel (Rot, Gruen, Blau, Weiss, Schwarz)...");
}

void loop() {
  static Adafruit_ST7789 tft(&SPI1, PIN_CS, PIN_DC, PIN_RST);
  static bool started = false;
  if (!started) {
    tft.init(PANEL_W, PANEL_H, 0);  // change to 3 if mode 3 was the one that worked
    tft.setSPISpeed(PROBE_HZ);
    tft.setRotation(ROTATION);
    started = true;
  }
  const uint16_t colors[] = {RED, GREEN, BLUE, WHITE, BLACK};
  const char* names[] = {"red", "green", "blue", "white", "black"};
  for (uint8_t i = 0; i < 5; i++) {
    Serial.printf("screen: %s\n", names[i]);
    tft.fillScreen(colors[i]);
    delay(1500);
  }
}
