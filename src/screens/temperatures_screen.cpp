#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_table_page.h"
#include "screens/temperature_page_values.h"

static const char *const TEMPERATURE_PAGE_FEED_KEYS[] = {"pages4.p01-temp"};

static const size_t TEMPERATURE_CURRENT_ROW_COUNT = 6;
static const size_t TEMPERATURE_FORECAST_COUNT = 8;
static const size_t TEMPERATURE_ROW_COUNT =
    TEMPERATURE_CURRENT_ROW_COUNT + 2;

static const char *const TEMPERATURE_LABELS[TEMPERATURE_ROW_COUNT] = {
    "Temperature",
    "Feels Like",
    "Apparent",
    "Dew Point",
    "Heat Index",
    "Wind Chill",
    "",
    "",
};

static const TextTableColor TEMPERATURE_LABEL_COLORS[TEMPERATURE_ROW_COUNT] = {
    TextTableColor::Cyan,
    TextTableColor::Yellow,
    TextTableColor::Yellow,
    TextTableColor::Cyan,
    TextTableColor::Pink,
    TextTableColor::Pink,
    TextTableColor::White,
    TextTableColor::White,
};

static const char *const TEMPERATURE_FORECAST_LABELS[TEMPERATURE_FORECAST_COUNT] = {
    "1h", "2h", "6h", "12h", "24h", "D1", "D2", "D5",
};

static String temperatureValues[TEMPERATURE_ROW_COUNT];
static String renderedTemperatureValues[TEMPERATURE_ROW_COUNT];
static String temperatureForecastValues[TEMPERATURE_FORECAST_COUNT];
static String renderedTemperatureForecastValues[TEMPERATURE_FORECAST_COUNT];
static const char *temperatureForecastText[TEMPERATURE_FORECAST_COUNT];
static bool forceTemperatureRender = true;
static String lastTemperaturePagePayload;

static TextTablePage temperaturesPage(const TextTableRow *rows)
{
    return {
        "Temperatures",
        COLOR_PANEL_FILL,
        130,
        rows,
        rows ? TEMPERATURE_ROW_COUNT : 0,
        enterDetailsScreen,
        {"Daily", enterTemperatureDailyScreen},
        {"History", enterTemperatureHistoryScreen},
        {300, 0,
         rows ? temperatureForecastText : nullptr,
         rows ? TEMPERATURE_FORECAST_COUNT : 0, TextTableColor::White},
    };
}

static void updateTemperatureRows(bool redrawPage)
{
    bool changed = forceTemperatureRender;
    TemperaturePageValues pageValues;
    bool hasPageValues = false;
    {
        String payload;
        if (adafruitIOManager.getFeedValue(TEMPERATURE_PAGE_FEED_KEYS[0], payload))
        {
            const char *error = parseTemperaturePageValues(payload.c_str(), pageValues);
            hasPageValues = !error;
            if (error && (forceTemperatureRender || payload != lastTemperaturePagePayload))
                Serial.printf("Temps page feed: invalid pages4.p01-temp: %s.\n", error);
            lastTemperaturePagePayload = payload;
        }
    }
    for (size_t i = 0; i < TEMPERATURE_CURRENT_ROW_COUNT; ++i)
    {
        temperatureValues[i] =
            hasPageValues ? formatTemperatureValue(pageValues.numeric[i], 0) : String("-- F");
        changed = changed || temperatureValues[i] != renderedTemperatureValues[i];
    }
    for (size_t i = TEMPERATURE_CURRENT_ROW_COUNT; i < TEMPERATURE_ROW_COUNT; ++i)
        temperatureValues[i] = "";

    for (size_t i = 0; i < 5; ++i)
    {
        temperatureForecastValues[i] = hasPageValues
            ? String(TEMPERATURE_FORECAST_LABELS[i]) + ": " +
                  formatTemperatureValue(pageValues.numeric[6 + i], 0)
            : String(TEMPERATURE_FORECAST_LABELS[i]) + ": --";
        changed = changed ||
            temperatureForecastValues[i] != renderedTemperatureForecastValues[i];
    }
    for (size_t day = 0; day < 3; ++day)
    {
        String forecast = TEMPERATURE_FORECAST_LABELS[5 + day];
        forecast += " ";
        if (hasPageValues)
        {
            const size_t firstValue = day * 4;
            forecast += "d";
            forecast += pageValues.daily[firstValue].data();
            forecast += "/";
            forecast += pageValues.daily[firstValue + 1].data();
            forecast += " n";
            forecast += pageValues.daily[firstValue + 2].data();
            forecast += "/";
            forecast += pageValues.daily[firstValue + 3].data();
            forecast += " F";
        }
        else
            forecast += "-- F";
        temperatureForecastValues[5 + day] = forecast;
        changed = changed ||
            temperatureForecastValues[5 + day] !=
                renderedTemperatureForecastValues[5 + day];
    }
    for (size_t i = 0; i < TEMPERATURE_FORECAST_COUNT; ++i)
        temperatureForecastText[i] = temperatureForecastValues[i].c_str();
    if (!changed)
        return;

    TextTableRow rows[TEMPERATURE_ROW_COUNT];
    for (size_t i = 0; i < TEMPERATURE_ROW_COUNT; ++i)
    {
        rows[i] = {
            TEMPERATURE_LABELS[i],
            temperatureValues[i].c_str(),
            TEMPERATURE_LABEL_COLORS[i],
            TextTableColor::White,
        };
    }

    const TextTablePage page = temperaturesPage(rows);
    const bool rendered = redrawPage
        ? drawTextTablePage(page)
        : refreshTextTablePageRows(page);
    if (rendered)
    {
        for (size_t i = 0; i < TEMPERATURE_ROW_COUNT; ++i)
            renderedTemperatureValues[i] = temperatureValues[i];
        for (size_t i = 0; i < TEMPERATURE_FORECAST_COUNT; ++i)
            renderedTemperatureForecastValues[i] = temperatureForecastValues[i];
        forceTemperatureRender = false;
    }
}

void drawTemperaturesScreen()
{
    if (!adafruitIOManager.setActiveFeeds(
            TEMPERATURE_PAGE_FEED_KEYS, 1))
    {
        Serial.println("Temperatures: could not activate pages4.p01-temp.");
    }
    forceTemperatureRender = true;
    updateTemperatureRows(true);
    drawNav3("Hourly");
}

void enterTemperaturesScreen()
{
    state.currentScreen = SCREEN_TEMPERATURES;
    drawCurrentScreen();
}

void handleTemperaturesTouch(int x, int y)
{
    if (navPressed3(x, y))
        enterTemperatureHourlyScreen();
    else
        handleTextTablePageTouch(temperaturesPage(nullptr), x, y);
}

void refreshTemperaturesResults()
{
    updateTemperatureRows(false);
}
