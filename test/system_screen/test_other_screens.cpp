#include "app.h"
#include <ESP32Ping.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

AppState state = {SCREEN_SYSTEM, PING_NOT_RUN, PING_NOT_RUN};
TestGraphics graphics;
TestGraphics *gfx = &graphics;
TestWiFi WiFi;
TestPing Ping;
TestSerial Serial;
uint32_t testMillis = 0;

struct Button { int x, y, width, height; };
static std::vector<Button> buttons;
static int pingsStarted = 0;

void drawWifiStatusScreen();
void refreshWifiStatusResults();
void handleWifiStatusTouch(int, int);
void drawToolsScreen();
void refreshToolsResults();
void handleToolsTouch(int, int);

void clearScreen(uint16_t) { graphics.text.clear(); }
void titleBar(const char *, uint16_t, uint16_t) {}
void setBodyFont() {}
void setDefaultFont() {}
void drawButton(int x, int y, int w, int h, const char *, uint16_t) { buttons.push_back({x, y, w, h}); }
void drawNav1(const char *) {}
void drawNav2(const char *) {}
void drawNav3(const char *) {}
void drawNav4(const char *) {}
void drawNav5(const char *) {}
bool buttonPressed(int x, int y, int left, int top, int width, int height)
{ return x >= left && x < left + width && y >= top && y < top + height; }
bool navPressed1(int x, int y) { return buttonPressed(x, y, NAV_X1, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed2(int x, int y) { return buttonPressed(x, y, NAV_X2, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed3(int x, int y) { return buttonPressed(x, y, NAV_X3, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed4(int x, int y) { return buttonPressed(x, y, NAV_X4, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
const char *formatUptime() { return "uptime"; }
const char *startDateTimeString() { return "start"; }
void drawCurrentScreen() {}
void enterSystemScreen() { state.currentScreen = SCREEN_SYSTEM; }
void enterWifiSetupScreen() { state.currentScreen = SCREEN_WIFI_SETUP; }
void enterBatteryScreen() { state.currentScreen = SCREEN_BATTERY; }
void enterTouchCalibrationScreen() { state.currentScreen = SCREEN_TOUCH_CALIBRATION; }
void startTimeSync() {}
bool ntpReplyReceived() { return false; }
bool finishTimeSync() { return true; }
void drawClock() {}
void networkSignalLED(int) {}
void refreshCurrentScreenResults() { ++pingsStarted; }

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static void checkPanel()
{
    check(graphics.panelFills.size() == 1 && graphics.panelOutlines.size() == 1 &&
          graphics.panelFills[0].color == COLOR_PANEL_FILL &&
          graphics.panelOutlines[0].color == COLOR_PANEL_OUTLINE &&
          graphics.panelOutlines[0].x == 5 && graphics.panelOutlines[0].y == 35 &&
          graphics.panelOutlines[0].width == 470 && graphics.panelOutlines[0].height == 246,
          "screen draws the themed panel");
}

int main()
{
    drawToolsScreen();
    checkPanel();
    check(buttons.size() == 1 && buttons[0].x == SCREEN_WIDTH - 102 &&
          buttons[0].y == 45 && buttons[0].width == 92 && buttons[0].height == 32,
          "Ping button stays inside the panel");
    check(graphics.rects.size() == 2, "Tools draws both result areas");
    for (const auto &rect : graphics.rects)
        check(rect.x == 13 && rect.width == SCREEN_WIDTH - 26 &&
              rect.color == COLOR_PANEL_FILL && rect.y >= 43 &&
              rect.y + rect.height <= 273, "Tools clears inside the panel");
    graphics.rects.clear();
    refreshToolsResults();
    check(graphics.rects.size() == 2 && graphics.panelOutlines.size() == 1,
          "Tools result refresh preserves the border");
    handleToolsTouch(SCREEN_WIDTH - 20, 42);
    check(state.gatewayPingMs == PING_NOT_RUN, "old Ping position no longer triggers");
    handleToolsTouch(SCREEN_WIDTH - 20, 46);
    check(state.gatewayPingMs == PING_RUNNING && state.internetPingMs == PING_RUNNING,
          "shifted Ping button starts ping");
    handleToolsTouch(NAV_X3 + 1, NAV_Y + 1);
    check(state.currentScreen == SCREEN_BATTERY, "Battery navigation remains active");
    handleToolsTouch(NAV_X4 + 1, NAV_Y + 1);
    check(state.currentScreen == SCREEN_TOUCH_CALIBRATION, "calibration navigation remains active");

    graphics.rects.clear();
    graphics.panelFills.clear();
    graphics.panelOutlines.clear();
    WiFi.ssid = "A very long network name that must fit within the panel";
    drawWifiStatusScreen();
    checkPanel();
    bool clippedSsid = false;
    for (const auto &text : graphics.text)
        if (text.y == 60 && text.text.size() >= 3 &&
            text.text.compare(text.text.size() - 3, 3, "...") == 0 &&
            text.x + static_cast<int>(text.text.size()) * 9 <= SCREEN_WIDTH - 13)
            clippedSsid = true;
    check(clippedSsid, "long network names remain inside the panel");
    check(graphics.rects.size() == 1 && graphics.rects[0].x == 13 &&
          graphics.rects[0].y == 147 && graphics.rects[0].width == SCREEN_WIDTH - 26 &&
          graphics.rects[0].height == 53 && graphics.rects[0].color == COLOR_PANEL_FILL,
          "WiFi ping refresh stays inside the panel");
    graphics.rects.clear();
    refreshWifiStatusResults();
    check(graphics.rects.size() == 1 && graphics.panelOutlines.size() == 1,
          "WiFi result refresh preserves the border");
    handleWifiStatusTouch(NAV_X3 + 1, NAV_Y + 1);
    check(state.currentScreen == SCREEN_WIFI_SETUP, "Scan navigation remains active");
    handleWifiStatusTouch(NAV_X1 + 1, NAV_Y + 1);
    check(state.currentScreen == SCREEN_SYSTEM, "Back navigation remains active");
    std::puts("PASS: Tools and WiFi Status panels");
}
