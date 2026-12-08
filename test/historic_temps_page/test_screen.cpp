#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "screens/text_block_page.h"

#include <cassert>
#include <map>
#include <string>

AppState state = {};
TestSerial Serial;
AdafruitIOManager adafruitIOManager;
static TestGraphics graphics;
TestGraphics *gfx = &graphics;
static String payload;
static bool available = false;
static bool snapshotOpened = false;
static bool subscribed = false;

bool AdafruitIOManager::setActiveFeeds(const char *const *keys, size_t count)
{
    subscribed = count == 1 && std::strcmp(keys[0], "pages4.p08-hist") == 0;
    return subscribed;
}
bool AdafruitIOManager::getFeedValue(const char *key, String &value) const
{
    assert(std::strcmp(key, "pages4.p08-hist") == 0);
    if (!available)
        return false;
    value = payload;
    return true;
}
void drawCurrentScreen() {}
void clearScreen(uint16_t) { graphics.textRecords.clear(); }
void titleBar(const char *) {}
void setDefaultFont() {}
void drawNav1(const char *) {}
void drawNav2(const char *) {}
void drawNav4(const char *) {}
void drawNav5(const char *) {}
bool navPressed1(int x, int) { return x == 1; }
bool navPressed2(int, int) { return false; }
bool navPressed4(int, int) { return false; }
bool navPressed5(int, int) { return false; }
bool buttonPressed(int x, int y, int left, int top, int width, int height)
{ return x >= left && x < left + width && y >= top && y < top + height; }
void enterHomeScreen() {}
void enterSnapshotScreen() { snapshotOpened = true; }
uint16_t textTableColorValue(TextTableColor) { return COLOR_TEXT; }

void drawHistoricTempsScreen();
void refreshHistoricTempsResults();
void handleHistoricTempsTouch(int, int);

static std::map<int, std::string> displayedLines()
{
    std::map<int, std::string> lines;
    for (const auto &text : graphics.textRecords)
    {
        assert(text.x >= 15 && text.x < SCREEN_WIDTH - 15);
        lines[text.y] += text.text;
    }
    return lines;
}

int main()
{
    bool catalogEntry = false;
    for (size_t i = 0; i < AIO_FEED_COUNT; ++i)
        if (std::strcmp(AIO_FEEDS[i].key, "pages4.p08-hist") == 0)
            catalogEntry = AIO_FEEDS[i].type == AdafruitIOValueType::LongText &&
                AIO_FEEDS[i].mayExceed45Chars &&
                AIO_FEEDS[i].refreshPolicy == AdafruitIORefreshPolicy::PagePeriodic &&
                AIO_FEEDS[i].refreshIntervalMinutes == 60;
    assert(catalogEntry);
    drawHistoricTempsScreen();
    assert(subscribed);
    assert(graphics.roundedRects.back().color == COLOR_PANEL_FILL &&
           graphics.roundedOutlines.back().color == COLOR_PANEL_OUTLINE);
    assert(displayedLines()[52] == "Loading...");

    payload = "\"Historic Temps\",\"Average historic temperature: 46 F\n"
              " - Average temperature today: 47 F\n"
              "  > 0.6 F degrees warmer than average\n\n"
              "Record high: 72 F (1998)\n"
              " - Maximum temperature today: 59 F\n\n"
              "Record low: 25 F (2013)\n"
              " - Minimum temperature today: 36 F\"";
    available = true;
    graphics.textRecords.clear();
    refreshHistoricTempsResults();
    auto lines = displayedLines();
    assert(lines[90] == "> 0.6 F degrees warmer than average" &&
           lines[128] == "Record high: 72 F (1998)" &&
           lines[147] == "- Maximum temperature today: 59 F" &&
           lines[185] == "Record low: 25 F (2013)" &&
           lines[204] == "- Minimum temperature today: 36 F");
    assert(graphics.roundedRects.back().x == 5 && graphics.roundedRects.back().y == 35 &&
           graphics.roundedRects.back().width == 470 && graphics.roundedRects.back().height == 246 &&
           graphics.roundedOutlines.back().color == COLOR_PANEL_OUTLINE);

    payload = "\"T\",\"First\r\n  \r\n  RECORD HIGH: 72\r\n"
              "Record higher is not a heading\r\nRecord low: 25\"";
    graphics.textRecords.clear();
    refreshHistoricTempsResults();
    lines = displayedLines();
    assert(lines[52] == "First" && lines[90] == "RECORD HIGH: 72" &&
           lines[109] == "Record higher is not a heading" &&
           lines[128] == "Record low: 25");

    payload = "\"T\",\"Record high: 72\nToday\"";
    graphics.textRecords.clear();
    refreshHistoricTempsResults();
    lines = displayedLines();
    assert(lines[52] == "Record high: 72" && lines[71] == "Today");

    std::string longText;
    for (int i = 0; i < 12; ++i)
        longText += "Line\n";
    longText += "Record High: 72";
    payload = String(std::string("\"T\",\"") + longText + "\"");
    graphics.textRecords.clear();
    graphics.triangles.clear();
    refreshHistoricTempsResults();
    assert(!graphics.triangles.empty() && displayedLines().count(280) == 0);
    graphics.textRecords.clear();
    handleHistoricTempsTouch(50, 100);
    assert(displayedLines()[71] == "Record High: 72");
    graphics.textRecords.clear();
    handleHistoricTempsTouch(50, 100);
    assert(displayedLines()[52] == "Line");

    payload = "invalid";
    graphics.textRecords.clear();
    refreshHistoricTempsResults();
    assert(graphics.textRecords.empty());
    handleHistoricTempsTouch(1, 0);
    assert(snapshotOpened);
    std::puts("PASS: Historic Temps panel, unchanged text, and paging");
}
