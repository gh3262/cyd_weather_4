#ifndef SCREEN_HELP_TEST_APP_H
#define SCREEN_HELP_TEST_APP_H

#include "cyd_theme.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

enum Screen
{
    SCREEN_HOME,
    SCREEN_SNAPSHOT,
    SCREEN_HISTORIC_TEMPS,
    SCREEN_SUMMARY,
    SCREEN_FORECAST,
    SCREEN_DETAILS,
    SCREEN_8_HOUR_OUTLOOK,
    SCREEN_CONDITIONS_CHART,
    SCREEN_DEGREE_DAYS,
    SCREEN_DEGREE_DAYS_SUMMARY,
    SCREEN_PRECIPITATION,
    SCREEN_PRECIPITATION_DAILY,
    SCREEN_PRECIPITATION_HISTORY,
    SCREEN_BAROMETER,
    SCREEN_BAROMETER_HISTORY,
    SCREEN_BAROMETER_TREND,
    SCREEN_BAROMETER_FORECAST_TREND,
    SCREEN_WIND,
    SCREEN_WIND_HISTORY,
    SCREEN_WIND_DAILY,
    SCREEN_WIND_DIRECTION,
    SCREEN_CLOUDS,
    SCREEN_CLOUD_LEVELS,
    SCREEN_TEMPERATURES,
    SCREEN_TEMPERATURE_HISTORY,
    SCREEN_TEMPERATURE_DAILY,
    SCREEN_TEMPERATURE_HOURLY,
    SCREEN_ASTRONOMICAL,
    SCREEN_AQI,
    SCREEN_ALERTS,
    SCREEN_ALERT_DETAILS,
    SCREEN_FULL_ALERT,
    SCREEN_WIFI_STATUS,
    SCREEN_WIFI_SETUP,
    SCREEN_SYSTEM,
    SCREEN_TOOLS,
    SCREEN_BATTERY,
    SCREEN_TOUCH_CALIBRATION,
    SCREEN_HUMIDITY,
    SCREEN_HUMIDITY_HOURLY,
    SCREEN_RANDOM_FACTS,
    SCREEN_LOCAL_TEMPERATURE,
    SCREEN_COUNT
};

struct TestGraphics
{
    struct Rect { int x, y, width, height; uint16_t color; };
    struct Text { int x, y, font; uint16_t color; std::string value; };
    struct Button { int x, y, width, height; std::string label; };
    std::vector<Rect> rectangles;
    std::vector<Text> texts;
    std::vector<Button> buttons;
    int x = 0, y = 0, font = 0, textSize = 2;
    uint16_t color = COLOR_TEXT;
    bool wrap = true;

    void fillRoundRect(int left, int top, int width, int height, int, uint16_t tint)
    { rectangles.push_back({left, top, width, height, tint}); }
    void drawRoundRect(int, int, int, int, int, uint16_t) {}
    void setTextSize(int size) { textSize = size; }
    void setTextColor(uint16_t tint) { color = tint; }
    void setTextWrap(bool enabled) { wrap = enabled; }
    void setCursor(int left, int top) { x = left; y = top; }
    void print(const char *text) { texts.push_back({x, y, font, color, text}); }
    void getTextBounds(const char *text, int left, int top, int16_t *x1, int16_t *y1,
                       uint16_t *width, uint16_t *height)
    {
        *x1 = left;
        *y1 = top - (font ? 13 : 0);
        *width = 0;
        for (const char *p = text; *p; ++p)
            *width += font ? (*p == 'i' || *p == 'l' || *p == ' ' ? 4 : 9) : 6;
        *height = font ? 17 : 8;
    }
    void reset()
    {
        rectangles.clear();
        texts.clear();
        buttons.clear();
    }
};

extern TestGraphics *gfx;
inline void setBodyFont() { gfx->font = 1; }
inline void setDefaultFont() { gfx->font = 0; }
inline void drawButton(int x, int y, int width, int height, const char *label,
                       uint16_t, uint16_t)
{ gfx->buttons.push_back({x, y, width, height, label}); }
inline void centerText(const char *text, int y, uint16_t color, int size)
{
    gfx->setTextSize(size);
    gfx->setTextColor(color);
    gfx->setCursor((SCREEN_WIDTH - static_cast<int>(std::strlen(text)) * 6) / 2, y);
    gfx->print(text);
}
inline bool touchInRect(int tx, int ty, int x, int y, int width, int height)
{ return tx >= x && tx <= x + width && ty >= y && ty <= y + height; }
inline bool buttonPressed(int tx, int ty, int x, int y, int width, int height)
{ return touchInRect(tx, ty, x, y, width, height); }

#endif
