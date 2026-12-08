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
static std::map<std::string, String> values;
static bool deactivated = false;
static bool homeOpened = false;
uint32_t esp_random() { return 1; }

bool AdafruitIOManager::setActiveFeeds(const char *const *keys, size_t count)
{
    deactivated = keys == nullptr && count == 0;
    return deactivated;
}
bool AdafruitIOManager::getFeedValue(const char *key, String &value) const
{
    const auto found = values.find(key);
    if (found == values.end())
        return false;
    value = found->second;
    return true;
}
void drawCurrentScreen();
void drawRandomFactsScreen();
void enterRandomFactsScreen();
void handleRandomFactsTouch(int, int);
void refreshRandomFactsResults();
void drawCurrentScreen() { drawRandomFactsScreen(); }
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
bool navPressed5(int x, int) { return x == 5; }
bool buttonPressed(int x, int y, int left, int top, int width, int height)
{ return x >= left && x < left + width && y >= top && y < top + height; }
void enterHomeScreen() { homeOpened = true; }
uint16_t textTableColorValue(TextTableColor color)
{
    switch (color)
    {
    case TextTableColor::Yellow: return CYD_YELLOW;
    case TextTableColor::Pink: return CYD_PINK;
    case TextTableColor::Cyan: return CYD_CYAN;
    case TextTableColor::White: return COLOR_TEXT;
    }
    return COLOR_TEXT;
}

struct Row { std::string text; uint16_t color; };
static std::map<int, Row> rows()
{
    std::map<int, Row> result;
    for (const auto &record : graphics.textRecords)
    {
        assert(record.x >= 15 && record.x < SCREEN_WIDTH - 15);
        Row &row = result[record.y];
        if (!row.text.empty())
            assert(row.color == record.color);
        row.text += record.text;
        row.color = record.color;
    }
    return result;
}

int main()
{
    enterRandomFactsScreen();
    assert(state.currentScreen == SCREEN_RANDOM_FACTS && deactivated);
    assert(graphics.roundedRects.back().color == COLOR_PANEL_FILL &&
           graphics.roundedOutlines.back().color == COLOR_PANEL_OUTLINE);
    auto output = rows();
    assert(output[52].text == "Loading history..." && output[52].color == COLOR_TEXT);
    assert(output[90].text == "Loading life hack..." && output[90].color == CYD_YELLOW);
    assert(output[128].text == "Loading useless fact..." && output[128].color == CYD_PINK);

    values["pages.todayfact"] = "Today in history\nSecond line";
    values["pages.lifehacks"] = std::string("Life hack ") + std::string(60, 'x');
    values["pages.uselessfacts"] = "Useless fact";
    graphics.textRecords.clear();
    refreshRandomFactsResults();
    output = rows();
    assert(output[52].text == "Today in history" && output[52].color == COLOR_TEXT);
    assert(output[71].text == "Second line" && output[71].color == COLOR_TEXT);
    assert(output[109].text == "Life hack" && output[109].color == CYD_YELLOW);
    bool sawWrappedYellow = false, sawPink = false;
    int lastYellow = 0, firstPink = 0;
    for (const auto &row : output)
    {
        if (row.first > 109 && row.second.color == CYD_YELLOW)
        {
            sawWrappedYellow = true;
            lastYellow = row.first;
        }
        if (row.second.text == "Useless fact" && row.second.color == CYD_PINK)
        {
            sawPink = true;
            firstPink = row.first;
        }
    }
    assert(sawWrappedYellow && sawPink && firstPink - lastYellow == 38);
    graphics.textRecords.clear();
    refreshRandomFactsResults();
    assert(graphics.textRecords.empty());

    values["pages.todayfact"] = "\x01\nHistory";
    values["pages.lifehacks"] = "Hack";
    values["pages.uselessfacts"] = "Fact";
    refreshRandomFactsResults();
    output = rows();
    assert(output[52].text == "History" && output[52].color == COLOR_TEXT &&
           output[90].text == "Hack" && output[90].color == CYD_YELLOW &&
           output[128].text == "Fact" && output[128].color == CYD_PINK);
    graphics.textRecords.clear();

    values["pages.lifehacks"] = " ";
    values.erase("pages.uselessfacts");
    refreshRandomFactsResults();
    output = rows();
    assert(output[90].text == "No life hack available" && output[90].color == CYD_YELLOW);
    assert(output[128].text == "Loading useless fact..." && output[128].color == CYD_PINK);

    std::string longHistory;
    for (int i = 0; i < 14; ++i)
        longHistory += (i ? "\n" : "") + std::string("History line");
    values["pages.todayfact"] = longHistory;
    values["pages.lifehacks"] = "Hack";
    values["pages.uselessfacts"] = "Fact";
    graphics.textRecords.clear();
    graphics.triangles.clear();
    refreshRandomFactsResults();
    assert(!graphics.triangles.empty() && rows()[52].text == "History line");
    graphics.textRecords.clear();
    handleRandomFactsTouch(50, 100);
    output = rows();
    assert(output[52].text == "History line" && output[128].text == "Hack" &&
           output[128].color == CYD_YELLOW && output[166].text == "Fact" &&
           output[166].color == CYD_PINK);
    graphics.textRecords.clear();
    handleRandomFactsTouch(50, 100);
    assert(rows()[52].text == "History line");
    handleRandomFactsTouch(1, 0);
    assert(homeOpened);
    std::puts("PASS: random facts page colors, updates, paging, and navigation");
}
