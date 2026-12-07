#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "adafruitio/random_facts.h"
#include "screens/weather_descriptor.h"
#include "widgets/thermometer_widget.h"

#include <Fonts/FreeSans18pt7b.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

static const int HOME_CONTENT_LEFT = 6;
static const int HOME_TEXT_WIDTH = SCREEN_WIDTH * 2 / 3;
static const int HOME_TIME_TOP = HEADER_HEIGHT + 6;
static const int HOME_TIME_BOTTOM = HOME_TIME_TOP + 60;
static const int HOME_TEMPERATURE_TOP = HOME_TIME_BOTTOM;
static const int HOME_TEMPERATURE_BOTTOM = HOME_TEMPERATURE_TOP + 60;
static const int HOME_FACT_ROWS = 3;
static const int HOME_FACT_TOP = NAV_Y - HOME_FACT_ROWS * 9 - 2;
static const uint32_t HOME_FACT_INTERVAL_MS = 5UL * 60UL * 1000UL;

// Alerts take precedence over the weather word in this shared area.
static const int HOME_ALERT_AREA_TOP = HOME_TEMPERATURE_BOTTOM;
static const int HOME_ALERT_AREA_BOTTOM = HOME_ALERT_AREA_TOP + 44;
static const int HOME_ALERT_BUTTON_W = 200;
static const int HOME_ALERT_BUTTON_H = 36;
static const int HOME_ALERT_BUTTON_X = HOME_CONTENT_LEFT;
static const int HOME_ALERT_BUTTON_Y =
    (HOME_ALERT_AREA_TOP + HOME_ALERT_AREA_BOTTOM - HOME_ALERT_BUTTON_H) / 2;

static String lastRenderedTemperature;
static String lastRenderedWeather;
static long renderedAlertCount = -1;
static bool invalidPressureLogged = false;
static String homeFact;
static uint32_t factSelectedAt = 0;
static uint32_t factAttemptRevision = 0;
static bool factAttempted = false;
static String renderedThermometerTemperature;
static String renderedThermometerApparent;
static bool forceThermometerRender = true;

static void refreshHomeThermometer()
{
    String temperature;
    String apparent;
    adafruitIOManager.getFeedValue("feed-avg", temperature);
    adafruitIOManager.getFeedValue("currenttemperatureapparent", apparent);
    temperature.trim();
    apparent.trim();
    if (!forceThermometerRender &&
        temperature == renderedThermometerTemperature &&
        apparent == renderedThermometerApparent)
        return;

    ThermometerWidgetOptions options;
    options.x = HOME_TEXT_WIDTH;
    options.width = SCREEN_WIDTH - HOME_TEXT_WIDTH;
    options.minimumTemperature = 10.0f;
    options.maximumTemperature = 100.0f;
    options.showCelsiusScale = true;
    options.backgroundColor = COLOR_BACKGROUND;
    if (parseTemperatureFeedValue(temperature, options.temperature))
    {
        options.hasApparentTemperature =
            parseTemperatureFeedValue(apparent, options.apparentTemperature);
        if (!drawThermometerWidget(options))
            return;
    }
    else
    {
        gfx->fillRect(options.x, options.y, options.width, options.height,
                      options.backgroundColor);
        drawButton(options.x + 4, HEADER_HEIGHT + 60, options.width - 8, 36,
                   "-- F", options.backgroundColor, COLOR_TEXT);
    }
    renderedThermometerTemperature = std::move(temperature);
    renderedThermometerApparent = std::move(apparent);
    forceThermometerRender = false;
}

static void drawHomeFact()
{
    gfx->fillRect(0, HOME_FACT_TOP, HOME_TEXT_WIDTH, NAV_Y - 2 - HOME_FACT_TOP,
                  COLOR_BACKGROUND);
    gfx->setFont(nullptr);
    gfx->setTextSize(FONT_SMALL);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setTextWrap(false);

    // The built-in small font advances six pixels and is eight pixels high.
    static const size_t columns = (HOME_TEXT_WIDTH - 12) / 6;
    const char *remaining = homeFact.c_str();
    for (int row = 0; row < HOME_FACT_ROWS && *remaining; ++row)
    {
        while (*remaining && isspace(static_cast<unsigned char>(*remaining)))
            ++remaining;
        size_t length = strlen(remaining);
        if (length > columns)
        {
            length = columns;
            if (row < HOME_FACT_ROWS - 1)
            {
                size_t split = length;
                while (split > 0 &&
                       !isspace(static_cast<unsigned char>(remaining[split])))
                    --split;
                if (split > 0)
                    length = split;
            }
        }
        char line[columns + 1];
        memcpy(line, remaining, length);
        line[length] = '\0';
        remaining += length;
        for (size_t i = 0; i < length; ++i)
            if (isspace(static_cast<unsigned char>(line[i])))
                line[i] = ' ';
        while (length > 0 && line[length - 1] == ' ')
            line[--length] = '\0';
        while (*remaining && isspace(static_cast<unsigned char>(*remaining)))
            ++remaining;
        if (row == HOME_FACT_ROWS - 1 && *remaining)
        {
            if (length > columns - 3)
                length = columns - 3;
            memcpy(line + length, "...", 3);
            length += 3;
            line[length] = '\0';
        }
        gfx->setCursor(HOME_CONTENT_LEFT, HOME_FACT_TOP + row * 9);
        gfx->print(line);
    }
    gfx->setTextWrap(true);
    setDefaultFont();
    gfx->setTextSize(FONT_NORMAL);
}

void refreshHomeFact()
{
    const uint32_t now = millis();
    const uint32_t revision = adafruitIOManager.getCacheRevision();
    if (!homeFact.isEmpty() && now - factSelectedAt < HOME_FACT_INTERVAL_MS)
        return;
    if (factAttempted && revision == factAttemptRevision &&
        now - factSelectedAt < HOME_FACT_INTERVAL_MS)
        return;

    factAttempted = true;
    factAttemptRevision = revision;
    factSelectedAt = now;
    String text;
    if (!chooseRandomFact(text))
        return;
    if (text != homeFact)
    {
        homeFact = std::move(text);
        drawHomeFact();
    }
}

void refreshHomeTime()
{
    gfx->fillRect(
        0,
        HOME_TIME_TOP,
        HOME_TEXT_WIDTH,
        HOME_TIME_BOTTOM - HOME_TIME_TOP,
        COLOR_BACKGROUND);

    const char *time = currentTimeString();
    if (time[0] == '0')
        ++time;
    gfx->setFont(FONT_EXTRA_LARGE);
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);

    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(time, 0, 0, &x1, &y1, &width, &height);
    gfx->setCursor(
        HOME_CONTENT_LEFT - x1,
        HOME_TIME_TOP - y1);
    gfx->print(time);

    setDefaultFont();
    gfx->setTextSize(2);
}

void refreshHomeTemperature()
{
    String feedValue;
    String temperature = "-- F";
    if (adafruitIOManager.getFeedValue("feed-avg", feedValue))
    {
        temperature = String(static_cast<long>(lroundf(feedValue.toFloat())));
        temperature += " F";
    }

    if (temperature == lastRenderedTemperature)
        return;
    lastRenderedTemperature = temperature;

    gfx->fillRect(
        0,
        HOME_TEMPERATURE_TOP,
        HOME_TEXT_WIDTH,
        HOME_TEMPERATURE_BOTTOM - HOME_TEMPERATURE_TOP,
        COLOR_BACKGROUND);

    gfx->setFont(FONT_EXTRA_LARGE);
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);

    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(
        temperature.c_str(), 0, 0, &x1, &y1, &width, &height);
    gfx->setCursor(
        HOME_CONTENT_LEFT - x1,
        HOME_TEMPERATURE_TOP - y1);
    gfx->print(temperature);

    setDefaultFont();
    gfx->setTextSize(2);
}

static long readAlertCount()
{
    String value;
    if (!adafruitIOManager.getFeedValue("alerts.nbr-alerts", value))
        return 0;
    const long count = value.toInt();
    return count > 0 ? count : 0;
}

static bool readHomePressure(const char *feedKey, float &pressure)
{
    String value;
    if (!adafruitIOManager.getFeedValue(feedKey, value))
        return false;

    char *end = nullptr;
    pressure = strtof(value.c_str(), &end);
    const bool parsed = end != value.c_str();
    while (*end && isspace(static_cast<unsigned char>(*end)))
        ++end;
    if (!parsed || *end || !validWeatherPressure(pressure))
    {
        if (!invalidPressureLogged)
            Serial.printf("Home: invalid pressure in feed '%s'; weather unavailable.\n", feedKey);
        invalidPressureLogged = true;
        return false;
    }
    return true;
}

static const char *readHomeWeather()
{
    float pressure;
    float forecastPressure;
    if (!readHomePressure("currentpressure", pressure) ||
        !readHomePressure("hours24pressure", forecastPressure))
        return "--";

    invalidPressureLogged = false;
    return weatherDescriptor(pressure, forecastPressure);
}

static void refreshHomeWeather()
{
    const long count = readAlertCount();
    const String weather = count > 0 ? "" : readHomeWeather();
    if (count == renderedAlertCount && weather == lastRenderedWeather)
        return;
    renderedAlertCount = count;
    lastRenderedWeather = weather;

    gfx->fillRect(
        0,
        HOME_ALERT_AREA_TOP,
        HOME_TEXT_WIDTH,
        HOME_ALERT_AREA_BOTTOM - HOME_ALERT_AREA_TOP,
        COLOR_BACKGROUND);

    if (count > 0)
    {
        char label[24];
        snprintf(label, sizeof(label), "%ld Active Alert%s",
                 count, count == 1 ? "" : "s");
        drawButton(
            HOME_ALERT_BUTTON_X,
            HOME_ALERT_BUTTON_Y,
            HOME_ALERT_BUTTON_W,
            HOME_ALERT_BUTTON_H,
            label,
            CYD_RED,
            CYD_WHITE);
    }
    else
    {
        gfx->setFont(FONT_SANS_LARGE);
        gfx->setTextSize(1);
        gfx->setTextColor(CYD_CYAN);
        int16_t x1, y1;
        uint16_t width, height;
        gfx->getTextBounds(weather.c_str(), 0, 0, &x1, &y1, &width, &height);
        gfx->setCursor(
            HOME_CONTENT_LEFT - x1,
            HOME_ALERT_AREA_TOP - y1);
        gfx->print(weather);
    }

    setDefaultFont();
    gfx->setTextSize(2);
}

void refreshHomeScreen()
{
    refreshHomeTemperature();
    refreshHomeWeather();
    refreshHomeThermometer();
}

void drawHomeScreen()
{
    clearScreen(COLOR_BACKGROUND);
    lastRenderedTemperature = "";
    lastRenderedWeather = "";
    renderedAlertCount = -1;
    invalidPressureLogged = false;
    homeFact = "";
    factAttempted = false;
    factSelectedAt = millis();
    forceThermometerRender = true;

    titleBar(
        "Home",
        COLOR_HEADER_BG,
        COLOR_HEADER_TEXT);

    const char *activeFeeds[] = {
        "feed-avg", "currentpressure", "hours24pressure",
        "currenttemperatureapparent",
    };
    if (!adafruitIOManager.setActiveFeeds(
            activeFeeds, sizeof(activeFeeds) / sizeof(activeFeeds[0])))
        Serial.println("Home: could not activate its Adafruit IO feeds.");

    refreshHomeTemperature();
    refreshHomeTime();
    refreshHomeWeather();
    refreshHomeFact();
    refreshHomeThermometer();

    drawNav1("Now");
    drawNav2("Forecast");
    drawNav4("Details");
    drawNav5("System");
}

void enterHomeScreen()
{
    state.currentScreen = SCREEN_HOME;
    drawCurrentScreen();
}

void handleHomeTouch(int x, int y)
{
    if (renderedAlertCount > 0 &&
        buttonPressed(x, y, HOME_ALERT_BUTTON_X, HOME_ALERT_BUTTON_Y,
                    HOME_ALERT_BUTTON_W, HOME_ALERT_BUTTON_H))
    {
        enterAlertsScreen();
        return;
    }

    if (navPressed1(x, y))
    {
        enterSnapshotScreen();
        return;
    }

    if (navPressed2(x, y))
    {
        enterForecastScreen();
        return;
    }

    if (navPressed4(x, y))
    {
        enterDetailsScreen();
        return;
    }

    // System button
    if (navPressed5(x, y))
    {
        adafruitIOManager.setActiveFeeds(nullptr, 0);
        enterSystemScreen();
    }
}
