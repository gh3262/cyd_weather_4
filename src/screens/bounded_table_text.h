#ifndef BOUNDED_TABLE_TEXT_H
#define BOUNDED_TABLE_TEXT_H

#include "app.h"

inline void drawBoundedTableText(const char *text, int x, int baseline, int right)
{
    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(text, x, baseline, &x1, &y1, &width, &height);
    String visible;
    if (x1 + width > right)
    {
        const String original(text);
        size_t length = original.length();
        do
        {
            if (length > 0)
                --length;
            visible = original.substring(0, length) + "...";
            gfx->getTextBounds(visible.c_str(), x, baseline, &x1, &y1, &width, &height);
        } while (length > 0 && x1 + width > right);
        if (x1 + width > right)
        {
            Serial.println("Table: column too narrow for ellipsis.");
            return;
        }
        text = visible.c_str();
    }
    gfx->setCursor(x, baseline);
    gfx->print(text);
}

#endif
