#ifndef SYSTEM_SCREEN_TEST_APP_H
#define SYSTEM_SCREEN_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"

enum Screen { SCREEN_SYSTEM };
struct AppState { Screen currentScreen; };
extern AppState state;

struct TestGraphics
{
    void setTextSize(int) {}
    void setCursor(int, int) {}
    void setTextColor(uint16_t) {}
    template <typename T> void print(const T &) {}
    template <typename T> void println(const T &) {}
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
void drawCurrentScreen();
void enterWifiStatusScreen();
void enterHomeScreen();
void enterToolsScreen();

#endif
