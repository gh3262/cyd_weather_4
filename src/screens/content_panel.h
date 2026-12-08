#ifndef CONTENT_PANEL_H
#define CONTENT_PANEL_H

#include "app.h"

inline void drawContentPanel()
{
    const int top = HEADER_HEIGHT + 5;
    const int height = NAV_Y - 5 - top;
    gfx->fillRoundRect(5, top, SCREEN_WIDTH - 10, height, 8, COLOR_PANEL_FILL);
    gfx->drawRoundRect(5, top, SCREEN_WIDTH - 10, height, 8, COLOR_PANEL_OUTLINE);
}

#endif
