#include "app.h"
#include "screens/content_panel.h"
#include "temperature_sensor.h"
#include <ESP32Ping.h>
#include <stdint.h>

static const char* timeSyncStatus = "--";
static const int TOOLS_PING_BUTTON_X = SCREEN_WIDTH - 102;
static const int TOOLS_PING_BUTTON_Y = 45;
static const int TOOLS_NTP_BUTTON_Y = 81;
static const int TOOLS_TEXT_X = 15;
static const int TOOLS_RESULTS_WIDTH = TOOLS_PING_BUTTON_X - 23;
static const int CALIBRATION_BUTTON_Y = 244;
static const int CALIBRATION_BUTTON_WIDTH = 60;
static const int CALIBRATION_PLUS_X = SCREEN_WIDTH - 220;
static const int CALIBRATION_MINUS_X = SCREEN_WIDTH - 150;
static const int CALIBRATION_SET_X = SCREEN_WIDTH - 80;
static bool calibratingTemperature = false;
static int32_t draftAdjustment = 0;
static const char *calibrationError = nullptr;
static bool forceTemperatureDraw = true;
static bool renderedSensorAvailable = false;
static float renderedSensorTemperature = 0;
static int32_t renderedAdjustment = 0;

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
    gfx->fillRect(13, 42, TOOLS_RESULTS_WIDTH, 55, COLOR_PANEL_FILL);

    gfx->setCursor(TOOLS_TEXT_X, 58);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Gateway ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(WiFi.gatewayIP());
    gfx->print(" - "); // Add spacing before the ping result
    drawPingResult(state.gatewayPingMs);

    gfx->setCursor(TOOLS_TEXT_X, 82);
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
    gfx->fillRect(13, 99, TOOLS_RESULTS_WIDTH, 20, COLOR_PANEL_FILL);

    gfx->setCursor(TOOLS_TEXT_X, 114);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Time: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->println(timeSyncStatus);
}

static void drawTemperatureControls()
{
    gfx->fillRect(13, 240, SCREEN_WIDTH - 26, 39, COLOR_PANEL_FILL);
    if (!calibratingTemperature)
        return;
    drawButton(CALIBRATION_PLUS_X, CALIBRATION_BUTTON_Y, CALIBRATION_BUTTON_WIDTH, 32, "+");
    drawButton(CALIBRATION_MINUS_X, CALIBRATION_BUTTON_Y, CALIBRATION_BUTTON_WIDTH, 32, "-");
    drawButton(CALIBRATION_SET_X, CALIBRATION_BUTTON_Y, CALIBRATION_BUTTON_WIDTH, 32, "Set");
    if (calibrationError)
    {
        setBodyFont();
        gfx->setTextSize(1);
        gfx->setTextColor(COLOR_ERROR);
        gfx->setCursor(TOOLS_TEXT_X, 266);
        gfx->print(calibrationError);
    }
}

void refreshToolsTemperature()
{
    float actual = 0;
    const bool available = temperatureSensorRawFahrenheit(actual);
    const int32_t adjustment = calibratingTemperature
        ? draftAdjustment : temperatureSensorAdjustmentTenths();
    if (!forceTemperatureDraw && available == renderedSensorAvailable &&
        (!available || actual == renderedSensorTemperature) &&
        adjustment == renderedAdjustment)
        return;
    forceTemperatureDraw = false;
    renderedSensorAvailable = available;
    renderedSensorTemperature = actual;
    renderedAdjustment = adjustment;

    gfx->fillRect(13, 170, SCREEN_WIDTH - 26, 69, COLOR_PANEL_FILL);
    setBodyFont();
    gfx->setTextSize(1);
    char value[48];
    gfx->setCursor(TOOLS_TEXT_X, 186);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Local Temp Sensor Actual: ");
    gfx->setTextColor(COLOR_TEXT);
    if (available)
        snprintf(value, sizeof(value), "%.1f F", actual);
    else
        snprintf(value, sizeof(value), "-- F");
    gfx->print(value);

    gfx->setCursor(TOOLS_TEXT_X, 210);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Adjustment Factor: ");
    gfx->setTextColor(COLOR_TEXT);
    snprintf(value, sizeof(value), "%+.1f F", adjustment / 10.0);
    gfx->print(value);

    gfx->setCursor(TOOLS_TEXT_X, 234);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Displayed: ");
    gfx->setTextColor(COLOR_TEXT);
    if (available)
        snprintf(value, sizeof(value), "%.1f F", actual + adjustment / 10.0);
    else
        snprintf(value, sizeof(value), "-- F");
    gfx->print(value);
    setDefaultFont();
    gfx->setTextSize(2);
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
    drawButton(TOOLS_PING_BUTTON_X, TOOLS_NTP_BUTTON_Y, 92, 32, "NTP");

    setBodyFont();
    gfx->setTextColor(COLOR_TEXT);

    drawPingRows();

    drawTimeRow();

    setBodyFont();
    gfx->setTextSize(1);
    gfx->setCursor(TOOLS_TEXT_X, 138);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("RSSI: ");
    gfx->setTextColor(COLOR_TEXT);
    gfx->print(WiFi.RSSI());
    gfx->println(" dBm");

    forceTemperatureDraw = true;
    refreshToolsTemperature();
    drawTemperatureControls();
    drawNav1("Back");
    drawNav2("Battery");
    drawNav3("Cali Temp");
    drawNav4("Cali TS");
    drawNav5("Home");
}

void enterToolsScreen()
{
    calibratingTemperature = false;
    calibrationError = nullptr;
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
    else if (buttonPressed(x, y, TOOLS_PING_BUTTON_X, TOOLS_NTP_BUTTON_Y, 92, 32))
    {
        startNtpSync();
        refreshToolsResults();
    }
    else if (calibratingTemperature &&
             buttonPressed(x, y, CALIBRATION_PLUS_X, CALIBRATION_BUTTON_Y, CALIBRATION_BUTTON_WIDTH, 32))
    {
        if (draftAdjustment < INT32_MAX)
        {
            ++draftAdjustment;
            calibrationError = nullptr;
        }
        else
            calibrationError = "Limit reached";
        refreshToolsTemperature();
        drawTemperatureControls();
    }
    else if (calibratingTemperature &&
             buttonPressed(x, y, CALIBRATION_MINUS_X, CALIBRATION_BUTTON_Y, CALIBRATION_BUTTON_WIDTH, 32))
    {
        if (draftAdjustment > INT32_MIN)
        {
            --draftAdjustment;
            calibrationError = nullptr;
        }
        else
            calibrationError = "Limit reached";
        refreshToolsTemperature();
        drawTemperatureControls();
    }
    else if (calibratingTemperature &&
             buttonPressed(x, y, CALIBRATION_SET_X, CALIBRATION_BUTTON_Y, CALIBRATION_BUTTON_WIDTH, 32))
    {
        if (temperatureSensorSaveAdjustment(draftAdjustment))
        {
            calibratingTemperature = false;
            calibrationError = nullptr;
        }
        else
            calibrationError = "Save failed";
        forceTemperatureDraw = true;
        refreshToolsTemperature();
        drawTemperatureControls();
    }
    // Back button returns to the System screen
    else if (navPressed1(x, y))
    {
        enterSystemScreen();
    }

    else if (navPressed2(x, y))
    {
        enterBatteryScreen();
    }

    else if (navPressed3(x, y))
    {
        if (!calibratingTemperature)
        {
            calibratingTemperature = true;
            draftAdjustment = temperatureSensorAdjustmentTenths();
            calibrationError = nullptr;
            forceTemperatureDraw = true;
            refreshToolsTemperature();
            drawTemperatureControls();
        }
    }

    // Touchscreen calibration button
    else if (navPressed4(x, y))
    {
        enterTouchCalibrationScreen();
    }
}
