#include "app.h"

#include <Fonts/FreeMono9pt7b.h>

#include "adafruitio/adafruitio_manager.h"
#include "screens/multi_column_table.h"
#include "screens/weather_page_values.h"

static const int WIND_COLUMN_X[4] = {
    MULTI_TABLE_FIRST_COLUMN, SCREEN_WIDTH / 4 + MULTI_TABLE_COLUMN_SHIFT,
    SCREEN_WIDTH / 2 + MULTI_TABLE_COLUMN_SHIFT, SCREEN_WIDTH * 3 / 4 + MULTI_TABLE_COLUMN_SHIFT
};
static const size_t WIND_VALUE_COUNT = 3;

struct WindRow
{
    const char *time;
};

static const WindRow WIND_ROWS[] = {
    {"Current"}, {"1 Hour"}, {"2 Hours"}, {"6 Hours"}, {"12 Hours"}, {"24 Hours"},
    {"1D Day"}, {"1D Night"}, {"2D Day"}, {"2D Night"}, {"5D Day"}, {"5D Night"},
};

static const size_t WIND_ROW_COUNT = sizeof(WIND_ROWS) / sizeof(WIND_ROWS[0]);
static String renderedWindValues[WIND_ROW_COUNT][WIND_VALUE_COUNT];
static bool forceWindRender = true;
static const char *const WIND_FEEDS[] = {"pages4.p03-wind"};
static String lastWindPayload;

void refreshWindResults()
{
    static WindPageValues pageValues;
    String payload;
    const bool available = adafruitIOManager.getFeedValue(WIND_FEEDS[0], payload);
    const char *error = available ? parseWindPageValues(payload.c_str(), pageValues) : nullptr;
    if (error && (forceWindRender || payload != lastWindPayload))
        Serial.printf("Wind: invalid %s: %s.\n", WIND_FEEDS[0], error);
    lastWindPayload = payload;
    gfx->setFont(FONT_MONO_SMALL);
    gfx->setTextSize(1);
    gfx->setTextWrap(false);

    for (size_t row = 0; row < WIND_ROW_COUNT; ++row)
    {
        String values[WIND_VALUE_COUNT];
        bool changed = forceWindRender;
        for (size_t column = 0; column < WIND_VALUE_COUNT; ++column)
        {
            values[column] = available && !error
                ? String(pageValues[row * WIND_VALUE_COUNT + column].data()) : String("--");
            if (values[column].isEmpty())
                values[column] = "--";
            changed = changed || values[column] != renderedWindValues[row][column];
        }
        if (!changed)
            continue;

        const int baseline = MULTI_TABLE_HEADER_BASELINE +
            static_cast<int>(row + 1) * MULTI_TABLE_ROW_SPACING;
        clearMultiColumnRow(baseline);
        gfx->setTextColor(row % 2 == 0 ? COLOR_TEXT : CYD_LIGHT_GRAY);
        drawBoundedTableText(WIND_ROWS[row].time, WIND_COLUMN_X[0], baseline, WIND_COLUMN_X[1]);
        for (size_t column = 0; column < WIND_VALUE_COUNT; ++column)
        {
            const int right = column + 2 < 4 ? WIND_COLUMN_X[column + 2] : MULTI_TABLE_RIGHT;
            drawBoundedTableText(values[column].c_str(), WIND_COLUMN_X[column + 1], baseline, right);
            renderedWindValues[row][column] = values[column];
        }
    }

    forceWindRender = false;
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);
}

void drawWindScreen()
{
    if (!adafruitIOManager.setActiveFeeds(WIND_FEEDS, 1))
        Serial.println("Wind: could not activate pages4.p03-wind.");

    clearScreen(COLOR_BACKGROUND);
    titleBar("Wind");
    drawContentPanel();
    gfx->setFont(FONT_MONO_SMALL);
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_CYAN);
    const char *const headers[] = {"Time", "Dir", "Speed", "Gust"};
    for (size_t column = 0; column < 4; ++column)
    {
        gfx->setCursor(WIND_COLUMN_X[column], MULTI_TABLE_HEADER_BASELINE);
        gfx->print(headers[column]);
    }

    forceWindRender = true;
    refreshWindResults();
    drawNav1("Back");
    drawNav2("Dir");
    drawNav3("Daily");
    drawNav4("Speed");
    drawNav5("Home");
}

void enterWindScreen()
{
    state.currentScreen = SCREEN_WIND;
    drawCurrentScreen();
}

void handleWindTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterDetailsScreen();
    else if (navPressed2(x, y))
        enterWindDirectionScreen();
    else if (navPressed3(x, y))
        enterWindDailyScreen();
    else if (navPressed4(x, y))
        enterWindHistoryScreen();
}
