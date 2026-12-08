#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_table_page.h"
#include "screens/temperature_page_values.h"

static const char *const TEMPERATURE_PAGE_FEED_KEYS[] = {"pages.p01-temp"};

static const size_t TEMPERATURE_ROW_COUNT = 6;

static const char *const TEMPERATURE_LABELS[TEMPERATURE_ROW_COUNT] = {
    "Temperature",
    "Feels Like",
    "Apparent",
    "Dew Point",
    "Heat Index",
    "Wind Chill",
};

static const TextTableColor TEMPERATURE_LABEL_COLORS[TEMPERATURE_ROW_COUNT] = {
    TextTableColor::Cyan,
    TextTableColor::Yellow,
    TextTableColor::Yellow,
    TextTableColor::Cyan,
    TextTableColor::Pink,
    TextTableColor::Pink,
};

static String temperatureValues[TEMPERATURE_ROW_COUNT];
static String renderedTemperatureValues[TEMPERATURE_ROW_COUNT];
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
        {0, 0, nullptr, 0, TextTableColor::White},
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
                Serial.printf("Temps page feed: invalid pages.p01-temp: %s.\n", error);
            lastTemperaturePagePayload = payload;
        }
    }
    for (size_t i = 0; i < TEMPERATURE_ROW_COUNT; ++i)
    {
        temperatureValues[i] =
            hasPageValues ? formatTemperatureValue(pageValues[i], 0) : String("-- F");
        changed = changed || temperatureValues[i] != renderedTemperatureValues[i];
    }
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
        forceTemperatureRender = false;
    }
}

void drawTemperaturesScreen()
{
    if (!adafruitIOManager.setActiveFeeds(
            TEMPERATURE_PAGE_FEED_KEYS, 1))
    {
        Serial.println("Temperatures: could not activate pages.p01-temp.");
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
