#include "app.h"

#include <Fonts/FreeMono9pt7b.h>

#include "adafruitio/adafruitio_manager.h"
#include "screens/humidity_page_values.h"
#include "screens/multi_column_table.h"

static const int HUMIDITY_COLUMN_X[4] = {
    MULTI_TABLE_FIRST_COLUMN, SCREEN_WIDTH / 4 + MULTI_TABLE_COLUMN_SHIFT,
    SCREEN_WIDTH / 2 + MULTI_TABLE_COLUMN_SHIFT, SCREEN_WIDTH * 3 / 4 + MULTI_TABLE_COLUMN_SHIFT
};
static const size_t HUMIDITY_VALUE_COUNT = 3;

struct HumidityRow
{
    const char *time;
};

static const HumidityRow HUMIDITY_ROWS[] = {
    {"Current"}, {"1 Hour"}, {"2 Hours"}, {"6 Hours"}, {"12 Hours"}, {"24 Hours"},
    {"1D Day"}, {"1D Night"}, {"2D Day"}, {"2D Night"}, {"5D Day"}, {"5D Night"},
};

static const size_t HUMIDITY_ROW_COUNT =
    sizeof(HUMIDITY_ROWS) / sizeof(HUMIDITY_ROWS[0]);
static String renderedHumidityValues[HUMIDITY_ROW_COUNT][HUMIDITY_VALUE_COUNT];
static bool forceHumidityRender = true;
static const char *const HUMIDITY_FEEDS[] = {"pages4.p07-humid"};
static String lastHumidityPayload;

void refreshHumidityResults()
{
    static HumidityPageValues pageValues;
    String payload;
    const bool available = adafruitIOManager.getFeedValue(HUMIDITY_FEEDS[0], payload);
    const char *error = available
        ? parseHumidityPageValues(payload.c_str(), pageValues) : nullptr;
    if (error && (forceHumidityRender || payload != lastHumidityPayload))
        Serial.printf("Humidity: invalid %s: %s.\n", HUMIDITY_FEEDS[0], error);
    lastHumidityPayload = payload;

    gfx->setFont(FONT_MONO_SMALL);
    gfx->setTextSize(1);
    gfx->setTextWrap(false);

    for (size_t row = 0; row < HUMIDITY_ROW_COUNT; ++row)
    {
        String values[HUMIDITY_VALUE_COUNT];
        bool changed = forceHumidityRender;
        for (size_t column = 0; column < HUMIDITY_VALUE_COUNT; ++column)
        {
            if (row < 6 || column == 0)
            {
                const size_t index = row < 6 ? row * HUMIDITY_VALUE_COUNT + column
                                             : 18 + row - 6;
                values[column] = available && !error
                    ? String(pageValues[index].data()) : String("--");
                if (values[column].isEmpty())
                    values[column] = "--";
            }
            if (column == 0 && values[column] != "--")
                values[column] += "%";
            changed = changed || values[column] != renderedHumidityValues[row][column];
        }
        if (!changed)
            continue;

        const int baseline = MULTI_TABLE_HEADER_BASELINE +
            static_cast<int>(row + 1) * MULTI_TABLE_ROW_SPACING;
        clearMultiColumnRow(baseline);
        gfx->setTextColor(row % 2 == 0 ? COLOR_TEXT : CYD_LIGHT_GRAY);
        drawBoundedTableText(HUMIDITY_ROWS[row].time, HUMIDITY_COLUMN_X[0],
                             baseline, HUMIDITY_COLUMN_X[1]);
        for (size_t column = 0; column < HUMIDITY_VALUE_COUNT; ++column)
        {
            if (!values[column].isEmpty())
            {
                const int right = column + 2 < 4 ? HUMIDITY_COLUMN_X[column + 2] : MULTI_TABLE_RIGHT;
                drawBoundedTableText(values[column].c_str(), HUMIDITY_COLUMN_X[column + 1],
                                     baseline, right);
            }
            renderedHumidityValues[row][column] = values[column];
        }
    }

    forceHumidityRender = false;
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);
}

void drawHumidityScreen()
{
    if (!adafruitIOManager.setActiveFeeds(HUMIDITY_FEEDS, 1))
        Serial.println("Humidity: could not activate pages4.p07-humid.");

    clearScreen(COLOR_BACKGROUND);
    titleBar("Humidity");
    drawContentPanel();
    gfx->setFont(FONT_MONO_SMALL);
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_CYAN);
    const char *const headers[] = {"Time", "Humid", "Dew Pt", "Temp"};
    for (size_t column = 0; column < 4; ++column)
    {
        gfx->setCursor(HUMIDITY_COLUMN_X[column], MULTI_TABLE_HEADER_BASELINE);
        gfx->print(headers[column]);
    }

    forceHumidityRender = true;
    refreshHumidityResults();
    drawNav1("Back");
    drawNav2("Hourly");
    drawNav5("Home");
}

void enterHumidityScreen()
{
    state.currentScreen = SCREEN_HUMIDITY;
    drawCurrentScreen();
}

void handleHumidityTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterDetailsScreen();
    else if (navPressed2(x, y))
        enterHumidityHourlyScreen();
}
