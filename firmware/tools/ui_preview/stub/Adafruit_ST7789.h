#pragma once
#include <Adafruit_GFX.h>
#include <SPI.h>
#include "Config.h"
// Panel stub: drawRGBBitmap() hands the frame to the simulation (arduino_stub.cpp).
class Adafruit_ST7789 {
public:
  Adafruit_ST7789(SPIClass*, int8_t, int8_t, int8_t) {}
  void init(uint16_t, uint16_t, uint8_t = 0) {}
  void setSPISpeed(uint32_t) {}
  void setRotation(uint8_t) {}
  int16_t width() const { return cfg::DISPLAY_NATIVE_H; }  // landscape
  int16_t height() const { return cfg::DISPLAY_NATIVE_W; }
  void invertDisplay(bool) {}
  void sendCommand(uint8_t, const uint8_t* = nullptr, uint8_t = 0) {}
  void fillScreen(uint16_t) {}
  void fillRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
  void setTextColor(uint16_t) {}
  void setTextSize(uint8_t) {}
  void setCursor(int16_t, int16_t) {}
  template <class T> void print(T) {}
  void drawRGBBitmap(int16_t, int16_t, uint16_t* b, int16_t w, int16_t h);
};
