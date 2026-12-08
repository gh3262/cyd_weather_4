#ifndef BATTERY_SCREEN_TEST_APP_H
#define BATTERY_SCREEN_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"
#include <algorithm>
#include <string>

using std::max;
using std::min;

enum Screen { SCREEN_TOOLS, SCREEN_BATTERY };
struct AppState { Screen currentScreen; };
extern AppState state;

struct TestGraphics
{
    int y = 0;
    int pixels = 0;
    int lines = 0;
    std::string voltage;
    void setFont() {}
    void setTextSize(int) {}
    void setTextColor(uint16_t) {}
    void setCursor(int, int cursorY) { y = cursorY; }
    void print(const char *text) { if (y == 52) voltage += text; }
    void fillRect(int, int, int, int, uint16_t) {}
    void drawLine(int, int, int, int, uint16_t) { ++lines; }
    void drawPixel(int, int, uint16_t) { ++pixels; }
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

#endif
