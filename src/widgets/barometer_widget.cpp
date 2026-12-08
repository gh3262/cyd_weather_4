#include "barometer_widget.h"
#include "app.h"

bool drawBarometerWidget(int x, int y, int pressure, BarometerTrend trend,
                         uint16_t backgroundColor)
{
    if (x < 0 || y < 0 || x > SCREEN_WIDTH - BAROMETER_WIDGET_SIZE ||
        y > SCREEN_HEIGHT - BAROMETER_WIDGET_SIZE ||
        pressure < -1 || pressure > 9999)
    {
        Serial.println("Barometer widget: invalid bounds or pressure.");
        return false;
    }

    gfx->fillRect(x, y, BAROMETER_WIDGET_SIZE, BAROMETER_WIDGET_SIZE, backgroundColor);
    const int cx = x + BAROMETER_WIDGET_SIZE / 2;
    const int cy = y + BAROMETER_WIDGET_SIZE / 2;
    const int left = cx - 30, right = cx + 30;
    int textY = cy;
    if (trend == BarometerTrend::Rising || trend == BarometerTrend::Falling)
    {
        const bool rising = trend == BarometerTrend::Rising;
        const int tip = rising ? y : y + BAROMETER_WIDGET_SIZE - 1;
        const int base = rising ? y + 28 : y + BAROMETER_WIDGET_SIZE - 29;
        const int end = rising ? y + BAROMETER_WIDGET_SIZE - 1 : y;
        gfx->drawLine(cx, tip, x, base, COLOR_TEXT);
        gfx->drawLine(x, base, left, base, COLOR_TEXT);
        gfx->drawLine(left, base, left, end, COLOR_TEXT);
        gfx->drawLine(left, end, right, end, COLOR_TEXT);
        gfx->drawLine(right, end, right, base, COLOR_TEXT);
        gfx->drawLine(right, base, x + BAROMETER_WIDGET_SIZE - 1, base, COLOR_TEXT);
        gfx->drawLine(x + BAROMETER_WIDGET_SIZE - 1, base, cx, tip, COLOR_TEXT);
        textY = (base + end) / 2;
    }
    else if (trend == BarometerTrend::Steady)
    {
        const int top = cy - 23, bottom = cy + 23;
        gfx->drawLine(x, cy, left, top, COLOR_TEXT);
        gfx->drawLine(left, top, right, top, COLOR_TEXT);
        gfx->drawLine(right, top, x + BAROMETER_WIDGET_SIZE - 1, cy, COLOR_TEXT);
        gfx->drawLine(x + BAROMETER_WIDGET_SIZE - 1, cy, right, bottom, COLOR_TEXT);
        gfx->drawLine(right, bottom, left, bottom, COLOR_TEXT);
        gfx->drawLine(left, bottom, x, cy, COLOR_TEXT);
    }
    else
    {
        gfx->drawLine(left, cy - 23, right, cy - 23, COLOR_TEXT);
        gfx->drawLine(right, cy - 23, right, cy + 23, COLOR_TEXT);
        gfx->drawLine(right, cy + 23, left, cy + 23, COLOR_TEXT);
        gfx->drawLine(left, cy + 23, left, cy - 23, COLOR_TEXT);
    }

    const String label = pressure < 0 ? String("--") : String(pressure);
    setDefaultFont();
    gfx->setTextSize(2);
    gfx->setTextColor(COLOR_TEXT);
    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(label.c_str(), 0, 0, &x1, &y1, &width, &height);
    gfx->setCursor(cx - width / 2 - x1, textY - height / 2 - y1);
    gfx->print(label);
    return true;
}
