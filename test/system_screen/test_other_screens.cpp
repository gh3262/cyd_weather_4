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

struct Button { int x, y, width, height; std::string label; };
static std::vector<Button> buttons;
static int pingsStarted = 0;
static int ntpStarts = 0;
static bool sensorAvailable = true;
static float sensorActual = 70.0f;
static int32_t savedAdjustment = 0;
static bool saveSucceeds = true;
static std::string navLabels[5];

void drawWifiStatusScreen();
void refreshWifiStatusResults();
void handleWifiStatusTouch(int, int);
void drawToolsScreen();
void enterToolsScreen();
void refreshToolsResults();
void refreshToolsTemperature();
void handleToolsTouch(int, int);

void clearScreen(uint16_t) { graphics.text.clear(); }
void titleBar(const char *, uint16_t, uint16_t) {}
void setBodyFont() {}
void setDefaultFont() {}
void drawButton(int x, int y, int w, int h, const char *label, uint16_t)
{ buttons.push_back({x, y, w, h, label}); }
void drawNav1(const char *label) { navLabels[0] = label; }
void drawNav2(const char *label) { navLabels[1] = label; }
void drawNav3(const char *label) { navLabels[2] = label; }
void drawNav4(const char *label) { navLabels[3] = label; }
void drawNav5(const char *label) { navLabels[4] = label; }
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
void startTimeSync() { ++ntpStarts; }
bool ntpReplyReceived() { return false; }
bool finishTimeSync() { return true; }
void drawClock() {}
void networkSignalLED(int) {}
void refreshCurrentScreenResults() { ++pingsStarted; }
bool temperatureSensorRawFahrenheit(float &fahrenheit)
{
    if (!sensorAvailable)
        return false;
    fahrenheit = sensorActual;
    return true;
}
int32_t temperatureSensorAdjustmentTenths() { return savedAdjustment; }
bool temperatureSensorSaveAdjustment(int32_t tenths)
{
    if (!saveSucceeds)
        return false;
    savedAdjustment = tenths;
    return true;
}

static bool hasTextAt(const char *text, int y)
{
    for (const auto &entry : graphics.text)
        if (entry.text == text && entry.y == y)
            return true;
    return false;
}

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
    check(buttons.size() == 2 && buttons[0].x == SCREEN_WIDTH - 102 &&
          buttons[0].y == 45 && buttons[0].label == "Ping" &&
          buttons[1].x == buttons[0].x && buttons[1].y == 81 && buttons[1].label == "NTP",
          "Ping and NTP buttons are stacked inside the panel");
    check(navLabels[0] == "Back" && navLabels[1] == "Battery" &&
          navLabels[2] == "Cali Temp" && navLabels[3] == "Cali TS" &&
          navLabels[4] == "Home", "Tools navigation labels use the requested slots");
    check(graphics.rects.size() == 4, "Tools draws result and calibration areas");
    for (const auto &rect : graphics.rects)
        check(rect.x == 13 && rect.width <= SCREEN_WIDTH - 26 &&
              rect.color == COLOR_PANEL_FILL && rect.y >= 42 &&
              rect.y + rect.height <= 279, "Tools clears inside the panel");
    check(hasTextAt("Gateway ", 58) && hasTextAt("Internet ", 82) &&
          hasTextAt("Time: ", 114) && hasTextAt("RSSI: ", 138) &&
          hasTextAt("Local Temp Sensor Actual: ", 186) &&
          hasTextAt("70.0 F", 186) && hasTextAt("+0.0 F", 210) &&
          hasTextAt("70.0 F", 234), "Tools shows the requested rows and initial values");
    graphics.rects.clear();
    refreshToolsResults();
    check(graphics.rects.size() == 2 && graphics.panelOutlines.size() == 1,
          "Tools result refresh preserves the border");
    for (const auto &rect : graphics.rects)
        check(rect.x + rect.width <= SCREEN_WIDTH - 102,
              "refreshing results does not erase the body buttons");
    sensorActual = 71.5f;
    graphics.text.clear();
    refreshToolsTemperature();
    check(hasTextAt("71.5 F", 186) && hasTextAt("71.5 F", 234),
          "sensor readings refresh while Tools is open");
    sensorActual = 70.0f;
    refreshToolsTemperature();
    handleToolsTouch(SCREEN_WIDTH - 20, 42);
    check(state.gatewayPingMs == PING_NOT_RUN, "old Ping position no longer triggers");
    handleToolsTouch(SCREEN_WIDTH - 20, 46);
    check(state.gatewayPingMs == PING_RUNNING && state.internetPingMs == PING_RUNNING,
          "shifted Ping button starts ping");
    handleToolsTouch(SCREEN_WIDTH - 20, 82);
    check(ntpStarts == 1, "NTP body button starts time sync");
    handleToolsTouch(NAV_X3 + 1, NAV_Y + 1);
    graphics.text.clear();
    buttons.clear();
    handleToolsTouch(261, 245);
    check(hasTextAt("+0.1 F", 210) && hasTextAt("70.1 F", 234) &&
          savedAdjustment == 0, "plus previews a tenth without saving");
    graphics.text.clear();
    handleToolsTouch(331, 245);
    handleToolsTouch(331, 245);
    check(hasTextAt("-0.1 F", 210) && hasTextAt("69.9 F", 234) &&
          savedAdjustment == 0, "minus previews a negative adjustment");
    drawToolsScreen();
    check(hasTextAt("-0.1 F", 210),
          "redrawing the page preserves the unsaved preview");
    saveSucceeds = false;
    handleToolsTouch(401, 245);
    check(hasTextAt("Save failed", 266) && savedAdjustment == 0,
          "failed save keeps editing and reports the error");
    saveSucceeds = true;
    handleToolsTouch(401, 245);
    check(savedAdjustment == -1, "Set saves the draft adjustment");
    graphics.text.clear();
    handleToolsTouch(261, 245);
    check(graphics.text.empty(), "Set hides and disables calibration buttons");
    handleToolsTouch(NAV_X3 + 1, NAV_Y + 1);
    handleToolsTouch(261, 245);
    check(savedAdjustment == -1, "new preview does not immediately change the saved value");
    enterToolsScreen();
    drawToolsScreen();
    check(hasTextAt("-0.1 F", 210), "leaving without Set discards the preview");
    graphics.text.clear();
    handleToolsTouch(261, 245);
    check(graphics.text.empty(), "re-entering Tools hides the calibration controls");
    sensorAvailable = false;
    refreshToolsTemperature();
    check(hasTextAt("-- F", 186) && hasTextAt("-- F", 234),
          "missing sensor does not display stale temperatures");
    handleToolsTouch(NAV_X2 + 1, NAV_Y + 1);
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
