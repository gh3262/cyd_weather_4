#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "widgets/barometer_widget.h"
#include <cassert>
#include <map>

TestSerial Serial;
uint32_t testMillis = 0;
const char *testTime = "12:00";
AppState state = {SCREEN_HOME};
AdafruitIOManager adafruitIOManager;
static TestGraphics graphics;
TestGraphics *gfx = &graphics;
static std::map<std::string, String> values;
static std::vector<std::string> activeFeeds;
uint32_t esp_random() { return 1; }
bool AdafruitIOManager::getFeedValue(const char *key, String &value) const
{
    const auto found = values.find(key);
    if (found == values.end())
        return false;
    value = found->second;
    return true;
}
uint32_t AdafruitIOManager::getCacheRevision() const { return 0; }
bool AdafruitIOManager::setActiveFeeds(const char *const keys[], size_t count)
{
    activeFeeds.clear();
    for (size_t i = 0; i < count; ++i)
        activeFeeds.emplace_back(keys[i]);
    return true;
}
void drawCurrentScreen() { drawHomeScreen(); }
void enterAlertsScreen() {}
void enterSnapshotScreen() {}
void enterForecastScreen() {}
void enterDetailsScreen() {}
void enterSystemScreen() {}

static void checkWidget(BarometerTrend trend, const char *label, int expectedY)
{
    clearScreen(0);
    assert(drawBarometerWidget(251, 144, 1013, trend, COLOR_PANEL_FILL));
    assert(graphics.rects.size() == 1 && graphics.rects[0].x == 251 &&
           graphics.rects[0].y == 144 && graphics.rects[0].w == 91 &&
           graphics.rects[0].h == 91 && graphics.rects[0].color == COLOR_PANEL_FILL);
    assert(graphics.texts.size() == 1 && graphics.texts[0].value == label &&
           graphics.texts[0].x == 272 && graphics.texts[0].y == expectedY);
    for (const auto &line : graphics.lines)
        assert(line.x0 >= 251 && line.x0 <= 341 && line.x1 >= 251 && line.x1 <= 341 &&
               line.y0 >= 144 && line.y0 <= 234 && line.y1 >= 144 && line.y1 <= 234);
}

static bool widgetWasCleared()
{
    for (const auto &rect : graphics.rects)
        if (rect.x == 251 && rect.y == 144 && rect.w == 91 && rect.h == 91)
            return true;
    return false;
}

static bool hasWidgetText(const char *text)
{
    for (const auto &item : graphics.texts)
        if (item.value == text && item.x >= 251 && item.x < 342 &&
            item.y >= 144 && item.y < 235)
            return true;
    return false;
}

int main()
{
    checkWidget(BarometerTrend::Rising, "1013", 195);
    assert(graphics.lines.size() == 7 && graphics.lines[0].x0 == 296 &&
           graphics.lines[0].y0 == 144);
    checkWidget(BarometerTrend::Falling, "1013", 167);
    assert(graphics.lines.size() == 7 && graphics.lines[0].x0 == 296 &&
           graphics.lines[0].y0 == 234);
    checkWidget(BarometerTrend::Steady, "1013", 181);
    assert(graphics.lines.size() == 6 && graphics.lines[0].x0 == 251 &&
           graphics.lines[0].y0 == 189 && graphics.lines[2].x1 == 341);
    checkWidget(BarometerTrend::Unknown, "1013", 181);
    assert(graphics.lines.size() == 4);
    clearScreen(0);
    assert(drawBarometerWidget(251, 144, -1, BarometerTrend::Unknown, COLOR_PANEL_FILL));
    assert(graphics.texts[0].value == "--");
    clearScreen(0);
    assert(!drawBarometerWidget(251, 144, 10000, BarometerTrend::Rising, COLOR_PANEL_FILL));
    assert(graphics.rects.empty());

    values["currentpressure"] = "1013.6";
    values["currentpressuretrend"] = " Rising ";
    values["hours24pressure"] = "1013";
    drawHomeScreen();
    assert(std::find(activeFeeds.begin(), activeFeeds.end(), "currentpressuretrend") != activeFeeds.end());
    assert(widgetWasCleared() && hasWidgetText("1014"));
    graphics.rects.clear();
    graphics.texts.clear();
    graphics.lines.clear();
    refreshHomeScreen();
    assert(graphics.rects.empty() && graphics.lines.empty());

    values["currentpressuretrend"] = "falling";
    refreshHomeScreen();
    assert(widgetWasCleared() && hasWidgetText("1014") &&
           graphics.lines[0].y0 == 234);
    graphics.rects.clear();
    graphics.texts.clear();
    graphics.lines.clear();
    values["currentpressuretrend"] = "steady";
    refreshHomeScreen();
    assert(widgetWasCleared() && graphics.lines.size() == 6 &&
           graphics.lines[0].x0 == 251 && graphics.lines[0].y0 == 189);
    graphics.rects.clear();
    graphics.texts.clear();
    graphics.lines.clear();
    values["currentpressure"] = "1013.4";
    refreshHomeScreen();
    assert(widgetWasCleared() && hasWidgetText("1013") && graphics.lines.size() == 6);
    graphics.rects.clear();
    graphics.texts.clear();
    graphics.lines.clear();
    values["currentpressure"] = "invalid";
    values["currentpressuretrend"] = "unexpected";
    refreshHomeScreen();
    assert(widgetWasCleared() && hasWidgetText("--") && graphics.lines.size() == 4);
    graphics.rects.clear();
    graphics.texts.clear();
    values.erase("currentpressure");
    values.erase("currentpressuretrend");
    refreshHomeScreen();
    assert(widgetWasCleared() && hasWidgetText("--"));

    graphics.rects.clear();
    values["feed-avg"] = "73";
    refreshHomeScreen();
    refreshHomeTime();
    for (const auto &rect : graphics.rects)
        assert(rect.x + rect.w <= 251 || rect.x >= 342 ||
               rect.y + rect.h <= 144 || rect.y >= 235);
    values["pages.lifehacks"] = "Fact";
    testMillis += 300000;
    graphics.rects.clear();
    refreshHomeFact();
    for (const auto &rect : graphics.rects)
        assert(rect.y >= 235);
    std::puts("Barometer widget and Home integration tests passed.");
}
