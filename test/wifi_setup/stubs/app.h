#ifndef WIFI_SETUP_TEST_APP_H
#define WIFI_SETUP_TEST_APP_H

#include <Arduino.h>
#include <WiFi.h>
#include "cyd_theme.h"
#include <string>
#include <vector>

enum Screen { SCREEN_WIFI_SETUP, SCREEN_WIFI_STATUS };
struct AppState { Screen currentScreen; int gatewayPingMs; int internetPingMs; };
extern AppState state;
static const int PING_NOT_RUN = -2;

struct TestGraphics
{
    std::string written;
    void setTextSize(int) {}
    void setTextColor(uint16_t) {}
    void setCursor(int, int) {}
    void print(const char *text) { written += text; }
    void write(char c) { written += c; }
    void getTextBounds(const char *text, int, int, int16_t *x, int16_t *y,
                       uint16_t *width, uint16_t *height)
    { *x = 0; *y = 0; *width = static_cast<uint16_t>(strlen(text) * 9); *height = 16; }
};
extern TestGraphics *gfx;

void clearScreen(uint16_t);
void titleBar(const char *);
void setDefaultFont();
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
void drawCurrentScreen();
void enterWifiStatusScreen();
void drawWifiSetupScreen();
void enterWifiSetupScreen();
void handleWifiSetupTouch(int, int);
void updateWifiSetupScreen();
void leaveWifiSetupScreen();
#endif
