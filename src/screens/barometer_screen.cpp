#include "app.h"

#include <ctype.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <stdlib.h>

#include "adafruitio/adafruitio_manager.h"
#include "screens/multi_column_table.h"
#include "screens/weather_descriptor.h"
#include "screens/weather_page_values.h"

static const int BAROMETER_COLUMN_X[3] = {
    MULTI_TABLE_FIRST_COLUMN, SCREEN_WIDTH / 3 + MULTI_TABLE_COLUMN_SHIFT,
    SCREEN_WIDTH * 2 / 3 + MULTI_TABLE_COLUMN_SHIFT
};

struct BarometerRow
{
    const char *time;
};

static const BarometerRow BAROMETER_ROWS[] = {
    {"Current"}, {"1 Hour"}, {"2 Hours"}, {"6 Hours"}, {"12 Hours"}, {"24 Hours"},
};

static const size_t BAROMETER_ROW_COUNT =
    sizeof(BAROMETER_ROWS) / sizeof(BAROMETER_ROWS[0]);
static String renderedBarometerValues[BAROMETER_ROW_COUNT][2];
static bool forceBarometerRender = true;
static const char *const BAROMETER_FEEDS[] = {
    "pages.p04-baro", "currentpressure", "hours24pressure",
};
static String lastBarometerPayload;
static String renderedBarometerWeather;
static bool invalidWeatherPressureLogged = false;

static bool readBarometerPressure(const char *feedKey, float &pressure)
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
        if (!invalidWeatherPressureLogged)
            Serial.printf("Barometer: invalid pressure in feed '%s'; weather unavailable.\n",
                          feedKey);
        invalidWeatherPressureLogged = true;
        return false;
    }
    return true;
}

static void refreshBarometerWeather()
{
    float pressure = -1;
    float forecastPressure = -1;
    const bool pressureAvailable = readBarometerPressure("currentpressure", pressure);
    const bool forecastAvailable = readBarometerPressure("hours24pressure", forecastPressure);
    if (pressureAvailable && forecastAvailable)
        invalidWeatherPressureLogged = false;

    const String weather = pressureAvailable && forecastAvailable
        ? weatherDescriptor(pressure, forecastPressure) : "--";
    if (!forceBarometerRender && weather == renderedBarometerWeather)
        return;

    const int lastRowBaseline = MULTI_TABLE_HEADER_BASELINE +
        static_cast<int>(BAROMETER_ROW_COUNT) * MULTI_TABLE_ROW_SPACING;
    const int weatherTop = lastRowBaseline + 2 * MULTI_TABLE_ROW_SPACING;
    gfx->fillRect(MULTI_TABLE_LEFT, weatherTop - 5,
                  MULTI_TABLE_RIGHT - MULTI_TABLE_LEFT, 64, COLOR_PANEL_FILL);
    gfx->setFont(FONT_SANS_LARGE);
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_CYAN);
    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(weather.c_str(), 0, 0, &x1, &y1, &width, &height);
    gfx->setCursor(BAROMETER_COLUMN_X[0] - x1, weatherTop - y1);
    gfx->print(weather);
    renderedBarometerWeather = weather;
}

void refreshBarometerResults()
{
    BarometerPageValues pageValues;
    String payload;
    const bool available = adafruitIOManager.getFeedValue(BAROMETER_FEEDS[0], payload);
    const char *error = available
        ? parseBarometerPageValues(payload.c_str(), pageValues) : nullptr;
    if (error && (forceBarometerRender || payload != lastBarometerPayload))
        Serial.printf("Barometer: invalid %s: %s.\n", BAROMETER_FEEDS[0], error);
    lastBarometerPayload = payload;
    gfx->setFont(FONT_MONO_SMALL);
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setTextWrap(false);

    const bool forceRender = forceBarometerRender;
    for (size_t row = 0; row < BAROMETER_ROW_COUNT; ++row)
    {
        const String pressure = available && !error
            ? String(pageValues[row * 2].data()) : String("--");
        String trend = available && !error
            ? String(pageValues[row * 2 + 1].data()) : String("--");
        if (trend.isEmpty())
            trend = "--";
        if (!forceBarometerRender &&
            pressure == renderedBarometerValues[row][0] &&
            trend == renderedBarometerValues[row][1])
            continue;

        const int baseline = MULTI_TABLE_HEADER_BASELINE +
            static_cast<int>(row + 1) * MULTI_TABLE_ROW_SPACING;
        clearMultiColumnRow(baseline);
        drawBoundedTableText(BAROMETER_ROWS[row].time, BAROMETER_COLUMN_X[0],
                             baseline, BAROMETER_COLUMN_X[1]);
        drawBoundedTableText(pressure.c_str(), BAROMETER_COLUMN_X[1],
                             baseline, BAROMETER_COLUMN_X[2]);
        drawBoundedTableText(trend.c_str(), BAROMETER_COLUMN_X[2], baseline, MULTI_TABLE_RIGHT);

        renderedBarometerValues[row][0] = pressure;
        renderedBarometerValues[row][1] = trend;
    }

    forceBarometerRender = forceRender;
    refreshBarometerWeather();
    forceBarometerRender = false;
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);
}

void drawBarometerScreen()
{
    if (!adafruitIOManager.setActiveFeeds(
            BAROMETER_FEEDS, sizeof(BAROMETER_FEEDS) / sizeof(BAROMETER_FEEDS[0])))
        Serial.println("Barometer: could not activate its feeds.");

    clearScreen(COLOR_BACKGROUND);
    titleBar("Barometer");
    drawContentPanel();
    gfx->setFont(FONT_MONO_SMALL);
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_CYAN);
    const char *const headers[] = {"Time", "Pressure", "Trend"};
    for (size_t column = 0; column < 3; ++column)
    {
        gfx->setCursor(BAROMETER_COLUMN_X[column], MULTI_TABLE_HEADER_BASELINE);
        gfx->print(headers[column]);
    }

    forceBarometerRender = true;
    refreshBarometerResults();
    drawNav1("Back");
    drawNav2("Trend");
    drawNav3("Forecast");
    drawNav4("History");
    drawNav5("Home");
}

void enterBarometerScreen()
{
    state.currentScreen = SCREEN_BAROMETER;
    drawCurrentScreen();
}

void handleBarometerTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterDetailsScreen();
    else if (navPressed2(x, y))
        enterBarometerTrendScreen();
    else if (navPressed3(x, y))
        enterBarometerForecastTrendScreen();
    else if (navPressed4(x, y))
        enterBarometerHistoryScreen();
}
