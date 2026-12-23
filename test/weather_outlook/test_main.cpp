#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "screens/screen_repaint.h"
#include "screens/weather_outlook_data.h"

#include <cstdio>
#include <cstdlib>
#include <string>

static const char *const sample =
    "[{\"wthr\":\"1 pm Clear sky\",\"clr\":\"CYD_YELLOW\"},"
    "{\"wthr\":\"2 pm Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"8 pm Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"9 pm Light drizzle\",\"clr\":\"CYD_CYAN\"},"
    "{\"wthr\":\"10 pm Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"--- Sunday ---\",\"clr\":\"CYD_GREEN\"},"
    "{\"wthr\":\"4 am Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"7 am Mainly clear\",\"clr\":\"CYD_YELLOW\"},"
    "{\"wthr\":\"8 am Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"12 pm Light drizzle\",\"clr\":\"CYD_CYAN\"},"
    "{\"wthr\":\"1 pm Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"4 pm Clear sky\",\"clr\":\"CYD_YELLOW\"},"
    "{\"wthr\":\"10 pm Clear sky\",\"clr\":\"CYD_YELLOW\"},"
    "{\"wthr\":\"11 pm Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"--- Monday ---\",\"clr\":\"CYD_GREEN\"},"
    "{\"wthr\":\"5 am Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"11 am Overcast / cloudy\",\"clr\":\"CYD_GRAY\"},"
    "{\"wthr\":\"12 pm Partly cloudy\",\"clr\":\"CYD_LIGHTGRAY\"},"
    "{\"wthr\":\"1 pm Mainly clear\",\"clr\":\"CYD_YELLOW\"},"
    "{\"wthr\":\"2 pm Clear sky\",\"clr\":\"CYD_YELLOW\"},"
    "{\"wthr\":\"8 pm Clear sky\",\"clr\":\"CYD_YELLOW\"}]";

TestSerial Serial;
TestWiFi WiFi;
uint32_t testMillis = 1000;
AdafruitIOManager adafruitIOManager;
AppState state = {SCREEN_DETAILS};
static TestGraphics graphics;
TestGraphics *gfx = &graphics;
static std::string activeFeed;
static std::string payload;
static bool available = false;
static std::string nav1, nav2, nav5;
static uint32_t revision = 0;
static uint32_t updatedAt = 1000;
static size_t checks = 0;

static void check(bool condition, const char *message)
{
    ++checks;
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static void testNewWeatherColors()
{
    struct ColorCase
    {
        const char *name;
        uint16_t expected;
    };
    static const ColorCase colors[] = {
        {"CYD_LIGHT_YELLOW", CYD_LIGHT_YELLOW},
        {"CYD_DARK_YELLOW", CYD_DARK_YELLOW},
        {"CYD_LIGHT_GREEN", CYD_LIGHT_GREEN},
        {"CYD_LIGHT_ORANGE", CYD_LIGHT_ORANGE},
        {"CYD_LIGHT_CYAN", CYD_LIGHT_CYAN},
        {"CYD_DARK_CYAN", CYD_DARK_CYAN},
    };

    for (const ColorCase &colorCase : colors)
    {
        uint16_t color = 0;
        check(weatherOutlookColor(colorCase.name, color),
              "recognize new weather color name");
        check(color == colorCase.expected, "resolve weather color to RGB565 value");
    }
}

bool AdafruitIOManager::setActiveFeeds(const char *const feeds[], size_t count)
{
    check(count == 1, "activate one feed");
    activeFeed = feeds[0];
    return true;
}
bool AdafruitIOManager::getFeedValue(const char *key, String &value) const
{
    check(activeFeed == key, "read the active feed");
    if (!available)
        return false;
    value = payload.c_str();
    return true;
}
bool AdafruitIOManager::getFeedValueRevision(const char *key, uint32_t &value) const
{
    check(activeFeed == key, "read the active feed revision");
    value = revision;
    return available;
}
bool AdafruitIOManager::getFeedUpdatedAt(const char *key, uint32_t &value) const
{
    check(activeFeed == key, "read the active feed timestamp");
    value = updatedAt;
    return available;
}
void AdafruitIOManager::cancelNumericHistory() {}
void clearScreen(uint16_t) { graphics.textRecords.clear(); }
void titleBar(const char *) {}
void setDefaultFont() { gfx->setFont(0); }
void drawNav1(const char *label) { nav1 = label; }
void drawNav2(const char *label) { nav2 = label; }
void drawNav5(const char *label) { nav5 = label; }
bool navPressed1(int x, int) { return x == 1; }
bool navPressed2(int x, int) { return x == 2; }
bool navPressed5(int x, int) { return x == 5; }
void enterDetailsScreen() { state.currentScreen = SCREEN_DETAILS; }
void enterHomeScreen() { state.currentScreen = SCREEN_HOME; }
void drawCurrentScreen()
{
    if (state.currentScreen == SCREEN_CONDITIONS_CHART)
        drawConditionsChartScreen();
    else
        drawEightHourOutlookScreen();
}

static std::string conditionsSample(int summaryCount = 4)
{
    std::string result = "[";
    for (int day = 0; day < 3; ++day)
        for (int hour = 0; hour < 24; ++hour)
        {
            char entry[180];
            std::snprintf(entry, sizeof(entry),
                          "%s{\"date\":\"202612%02d-%02d\","
                          "\"weather_category\":\"Clear\","
                          "\"weather_description\":\"Clear sky\","
                          "\"weather_color\":\"%s\"}",
                          day || hour ? "," : "", 18 + day, hour,
                          hour == 4 ? "CYD_LIGHTGRAY" :
                          hour == 14 ? "CYD_GRAY" : "CYD_YELLOW");
            result += entry;
        }
    result += ",{\"summary\":[";
    for (int i = 0; i < summaryCount; ++i)
    {
        if (i) result += ",";
        if (i == 1)
            result += "{\"weather_description\":\"Partly cloudy\",\"weather_color\":\"CYD_LIGHTGRAY\"}";
        else if (i == 2)
            result += "{\"weather_description\":\"Overcast / cloudy\",\"weather_color\":\"CYD_GRAY\"}";
        else
            result += "{\"weather_description\":\"Clear sky\",\"weather_color\":\"CYD_YELLOW\"}";
    }
    return result + "]}]";
}

static void publishConditions(const std::string &value)
{
    payload = value;
    available = true;
    ++revision;
    updatedAt = testMillis;
    graphics.textRecords.clear();
    graphics.rects.clear();
    refreshConditionsChartResults();
}

static bool hasText(const char *value, uint16_t color)
{
    for (const auto &text : graphics.textRecords)
        if (text.text == value && text.color == color)
            return true;
    return false;
}

static void testConditionsChart()
{
    bool catalogEntry = false;
    for (size_t i = 0; i < AIO_FEED_COUNT; ++i)
        if (std::string(AIO_FEEDS[i].key) == "pages4.dailyweatherdesc")
            catalogEntry = AIO_FEEDS[i].type == AdafruitIOValueType::LongText &&
                AIO_FEEDS[i].mayExceed45Chars &&
                AIO_FEEDS[i].refreshPolicy == AdafruitIORefreshPolicy::PagePeriodic &&
                AIO_FEEDS[i].refreshIntervalMinutes == 60;
    check(catalogEntry, "register hourly conditions page feed");

    available = false;
    state.currentScreen = SCREEN_8_HOUR_OUTLOOK;
    handleEightHourOutlookTouch(2, 0);
    check(state.currentScreen == SCREEN_CONDITIONS_CHART &&
          activeFeed == "pages4.dailyweatherdesc" &&
          hasText("Loading forecast...", COLOR_TEXT),
          "Chart opens the new page and activates its feed");
    const std::string sampleConditions = conditionsSample();
    publishConditions(sampleConditions);
    check(hasText("12-18", COLOR_TEXT) && hasText("12-19", COLOR_TEXT) &&
          hasText("12-20", COLOR_TEXT), "render the three date labels");
    check(hasText("Partly cloudy", CYD_LIGHT_GRAY) && hasText("Clear sky", CYD_YELLOW) &&
          hasText("Overcast / cloudy", CYD_GRAY),
          "show supplied descriptions in their supplied colors");
    size_t bars = 0;
    for (const auto &rect : graphics.rects)
        if (rect.width == 16 && rect.height == 38)
        {
            check(rect.y == 60 || rect.y == 102 || rect.y == 144,
                  "bars fit within the top two thirds");
            check(rect.color == (rect.x == 136 ? CYD_LIGHT_GRAY :
                                 rect.x == 296 ? CYD_GRAY : CYD_YELLOW),
                  "each full-height bar uses its hourly feed color");
            ++bars;
        }
    check(bars == 72, "render exactly 72 full-height hourly bars");
    graphics.textRecords.clear();
    refreshConditionsChartResults();
    check(graphics.textRecords.empty(), "unchanged chart is not redrawn");

    publishConditions(conditionsSample(12));
    check(nav2 == "More", "show More when the legend exceeds the bottom third");
    handleConditionsChartTouch(2, 0);
    check(nav2 == "Up", "legend More reaches the last page");
    {
        ScreenRepaintScope repaint;
        drawConditionsChartScreen();
    }
    check(nav2 == "Up", "Help repaint preserves the legend page");
    handleConditionsChartTouch(2, 0);
    check(nav2 == "More", "legend Up returns to the first page");

    publishConditions("[]");
    check(hasText("Stale", COLOR_WARNING) && hasText("Clear sky", CYD_YELLOW),
          "invalid update retains the last valid chart and reports stale data");
    std::string bad = sampleConditions;
    bad.replace(bad.find("CYD_LIGHTGRAY"), 13, "CYD_UNKNOWN");
    publishConditions(bad);
    check(hasText("Stale", COLOR_WARNING), "reject unknown colors");
    bad = sampleConditions;
    bad.replace(bad.find("20261218-01"), 11, "20261218-00");
    publishConditions(bad);
    check(hasText("Stale", COLOR_WARNING), "reject duplicate hours");
    bad = sampleConditions;
    bad.replace(bad.find("20261218-01"), 11, "20260229-01");
    publishConditions(bad);
    check(hasText("Stale", COLOR_WARNING), "reject invalid calendar dates");
    bad = sampleConditions.substr(0, sampleConditions.find(",{\"summary\"")) + "]";
    publishConditions(bad);
    check(hasText("Stale", COLOR_WARNING), "reject a missing summary");
    publishConditions(sampleConditions);
    check(hasText("Hourly conditions", COLOR_TEXT), "valid data recovers after failure");
    testMillis += 7200001U;
    graphics.textRecords.clear();
    refreshConditionsChartResults();
    check(hasText("Stale", COLOR_WARNING), "old data becomes stale");
    handleConditionsChartTouch(1, 0);
    check(state.currentScreen == SCREEN_8_HOUR_OUTLOOK &&
          activeFeed == "pages4.om-weatherdesc", "Back returns to Weather Outlook");
}

static void refresh(const char *value)
{
    payload = value;
    available = true;
    graphics.textRecords.clear();
    refreshEightHourOutlookResults();
}

int main()
{
    testNewWeatherColors();

    bool catalogEntry = false;
    bool homeCatalogEntry = false;
    for (size_t i = 0; i < AIO_FEED_COUNT; ++i)
    {
        if (std::string(AIO_FEEDS[i].key) == "pages4.om-weatherdesc")
        {
            catalogEntry = AIO_FEEDS[i].type == AdafruitIOValueType::LongText &&
                AIO_FEEDS[i].mayExceed45Chars &&
                AIO_FEEDS[i].refreshPolicy == AdafruitIORefreshPolicy::PagePeriodic &&
                AIO_FEEDS[i].refreshIntervalMinutes == 1;
        }
        if (std::string(AIO_FEEDS[i].key) == "pages4.om-weatherdesc4home")
        {
            homeCatalogEntry = AIO_FEEDS[i].type == AdafruitIOValueType::LongText &&
                AIO_FEEDS[i].mayExceed45Chars &&
                AIO_FEEDS[i].refreshPolicy == AdafruitIORefreshPolicy::PagePeriodic &&
                AIO_FEEDS[i].refreshIntervalMinutes == 1;
        }
    }
    check(catalogEntry, "register the long page feed with minute refresh");
    check(homeCatalogEntry, "register the Home outlook feed with minute refresh");
    enterEightHourOutlookScreen();
    check(activeFeed == "pages4.om-weatherdesc" &&
          state.currentScreen == SCREEN_8_HOUR_OUTLOOK,
          "activate new outlook feed");
    check(nav1 == "Back" && nav2 == "Chart" && nav5 == "Home",
          "provide Chart while preserving navigation");
    check(graphics.textRecords.size() == 1 &&
          graphics.textRecords[0].text == "Loading...", "show loading");
    check(graphics.roundedRects.size() == 1 && graphics.roundedOutlines.size() == 1 &&
          graphics.roundedRects[0].color == COLOR_PANEL_FILL &&
          graphics.roundedOutlines[0].x == 5 && graphics.roundedOutlines[0].y == 35 &&
          graphics.roundedOutlines[0].width == 470 && graphics.roundedOutlines[0].height == 246 &&
          graphics.roundedOutlines[0].color == COLOR_PANEL_OUTLINE,
          "loading view draws the themed panel");

    refresh(sample);
    check(graphics.textRecords.size() == 21, "render all sample entries");
    for (size_t i = 0; i < 21; ++i)
    {
        const TestGraphics::Text &record = graphics.textRecords[i];
        check(record.x == (i < 12 ? 13 : 253) &&
              record.y == 56 + static_cast<int>(i % 12) * 19,
              "place entries in two columns of twelve");
    }
    check(graphics.roundedOutlines.size() == 2, "changed feed redraws the themed panel");
    check(graphics.textRecords[0].color == CYD_YELLOW &&
          graphics.textRecords[1].color == CYD_GRAY &&
          graphics.textRecords[3].color == CYD_CYAN &&
          graphics.textRecords[5].text == "--- Sunday ---" &&
          graphics.textRecords[5].color == CYD_GREEN &&
          graphics.textRecords[14].text == "--- Monday ---" &&
          graphics.textRecords[14].color == CYD_GREEN &&
          graphics.textRecords[17].color == CYD_LIGHT_GRAY,
          "use each supplied color and preserve day separators");
    graphics.textRecords.clear();
    refreshEightHourOutlookResults();
    check(graphics.textRecords.empty(), "unchanged feed is not redrawn");

    refresh("[{\"wthr\":\"A very long weather description that cannot fit in a single column\","
            "\"clr\":\"CYD_WHITE\"},{\"wthr\":\"next\",\"clr\":\"CYD_CYAN\"}]");
    check(graphics.textRecords.size() == 2 &&
          graphics.textRecords[0].text.find("...") != std::string::npos,
          "truncate long entries rather than wrapping");
    int16_t x1, y1;
    uint16_t width, height;
    gfx->setFont(2);
    gfx->getTextBounds(graphics.textRecords[0].text.c_str(), 0, 0,
                       &x1, &y1, &width, &height);
    check(graphics.textRecords[0].x + x1 + width <= 240,
          "truncated text stays inside its column");

    std::string many = "[";
    for (int i = 0; i < 25; ++i)
    {
        if (i) many += ",";
        many += "{\"wthr\":\"entry\",\"clr\":\"CYD_WHITE\"}";
    }
    many += "]";
    refresh(many.c_str());
    check(graphics.textRecords.size() == 25 &&
          graphics.textRecords[23].x == 253 && graphics.textRecords[23].y == 265 &&
          graphics.textRecords[24].text == "+ more" &&
          graphics.textRecords[24].x == 253 && graphics.textRecords[24].y == 271 &&
          graphics.textRecords[24].font == 0,
          "cap at 24 entries and indicate additional data");

    for (const char *invalid : {
             "not json", "{}", "[{\"wthr\":\"text\"}]",
             "[{\"wthr\":\"text\",\"clr\":\"unknown\"}]",
             "[{\"wthr\":\"\",\"clr\":\"CYD_WHITE\"}]"})
    {
        refresh(invalid);
        check(graphics.textRecords.size() == 1 &&
              graphics.textRecords[0].text == "Invalid outlook data",
              "reject invalid input visibly");
    }
    refresh("[]");
    check(graphics.textRecords[0].text == "No outlook data", "show empty array");
    refresh(sample);
    check(graphics.textRecords.size() == 21, "recover after invalid data");
    handleEightHourOutlookTouch(1, 0);
    check(state.currentScreen == SCREEN_DETAILS, "Back returns to Details");
    handleEightHourOutlookTouch(5, 0);
    check(state.currentScreen == SCREEN_HOME, "Home returns to Home");
    testConditionsChart();
    std::printf("PASS: %zu weather outlook checks\n", checks);
}
