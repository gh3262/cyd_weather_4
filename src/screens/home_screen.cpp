#include "app.h"
#include "screen_repaint.h"
#include "adafruitio/adafruitio_manager.h"
#include "adafruitio/random_facts.h"
#include "screens/weather_descriptor.h"
#include "screens/weather_outlook_data.h"
#include "widgets/thermometer_widget.h"
#include "widgets/wind_widget.h"
#include "widgets/barometer_widget.h"
#include "screens/wind_direction_stats.h"
#include "temperature_sensor.h"

#include <Fonts/FreeSans18pt7b.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

static const int HOME_PANEL_X = 5;
static const int HOME_PANEL_Y = HEADER_HEIGHT + 5;
static const int HOME_PANEL_WIDTH = SCREEN_WIDTH - 10;
static const int HOME_PANEL_HEIGHT = NAV_Y - 5 - HOME_PANEL_Y;
static const int HOME_PANEL_RADIUS = 8;
static const int HOME_CONTENT_LEFT = 16;
static const int HOME_FACT_LEFT = HOME_PANEL_X + HOME_PANEL_RADIUS;
// Widening the left area 20 px shifts the centered thermometer 10 px right.
static const int HOME_TEXT_WIDTH = SCREEN_WIDTH * 2 / 3 + 20;
static const int HOME_FACT_RIGHT = HOME_TEXT_WIDTH + 20;
static const int HOME_WIND_CENTER_X = HOME_TEXT_WIDTH - 44;
static const int HOME_WIND_X = HOME_WIND_CENTER_X - WIND_WIDGET_BACKGROUND_DIAMETER / 2;
static const int HOME_WIND_Y = HEADER_HEIGHT + 15;
static const int HOME_BAROMETER_Y =
    HOME_WIND_Y + WIND_WIDGET_BACKGROUND_DIAMETER + 1 + 8;
static const int HOME_THERMOMETER_X =
    HOME_WIND_X + WIND_WIDGET_BACKGROUND_DIAMETER + 1;
static const int HOME_THERMOMETER_INSET =
    SCREEN_WIDTH - (HOME_PANEL_X + HOME_PANEL_WIDTH - HOME_PANEL_RADIUS);
static const int HOME_THERMOMETER_LEFT = HOME_THERMOMETER_X + HOME_THERMOMETER_INSET;
static const int HOME_THERMOMETER_TOP = HEADER_HEIGHT + 10;
static const int HOME_THERMOMETER_WIDTH =
    SCREEN_WIDTH - HOME_THERMOMETER_X - 2 * HOME_THERMOMETER_INSET;
static const int HOME_THERMOMETER_HEIGHT = NAV_Y - HEADER_HEIGHT - 20;
static const int HOME_TIME_TOP = HEADER_HEIGHT + 16;
static const int HOME_TIME_BOTTOM = HEADER_HEIGHT + 66;
static const int HOME_TEMPERATURE_TOP = HOME_TIME_BOTTOM;
static const int HOME_TEMPERATURE_BOTTOM = HOME_TEMPERATURE_TOP + 60;
static const int HOME_FACT_ROWS = 3;
static const int HOME_FACT_TOP = NAV_Y - 11 - HOME_FACT_ROWS * 9;
static const uint32_t HOME_FACT_INTERVAL_MS = 5UL * 60UL * 1000UL;

// Alerts take precedence over the weather word in this shared area.
static const int HOME_ALERT_AREA_TOP = HOME_TEMPERATURE_BOTTOM - 10;
static const int HOME_WEATHER_TOP = HOME_ALERT_AREA_TOP - 5;
static const int HOME_ALERT_AREA_BOTTOM = HOME_ALERT_AREA_TOP + 31;
static const int HOME_OUTLOOK_X = HOME_FACT_LEFT;
static const int HOME_OUTLOOK_Y = HOME_ALERT_AREA_BOTTOM + 3;
static const int HOME_OUTLOOK_WIDTH = HOME_WIND_X - HOME_OUTLOOK_X - 5;
static const int HOME_OUTLOOK_HEIGHT = 50;
static const char *const HOME_OUTLOOK_FEED = "pages4.om-weatherdesc4home";
static const int HOME_ALERT_BUTTON_W = 200;
static const int HOME_ALERT_BUTTON_H = 30;
static const int HOME_ALERT_BUTTON_X = HOME_CONTENT_LEFT - 5;
static const int HOME_ALERT_BUTTON_Y =
    (HOME_ALERT_AREA_TOP + HOME_ALERT_AREA_BOTTOM - HOME_ALERT_BUTTON_H) / 2;

static String lastRenderedTemperature;
static String lastRenderedSensorTemperature;
static int sensorTouchX, sensorTouchY, sensorTouchWidth, sensorTouchHeight;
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
static String renderedWindSpeed;
static String renderedWindDirection;
static bool forceWindRender = true;
static String renderedBarometerPressure;
static String renderedBarometerTrend;
static bool forceBarometerRender = true;
static String renderedOutlookPayload;
static bool renderedOutlookAvailable = false;
static bool forceOutlookRender = true;

static void drawHomeOutlookLine(const char *source, uint16_t color, int row)
{
    static const size_t columns = (HOME_OUTLOOK_WIDTH - 12) / 6;
    char text[columns + 1];
    size_t length = 0;
    bool truncated = false;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(source); *p; ++p)
    {
        if (*p < 0x20 || *p >= 0x7f)
            continue;
        if (length == columns)
        {
            truncated = true;
            break;
        }
        text[length++] = static_cast<char>(*p);
    }
    if (truncated)
    {
        length = columns - 3;
        memcpy(text + length, "...", 3);
        length += 3;
    }
    text[length] = '\0';
    gfx->setTextColor(color);
    gfx->setCursor(HOME_OUTLOOK_X + 6, HOME_OUTLOOK_Y + 5 + row * 16);
    gfx->print(text);
}

static void refreshHomeOutlook()
{
    String payload;
    const bool available = adafruitIOManager.getFeedValue(HOME_OUTLOOK_FEED, payload);
    if (!forceOutlookRender && available == renderedOutlookAvailable &&
        (!available || payload == renderedOutlookPayload))
        return;
    renderedOutlookAvailable = available;
    renderedOutlookPayload = payload;
    forceOutlookRender = false;

    JsonDocument document;
    const char *error = nullptr;
    if (available)
    {
        const DeserializationError jsonError = deserializeJson(document, payload.c_str());
        error = jsonError ? jsonError.c_str() : validateWeatherOutlook(document);
        if (error)
            Serial.printf("Home: invalid %s: %s.\n", HOME_OUTLOOK_FEED, error);
    }

    gfx->fillRoundRect(HOME_OUTLOOK_X, HOME_OUTLOOK_Y, HOME_OUTLOOK_WIDTH,
                       HOME_OUTLOOK_HEIGHT, 8, CYD_BLACK);
    gfx->drawRoundRect(HOME_OUTLOOK_X, HOME_OUTLOOK_Y, HOME_OUTLOOK_WIDTH,
                       HOME_OUTLOOK_HEIGHT, 8, COLOR_PANEL_OUTLINE);
    setDefaultFont();
    gfx->setTextSize(1);
    gfx->setTextWrap(false);
    if (!available || error)
        drawHomeOutlookLine(!available ? "Loading..." : "Invalid outlook data", COLOR_TEXT, 0);
    else
    {
        int row = 0;
        for (JsonVariantConst entry : document.as<JsonArrayConst>())
        {
            const char *text = entry["wthr"].as<const char *>();
            uint16_t color;
            weatherOutlookColor(entry["clr"].as<const char *>(), color);
            drawHomeOutlookLine(text, color, row++);
            if (row == 3)
                break;
        }
        if (row == 0)
            drawHomeOutlookLine("No outlook data", COLOR_TEXT, 0);
    }
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(FONT_NORMAL);
}

static void refreshHomeBarometer()
{
    String pressureText;
    String trendText;
    adafruitIOManager.getFeedValue("currentpressure", pressureText);
    adafruitIOManager.getFeedValue("currentpressuretrend", trendText);
    pressureText.trim();
    trendText.trim();
    if (!forceBarometerRender && pressureText == renderedBarometerPressure &&
        trendText == renderedBarometerTrend)
        return;

    int pressure = -1;
    if (!pressureText.isEmpty())
    {
        char *end = nullptr;
        const float value = strtof(pressureText.c_str(), &end);
        if (end != pressureText.c_str() && !*end && validWeatherPressure(value) &&
            value < 9999.5f)
            pressure = static_cast<int>(lroundf(value));
        else
            Serial.println("Home: invalid currentpressure; barometer pressure unavailable.");
    }

    String normalizedTrend;
    for (size_t i = 0; i < trendText.length(); ++i)
        normalizedTrend += static_cast<char>(tolower(static_cast<unsigned char>(trendText[i])));
    BarometerTrend trend = BarometerTrend::Unknown;
    if (normalizedTrend == "rising")
        trend = BarometerTrend::Rising;
    else if (normalizedTrend == "falling")
        trend = BarometerTrend::Falling;
    else if (normalizedTrend == "steady")
        trend = BarometerTrend::Steady;
    else if (!normalizedTrend.isEmpty())
        Serial.println("Home: invalid currentpressuretrend; barometer trend unavailable.");

    if (!drawBarometerWidget(HOME_WIND_X, HOME_BAROMETER_Y, pressure, trend,
                             CYD_DARK_PURPLE))
        return;
    renderedBarometerPressure = std::move(pressureText);
    renderedBarometerTrend = std::move(trendText);
    forceBarometerRender = false;
}

static void refreshHomeWind()
{
    String speedText;
    String direction;
    adafruitIOManager.getFeedValue("currentwindspeed", speedText);
    adafruitIOManager.getFeedValue("currentwinddirection", direction);
    speedText.trim();
    direction.trim();
    if (!forceWindRender && speedText == renderedWindSpeed &&
        direction == renderedWindDirection)
        return;

    int speed = -1;
    if (!speedText.isEmpty())
    {
        char *end = nullptr;
        const float value = strtof(speedText.c_str(), &end);
        if (end != speedText.c_str() && !*end && isfinite(value) &&
            value >= 0 && value <= 999)
            speed = static_cast<int>(lroundf(value));
        else
            Serial.println("Home: invalid currentwindspeed; wind speed unavailable.");
    }
    float bearing = NAN;
    if (!direction.isEmpty())
    {
        char compass[4] = {};
        if (direction.length() < sizeof(compass))
        {
            for (size_t i = 0; i < direction.length(); ++i)
                compass[i] = toupper(static_cast<unsigned char>(direction.c_str()[i]));
            for (size_t sector = 0; sector < WIND_ROSE_SECTORS; ++sector)
            {
                if (strcmp(compass, windCompassPoint(sector * 22.5)) == 0)
                {
                    bearing = sector * 22.5f;
                    break;
                }
            }
        }
        if (isnan(bearing))
            Serial.println("Home: invalid currentwinddirection; wind arrow unavailable.");
    }
    if (!drawWindWidget(HOME_WIND_X, HOME_WIND_Y, speed, bearing, COLOR_PANEL_FILL))
        return;
    renderedWindSpeed = std::move(speedText);
    renderedWindDirection = std::move(direction);
    forceWindRender = false;
}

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
    // Narrow both sides equally to keep the tube centered at its original x.
    options.x = HOME_THERMOMETER_LEFT;
    options.y = HOME_THERMOMETER_TOP;
    options.width = HOME_THERMOMETER_WIDTH;
    options.height = HOME_THERMOMETER_HEIGHT;
    options.minimumTemperature = 10.0f;
    options.maximumTemperature = 100.0f;
    options.showCelsiusScale = true;
    options.backgroundColor = COLOR_PANEL_FILL;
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
        drawButton(options.x + 4, options.y + 60, options.width - 8, 36,
                   "-- F", options.backgroundColor, COLOR_TEXT);
    }
    renderedThermometerTemperature = std::move(temperature);
    renderedThermometerApparent = std::move(apparent);
    forceThermometerRender = false;
}

static void drawHomeFact()
{
    // The built-in small font advances six pixels and is eight pixels high.
    static const size_t columns = (HOME_FACT_RIGHT - HOME_FACT_LEFT) / 6;
    gfx->fillRect(HOME_FACT_LEFT, HOME_FACT_TOP, columns * 6,
                  HOME_FACT_ROWS * 9, COLOR_PANEL_FILL);
    gfx->setFont(nullptr);
    gfx->setTextSize(FONT_SMALL);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setTextWrap(false);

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
        gfx->setCursor(HOME_FACT_LEFT, HOME_FACT_TOP + row * 9);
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
        HOME_CONTENT_LEFT - 1,
        HOME_TIME_TOP,
        HOME_WIND_X - HOME_CONTENT_LEFT + 1,
        HOME_TIME_BOTTOM - HOME_TIME_TOP,
        COLOR_PANEL_FILL);

    const char *time = currentTimeString();
    if (time[0] == '0')
        ++time;
    gfx->setFont(FONT_EXTRA_LARGE);
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);

    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(time, 0, 0, &x1, &y1, &width, &height);
    if (width > HOME_WIND_X - 2 * HOME_CONTENT_LEFT)
    {
        gfx->setFont(FONT_SANS_LARGE);
        gfx->getTextBounds(time, 0, 0, &x1, &y1, &width, &height);
    }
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

    float sensorFahrenheit;
    String sensorTemperature = "-- F";
    if (temperatureSensorFahrenheit(sensorFahrenheit))
    {
        sensorTemperature = String(static_cast<long>(lroundf(sensorFahrenheit)));
        sensorTemperature += " F";
    }

    if (temperature == lastRenderedTemperature &&
        sensorTemperature == lastRenderedSensorTemperature)
        return;
    lastRenderedTemperature = temperature;
    lastRenderedSensorTemperature = sensorTemperature;

    gfx->fillRect(
        HOME_CONTENT_LEFT - 1,
        HOME_TEMPERATURE_TOP,
        HOME_WIND_X - HOME_CONTENT_LEFT + 1,
        HOME_WEATHER_TOP - HOME_TEMPERATURE_TOP,
        COLOR_PANEL_FILL);

    gfx->setFont(FONT_EXTRA_LARGE);
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_YELLOW);

    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(
        temperature.c_str(), 0, 0, &x1, &y1, &width, &height);
    gfx->setFont(FONT_SANS_LARGE);
    int16_t sensorX1, sensorY1;
    uint16_t sensorWidth, sensorHeight;
    gfx->getTextBounds(sensorTemperature.c_str(), 0, 0, &sensorX1, &sensorY1,
                       &sensorWidth, &sensorHeight);
    const int gap = 16;
    const bool useSmallFont =
        width + gap + sensorWidth > HOME_WIND_X - HOME_CONTENT_LEFT;
    if (useSmallFont)
    {
        setDefaultFont();
        gfx->setTextSize(2);
        gfx->getTextBounds(temperature.c_str(), 0, 0, &x1, &y1, &width, &height);
        gfx->getTextBounds(sensorTemperature.c_str(), 0, 0, &sensorX1, &sensorY1,
                           &sensorWidth, &sensorHeight);
    }
    else
        gfx->setFont(FONT_EXTRA_LARGE);
    gfx->setCursor(
        HOME_CONTENT_LEFT - x1,
        HOME_TEMPERATURE_TOP - y1);
    gfx->print(temperature);

    if (!useSmallFont)
        gfx->setFont(FONT_SANS_LARGE);
    gfx->setTextColor(CYD_ORANGE);
    sensorTouchX = HOME_CONTENT_LEFT + width + gap;
    sensorTouchY = HOME_TEMPERATURE_TOP + (height - sensorHeight) / 2;
    sensorTouchWidth = sensorWidth;
    sensorTouchHeight = sensorHeight;
    gfx->setCursor(
        sensorTouchX - sensorX1,
        sensorTouchY - sensorY1);
    gfx->print(sensorTemperature);

    gfx->setTextColor(COLOR_TEXT);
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
        HOME_ALERT_BUTTON_X - 1,
        HOME_WEATHER_TOP,
        HOME_WIND_X - HOME_ALERT_BUTTON_X + 1,
        HOME_ALERT_AREA_BOTTOM - HOME_WEATHER_TOP,
        COLOR_PANEL_FILL);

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
            HOME_WEATHER_TOP - y1);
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
    refreshHomeWind();
    refreshHomeBarometer();
    refreshHomeOutlook();
}

void drawHomeScreen()
{
    clearScreen(COLOR_BACKGROUND);
    lastRenderedTemperature = "";
    lastRenderedSensorTemperature = "";
    lastRenderedWeather = "";
    renderedAlertCount = -1;
    invalidPressureLogged = false;
    if (!ScreenRepaintScope::active())
    {
        homeFact = "";
        factAttempted = false;
        factSelectedAt = millis();
    }
    forceThermometerRender = true;
    forceWindRender = true;
    forceBarometerRender = true;
    forceOutlookRender = true;

    titleBar(
        "Home",
        COLOR_HEADER_BG,
        COLOR_HEADER_TEXT);

    gfx->fillRoundRect(HOME_PANEL_X, HOME_PANEL_Y, HOME_PANEL_WIDTH,
                       HOME_PANEL_HEIGHT, HOME_PANEL_RADIUS, COLOR_PANEL_FILL);
    gfx->drawRoundRect(HOME_PANEL_X, HOME_PANEL_Y, HOME_PANEL_WIDTH,
                       HOME_PANEL_HEIGHT, HOME_PANEL_RADIUS, COLOR_PANEL_OUTLINE);

    const char *activeFeeds[] = {
        "feed-avg", "currentpressure", "currentpressuretrend", "hours24pressure",
        "currenttemperatureapparent",
        "currentwindspeed", "currentwinddirection",
        HOME_OUTLOOK_FEED,
    };
    if (!adafruitIOManager.setActiveFeeds(
            activeFeeds, sizeof(activeFeeds) / sizeof(activeFeeds[0])))
        Serial.println("Home: could not activate its Adafruit IO feeds.");

    refreshHomeTemperature();
    refreshHomeTime();
    refreshHomeWeather();
    refreshHomeFact();
    if (ScreenRepaintScope::active())
        drawHomeFact();
    refreshHomeThermometer();
    refreshHomeWind();
    refreshHomeBarometer();
    refreshHomeOutlook();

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
    if (buttonPressed(x, y, sensorTouchX, sensorTouchY,
                      sensorTouchWidth, sensorTouchHeight))
    {
        enterLocalTemperatureScreen();
        return;
    }

    if (!homeFact.isEmpty() &&
        buttonPressed(x, y, HOME_FACT_LEFT, HOME_FACT_TOP,
                      ((HOME_FACT_RIGHT - HOME_FACT_LEFT) / 6) * 6,
                      HOME_FACT_ROWS * 9))
    {
        enterRandomFactsScreen();
        return;
    }

    if (renderedAlertCount > 0 &&
        buttonPressed(x, y, HOME_ALERT_BUTTON_X, HOME_ALERT_BUTTON_Y,
                    HOME_ALERT_BUTTON_W, HOME_ALERT_BUTTON_H))
    {
        enterAlertsScreen();
        return;
    }

    const int windRadius = WIND_WIDGET_BACKGROUND_DIAMETER / 2;
    const int windDx = x - HOME_WIND_CENTER_X;
    const int windDy = y - (HOME_WIND_Y + windRadius);
    if (buttonPressed(x, y, HOME_WIND_X, HOME_WIND_Y,
                      windRadius * 2 + 1, windRadius * 2 + 1) &&
        windDx * windDx + windDy * windDy <= windRadius * windRadius)
    {
        enterWindScreen();
        return;
    }

    if (buttonPressed(x, y, HOME_THERMOMETER_LEFT, HOME_THERMOMETER_TOP,
                      HOME_THERMOMETER_WIDTH, HOME_THERMOMETER_HEIGHT))
    {
        enterTemperaturesScreen();
        return;
    }

    if (buttonPressed(x, y, HOME_WIND_X, HOME_BAROMETER_Y,
                      BAROMETER_WIDGET_SIZE, BAROMETER_WIDGET_SIZE))
    {
        enterBarometerScreen();
        return;
    }

    if (buttonPressed(x, y, HOME_OUTLOOK_X, HOME_OUTLOOK_Y,
                      HOME_OUTLOOK_WIDTH, HOME_OUTLOOK_HEIGHT))
    {
        enterEightHourOutlookScreen();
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
