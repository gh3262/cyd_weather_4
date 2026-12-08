#include "wind_widget.h"
#include "app.h"
#include <math.h>

bool drawWindWidget(int x, int y, int speed, float bearing, uint16_t backgroundColor)
{
    const int backgroundRadius = WIND_WIDGET_BACKGROUND_DIAMETER / 2;
    const int backgroundSize = backgroundRadius * 2 + 1;
    if (x < 0 || y < 0 || x > SCREEN_WIDTH - backgroundSize ||
        y > SCREEN_HEIGHT - backgroundSize || speed < -1 || speed > 999 ||
        (!isnan(bearing) && (!isfinite(bearing) || bearing < 0 || bearing > 360)))
    {
        Serial.println("Wind widget: invalid bounds, speed, or bearing.");
        return false;
    }

    const int radius = WIND_WIDGET_DIAMETER / 2;
    const int cx = x + backgroundRadius;
    const int cy = y + backgroundRadius;
    gfx->fillRect(x, y, backgroundSize, backgroundSize, backgroundColor);
    gfx->fillCircle(cx, cy, backgroundRadius, CYD_DARK_PURPLE);
    gfx->drawCircle(cx, cy, radius, COLOR_TEXT);
    gfx->drawLine(cx, cy - radius, cx, cy - radius + 4, COLOR_TEXT);
    gfx->drawLine(cx + radius - 4, cy, cx + radius, cy, COLOR_TEXT);
    gfx->drawLine(cx, cy + radius - 4, cx, cy + radius, COLOR_TEXT);
    gfx->drawLine(cx - radius, cy, cx - radius + 4, cy, COLOR_TEXT);
    for (int i = 0; i < 4; ++i)
    {
        const float radians = (45 + i * 90) * 3.14159265f / 180.0f;
        const int outer = lroundf(radius * sinf(radians));
        const int inner = outer > 0 ? outer - 2 : outer + 2;
        const int outerY = lroundf(-radius * cosf(radians));
        const int innerY = outerY > 0 ? outerY - 2 : outerY + 2;
        gfx->drawLine(cx + outer, cy + outerY, cx + inner, cy + innerY, COLOR_TEXT);
    }

    if (isfinite(bearing))
    {
        const float radians = bearing * 3.14159265f / 180.0f;
        const float dx = sinf(radians);
        const float dy = -cosf(radians);
        const int tipX = cx + lroundf(dx * (radius - 8));
        const int tipY = cy + lroundf(dy * (radius - 8));
        const int neckX = cx + lroundf(dx * (radius - 17));
        const int neckY = cy + lroundf(dy * (radius - 17));
        const int tailX = cx - lroundf(dx * (radius - 12));
        const int tailY = cy - lroundf(dy * (radius - 12));
        gfx->drawLine(tailX, tailY, neckX, neckY, CYD_YELLOW);
        gfx->fillTriangle(tipX, tipY,
                          neckX + lroundf(-dy * 6), neckY + lroundf(dx * 6),
                          neckX - lroundf(-dy * 6), neckY - lroundf(dx * 6),
                          CYD_YELLOW);
    }

    const String label = speed < 0 ? String("--") : String(speed);
    setDefaultFont();
    gfx->setTextSize(2);
    gfx->setTextColor(COLOR_TEXT);
    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(label.c_str(), 0, 0, &x1, &y1, &width, &height);
    const int left = cx - width / 2;
    const int top = cy - height / 2;
    // Keep the central speed readable over the arrow shaft.
    gfx->fillRect(left - 1, top - 1, width + 2, height + 2, CYD_DARK_PURPLE);
    gfx->setCursor(left - x1, top - y1);
    gfx->print(label);
    return true;
}
