#include "Theme.h"
// Latin-1 versions of the Adafruit FreeSans fonts (DESIGN.md 2.3). Included only here.
#include "../fonts/FreeSans9pt8b.h"
#include "../fonts/FreeSansBold9pt8b.h"
#include "../fonts/FreeSansBold12pt8b.h"
#include "../fonts/FreeSansBold18pt8b.h"
#include "../fonts/FreeSansBold24pt8b.h"

namespace theme {

const GFXfont* const FONT_BODY = &FreeSans9pt8b;
const GFXfont* const FONT_LABEL = &FreeSansBold9pt8b;
const GFXfont* const FONT_TITLE = &FreeSansBold12pt8b;
const GFXfont* const FONT_VALUE = &FreeSansBold18pt8b;
const GFXfont* const FONT_HERO = &FreeSansBold24pt8b;
const GFXfont* const FONT_TINY = nullptr;

}  // namespace theme
