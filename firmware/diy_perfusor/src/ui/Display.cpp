#include "Display.h"
#include <SPI.h>
#include "../Config.h"
#include "../Pins.h"
#include "Theme.h"

Display::Display()
    : tft_(&SPI1, pins::TFT_CS, pins::TFT_DC, pins::TFT_RST) {}

bool Display::begin() {
  SPI1.setSCK(pins::TFT_SCK);
  SPI1.setTX(pins::TFT_MOSI);
  // Keep GP12 (PWR_KILL, the default SPI1 MISO) in GPIO output mode instead of letting SPI1.begin() take it.
  SPI1.setRX(NOPIN);

  initPanel(cfg::DISPLAY_SPI_MODE, cfg::DISPLAY_SPI_HZ);

  canvas_ = new GFXcanvas16(tft_.width(), tft_.height());
  if (!canvas_) return false;
  canvas_->setTextWrap(false);
  return true;
}

void Display::initPanel(uint8_t spiMode, uint32_t hz) {
  tft_.init(cfg::DISPLAY_NATIVE_W, cfg::DISPLAY_NATIVE_H, spiMode);  // sets the offsets of the panel size
  tft_.setSPISpeed(hz);
  tft_.setRotation(cfg::DISPLAY_ROTATION);
  setColours(invert_, bgr_);
}

// INVON/INVOFF, and MADCTL again with the colour order bit (the library always writes RGB in setRotation;
// the orientation bits as in Adafruit_ST7789::setRotation).
void Display::setColours(bool invert, bool bgr) {
  invert_ = invert;
  bgr_ = bgr;
  tft_.invertDisplay(invert);
  static const uint8_t ORIENT[4] = {0xC0, 0xA0, 0x00, 0x60};  // MX|MY, MY|MV, -, MX|MV
  const uint8_t madctl = static_cast<uint8_t>(ORIENT[cfg::DISPLAY_ROTATION & 3] | (bgr ? 0x08 : 0x00));
  tft_.sendCommand(0x36, &madctl, 1);  // MADCTL
}

namespace {
// One band darkened (night mode): RGB565 channel by channel times level / 256.
uint16_t dimBand[Display::BAND_ROWS * 320];

void darken(const uint16_t* src, uint16_t* dst, int32_t n, uint16_t level) {
  for (int32_t i = 0; i < n; i++) {
    const uint16_t c = src[i];
    const uint16_t r = static_cast<uint16_t>((((c >> 11) & 0x1F) * level) >> 8);
    const uint16_t g = static_cast<uint16_t>((((c >> 5) & 0x3F) * level) >> 8);
    const uint16_t b = static_cast<uint16_t>(((c & 0x1F) * level) >> 8);
    dst[i] = static_cast<uint16_t>((r << 11) | (g << 5) | b);
  }
}
}  // namespace

// Rows y0 .. y0 + rows - 1 in bands; a band is one window of the buffer (no copy), or a darkened copy.
void Display::pushRows(int16_t y0, int16_t rows) {
  const int16_t w = canvas_->width();
  const bool dimmed = dim_ < 256 && w <= 320;
  if (hook_) hook_();
  for (int16_t y = y0; y < y0 + rows; y = static_cast<int16_t>(y + BAND_ROWS)) {
    const int16_t h = static_cast<int16_t>(y + BAND_ROWS <= y0 + rows ? BAND_ROWS : y0 + rows - y);
    const uint16_t* band = canvas_->getBuffer() + static_cast<int32_t>(y) * w;
    if (dimmed) {
      darken(band, dimBand, static_cast<int32_t>(w) * h, dim_);
      band = dimBand;
    }
    tft_.drawRGBBitmap(0, y, const_cast<uint16_t*>(band), w, h);
    if (hook_) hook_();
  }
}

void Display::push() { pushRows(0, canvas_->height()); }

void Display::pushTop(int16_t h) {
  if (h <= 0) return;
  if (h > canvas_->height()) h = canvas_->height();
  pushRows(0, h);
}
