#ifndef SYSTEM_SCREEN_TEST_APP_H
#define SYSTEM_SCREEN_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"
#include <string>

enum Screen { SCREEN_SYSTEM };
struct AppState { Screen currentScreen; };
extern AppState state;

struct TestGraphics
{
    int cursorY = 0;
    std::string batteryLine;
    void setTextSize(int) {}
    void setCursor(int, int y) { cursorY = y; }
    void setTextColor(uint16_t) {}
    void print(const char *text) { if (cursorY == 209) batteryLine += text; }
    void println(const char *text) { print(text); }
    void println(char *text) { print(static_cast<const char *>(text)); }
    template <size_t N> void print(const char (&text)[N]) { print(static_cast<const char *>(text)); }
    template <size_t N> void println(char (&text)[N]) { print(static_cast<const char *>(text)); }
    template <typename T> void print(const T &) {}
    template <typename T> void println(const T &value) { print(value); }
};
extern TestGraphics *gfx;

struct TestESP
{
    unsigned getFreeHeap() { return 0; }
    unsigned getSketchSize() { return 0; }
    unsigned getMinFreeHeap() { return 0; }
};
extern TestESP ESP;

struct TestWiFi { const char *macAddress() { return ""; } };
extern TestWiFi WiFi;

bool buttonBeepsEnabled();
void setButtonBeepsEnabled(bool enabled);
void clearScreen(uint16_t);
void titleBar(const char *);
void setBodyFont();
void drawButton(int, int, int, int, const char *, uint16_t = COLOR_BUTTON);
void drawNav1(const char *);
void drawNav2(const char *);
void drawNav3(const char *);
void drawNav4(const char *);
void drawNav5(const char *);
bool buttonPressed(int, int, int, int, int, int);
bool navPressed1(int, int);
bool navPressed2(int, int);
bool navPressed3(int, int);
bool navPressed4(int, int);
const char *formatUptime();
const char *startDateTimeString();
uint32_t batteryVoltageMillivolts();
void drawCurrentScreen();
void enterWifiStatusScreen();
void enterHomeScreen();
void enterToolsScreen();

#endif
