#ifndef MULTI_COLUMN_TABLE_H
#define MULTI_COLUMN_TABLE_H

#include "screens/bounded_table_text.h"
#include "screens/content_panel.h"

static const int MULTI_TABLE_HEADER_BASELINE = HEADER_HEIGHT + 23;
static const int MULTI_TABLE_ROW_SPACING = 18;
static const int MULTI_TABLE_LEFT = 6;
static const int MULTI_TABLE_RIGHT = SCREEN_WIDTH - 6;
static const int MULTI_TABLE_FIRST_COLUMN = 14;
static const int MULTI_TABLE_COLUMN_SHIFT = 5;

inline void clearMultiColumnRow(int baseline)
{
    gfx->fillRect(MULTI_TABLE_LEFT, baseline - 14,
                  MULTI_TABLE_RIGHT - MULTI_TABLE_LEFT, MULTI_TABLE_ROW_SPACING,
                  COLOR_PANEL_FILL);
}

#endif
