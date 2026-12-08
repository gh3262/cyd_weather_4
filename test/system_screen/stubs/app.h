#ifndef SYSTEM_SCREEN_TEST_APP_H
#define SYSTEM_SCREEN_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"
#include <string>
#include <vector>

enum Screen { SCREEN_SYSTEM, SCREEN_WIFI_STATUS, SCREEN_TOOLS, SCREEN_WIFI_SETUP,
              SCREEN_BATTERY, SCREEN_TOUCH_CALIBRATION, SCREEN_HOME };
struct AppState { Screen currentScreen; int gatewayPingMs; int internetPingMs; };
extern AppState state;

struct TestGraphics
{
    struct Rect { int x, y, width, height; uint16_t color; };
    struct Text { std::string text; int x, y; };
    int cursorX = 0;
    int cursorY = 0;
    std::string batteryLine;
    std::vector<Rect> rects, panelFills, panelOutlines;
    std::vector<Text> text;
    void setTextSize(int) {}
    void setTextWrap(bool) {}
    void setCursor(int x, int y) { cursorX = x; cursorY = y; }
    int getCursorX() const { return cursorX; }
    void getTextBounds(const char *value, int x, int y, int16_t *x1, int16_t *y1,
                       uint16_t *width, uint16_t *height)
    { *x1 = x; *y1 = y - 13; *width = static_cast<uint16_t>(strlen(value) * 9); *height = 17; }
    void setTextColor(uint16_t) {}
    void fillRect(int x, int y, int w, int h, uint16_t color) { rects.push_back({x, y, w, h, color}); }
    void fillRoundRect(int x, int y, int w, int h, int, uint16_t color)
    { panelFills.push_back({x, y, w, h, color}); }
    void drawRoundRect(int x, int y, int w, int h, int, uint16_t color)
    { panelOutlines.push_back({x, y, w, h, color}); }
    void print(const char *value)
    { text.push_back({value, cursorX, cursorY}); if (cursorY == 219) batteryLine += value; cursorX += strlen(value) * 9; }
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

struct IPAddress { bool fromString(const char *) { return true; } };
static const int WL_CONNECTED = 3;
struct TestWiFi
{
    String ssid = "Test";
    const char *macAddress() { return ""; }
    int status() { return WL_CONNECTED; }
    String SSID() { return ssid; }
    const char *localIP() { return "192.168.1.2"; }
    IPAddress gatewayIP() { return {}; }
    int RSSI() { return -50; }
};
extern TestWiFi WiFi;

static const int PING_RUNNING = -3;
static const int PING_NOT_RUN = -2;
static const int PING_FAILED = -1;
static const int PING_SLOW_MS = 100;
static const char *const INTERNET_PING_HOST = "8.8.8.8";
inline int xTaskCreate(void (*)(void *), const char *, int, void *, int, void *) { return pdPASS; }
inline void vTaskDelete(void *) {}

bool buttonBeepsEnabled();
void setButtonBeepsEnabled(bool enabled);
void clearScreen(uint16_t);
void titleBar(const char *, uint16_t = COLOR_HEADER_BG, uint16_t = COLOR_HEADER_TEXT);
void setBodyFont();
void setDefaultFont();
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
void enterSystemScreen();
void enterWifiSetupScreen();
void enterBatteryScreen();
void enterTouchCalibrationScreen();
void startPings();
void startTimeSync();
bool ntpReplyReceived();
bool finishTimeSync();
void drawClock();
void networkSignalLED(int);
void refreshCurrentScreenResults();

#endif
