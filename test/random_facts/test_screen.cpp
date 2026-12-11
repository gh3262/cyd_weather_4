#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "adafruitio/random_facts.h"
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
uint32_t esp_random()
{
    static uint32_t seed = 1;
    seed = seed * 1664525U + 1013904223U;
    return seed >> 8;
}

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
    String selected = "unchanged";
    assert(!chooseRandomFact(selected) && selected == "unchanged");
    values["pages.weather-facts"] = " \r\n ";
    assert(!chooseRandomFact(selected) && selected == "unchanged");
    values["pages.weather-facts"] = "  Weather fact  ";
    assert(chooseRandomFact(selected) && selected == "Weather fact");
    values["pages.todayfact"] = "History";
    values["pages.lifehacks"] = "Hack";
    values["pages.uselessfacts"] = "Fact";
    std::map<std::string, int> selections;
    for (int i = 0; i < 12000; ++i)
    {
        assert(chooseRandomFact(selected));
        ++selections[selected.c_str()];
    }
    assert(selections.size() == 4);
    for (const auto &entry : selections)
        assert(entry.second > 2500 && entry.second < 3500);
    values.clear();

    enterRandomFactsScreen();
    assert(state.currentScreen == SCREEN_RANDOM_FACTS && deactivated);
    assert(graphics.roundedRects.back().color == COLOR_PANEL_FILL &&
           graphics.roundedOutlines.back().color == COLOR_PANEL_OUTLINE);
    auto output = rows();
    assert(output[52].text == "Loading weather fact..." && output[52].color == CYD_CYAN);
    assert(output[90].text == "Loading history..." && output[90].color == COLOR_TEXT);
    assert(output[128].text == "Loading life hack..." && output[128].color == CYD_YELLOW);
    assert(output[166].text == "Loading useless fact..." && output[166].color == CYD_PINK);

    values["pages.weather-facts"] = "Weather fact";
    values["pages.todayfact"] = "Today in history\nSecond line";
    values["pages.lifehacks"] = std::string("Life hack ") + std::string(60, 'x');
    values["pages.uselessfacts"] = "Useless fact";
    graphics.textRecords.clear();
    refreshRandomFactsResults();
    output = rows();
    assert(output[52].text == "Weather fact" && output[52].color == CYD_CYAN);
    assert(output[90].text == "Today in history" && output[90].color == COLOR_TEXT);
    assert(output[109].text == "Second line" && output[109].color == COLOR_TEXT);
    assert(output[147].text == "Life hack" && output[147].color == CYD_YELLOW);
    bool sawWrappedYellow = false, sawPink = false;
    int lastYellow = 0, firstPink = 0;
    for (const auto &row : output)
    {
        if (row.first > 147 && row.second.color == CYD_YELLOW)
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
    assert(output[52].text == "Weather fact" && output[52].color == CYD_CYAN &&
           output[90].text == "History" && output[90].color == COLOR_TEXT &&
           output[128].text == "Hack" && output[128].color == CYD_YELLOW &&
           output[166].text == "Fact" && output[166].color == CYD_PINK);
    graphics.textRecords.clear();

    values["pages.weather-facts"] = " ";
    values["pages.lifehacks"] = " ";
    values.erase("pages.uselessfacts");
    refreshRandomFactsResults();
    output = rows();
    assert(output[52].text == "No weather fact available" && output[52].color == CYD_CYAN);
    assert(output[128].text == "No life hack available" && output[128].color == CYD_YELLOW);
    assert(output[166].text == "Loading useless fact..." && output[166].color == CYD_PINK);

    std::string longHistory;
    for (int i = 0; i < 14; ++i)
        longHistory += (i ? "\n" : "") + std::string("History line");
    values["pages.weather-facts"] = "Weather fact";
    values["pages.todayfact"] = longHistory;
    values["pages.lifehacks"] = "Hack";
    values["pages.uselessfacts"] = "Fact";
    graphics.textRecords.clear();
    graphics.triangles.clear();
    refreshRandomFactsResults();
    assert(!graphics.triangles.empty() && rows()[52].text == "Weather fact");
    graphics.textRecords.clear();
    handleRandomFactsTouch(50, 100);
    output = rows();
    assert(output[52].text == "History line" && output[166].text == "Hack" &&
           output[166].color == CYD_YELLOW && output[204].text == "Fact" &&
           output[204].color == CYD_PINK);
    graphics.textRecords.clear();
    handleRandomFactsTouch(50, 100);
    assert(rows()[52].text == "Weather fact");

    values["pages.weather-facts"] =
        "Sea breezes blow inland during sunny afternoons because land heats up faster than "
        "ocean water, creating rising air over the shore.";
    values["pages.todayfact"] = "History";
    graphics.textRecords.clear();
    refreshRandomFactsResults();
    output = rows();
    std::string weather;
    size_t cyanRows = 0;
    for (const auto &row : output)
        if (row.second.color == CYD_CYAN)
        {
            if (!weather.empty())
                weather += ' ';
            weather += row.second.text;
            ++cyanRows;
        }
    assert(cyanRows > 1 && weather == values["pages.weather-facts"].c_str());
    assert(output[52].color == CYD_CYAN);
    handleRandomFactsTouch(1, 0);
    assert(homeOpened);
    std::puts("PASS: four-source fact selection, weather-first colors, updates, paging, and navigation");
}
