#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "battery/battery_charge.h"
#include "screens/content_panel.h"
#include "firmware_version.h"
#include <esp_heap_caps.h>

static const int SYSTEM_BUTTON_W = 92;
static const int SYSTEM_BUTTON_H = 36;
static const int SYSTEM_BUTTON_X = SCREEN_WIDTH - SYSTEM_BUTTON_W - 10;
static const int SYSTEM_REFRESH_Y = 91;
static const int SYSTEM_TEXT_X = 15;
static const int SYSTEM_TEXT_Y_OFFSET = 10;

static void drawBeepsButton()
{
    if (buttonBeepsEnabled())
        drawNav4("Beeps");
    else
        drawButton(NAV_X4, NAV_Y, NAV_WIDTH, NAV_HEIGHT, "Silent", COLOR_BUTTON_OPT);
}

void drawSystemScreen()
{
    clearScreen(COLOR_BACKGROUND);

    titleBar("SYSTEM");
    drawContentPanel();

    drawButton(SYSTEM_BUTTON_X, SYSTEM_REFRESH_Y, SYSTEM_BUTTON_W, SYSTEM_BUTTON_H, "Refresh");

    setBodyFont();
    gfx->setTextSize(1);

    gfx->setCursor(SYSTEM_TEXT_X, 49 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Free Heap: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(ESP.getFreeHeap() / 1024);
    gfx->println(" KB");

    gfx->setCursor(SYSTEM_TEXT_X, 69 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Sketch Size: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(ESP.getSketchSize() / 1024);
    gfx->println(" KB");

    gfx->setCursor(SYSTEM_TEXT_X, 89 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Min Heap: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(ESP.getMinFreeHeap() / 1024);
    gfx->println(" KB");

    gfx->setCursor(SYSTEM_TEXT_X, 109 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Largest Block: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024);
    gfx->println(" KB");

    gfx->setCursor(SYSTEM_TEXT_X, 129 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("AIO Stack Free: ");
    gfx->setTextColor(COLOR_TEXT);
    size_t stackBytes;
    if (adafruitIOManager.getWorkerStackHeadroom(stackBytes))
    {
        gfx->print(stackBytes);
        gfx->println(" B");
    }
    else
        gfx->println("Not running");

    gfx->setCursor(SYSTEM_TEXT_X, 149 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Uptime: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->println(formatUptime());
    gfx->setCursor(SYSTEM_TEXT_X, 169 + SYSTEM_TEXT_Y_OFFSET);
    gfx->println(startDateTimeString());

    gfx->setCursor(SYSTEM_TEXT_X, 189 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("MAC: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(WiFi.macAddress());

    const uint32_t batteryMillivolts = batteryVoltageMillivolts();
    char batteryVoltage[32];
    snprintf(batteryVoltage, sizeof(batteryVoltage), "%lu.%03lu V (%u%%)",
             static_cast<unsigned long>(batteryMillivolts / 1000),
             static_cast<unsigned long>(batteryMillivolts % 1000),
             batteryChargePercent(batteryMillivolts));
    gfx->setCursor(SYSTEM_TEXT_X, 209 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Battery Voltage: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->println(batteryVoltage);

    gfx->setCursor(SYSTEM_TEXT_X, 229 + SYSTEM_TEXT_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Version: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->println(FIRMWARE_VERSION);

    drawNav1("Back");
    drawNav2("Tools");
    drawNav3("WiFi");
    drawBeepsButton();
    drawNav5("Home");
}

void enterSystemScreen()
{
    state.currentScreen = SCREEN_SYSTEM;
    drawCurrentScreen();
}

void handleSystemTouch(int x, int y)
{
    if (buttonPressed(x, y, SYSTEM_BUTTON_X, SYSTEM_REFRESH_Y, SYSTEM_BUTTON_W, SYSTEM_BUTTON_H))
    {
        drawCurrentScreen();
    }
    // Back button
    else if (navPressed1(x, y))
    {
        enterHomeScreen();
    }

    // Tools button
    else if (navPressed2(x, y))
    {
        enterToolsScreen();
    }

    else if (navPressed3(x, y))
    {
        enterWifiStatusScreen();
    }

    // Beeps/Silent toggle
    else if (navPressed4(x, y))
    {
        setButtonBeepsEnabled(!buttonBeepsEnabled());
        drawBeepsButton();
    }
}
