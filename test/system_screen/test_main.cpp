#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "firmware_version.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

AppState state = {};
TestGraphics graphics;
TestGraphics *gfx = &graphics;
TestESP ESP;
TestWiFi WiFi;
AdafruitIOManager adafruitIOManager;

static const char *navLabels[5];
static int upperButtons;
static int wifiVisits;
static int homeVisits;
static int toolsVisits;
static int refreshes;
static bool beeps = true;
static uint32_t batteryMillivolts = 4120;
static int batteryReads;

bool buttonBeepsEnabled() { return beeps; }
void setButtonBeepsEnabled(bool enabled) { beeps = enabled; }
void clearScreen(uint16_t) { graphics.batteryLine.clear(); }
void titleBar(const char *, uint16_t, uint16_t) {}
void setBodyFont() {}
void drawButton(int, int, int, int, const char *, uint16_t) { ++upperButtons; }
void drawNav1(const char *label) { navLabels[0] = label; }
void drawNav2(const char *label) { navLabels[1] = label; }
void drawNav3(const char *label) { navLabels[2] = label; }
void drawNav4(const char *label) { navLabels[3] = label; }
void drawNav5(const char *label) { navLabels[4] = label; }
bool buttonPressed(int x, int y, int left, int top, int width, int height)
{
    return x >= left && x < left + width && y >= top && y < top + height;
}
bool navPressed1(int x, int y) { return buttonPressed(x, y, NAV_X1, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed2(int x, int y) { return buttonPressed(x, y, NAV_X2, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed3(int x, int y) { return buttonPressed(x, y, NAV_X3, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed4(int x, int y) { return buttonPressed(x, y, NAV_X4, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
const char *formatUptime() { return ""; }
const char *startDateTimeString() { return ""; }
void drawSystemScreen();
void drawCurrentScreen() { ++refreshes; drawSystemScreen(); }
uint32_t batteryVoltageMillivolts() { ++batteryReads; return batteryMillivolts; }
void enterWifiStatusScreen() { ++wifiVisits; }
void enterHomeScreen() { ++homeVisits; }
void enterToolsScreen() { ++toolsVisits; }

void handleSystemTouch(int x, int y);

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

int main()
{
    drawSystemScreen();
    check(graphics.panelFills.size() == 1 && graphics.panelOutlines.size() == 1 &&
          graphics.panelFills[0].color == COLOR_PANEL_FILL &&
          graphics.panelOutlines[0].color == COLOR_PANEL_OUTLINE &&
          graphics.panelOutlines[0].x == 5 && graphics.panelOutlines[0].y == 35 &&
          graphics.panelOutlines[0].width == 470 && graphics.panelOutlines[0].height == 246,
          "System draws the shared themed panel");
    check(navLabels[2] && std::strcmp(navLabels[2], "WiFi") == 0,
          "WiFi is drawn in navigation slot 3");
    check(upperButtons == 1, "only Refresh is drawn in the upper area");
    check(batteryReads == 1 && graphics.batteryLine == "Battery Voltage: 4.120 V (100%)",
          "page draws a fresh voltage and charge estimate below the MAC address");
    bool batteryFits = false;
    bool versionLabel = false, versionValue = false;
    for (const auto &item : graphics.text)
    {
        if (item.y == 219 && item.text == "4.120 V (100%)" &&
            item.x + static_cast<int>(item.text.size()) * 9 < 474)
            batteryFits = true;
        if (item.text == "Version: " && item.x == 15 && item.y == 239)
            versionLabel = true;
        if (item.text == FIRMWARE_VERSION && item.y == 239 &&
            item.x + static_cast<int>(item.text.size()) * 9 < 474)
            versionValue = true;
    }
    check(batteryFits, "voltage and charge estimate fit inside the panel");
    check(versionLabel && versionValue, "firmware version is visible below the battery");

    handleSystemTouch(NAV_X3 + NAV_WIDTH / 2, NAV_Y + NAV_HEIGHT / 2);
    check(wifiVisits == 1, "slot 3 opens WiFi status");
    handleSystemTouch(SCREEN_WIDTH - 20, 60);
    check(wifiVisits == 1 && refreshes == 0, "former WiFi location is inactive");
    batteryMillivolts = 3982;
    handleSystemTouch(SCREEN_WIDTH - 20, 100);
    check(refreshes == 1, "Refresh remains in its original location");
    check(graphics.panelOutlines.size() == 2, "Refresh redraws the themed panel");
    check(batteryReads == 2 && graphics.batteryLine == "Battery Voltage: 3.982 V (88%)",
          "Refresh reads and displays the current battery voltage");
    handleSystemTouch(NAV_X1 + 1, NAV_Y + 1);
    handleSystemTouch(NAV_X2 + 1, NAV_Y + 1);
    handleSystemTouch(NAV_X4 + 1, NAV_Y + 1);
    check(homeVisits == 1 && toolsVisits == 1 && !beeps,
          "Back, Tools, and Beeps actions remain available");
    std::puts("System screen tests passed");
    return 0;
}
