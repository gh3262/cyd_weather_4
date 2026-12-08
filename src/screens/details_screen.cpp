#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_table_page.h"
#include "widgets/thermometer_widget.h"

static const char *const DETAILS_FEED_KEYS[] = {
    "feed-avg",
    "currenttemperatureapparent",
};

static const int DETAILS_PANEL_X = 5;
static const int DETAILS_PANEL_Y = HEADER_HEIGHT + 5;
static const int DETAILS_PANEL_WIDTH = SCREEN_WIDTH - 10;
static const int DETAILS_PANEL_HEIGHT = NAV_Y - 5 - DETAILS_PANEL_Y;
static const int DETAILS_PANEL_RADIUS = 8;
static const int GRID_COLUMNS = 2;
static const int GRID_ROWS = 5;
static const int GRID_WIDTH = SCREEN_WIDTH * 2 / 3;
static const int GRID_GAP = 4;
static const int GRID_LEFT = DETAILS_PANEL_X + DETAILS_PANEL_RADIUS + 1;
static const int GRID_TOP = DETAILS_PANEL_Y + DETAILS_PANEL_RADIUS + 1;
static const int GRID_BOTTOM = NAV_Y - 10;
static const int GRID_BUTTON_WIDTH =
    (GRID_WIDTH - GRID_LEFT - GRID_GAP * GRID_COLUMNS) / GRID_COLUMNS;
static const int GRID_BUTTON_HEIGHT =
    (GRID_BOTTOM - GRID_TOP - (GRID_ROWS - 1) * GRID_GAP) / GRID_ROWS;

static const TextTableButton DETAIL_BUTTONS[GRID_COLUMNS * GRID_ROWS] = {
    {"Temperature", enterTemperaturesScreen},
    {"Wind", enterWindScreen},
    {"Barometer", enterBarometerScreen},
    {"Clouds", enterCloudsScreen},
    {"Precipitation", enterPrecipitationScreen},
    {"Humidity", enterHumidityScreen},
    {"Astronomical", enterAstronomicalScreen},
    {"AQI", enterAqiScreen},
    {"Degree Days", enterDegreeDaysSummaryScreen},
    {"Conditions", enterEightHourOutlookScreen},
};

static String renderedTemperature;
static String renderedApparentTemperature;
static bool forceThermometerRender = true;

static int gridButtonX(int index)
{
    return GRID_LEFT + (index % GRID_COLUMNS) * (GRID_BUTTON_WIDTH + GRID_GAP);
}

static int gridButtonY(int index)
{
    return GRID_TOP +
           (index / GRID_COLUMNS) * (GRID_BUTTON_HEIGHT + GRID_GAP);
}

void refreshDetailsResults()
{
    String temperature;
    String apparent;
    adafruitIOManager.getFeedValue("feed-avg", temperature);
    adafruitIOManager.getFeedValue("currenttemperatureapparent", apparent);
    temperature.trim();
    apparent.trim();
    if (!forceThermometerRender &&
        temperature == renderedTemperature && apparent == renderedApparentTemperature)
        return;

    ThermometerWidgetOptions options;
    const int horizontalInset = DETAILS_PANEL_X + DETAILS_PANEL_RADIUS;
    options.x = GRID_WIDTH + horizontalInset;
    options.width = SCREEN_WIDTH - GRID_WIDTH - 2 * horizontalInset;
    options.y += 10;
    options.height -= 20;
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
        // Do not display the widget's default temperature while data is missing.
        gfx->fillRect(options.x, options.y, options.width, options.height,
                      options.backgroundColor);
        drawButton(options.x + 4, options.y + 60, options.width - 8, 36,
                   "-- F", options.backgroundColor, COLOR_TEXT);
    }

    renderedTemperature = temperature;
    renderedApparentTemperature = apparent;
    forceThermometerRender = false;
}

void drawDetailsScreen()
{
    if (!adafruitIOManager.setActiveFeeds(
            DETAILS_FEED_KEYS, sizeof(DETAILS_FEED_KEYS) / sizeof(DETAILS_FEED_KEYS[0])))
    {
        Serial.println("Details: could not activate its Adafruit IO feeds.");
    }

    clearScreen(COLOR_BACKGROUND);
    titleBar("Details");
    gfx->fillRoundRect(DETAILS_PANEL_X, DETAILS_PANEL_Y, DETAILS_PANEL_WIDTH,
                       DETAILS_PANEL_HEIGHT, DETAILS_PANEL_RADIUS, COLOR_PANEL_FILL);
    gfx->drawRoundRect(DETAILS_PANEL_X, DETAILS_PANEL_Y, DETAILS_PANEL_WIDTH,
                       DETAILS_PANEL_HEIGHT, DETAILS_PANEL_RADIUS, COLOR_PANEL_OUTLINE);
    for (int i = 0; i < GRID_COLUMNS * GRID_ROWS; ++i)
    {
        const TextTableButton &button = DETAIL_BUTTONS[i];
        drawButton(gridButtonX(i), gridButtonY(i),
                   GRID_BUTTON_WIDTH, GRID_BUTTON_HEIGHT,
                   button.label ? button.label : "",
                   button.action ? COLOR_BUTTON : COLOR_BUTTON_OPT);
    }

    forceThermometerRender = true;
    refreshDetailsResults();
    drawNav1("Back");
    drawNav5("Home");
}

void enterDetailsScreen()
{
    state.currentScreen = SCREEN_DETAILS;
    drawCurrentScreen();
}

void handleDetailsTouch(int x, int y)
{
    if (navPressed1(x, y))
    {
        enterHomeScreen();
        return;
    }
    for (int i = 0; i < GRID_COLUMNS * GRID_ROWS; ++i)
    {
        if (DETAIL_BUTTONS[i].action &&
            buttonPressed(x, y, gridButtonX(i), gridButtonY(i),
                        GRID_BUTTON_WIDTH, GRID_BUTTON_HEIGHT))
        {
            DETAIL_BUTTONS[i].action();
            return;
        }
    }
}
