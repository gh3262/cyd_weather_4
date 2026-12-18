#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_table_page.h"
#include "screens/temperature_page_values.h"

static const char *const TEMPERATURE_PAGE_FEED_KEYS[] = {"pages4.p01-temp"};

static const size_t TEMPERATURE_CURRENT_ROW_COUNT = 6;
static const size_t TEMPERATURE_FORECAST_COUNT = 8;
static const size_t TEMPERATURE_ROW_COUNT =
    TEMPERATURE_FORECAST_COUNT + 1;
static const size_t TEMPERATURE_HEADER_ROWS = 2;
static const size_t TEMPERATURE_TABLE_ROW_COUNT =
    TEMPERATURE_HEADER_ROWS + TEMPERATURE_ROW_COUNT;

static const char *const TEMPERATURE_LABELS[TEMPERATURE_ROW_COUNT] = {
    "Temperature",
    "Feels Like",
    "Apparent",
    "Dew Point",
    "Heat Index",
    "Wind Chill",
    "",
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
    TextTableColor::White,
};

static const char *const TEMPERATURE_TABLE_FORECAST_LABELS[TEMPERATURE_TABLE_ROW_COUNT] = {
    "", "", "1h", "2h", "6h", "12h", "24h", "", "D1", "D2", "D5",
};
static const TextTableColor TEMPERATURE_FORECAST_COLORS[TEMPERATURE_TABLE_ROW_COUNT] = {
    TextTableColor::White, TextTableColor::White,
    TextTableColor::Cyan, TextTableColor::Cyan, TextTableColor::Cyan,
    TextTableColor::Cyan, TextTableColor::Cyan, TextTableColor::White,
    TextTableColor::Cyan, TextTableColor::Cyan, TextTableColor::Cyan,
};
static const TextTableRowOffsets TEMPERATURE_ROW_OFFSETS[TEMPERATURE_TABLE_ROW_COUNT] = {
    {-30, -30}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -30}, {0, 0}, {0, 0}, {0, 0},
};

static String temperatureValues[TEMPERATURE_ROW_COUNT];
static String renderedTemperatureValues[TEMPERATURE_ROW_COUNT];
static String temperatureForecastValues[TEMPERATURE_FORECAST_COUNT];
static String renderedTemperatureForecastValues[TEMPERATURE_FORECAST_COUNT];
static const char *temperatureForecastText[TEMPERATURE_TABLE_ROW_COUNT];
static bool forceTemperatureRender = true;
static String lastTemperaturePagePayload;

static TextTablePage temperaturesPage(const TextTableRow *rows)
{
    return {
        "Temperatures",
        COLOR_PANEL_FILL,
        130,
        rows,
        rows ? TEMPERATURE_TABLE_ROW_COUNT : 0,
        enterDetailsScreen,
        {"Daily", enterTemperatureDailyScreen},
        {"History", enterTemperatureHistoryScreen},
        {280, 0,
         rows ? temperatureForecastText : nullptr,
         rows ? TEMPERATURE_TABLE_ROW_COUNT : 0, TextTableColor::White,
         rows ? TEMPERATURE_TABLE_FORECAST_LABELS : nullptr, 330,
         rows ? TEMPERATURE_FORECAST_COLORS : nullptr},
        rows ? TEMPERATURE_ROW_OFFSETS : nullptr,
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
            ? formatTemperatureValue(pageValues.numeric[6 + i], 0)
            : String("--");
        changed = changed ||
            temperatureForecastValues[i] != renderedTemperatureForecastValues[i];
    }
    for (size_t day = 0; day < 3; ++day)
    {
        temperatureForecastValues[5 + day] = hasPageValues
            ? String(pageValues.daily[day].data()) : String("-- F");
        changed = changed ||
            temperatureForecastValues[5 + day] !=
                renderedTemperatureForecastValues[5 + day];
    }
    temperatureForecastText[0] = "FORECAST";
    temperatureForecastText[1] = "";
    temperatureForecastText[TEMPERATURE_HEADER_ROWS + 5] = "DAILY MIN/MAX";
    for (size_t i = 0; i < TEMPERATURE_FORECAST_COUNT; ++i)
        temperatureForecastText[TEMPERATURE_HEADER_ROWS + i + (i >= 5 ? 1 : 0)] =
            temperatureForecastValues[i].c_str();
    if (!changed)
        return;

    TextTableRow rows[TEMPERATURE_TABLE_ROW_COUNT];
    rows[0] = {"", "CURRENTLY", TextTableColor::White, TextTableColor::White};
    rows[1] = {"", "", TextTableColor::White, TextTableColor::White};
    for (size_t i = 0; i < TEMPERATURE_ROW_COUNT; ++i)
    {
        rows[TEMPERATURE_HEADER_ROWS + i] = {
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
