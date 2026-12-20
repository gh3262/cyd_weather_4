#include <Arduino.h>
#include <WiFi.h>
#include "app.h"
#include "credentials.h"
#include "adafruitio/adafruitio_manager.h"
#include "battery/battery_history.h"
#include "screens/history_chart_page.h"
#include "screens/screen_help.h"
#include "screens/screen_repaint.h"
#include "memory_diagnostics.h"
#include "temperature_sensor.h"
#include "touch_press_settler.h"
#include "wifi/wifi_connection.h"

#ifndef CYD_TOUCH_DIAGNOSTICS
#define CYD_TOUCH_DIAGNOSTICS 0
#endif

AppState state = {SCREEN_HOME, PING_NOT_RUN, PING_NOT_RUN};
AdafruitIOManager adafruitIOManager;
BatteryHistory batteryHistory;
BatteryMonitor batteryMonitor;
bool headerAlertActive = false;

static const unsigned long BACKLIGHT_IDLE_TIMEOUT_MS = 5UL * 60UL * 1000UL;
static unsigned long lastTouchActivityMs = 0;
static bool backlightSleeping = false;

// Diagnostics
void colorTest();

static void logBatteryVoltage()
{
    const uint32_t adcMillivolts = analogReadMilliVolts(BATTERY_ADC);
    const uint32_t batteryMillivolts = batteryMillivoltsFromAdc(adcMillivolts);
    const uint32_t now = millis();
    batteryMonitor.record(now, batteryMillivolts);
    batteryHistory.begin(now, static_cast<uint16_t>(batteryMillivolts));
    Serial.printf("Battery estimate: %lu.%03lu V (GPIO34: %lu mV)\n",
                  static_cast<unsigned long>(batteryMillivolts / 1000),
                  static_cast<unsigned long>(batteryMillivolts % 1000),
                  static_cast<unsigned long>(adcMillivolts));
    if (batteryMonitor.status() == BatteryStatus::Critical)
        Serial.println("Battery: critical voltage; shutdown warning (no automatic shutdown).");
}

void setup()
{
    Serial.begin(115200);
    pinMode(BATTERY_ADC, INPUT);
    analogSetPinAttenuation(BATTERY_ADC, ADC_11db);
    logBatteryVoltage();
    logMemoryDiagnostic("boot", "start", millis());

    if (!initCYD())
    {
        while (true)
        {
        }
    }

    temperatureSensorInit();
    showSplash("CYD Weather Display");

    if (!soundInit())
        Serial.println("Sound initialization failed.");

    wifiConnectionInit();
    drawCurrentScreen();
    lastTouchActivityMs = millis();
}

static void maintainWiFi()
{
    static bool wasConnected = false;
    static bool hadLink = false;
    wifiConnectionUpdate();
    if (wifiTakeStartupFailure())
    {
        networkDisconnected();
        playSound(SOUND_ERROR);
        if (state.currentScreen == SCREEN_HOME)
        {
            state.currentScreen = SCREEN_WIFI_STATUS;
            drawCurrentScreen();
        }
    }
    const bool connected = (WiFi.status() == WL_CONNECTED);
    if (connected)
    {
        if (!wasConnected)
        {
            Serial.println("WiFi reconnected");
            networkSignalLED(WiFi.RSSI());
            playSound(SOUND_SUCCESS);

            if (!adafruitIOManager.isRunning())
                adafruitIOManager.begin();

            // Time was never set if the boot-time sync was skipped or failed
            if (synchronizedStartDateTime()[0] == '\0')
                startNtpSync();

            if (state.currentScreen != SCREEN_WIFI_SETUP)
                drawCurrentScreen();
        }
    }
    else
    {
        if (wasConnected)
        {
            Serial.println("WiFi lost");
            networkDisconnected();
            const WifiConnectionState wifiState = wifiConnectionState();
            if (hadLink && wifiState != WifiConnectionState::ManualDisconnecting &&
                wifiState != WifiConnectionState::ManualConnecting &&
                wifiState != WifiConnectionState::ManualScanning)
                playSound(SOUND_ERROR);
            state.gatewayPingMs = PING_NOT_RUN;
            state.internetPingMs = PING_NOT_RUN;
            if (state.currentScreen == SCREEN_WIFI_STATUS)
                drawCurrentScreen();
        }
    }

    wasConnected = connected;
    if (connected)
        hadLink = true;
    else
    {
        const WifiConnectionState wifiState = wifiConnectionState();
        if (wifiState == WifiConnectionState::AutoScanning ||
            wifiState == WifiConnectionState::AutoSaved ||
            wifiState == WifiConnectionState::AutoConfigured ||
            wifiState == WifiConnectionState::ManualScanning ||
            wifiState == WifiConnectionState::ManualDisconnecting ||
            wifiState == WifiConnectionState::ManualConnecting)
            networkConnecting();
        else
            networkDisconnected();
    }
}

// One entry per Screen, in enum order
struct ScreenDef
{
    void (*draw)();
    void (*handleTouch)(int x, int y);
    // Called when a background job (ping, NTP) finishes; nullptr if unused.
    void (*refreshResults)();
    // Checked every SCREEN_POLL_INTERVAL_MS, called after cache changes or a
    // screen redraw; must only redraw what changed. nullptr for no live data.
    void (*poll)();
    bool hasHomeButton;
};

static const unsigned long SCREEN_POLL_INTERVAL_MS = 250;

static const ScreenDef screens[] = {
    /* SCREEN_HOME        */ { drawHomeScreen,       handleHomeTouch,       nullptr,                  refreshHomeScreen,      false },
    /* SCREEN_SNAPSHOT    */ { drawSnapshotScreen,   handleSnapshotTouch,   nullptr,                  refreshSnapshotResults, true  },
    /* SCREEN_HISTORIC_TEMPS */ { drawHistoricTempsScreen, handleHistoricTempsTouch, nullptr,        refreshHistoricTempsResults, true },
    /* SCREEN_SUMMARY     */ { drawSummaryScreen,    handleSummaryTouch,    nullptr,                  refreshSummaryResults,  true  },
    /* SCREEN_FORECAST    */ { drawForecastScreen,   handleForecastTouch,   nullptr,                  refreshForecastResults, true  },
    /* SCREEN_DETAILS     */ { drawDetailsScreen,    handleDetailsTouch,    nullptr,                  refreshDetailsResults,  true  },
    /* SCREEN_8_HOUR_OUTLOOK */ { drawEightHourOutlookScreen, handleEightHourOutlookTouch, nullptr, refreshEightHourOutlookResults, true },
    /* SCREEN_CONDITIONS_CHART */ { drawConditionsChartScreen, handleConditionsChartTouch, nullptr, refreshConditionsChartResults, true },
    /* SCREEN_DEGREE_DAYS */ { drawDegreeDaysScreen, handleDegreeDaysTouch, nullptr, refreshDegreeDaysResults, true },
    /* SCREEN_DEGREE_DAYS_SUMMARY */ { drawDegreeDaysSummaryScreen, handleDegreeDaysSummaryTouch, nullptr, refreshDegreeDaysSummaryResults, true },
    /* SCREEN_PRECIPITATION */ { drawPrecipitationScreen, handlePrecipitationTouch, nullptr,           refreshPrecipitationResults, true },
    /* SCREEN_PRECIPITATION_DAILY */ { drawPrecipitationDailyScreen, handlePrecipitationDailyTouch, nullptr, refreshPrecipitationDailyResults, true },
    /* SCREEN_PRECIPITATION_HISTORY */ { drawPrecipitationHistoryScreen, handlePrecipitationHistoryTouch, nullptr, refreshPrecipitationHistoryResults, true },
    /* SCREEN_BAROMETER    */ { drawBarometerScreen, handleBarometerTouch, nullptr,                   refreshBarometerResults, true },
    /* SCREEN_BAROMETER_HISTORY */ { drawBarometerHistoryScreen, handleBarometerHistoryTouch, nullptr, refreshBarometerHistoryResults, true },
    /* SCREEN_BAROMETER_TREND */ { drawBarometerTrendScreen, handleBarometerTrendTouch, nullptr, refreshBarometerTrendResults, true },
    /* SCREEN_BAROMETER_FORECAST_TREND */ { drawBarometerForecastTrendScreen, handleBarometerForecastTrendTouch, nullptr, refreshBarometerForecastTrendResults, true },
    /* SCREEN_WIND         */ { drawWindScreen, handleWindTouch, nullptr,                             refreshWindResults, true },
    /* SCREEN_WIND_HISTORY */ { drawWindHistoryScreen, handleWindHistoryTouch, nullptr, refreshWindHistoryResults, true },
    /* SCREEN_WIND_DAILY */ { drawWindDailyScreen, handleWindDailyTouch, nullptr, refreshWindDailyResults, true },
    /* SCREEN_WIND_DIRECTION */ { drawWindDirectionScreen, handleWindDirectionTouch, nullptr, refreshWindDirectionResults, true },
    /* SCREEN_CLOUDS       */ { drawCloudsScreen, handleCloudsTouch, nullptr, refreshCloudsResults, true },
    /* SCREEN_CLOUD_LEVELS */ { drawCloudLevelsScreen, handleCloudLevelsTouch, nullptr, refreshCloudLevelsResults, true },
    /* SCREEN_TEMPERATURES */ { drawTemperaturesScreen, handleTemperaturesTouch, nullptr,               refreshTemperaturesResults, true },
    /* SCREEN_TEMPERATURE_HISTORY */ { drawTemperatureHistoryScreen, handleTemperatureHistoryTouch, nullptr, refreshTemperatureHistoryResults, true },
    /* SCREEN_TEMPERATURE_DAILY */ { drawTemperatureDailyScreen, handleTemperatureDailyTouch, nullptr, refreshTemperatureDailyResults, true },
    /* SCREEN_TEMPERATURE_HOURLY */ { drawTemperatureHourlyScreen, handleTemperatureHourlyTouch, nullptr, refreshTemperatureHourlyResults, true },
    /* SCREEN_ASTRONOMICAL */ { drawAstronomicalScreen, handleAstronomicalTouch, nullptr,               refreshAstronomicalResults, true },
    /* SCREEN_AQI         */ { drawAqiScreen, handleAqiTouch, nullptr, refreshAqiResults, true },
    /* SCREEN_ALERTS      */ { drawAlertsScreen,     handleAlertsTouch,     nullptr,                  refreshAlertsResults,   true  },
    /* SCREEN_ALERT_DETAILS */ { drawAlertsScreen,   handleAlertsTouch,     nullptr,                  refreshAlertsResults,   true  },
    /* SCREEN_FULL_ALERT  */ { drawAlertsScreen,     handleAlertsTouch,     nullptr,                  refreshAlertsResults,   true  },
    /* SCREEN_WIFI_STATUS */ { drawWifiStatusScreen, handleWifiStatusTouch, refreshWifiStatusResults, nullptr,                true  },
    /* SCREEN_WIFI_SETUP  */ { drawWifiSetupScreen, handleWifiSetupTouch, nullptr, nullptr, true },
    /* SCREEN_SYSTEM      */ { drawSystemScreen,     handleSystemTouch,     nullptr,                  nullptr,                true  },
    /* SCREEN_TOOLS       */ { drawToolsScreen,      handleToolsTouch,      refreshToolsResults,      nullptr,                true  },
    /* SCREEN_BATTERY     */ { drawBatteryScreen,    handleBatteryTouch,    nullptr,                  nullptr,                true  },
    /* SCREEN_TOUCH_CALIBRATION */ { drawTouchCalibrationScreen, handleTouchCalibrationTouch, nullptr, nullptr,       false },
    /* SCREEN_HUMIDITY    */ { drawHumidityScreen, handleHumidityTouch, nullptr, refreshHumidityResults, true },
    /* SCREEN_HUMIDITY_HOURLY */ { drawHumidityHourlyScreen, handleHumidityHourlyTouch, nullptr, refreshHumidityHourlyResults, true },
    /* SCREEN_RANDOM_FACTS */ { drawRandomFactsScreen, handleRandomFactsTouch, nullptr, refreshRandomFactsResults, true },
    /* SCREEN_LOCAL_TEMPERATURE */ { drawLocalTemperatureScreen, handleLocalTemperatureTouch, nullptr, refreshLocalTemperatureResults, true },
};

static_assert(sizeof(screens) / sizeof(screens[0]) == SCREEN_COUNT,
              "screens[] must have one entry per Screen");

static bool screenPollPending = true;

// History charts poll every interval because their data is outside the feed cache.
static bool isHistoryChartScreen(Screen screen)
{
    return screen == SCREEN_TEMPERATURE_HISTORY ||
        screen == SCREEN_TEMPERATURE_DAILY ||
        screen == SCREEN_TEMPERATURE_HOURLY ||
        screen == SCREEN_HUMIDITY_HOURLY ||
        screen == SCREEN_BAROMETER_HISTORY ||
        screen == SCREEN_BAROMETER_TREND ||
        screen == SCREEN_BAROMETER_FORECAST_TREND ||
        screen == SCREEN_CLOUDS ||
        screen == SCREEN_CLOUD_LEVELS ||
        screen == SCREEN_DEGREE_DAYS ||
        screen == SCREEN_PRECIPITATION_DAILY ||
        screen == SCREEN_WIND_HISTORY ||
        screen == SCREEN_WIND_DAILY;
}

// Screens whose data comes from timestamped history poll every interval too.
static bool pollsEveryInterval(Screen screen)
{
    return isHistoryChartScreen(screen) || screen == SCREEN_WIND_DIRECTION ||
        screen == SCREEN_PRECIPITATION_HISTORY ||
        screen == SCREEN_CONDITIONS_CHART || screen == SCREEN_LOCAL_TEMPERATURE;
}

void drawCurrentScreen()
{
    if (screenHelpVisible())
    {
        if (screenHelpScreen() == state.currentScreen)
            return;
        dismissScreenHelp();
    }
    if (state.currentScreen != SCREEN_WIFI_SETUP)
        leaveWifiSetupScreen();
    const uint32_t startedAt = millis();
    char diagnosticContext[24];
    snprintf(diagnosticContext, sizeof(diagnosticContext), "screen-%u",
             static_cast<unsigned>(state.currentScreen));
    logMemoryDiagnostic(diagnosticContext, "draw-start", startedAt);
    if (!isHistoryChartScreen(state.currentScreen))
        leaveHistoryChartPage();
    if (state.currentScreen != SCREEN_WIND_DIRECTION)
        leaveWindDirectionScreen();
    screenPollPending = true;
    screens[state.currentScreen].draw();
    logMemoryDiagnostic(diagnosticContext, "draw-end", startedAt);
}

void refreshCurrentScreenResults()
{
    screenPollPending = true;
    if (screenHelpVisible())
        return;
    const ScreenDef &screen = screens[state.currentScreen];

    if (screen.refreshResults)
        screen.refreshResults();
}

static void updateAlertIndicator()
{
    String value;
    const bool active =
        adafruitIOManager.getFeedValue("alerts.nbr-alerts", value) && value.toInt() > 0;
    if (active == headerAlertActive)
        return;

    headerAlertActive = active;
    // Calibration draws its own targets; its next title bar picks up the state.
    if (state.currentScreen != SCREEN_TOUCH_CALIBRATION)
        drawAlertIndicator();
}

static void pollCurrentScreen()
{
    static unsigned long lastPoll = 0;
    if (millis() - lastPoll < SCREEN_POLL_INTERVAL_MS)
        return;
    lastPoll = millis();
    if (screenHelpVisible())
    {
        updateAlertIndicator();
        return;
    }

    // Sensor readings and fact rotation change independently of the feed cache.
    if (state.currentScreen == SCREEN_HOME)
    {
        refreshHomeTemperature();
        refreshHomeFact();
    }
    else if (state.currentScreen == SCREEN_TOOLS)
        refreshToolsTemperature();

    static uint32_t lastRevision = 0;
    const uint32_t revision = adafruitIOManager.getCacheRevision();
    if (!screenPollPending && revision == lastRevision &&
        !pollsEveryInterval(state.currentScreen))
        return;
    // Capture before polling so a concurrent cache update is checked next time.
    lastRevision = revision;
    screenPollPending = false;

    updateAlertIndicator();

    const ScreenDef &screen = screens[state.currentScreen];
    if (screen.poll)
        screen.poll();
}

void colorTest()
{
    gfx->fillRect(0,   0, 80, 80, CYD_BLACK);
    gfx->fillRect(80,  0, 80, 80, CYD_WHITE);
    gfx->fillRect(160, 0, 80, 80, CYD_RED);
    gfx->fillRect(240, 0, 80, 80, CYD_GREEN);

    gfx->fillRect(0,   80, 80, 80, CYD_BLUE);
    gfx->fillRect(80,  80, 80, 80, CYD_YELLOW);
    gfx->fillRect(160, 80, 80, 80, CYD_CYAN);
    gfx->fillRect(240, 80, 80, 80, CYD_MAGENTA);
}

static void handleTouch(int x, int y)
{
    const bool helpWasVisible = screenHelpVisible();
    const bool handled = handleScreenHelpTouch(state.currentScreen, x, y);
    if (helpWasVisible && !screenHelpVisible())
    {
        ScreenRepaintScope repaint;
        drawCurrentScreen();
    }
    if (handled)
        return;
    const ScreenDef &screen = screens[state.currentScreen];

    // Home button (present on every screen except Home)
    if (screen.hasHomeButton && navPressed5(x, y))
    {
        enterHomeScreen();
        return;
    }

    screen.handleTouch(x, y);
}
static void logTouchPosition(const char *phase, int x, int y)
{
    if (state.currentScreen == SCREEN_WIFI_SETUP)
        return;
    Serial.printf("%s: %d,%d", phase, x, y);
    const int navPositions[] = {NAV_X1, NAV_X2, NAV_X3, NAV_X4, NAV_X5};
    int navSlot = 0;
    for (int i = 0; i < NAV_BUTTONS; ++i)
    {
        if (touchInRect(x, y, navPositions[i], NAV_Y, NAV_WIDTH, NAV_HEIGHT))
        {
            navSlot = i + 1;
            break;
        }
    }
    Serial.print(" | Bottom slot: ");
    if (navSlot == 0)
        Serial.println("none");
    else
        Serial.println(navSlot);
}

void loop()
{
    temperatureSensorUpdate();
    int x, y;
    static bool touchArmed = true;
    static unsigned long lastTouchMs = 0;
    static bool calibrationCapture = false;
    static TouchPressSettler touchPressSettler;
#if CYD_TOUCH_DIAGNOSTICS
    static unsigned long diagnosticStartMs = 0;
    static int diagnosticInitialX = 0;
    static int diagnosticInitialY = 0;
    static uint8_t diagnosticStep = 0;
#endif

    const uint32_t batteryNow = millis();
    const bool historyDue = batteryHistory.due(batteryNow);
    if (historyDue || batteryMonitor.due(batteryNow))
    {
        const BatteryStatus previousStatus = batteryMonitor.status();
        const uint32_t millivolts = batteryVoltageMillivolts();
        batteryMonitor.record(batteryNow, millivolts);
        if (previousStatus != BatteryStatus::Critical &&
            batteryMonitor.status() == BatteryStatus::Critical)
            Serial.println("Battery: critical voltage; shutdown warning (no automatic shutdown).");
        if (historyDue)
        {
            batteryHistory.record(batteryNow, static_cast<uint16_t>(millivolts));
            if (state.currentScreen == SCREEN_BATTERY)
                drawCurrentScreen();
        }
    }
    static uint16_t renderedBatteryColor = COLOR_HEADER_BG;
    const uint16_t batteryColor = batteryIndicatorColor(batteryNow);
    if (batteryColor != renderedBatteryColor)
    {
        renderedBatteryColor = batteryColor;
        drawBatteryIndicator(batteryNow);
    }

    maintainWiFi();
    if (state.currentScreen == SCREEN_WIFI_SETUP)
        updateWifiSetupScreen();
    soundUpdate();
    updateBackgroundJobs();

    static int lastMinute = -1;

    struct tm timeinfo;

    // Zero timeout: don't stall the UI when the clock was never set
    if (getLocalTime(&timeinfo, 0))
    {
        if (timeinfo.tm_min != lastMinute)
        {
            drawClock();
            if (state.currentScreen == SCREEN_HOME && !screenHelpVisible())
                refreshHomeTime();

            lastMinute = timeinfo.tm_min;
        }
    }

    pollCurrentScreen();

    ledUpdateStatus(millis(), WiFi.status() == WL_CONNECTED,
                    batteryMonitor.status(), headerAlertActive);

    if (getTouch(x, y))
    {
        lastTouchMs = millis();
        lastTouchActivityMs = lastTouchMs;

#if CYD_TOUCH_DIAGNOSTICS
        const unsigned long heldMs = lastTouchMs - diagnosticStartMs;
        if (state.currentScreen != SCREEN_WIFI_SETUP && diagnosticStep != 0 &&
            heldMs >= (diagnosticStep == 1 ? 100UL : 250UL))
        {
            Serial.printf("Touch held %lu ms: initial %d,%d; now %d,%d; delta %d,%d\n",
                          heldMs, diagnosticInitialX, diagnosticInitialY,
                          x, y, x - diagnosticInitialX, y - diagnosticInitialY);
            diagnosticStep = diagnosticStep == 1 ? 2 : 0;
        }
#endif

        if (backlightSleeping)
        {
            backlightOn();
            ledSetEnabled(true);
            backlightSleeping = false;
            // Consume the entire wake press, including a held finger.
            touchArmed = false;
        }
        else if (calibrationCapture)
        {
            sampleTouchCalibrationCapture();
        }
        else if (touchPressSettler.update(true, lastTouchMs))
        {
            logTouchPosition("Touch accepted", x, y);
            handleTouch(x, y);
        }
        // Start once per press; normal actions wait for settled coordinates.
        else if (touchArmed)
        {
            touchArmed = false;

            logTouchPosition("Touch", x, y);

            if (state.currentScreen == SCREEN_TOUCH_CALIBRATION &&
                touchCalibrationAwaitingTarget())
            {
                calibrationCapture = true;
                beginTouchCalibrationCapture();
            }
            else
            {
#if CYD_TOUCH_DIAGNOSTICS
                if (state.currentScreen != SCREEN_WIFI_SETUP)
                {
                    diagnosticStartMs = lastTouchMs;
                    diagnosticInitialX = x;
                    diagnosticInitialY = y;
                    diagnosticStep = 1;
                }
                else
                    diagnosticStep = 0;
#endif
                touchPressSettler.begin(lastTouchMs);
            }
        }
    }
    else
    {
#if CYD_TOUCH_DIAGNOSTICS
        diagnosticStep = 0;
#endif
        const unsigned long now = millis();
        touchPressSettler.update(false, now);
        if (!touchArmed && now - lastTouchMs > TOUCH_RELEASE_MS)
        {
            touchArmed = true;
            if (calibrationCapture)
            {
                calibrationCapture = false;
                finishTouchCalibrationCapture(lastTouchMs);
            }
        }

        if (!backlightSleeping &&
            now - lastTouchActivityMs >= BACKLIGHT_IDLE_TIMEOUT_MS)
        {
            backlightOff();
            ledSetEnabled(false);
            backlightSleeping = true;
        }
    }
}
