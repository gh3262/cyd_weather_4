#ifndef BATTERY_SCREEN_TEST_APP_H
#define BATTERY_SCREEN_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"
#include <algorithm>
#include <string>
#include <vector>

using std::max;
using std::min;

enum Screen { SCREEN_TOOLS, SCREEN_BATTERY, SCREEN_LOCAL_TEMPERATURE };
struct AppState { Screen currentScreen; };
extern AppState state;

struct TestGraphics
{
    struct Rect { int x, y, width, height; uint16_t color; };
    struct Text { int x, y; std::string value; uint16_t color; };
    int x = 0;
    int y = 0;
    int pixels = 0;
    int lines = 0;
    int outsideChart = 0;
    uint16_t textColor = 0;
    int textCharacterWidth = 8;
    std::string voltage;
    std::vector<Rect> panelFills, panelOutlines, rects;
    std::vector<Text> texts;
    void setFont() {}
    void setTextSize(int) {}
    void setTextColor(uint16_t color) { textColor = color; }
    void setCursor(int cursorX, int cursorY) { x = cursorX; y = cursorY; }
    void getTextBounds(const char *text, int px, int py, int16_t *x1, int16_t *y1,
                       uint16_t *width, uint16_t *height)
    {
        *x1 = px;
        *y1 = py - 10;
        *width = static_cast<uint16_t>(std::string(text).size() * textCharacterWidth);
        *height = 10;
    }
    void print(const char *text) { texts.push_back({x, y, text, textColor}); if (y == 54) voltage += text; }
    void fillRoundRect(int px, int py, int w, int h, int, uint16_t color)
    { panelFills.push_back({px, py, w, h, color}); }
    void drawRoundRect(int px, int py, int w, int h, int, uint16_t color)
    { panelOutlines.push_back({px, py, w, h, color}); }
    void fillRect(int px, int py, int w, int h, uint16_t color)
    { rects.push_back({px, py, w, h, color}); }
    void drawLine(int x0, int y0, int x1, int y1, uint16_t)
    {
        ++lines;
        if (x0 < 12 || x0 >= SCREEN_WIDTH - 12 || x1 < 12 || x1 >= SCREEN_WIDTH - 12 ||
            y0 < 65 || y0 >= NAV_Y - 24 || y1 < 65 || y1 >= NAV_Y - 24)
            ++outsideChart;
    }
    void drawPixel(int px, int py, uint16_t)
    {
        ++pixels;
        if (px < 12 || px >= SCREEN_WIDTH - 12 || py < 65 || py >= NAV_Y - 24)
            ++outsideChart;
    }
};
extern TestGraphics *gfx;

void clearScreen(uint16_t);
void titleBar(const char *);
void drawNav1(const char *);
void drawNav5(const char *);
void setBodyFont();
void setDefaultFont();
bool navPressed1(int, int);
uint32_t batteryVoltageMillivolts();
void drawCurrentScreen();
void enterToolsScreen();
void enterHomeScreen();

#endif
