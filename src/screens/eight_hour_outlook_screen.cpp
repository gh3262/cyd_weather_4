#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/content_panel.h"
#include "screens/weather_outlook_data.h"
#include <cstring>

static const size_t OUTLOOK_ROWS = 12;
static const size_t OUTLOOK_CAPACITY = OUTLOOK_ROWS * 2;
static const int OUTLOOK_MARGIN = 13;
static const int OUTLOOK_FIRST_BASELINE = 56;
static const int OUTLOOK_LINE_SPACING = 19;

static String lastPayload;
static bool lastAvailable = false;
static bool forceRender = true;

static void drawOutlookLine(const char *source, uint16_t color, size_t index)
{
    char text[256];
    size_t length = 0;
    bool truncated = false;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(source); *p; ++p)
    {
        if (*p < 0x20 || *p >= 0x7f)
            continue;
        if (length == sizeof(text) - 4)
        {
            truncated = true;
            break;
        }
        text[length++] = static_cast<char>(*p);
    }
    text[length] = '\0';
    const int column = static_cast<int>(index / OUTLOOK_ROWS);
    const int left = column * (SCREEN_WIDTH / 2) + OUTLOOK_MARGIN;
    const int right = column == 0 ? SCREEN_WIDTH / 2 : SCREEN_WIDTH - OUTLOOK_MARGIN;
    int16_t x1, y1;
    uint16_t width, height;
    gfx->getTextBounds(text, 0, 0, &x1, &y1, &width, &height);
    int cursor = left - (x1 < 0 ? x1 : 0);
    if (cursor + x1 + width > right)
        truncated = true;
    if (truncated)
    {
        do
        {
            if (length > 0)
                --length;
            std::memcpy(text + length, "...", 4);
            gfx->getTextBounds(text, 0, 0, &x1, &y1, &width, &height);
            cursor = left - (x1 < 0 ? x1 : 0);
        } while (length > 0 && cursor + x1 + width > right);
    }
    gfx->setTextColor(color);
    gfx->setCursor(cursor, OUTLOOK_FIRST_BASELINE +
                    static_cast<int>(index % OUTLOOK_ROWS) * OUTLOOK_LINE_SPACING);
    gfx->print(text);
}

void refreshEightHourOutlookResults()
{
    String payload;
    const bool available = adafruitIOManager.getFeedValue(WEATHER_OUTLOOK_FEED, payload);
    if (!forceRender && available == lastAvailable && (!available || payload == lastPayload))
        return;
    lastAvailable = available;
    lastPayload = payload;
    forceRender = false;

    JsonDocument document;
    const char *error = nullptr;
    if (available)
    {
        const DeserializationError jsonError = deserializeJson(document, payload.c_str());
        error = jsonError ? jsonError.c_str() : validateWeatherOutlook(document);
        if (error)
            Serial.printf("Weather Outlook: invalid %s: %s.\n", WEATHER_OUTLOOK_FEED, error);
    }

    drawContentPanel();
    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextWrap(false);
    if (!available || error || document.as<JsonArrayConst>().size() == 0)
        drawOutlookLine(!available ? "Loading..." :
                        error ? "Invalid outlook data" : "No outlook data", CYD_WHITE, 0);
    else
    {
        const JsonArrayConst entries = document.as<JsonArrayConst>();
        size_t index = 0;
        for (JsonVariantConst entry : entries)
        {
            if (index >= OUTLOOK_CAPACITY)
                break;
            uint16_t color;
            weatherOutlookColor(entry["clr"].as<const char *>(), color);
            drawOutlookLine(entry["wthr"].as<const char *>(), color, index++);
        }
        if (entries.size() > OUTLOOK_CAPACITY)
        {
            setDefaultFont();
            gfx->setTextColor(CYD_WHITE);
            gfx->setCursor(SCREEN_WIDTH / 2 + OUTLOOK_MARGIN, NAV_Y - 15);
            gfx->print("+ more");
        }
    }
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);
}

void drawEightHourOutlookScreen()
{
    if (!adafruitIOManager.setActiveFeeds(&WEATHER_OUTLOOK_FEED, 1))
        Serial.printf("Weather Outlook: could not activate %s.\n", WEATHER_OUTLOOK_FEED);
    clearScreen(COLOR_BACKGROUND);
    titleBar("Weather Outlook");
    forceRender = true;
    refreshEightHourOutlookResults();
    drawNav1("Back");
    drawNav2("Chart");
    drawNav5("Home");
}

void enterEightHourOutlookScreen()
{
    state.currentScreen = SCREEN_8_HOUR_OUTLOOK;
    drawCurrentScreen();
}

void handleEightHourOutlookTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterDetailsScreen();
    else if (navPressed2(x, y))
        enterConditionsChartScreen();
    else if (navPressed5(x, y))
        enterHomeScreen();
}
