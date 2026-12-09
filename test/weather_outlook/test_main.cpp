#include "app.h"
#include "adafruitio/adafruitio_manager.h"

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
AdafruitIOManager adafruitIOManager;
AppState state = {SCREEN_DETAILS};
static TestGraphics graphics;
TestGraphics *gfx = &graphics;
static std::string activeFeed;
static std::string payload;
static bool available = false;
static std::string nav1, nav5;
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
void clearScreen(uint16_t) { graphics.textRecords.clear(); }
void titleBar(const char *) {}
void setDefaultFont() { gfx->setFont(0); }
void drawNav1(const char *label) { nav1 = label; }
void drawNav5(const char *label) { nav5 = label; }
bool navPressed1(int x, int) { return x == 1; }
bool navPressed5(int x, int) { return x == 5; }
void enterDetailsScreen() { state.currentScreen = SCREEN_DETAILS; }
void enterHomeScreen() { state.currentScreen = SCREEN_HOME; }
void drawCurrentScreen() { drawEightHourOutlookScreen(); }

static void refresh(const char *value)
{
    payload = value;
    available = true;
    graphics.textRecords.clear();
    refreshEightHourOutlookResults();
}

int main()
{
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
    check(nav1 == "Back" && nav5 == "Home", "preserve navigation");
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
    std::printf("PASS: %zu weather outlook checks\n", checks);
}
