#include "app.h"
#include "screens/content_panel.h"
#include <ESP32Ping.h>

static const char* timeSyncStatus = "--";
static const int TOOLS_PING_BUTTON_X = SCREEN_WIDTH - 102;
static const int TOOLS_PING_BUTTON_Y = 45;
static const int TOOLS_TEXT_X = 15;
static const int TOOLS_Y_OFFSET = 10;

static void drawPingResult(int pingMs)
{
    if (pingMs == PING_NOT_RUN)
    {
        gfx->setTextColor(COLOR_TEXT);
        gfx->println("--");
    }
    else if (pingMs == PING_RUNNING)
    {
        gfx->setTextColor(COLOR_WARNING);
        gfx->println("Pinging...");
    }
    else if (pingMs == PING_FAILED)
    {
        gfx->setTextColor(COLOR_ERROR);
        gfx->println("No reply");
    }
    else
    {
        gfx->setTextColor(pingMs > PING_SLOW_MS ? COLOR_WARNING : COLOR_OK);
        gfx->print(pingMs);
        gfx->println(" ms");
    }

    gfx->setTextColor(COLOR_TEXT);
}

static int pingHost(const IPAddress& host)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        return PING_FAILED;
    }

    if (Ping.ping(host, 3))
    {
        return (int)Ping.averageTime();
    }

    return PING_FAILED;
}

// ---- Pings run in a background task so the UI stays responsive ----

static bool pingActive = false;
static volatile bool pingFinished = false;

static void pingTask(void*)
{
    state.gatewayPingMs = pingHost(WiFi.gatewayIP());

    IPAddress host;
    state.internetPingMs = host.fromString(INTERNET_PING_HOST)
        ? pingHost(host)
        : PING_FAILED;

    pingFinished = true;
    vTaskDelete(NULL);
}

void startPings()
{
    if (pingActive)
        return;

    state.gatewayPingMs = PING_RUNNING;
    state.internetPingMs = PING_RUNNING;
    pingFinished = false;

    pingActive = (xTaskCreate(pingTask, "ping", 6144, NULL, 1, NULL) == pdPASS);

    if (!pingActive)
    {
        state.gatewayPingMs = PING_FAILED;
        state.internetPingMs = PING_FAILED;
    }
}

// ---- NTP sync is polled instead of waited on ----

static const unsigned long NTP_TIMEOUT_MS = 10000;

static bool ntpActive = false;
static unsigned long ntpStartMs = 0;

void startNtpSync()
{
    if (ntpActive)
        return;

    timeSyncStatus = "Syncing...";
    ntpActive = true;
    ntpStartMs = millis();
    startTimeSync();
}

// Called from loop(): redraws when a background job finishes
void updateBackgroundJobs()
{
    if (pingActive && pingFinished)
    {
        pingActive = false;

        if (WiFi.status() == WL_CONNECTED)
            networkSignalLED(WiFi.RSSI());

        refreshCurrentScreenResults();
    }

    if (ntpActive)
    {
        const bool replied = ntpReplyReceived();

        if (replied || millis() - ntpStartMs > NTP_TIMEOUT_MS)
        {
            ntpActive = false;
            timeSyncStatus = (replied && finishTimeSync()) ? "Synced" : "Sync failed";

            refreshCurrentScreenResults();
            drawClock();
        }
    }
}
static void drawPingRows()
{
    setBodyFont();
    gfx->setTextSize(1);
    gfx->fillRect(13, 80 + TOOLS_Y_OFFSET, SCREEN_WIDTH - 26, 55, COLOR_PANEL_FILL);

    gfx->setCursor(TOOLS_TEXT_X, 96 + TOOLS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Gateway ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(WiFi.gatewayIP());
    gfx->print(" - "); // Add spacing before the ping result
    drawPingResult(state.gatewayPingMs);

    gfx->setCursor(TOOLS_TEXT_X, 120 + TOOLS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Internet ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(INTERNET_PING_HOST);
    gfx->print(" - "); // Add spacing before the ping result
    drawPingResult(state.internetPingMs);
}

static void drawTimeRow()
{
    setBodyFont();
    gfx->setTextSize(1);
    gfx->fillRect(13, 137 + TOOLS_Y_OFFSET, SCREEN_WIDTH - 26, 20, COLOR_PANEL_FILL);

    gfx->setCursor(TOOLS_TEXT_X, 152 + TOOLS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Time: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->println(timeSyncStatus);
}

void refreshToolsResults()
{
    drawPingRows();
    drawTimeRow();
    setDefaultFont();
    gfx->setTextSize(2);
}

void drawToolsScreen()
{
    clearScreen(COLOR_BACKGROUND);

    titleBar("TOOLS");
    drawContentPanel();
    drawButton(TOOLS_PING_BUTTON_X, TOOLS_PING_BUTTON_Y, 92, 32, "Ping");

    setBodyFont();
    gfx->setTextColor(COLOR_TEXT);

    drawPingRows();

    drawTimeRow();

    gfx->setCursor(TOOLS_TEXT_X, 176 + TOOLS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("RSSI: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(WiFi.RSSI());
    gfx->println(" dBm");

    drawNav1("Back");
    drawNav2("NTP");
    drawNav3("Battery");
    drawNav4("Cali TS");
    drawNav5("Home");
}

void enterToolsScreen()
{
    state.currentScreen = SCREEN_TOOLS;
    drawCurrentScreen();
}

void handleToolsTouch(int x, int y)
{
    if (buttonPressed(x, y, TOOLS_PING_BUTTON_X, TOOLS_PING_BUTTON_Y, 92, 32))
    {
        startPings();
        refreshToolsResults();
    }
    // Back button returns to the System screen
    else if (navPressed1(x, y))
    {
        enterSystemScreen();
    }

    // NTP sync button
    else if (navPressed2(x, y))
    {
        startNtpSync();
        refreshToolsResults();
    }

    else if (navPressed3(x, y))
    {
        enterBatteryScreen();
    }

    // Touchscreen calibration button
    else if (navPressed4(x, y))
    {
        enterTouchCalibrationScreen();
    }
}
