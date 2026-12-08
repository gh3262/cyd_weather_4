#ifndef CYD_THEME_H
#define CYD_THEME_H

#include "cyd_pins.h"

// ====================================================
// Colors
// ====================================================

#define COLOR_BACKGROUND   CYD_BLACK
#define COLOR_TEXT         CYD_WHITE
#define COLOR_LABEL_TEXT   CYD_CYAN
#define COLOR_HEADER_BG    CYD_DARK_PURPLE
#define COLOR_HEADER_TEXT  CYD_WHITE
#define COLOR_PANEL_FILL   CYD_NAVY
#define COLOR_PANEL_OUTLINE CYD_SKY_BLUE

#define COLOR_OK           CYD_GREEN
#define COLOR_WARNING      CYD_YELLOW
#define COLOR_ERROR        CYD_RED

#define COLOR_BUTTON       CYD_DARK_GREEN
#define COLOR_BUTTON_ALT   CYD_DARK_RED
#define COLOR_BUTTON_OPT   CYD_DARK_GRAY
#define COLOR_BUTTON_TEXT  CYD_WHITE

// ====================================================
// Font Settings
// ====================================================

#define FONT_SMALL   1
#define FONT_NORMAL  2
#define FONT_LARGE   3
#define FONT_SANS_SMALL (&FreeSans9pt7b)
#define FONT_SANS_NORMAL (&FreeSans12pt7b)
#define FONT_SANS_LARGE (&FreeSans18pt7b)
#define FONT_MONO_SMALL (&FreeMono9pt7b)
#define FONT_MONO_NORMAL (&FreeMono12pt7b)
#define FONT_EXTRA_LARGE (&FreeSansBold24pt7b)

// ====================================================
// Screen Layout
// ====================================================

#define SCREEN_WIDTH   480
#define SCREEN_HEIGHT  320

#define HEADER_HEIGHT   30

// Touch handling
#define TOUCH_MIN_PRESSURE   200
#define TOUCH_RELEASE_MS      90   // finger must be up this long before a new press counts

// ====================================================
// Buttons
// ====================================================

#define NAV_BUTTONS 5

#define NAV_HEIGHT  30
#define NAV_Y       (SCREEN_HEIGHT - NAV_HEIGHT - 4)
#define NAV_GAP     1
#define NAV_MARGIN  2
#define NAV_WIDTH   ((SCREEN_WIDTH - 2 * NAV_MARGIN - (NAV_BUTTONS - 1) * NAV_GAP) / NAV_BUTTONS)
#define NAV_X1      NAV_MARGIN
#define NAV_X2      (NAV_X1 + NAV_WIDTH + NAV_GAP)
#define NAV_X3      (NAV_X2 + NAV_WIDTH + NAV_GAP)
#define NAV_X4      (NAV_X3 + NAV_WIDTH + NAV_GAP)
#define NAV_X5      (NAV_X4 + NAV_WIDTH + NAV_GAP)



#endif