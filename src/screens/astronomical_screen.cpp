#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_table_page.h"
#include "screens/weather_page_values.h"

static const char *const ASTRONOMICAL_FEED_KEYS[] = {
    "pages4.p05-astro",
};

static const size_t ASTRONOMICAL_ROW_COUNT = 8;
static const size_t ASTRONOMICAL_UPCOMING_COUNT = 4;
static const size_t ASTRONOMICAL_DISPLAY_ROW_COUNT = ASTRONOMICAL_ROW_COUNT + 3;
// Upcoming phases start on the spacer row above Illumination.
static const size_t ASTRONOMICAL_UPCOMING_FIRST_ROW = 7;
static const int ASTRONOMICAL_VALUE_COLUMN_X = 135;
static const int ASTRONOMICAL_UPCOMING_COLUMN_X = SCREEN_WIDTH / 2 + 15;

static const char *const ASTRONOMICAL_LABELS[ASTRONOMICAL_ROW_COUNT] = {
    "Sunrise",
    "Sunset",
    "Moonrise",
    "Moonset",
    "Moon Phase",
    "Illumination",
    "Moon Age",
    "Moon Angle",
};

static String astronomicalValues[ASTRONOMICAL_ROW_COUNT];
static String renderedAstronomicalValues[ASTRONOMICAL_ROW_COUNT];
static String upcomingValues[ASTRONOMICAL_UPCOMING_COUNT];
static String renderedUpcomingValues[ASTRONOMICAL_UPCOMING_COUNT];
static String daylightValue;
static String renderedDaylightValue;
static bool forceAstronomicalRender = true;
static String lastAstronomicalPayload;

static TextTablePage astronomicalPage(const TextTableRow *rows,
                                      const char *const *upcoming)
{
    return {
        "Astronomical",
        COLOR_PANEL_FILL,
        ASTRONOMICAL_VALUE_COLUMN_X,
        rows,
        rows ? ASTRONOMICAL_DISPLAY_ROW_COUNT : 0,
        enterDetailsScreen,
        {nullptr, nullptr},
        {nullptr, nullptr},
        {
            ASTRONOMICAL_UPCOMING_COLUMN_X,
            ASTRONOMICAL_UPCOMING_FIRST_ROW,
            upcoming,
            rows && upcoming ? ASTRONOMICAL_UPCOMING_COUNT : 0,
            TextTableColor::White,
            nullptr,
            0,
            nullptr,
        },
        nullptr,
    };
}

static void updateAstronomicalRows(bool redrawPage)
{
    bool changed = forceAstronomicalRender;
    AstronomicalPageValues pageValues;
    int daylightMinutes = 0;
    String payload;
    const bool available = adafruitIOManager.getFeedValue(ASTRONOMICAL_FEED_KEYS[0], payload);
    const char *error = available
        ? parseAstronomicalPageValues(payload.c_str(), pageValues, daylightMinutes) : nullptr;
    if (error && (forceAstronomicalRender || payload != lastAstronomicalPayload))
        Serial.printf("Astronomical: invalid %s: %s.\n", ASTRONOMICAL_FEED_KEYS[0], error);
    lastAstronomicalPayload = payload;
    for (size_t i = 0; i < ASTRONOMICAL_ROW_COUNT; ++i)
    {
        astronomicalValues[i] = available && !error
            ? String(pageValues[i].data()) : String("--");
        if (astronomicalValues[i].isEmpty())
            astronomicalValues[i] = "--";
        changed = changed || astronomicalValues[i] != renderedAstronomicalValues[i];
    }
    for (size_t i = 0; i < ASTRONOMICAL_UPCOMING_COUNT; ++i)
    {
        upcomingValues[i] = available && !error
            ? String(pageValues[ASTRONOMICAL_ROW_COUNT + i].data()) : String("--");
        if (upcomingValues[i].isEmpty())
            upcomingValues[i] = "--";
        changed = changed || upcomingValues[i] != renderedUpcomingValues[i];
    }
    char daylight[6];
    snprintf(daylight, sizeof(daylight), "%d:%02d", daylightMinutes / 60, daylightMinutes % 60);
    daylightValue = available && !error ? String(daylight) : String("--");
    changed = changed || daylightValue != renderedDaylightValue;
    if (!changed)
        return;

    // Feed order -> display row; Moon Phase sits above Moonrise/Moonset.
    static const size_t DISPLAY_ROWS[ASTRONOMICAL_ROW_COUNT] = {0, 1, 5, 6, 4, 8, 9, 10};
    TextTableRow rows[ASTRONOMICAL_DISPLAY_ROW_COUNT] = {};
    for (size_t i = 0; i < ASTRONOMICAL_ROW_COUNT; ++i)
    {
        rows[DISPLAY_ROWS[i]] = {
            ASTRONOMICAL_LABELS[i],
            astronomicalValues[i].c_str(),
            i < 2 ? TextTableColor::Yellow : TextTableColor::Cyan,
            TextTableColor::White,
        };
    }
    rows[2] = {
        "Daylight",
        daylightValue.c_str(),
        TextTableColor::Yellow,
        TextTableColor::White,
    };

    const char *upcoming[ASTRONOMICAL_UPCOMING_COUNT];
    for (size_t i = 0; i < ASTRONOMICAL_UPCOMING_COUNT; ++i)
        upcoming[i] = upcomingValues[i].c_str();

    const TextTablePage page = astronomicalPage(rows, upcoming);
    const bool rendered = redrawPage
        ? drawTextTablePage(page)
        : refreshTextTablePageRows(page);
    if (rendered)
    {
        for (size_t i = 0; i < ASTRONOMICAL_ROW_COUNT; ++i)
            renderedAstronomicalValues[i] = astronomicalValues[i];
        for (size_t i = 0; i < ASTRONOMICAL_UPCOMING_COUNT; ++i)
            renderedUpcomingValues[i] = upcomingValues[i];
        renderedDaylightValue = daylightValue;
        forceAstronomicalRender = false;
    }
}

void drawAstronomicalScreen()
{
    if (!adafruitIOManager.setActiveFeeds(
            ASTRONOMICAL_FEED_KEYS, 1))
    {
        Serial.println("Astronomical: could not activate pages4.p05-astro.");
    }
    forceAstronomicalRender = true;
    updateAstronomicalRows(true);
}

void enterAstronomicalScreen()
{
    state.currentScreen = SCREEN_ASTRONOMICAL;
    drawCurrentScreen();
}

void handleAstronomicalTouch(int x, int y)
{
    handleTextTablePageTouch(astronomicalPage(nullptr, nullptr), x, y);
}

void refreshAstronomicalResults()
{
    updateAstronomicalRows(false);
}
