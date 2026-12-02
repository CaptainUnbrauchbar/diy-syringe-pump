#pragma once
#include <Adafruit_ST7789.h>
#include "../Config.h"

// ST7789 panel plus a full-screen 16 bit canvas in RAM (320 x 240 x 2 = 154 kB). Everything is
// drawn into the canvas and pushed in one go: no flicker, and screens can simply redraw all.
// A full push takes about 27 ms at 40 MHz. It is sent in bands of BAND_ROWS rows, with the band hook
// called before the first and after every band: the app polls the port expander there, so a short
// press of the power key (~INT 19 ms at least) is not missed while a frame goes out.
class Display {
public:
  static constexpr int16_t BAND_ROWS = 30;
  using BandHook = void (*)();

  Display();
  void setBandHook(BandHook hook) { hook_ = hook; }
  bool begin();  // false = the canvas could not be allocated, nothing can be drawn
  bool hasCanvas() const { return canvas_ != nullptr; }
  GFXcanvas16& canvas() { return *canvas_; }
  void push();
  void pushTop(int16_t h);  // only the top h rows (status bar animation), the rest stays
  int16_t width() const { return canvas_->width(); }
  int16_t height() const { return canvas_->height(); }
  // Colours of the panel (cfg::DISPLAY_INVERT / DISPLAY_BGR at the start), changeable at run time to
  // find the right ones (serial "anzeige").
  void setColours(bool invert, bool bgr);
  bool invert() const { return invert_; }
  bool bgr() const { return bgr_; }
  // Night mode: every push sends the picture darkened to level / 256 (256 = as drawn). The canvas stays
  // as drawn; the backlight cannot be dimmed on the carrier v2 (fixed at 3.3 V). Takes effect at the
  // next push.
  void setDim(uint16_t level) { dim_ = level > 256 ? 256 : level; }
  uint16_t dim() const { return dim_; }

  // Panel tests without the UI (colour bars, SPI mode probe): tools/display_test.

private:
  void initPanel(uint8_t spiMode, uint32_t hz);

  void pushRows(int16_t y0, int16_t rows);

  Adafruit_ST7789 tft_;
  GFXcanvas16* canvas_ = nullptr;
  bool invert_ = cfg::DISPLAY_INVERT;
  bool bgr_ = cfg::DISPLAY_BGR;
  BandHook hook_ = nullptr;
  uint16_t dim_ = 256;
};
