#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/bounded_table_text.h"
#include "screens/content_panel.h"
#include "screens/degree_days_summary_values.h"

static const char *const SUMMARY_FEED = "pages.p09-hdd";
static const char *const SUMMARY_ROWS[] = {
    "Today", "- Today (hst)", "Month to Date", "- Month to Date (hst)",
    "Past 30 Days", "- Past 30 Days (hst)",
};
static const size_t SUMMARY_ROW_COUNT = sizeof(SUMMARY_ROWS) / sizeof(SUMMARY_ROWS[0]);
static const int SUMMARY_OFFSET_X = 15;
static const int SUMMARY_LABEL_X = 4 + SUMMARY_OFFSET_X;
static const int SUMMARY_ROW_SPACING = 21;
static const int SUMMARY_OFFSET_Y = 10;
static const int SUMMARY_MAX_VALUE_WIDTH = 100;
static const int SUMMARY_VALUE_CENTERS[] = {
    SCREEN_WIDTH / 2 + SUMMARY_OFFSET_X, SCREEN_WIDTH * 3 / 4 + SUMMARY_OFFSET_X
};
static String renderedValues[SUMMARY_ROW_COUNT][2];
static String lastPayload;
static bool forceRender = true;

static void printCentered(const char *text, int center, int baseline)
{
    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(text, 0, 0, &x1, &y1, &width, &height);
    if (width > SUMMARY_MAX_VALUE_WIDTH)
        drawBoundedTableText(text, center - SUMMARY_MAX_VALUE_WIDTH / 2 - x1,
                             baseline, center + SUMMARY_MAX_VALUE_WIDTH / 2);
    else
    {
        gfx->setCursor(center - static_cast<int>(width) / 2 - x1, baseline);
        gfx->print(text);
    }
}

void refreshDegreeDaysSummaryResults()
{
    DegreeDaysSummaryValues values;
    String payload;
    const bool available = adafruitIOManager.getFeedValue(SUMMARY_FEED, payload);
    const char *error = available ? parseDegreeDaysSummaryValues(payload.c_str(), values) : nullptr;
    if (error && (forceRender || payload != lastPayload))
        Serial.printf("Degree Days summary: invalid %s: %s.\n", SUMMARY_FEED, error);
    lastPayload = payload;

    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextWrap(false);
    for (size_t row = 0; row < SUMMARY_ROW_COUNT; ++row)
    {
        String current[2];
        bool changed = forceRender;
        for (size_t column = 0; column < 2; ++column)
        {
            current[column] = available && !error ? String(values[row * 2 + column], 1) : String("--");
            changed = changed || current[column] != renderedValues[row][column];
        }
        if (!changed)
            continue;

        const int baseline = 78 + SUMMARY_OFFSET_Y +
            static_cast<int>(row + row / 2) * SUMMARY_ROW_SPACING;
        gfx->fillRect(SUMMARY_OFFSET_X, baseline - 14,
                      SCREEN_WIDTH - 13 - SUMMARY_OFFSET_X,
                      SUMMARY_ROW_SPACING, COLOR_PANEL_FILL);
        gfx->setTextColor(row % 2 == 0 ? CYD_YELLOW : CYD_WHITE);
        gfx->setCursor(SUMMARY_LABEL_X, baseline);
        gfx->print(SUMMARY_ROWS[row]);
        for (size_t column = 0; column < 2; ++column)
        {
            printCentered(current[column].c_str(), SUMMARY_VALUE_CENTERS[column], baseline);
            renderedValues[row][column] = current[column];
        }
    }
    forceRender = false;
    gfx->setTextWrap(true);
    setDefaultFont();
    gfx->setTextSize(2);
}

void drawDegreeDaysSummaryScreen()
{
    const char *feeds[] = {SUMMARY_FEED};
    if (!adafruitIOManager.setActiveFeeds(feeds, 1))
        Serial.printf("Degree Days summary: could not activate %s.\n", SUMMARY_FEED);

    clearScreen(COLOR_BACKGROUND);
    titleBar("Degree Days Summary");
    drawContentPanel();
    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_CYAN);
    gfx->setCursor(SUMMARY_LABEL_X, 50 + SUMMARY_OFFSET_Y);
    gfx->print("Time frame");
    printCentered("Heating", SUMMARY_VALUE_CENTERS[0], 44 + SUMMARY_OFFSET_Y);
    printCentered("Cooling", SUMMARY_VALUE_CENTERS[1], 44 + SUMMARY_OFFSET_Y);
    printCentered("DD", SUMMARY_VALUE_CENTERS[0], 59 + SUMMARY_OFFSET_Y);
    printCentered("DD", SUMMARY_VALUE_CENTERS[1], 59 + SUMMARY_OFFSET_Y);
    forceRender = true;
    refreshDegreeDaysSummaryResults();
    drawNav1("Back");
    drawNav2("Chart");
    drawNav5("Home");
}

void enterDegreeDaysSummaryScreen()
{
    state.currentScreen = SCREEN_DEGREE_DAYS_SUMMARY;
    drawCurrentScreen();
}

void handleDegreeDaysSummaryTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterDetailsScreen();
    else if (navPressed2(x, y))
        enterDegreeDaysScreen();
}
