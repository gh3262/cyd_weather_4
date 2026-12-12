#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "widgets/barometer_widget.h"
#include "screens/screen_repaint.h"
#include <cassert>
#include <map>

TestSerial Serial;
bool testSensorAvailable = false;
float testSensorFahrenheit = 0;
uint32_t testMillis = 0;
const char *testTime = "12:00";
AppState state = {SCREEN_HOME};
AdafruitIOManager adafruitIOManager;
static TestGraphics graphics;
TestGraphics *gfx = &graphics;
static std::map<std::string, String> values;
static std::vector<std::string> activeFeeds;
static bool alertOpened = false;
static bool factsOpened = false;
enum class Destination { None, Wind, Temperatures, Barometer, Conditions };
static Destination destination = Destination::None;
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
void enterAlertsScreen() { alertOpened = true; }
void enterRandomFactsScreen() { factsOpened = true; }
void enterSnapshotScreen() {}
void enterForecastScreen() {}
void enterDetailsScreen() {}
void enterSystemScreen() {}
void enterWindScreen() { destination = Destination::Wind; }
void enterTemperaturesScreen() { destination = Destination::Temperatures; }
void enterBarometerScreen() { destination = Destination::Barometer; }
void enterEightHourOutlookScreen() { destination = Destination::Conditions; }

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
            return rect.color == CYD_DARK_PURPLE;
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

static std::vector<TestGraphics::Text> outlookLines()
{
    std::vector<TestGraphics::Text> result;
    for (const auto &text : graphics.texts)
        if (text.x == 19 && text.y >= 185 && text.y <= 217)
            result.push_back(text);
    return result;
}

int main()
{
    values["feed-avg"] = "72";
    drawHomeScreen();
    bool matchingWindBackground = false;
    for (const auto &circle : graphics.circles)
        if (circle.x == 296 && circle.radius == 45 && circle.color == CYD_DARK_PURPLE)
            matchingWindBackground = true;
    assert(matchingWindBackground);
    assert(widgetWasCleared());
    assert(graphics.texts[0].value == "72 F" && graphics.texts[0].color == CYD_YELLOW);
    assert(graphics.texts[1].value == "-- F" && graphics.texts[1].color == CYD_ORANGE);
    assert(graphics.texts[1].x > graphics.texts[0].x);
    graphics.texts.clear();
    graphics.rects.clear();
    testSensorAvailable = true;
    testSensorFahrenheit = 77.3f;
    refreshHomeTemperature();
    assert(graphics.texts.size() == 2 && graphics.texts[0].value == "72 F" &&
           graphics.texts[0].color == CYD_YELLOW &&
           graphics.texts[1].value == "77 F" && graphics.texts[1].color == CYD_ORANGE);
    assert(graphics.texts[1].x + 2 == graphics.texts[0].x + 2 + 4 * 30 + 16);
    assert(graphics.texts[1].x + 2 + 4 * 20 <= 251);
    assert(graphics.rects.size() == 1 && graphics.rects[0].x + graphics.rects[0].w <= 251);
    graphics.texts.clear();
    graphics.rects.clear();
    refreshHomeTemperature();
    assert(graphics.texts.empty() && graphics.rects.empty());
    testSensorFahrenheit = -40;
    values["feed-avg"] = "-67";
    refreshHomeTemperature();
    assert(graphics.texts.size() == 2 && graphics.texts[0].value == "-67 F" &&
           graphics.texts[0].color == CYD_YELLOW &&
           graphics.texts[1].value == "-40 F" && graphics.texts[1].color == CYD_ORANGE);
    assert(graphics.texts[0].font == nullptr && graphics.texts[1].font == nullptr);
    assert(graphics.texts[1].x == graphics.texts[0].x + 5 * 12 + 16 &&
           graphics.texts[1].x + 5 * 12 <= 251);
    graphics.texts.clear();
    testSensorAvailable = false;
    refreshHomeTemperature();
    assert(graphics.texts.size() == 2 && graphics.texts[1].value == "-- F" &&
           graphics.texts[1].color == CYD_ORANGE);
    values.erase("feed-avg");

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
    handleHomeTouch(296, 90);
    assert(destination == Destination::Wind);
    destination = Destination::None;
    handleHomeTouch(251, 45);
    handleHomeTouch(296, 136);
    assert(destination == Destination::None);
    handleHomeTouch(296, 45);
    assert(destination == Destination::Wind);
    destination = Destination::None;
    handleHomeTouch(411, 150);
    assert(destination == Destination::Temperatures);
    destination = Destination::None;
    handleHomeTouch(355, 275);
    assert(destination == Destination::Temperatures);
    destination = Destination::None;
    handleHomeTouch(355, 276);
    handleHomeTouch(354, 150);
    assert(destination == Destination::None);
    handleHomeTouch(296, 189);
    assert(destination == Destination::Barometer);
    destination = Destination::None;
    handleHomeTouch(251, 234);
    assert(destination == Destination::Barometer);
    destination = Destination::None;
    handleHomeTouch(251, 235);
    assert(destination == Destination::None);
    handleHomeTouch(20, 200);
    assert(destination == Destination::Conditions);
    destination = Destination::None;
    handleHomeTouch(245, 229);
    assert(destination == Destination::Conditions);
    destination = Destination::None;
    handleHomeTouch(246, 200);
    handleHomeTouch(20, 230);
    handleHomeTouch(296, NAV_Y);
    assert(destination == Destination::None);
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
    values["pages.lifehacks"] = "Replacement fact";
    graphics.texts.clear();
    {
        ScreenRepaintScope repaint;
        drawHomeScreen();
    }
    bool retainedFact = false;
    for (const auto &text : graphics.texts)
        if (text.value == "Fact" && text.y >= 235)
            retainedFact = true;
    assert(retainedFact);

    values.erase("pages.lifehacks");
    values["pages.weather-facts"] = "Sea breezes blow inland.";
    graphics.texts.clear();
    drawHomeScreen();
    bool weatherFactShown = false;
    for (const auto &text : graphics.texts)
        if (text.y >= 235 && text.value == "Sea breezes blow inland.")
            weatherFactShown = true;
    assert(weatherFactShown);
    values["pages.weather-facts"] = "Hoarfrost forms from water vapor.";
    graphics.texts.clear();
    testMillis += 150000;
    refreshHomeFact();
    assert(graphics.texts.empty());
    testMillis += 150000;
    refreshHomeFact();
    assert(graphics.texts.size() == 1 &&
           graphics.texts[0].value == "Hoarfrost forms from water vapor.");
    values.erase("pages.weather-facts");
    values["pages.lifehacks"] = "Replacement fact";

    values["pages4.om-weatherdesc"] = "[{\"wthr\":\"Wrong feed\",\"clr\":\"CYD_RED\"}]";
    values["pages4.om-weatherdesc4home"] =
        "[{\"wthr\":\"1 pm Clear sky\",\"clr\":\"CYD_YELLOW\"},"
        "{\"wthr\":\"2 pm Cloudy\",\"clr\":\"CYD_GRAY\"},"
        "{\"wthr\":\"3 pm Drizzle\",\"clr\":\"CYD_CYAN\"},"
        "{\"wthr\":\"4 pm Rain\",\"clr\":\"CYD_RED\"}]";
    drawHomeScreen();
    assert(std::find(activeFeeds.begin(), activeFeeds.end(), "pages4.om-weatherdesc4home") != activeFeeds.end());
    assert(std::find(activeFeeds.begin(), activeFeeds.end(), "pages4.om-weatherdesc") == activeFeeds.end());
    handleHomeTouch(20, 250);
    assert(factsOpened);
    assert(destination == Destination::None);
    factsOpened = false;
    handleHomeTouch(20, 247);
    handleHomeTouch(356, 250);
    assert(!factsOpened && destination == Destination::Temperatures);
    destination = Destination::None;
    bool foundOutlookPanel = false;
    for (const auto &rect : graphics.filledRoundRects)
        if (rect.x == 13 && rect.y == 180 && rect.w == 233 && rect.h == 50 &&
            rect.color == CYD_BLACK)
            foundOutlookPanel = true;
    assert(foundOutlookPanel);
    bool foundOutlookOutline = false;
    for (const auto &rect : graphics.roundRects)
        if (rect.x == 13 && rect.y == 180 && rect.w == 233 && rect.h == 50 &&
            rect.color == COLOR_PANEL_OUTLINE)
            foundOutlookOutline = true;
    assert(foundOutlookOutline);
    auto outlook = outlookLines();
    assert(outlook.size() == 3 && outlook[0].value == "1 pm Clear sky" &&
           outlook[0].color == CYD_YELLOW && outlook[0].y == 185 &&
           outlook[1].value == "2 pm Cloudy" && outlook[1].color == CYD_GRAY &&
           outlook[1].y == 201 && outlook[2].value == "3 pm Drizzle" &&
           outlook[2].color == CYD_CYAN && outlook[2].y == 217);
    graphics.texts.clear();
    graphics.filledRoundRects.clear();
    graphics.roundRects.clear();
    refreshHomeScreen();
    assert(outlookLines().empty() && graphics.filledRoundRects.empty() &&
           graphics.roundRects.empty());

    values["pages4.om-weatherdesc4home"] =
        "[{\"wthr\":\"A weather description that is far too long to fit in the widget\","
        "\"clr\":\"CYD_WHITE\"}]";
    refreshHomeScreen();
    outlook = outlookLines();
    assert(outlook.size() == 1 && outlook[0].value.size() == 36 &&
           outlook[0].value.substr(33) == "..." && outlook[0].color == CYD_WHITE);
    assert(graphics.roundRects.size() == 1 && graphics.roundRects[0].x == 13 &&
           graphics.roundRects[0].y == 180 &&
           graphics.roundRects[0].color == COLOR_PANEL_OUTLINE);
    graphics.texts.clear();
    values["pages4.om-weatherdesc4home"] = "[{\"wthr\":\"bad\",\"clr\":\"unknown\"}]";
    refreshHomeScreen();
    assert(outlookLines().size() == 1 && outlookLines()[0].value == "Invalid outlook data");
    graphics.texts.clear();
    values["pages4.om-weatherdesc4home"] = "[]";
    refreshHomeScreen();
    assert(outlookLines().size() == 1 && outlookLines()[0].value == "No outlook data");
    graphics.texts.clear();
    values["pages4.om-weatherdesc4home"] =
        "[{\"wthr\":\"  --- Monday ---  \",\"clr\":\"CYD_GREEN\"}]";
    refreshHomeScreen();
    assert(outlookLines().size() == 1 && outlookLines()[0].value == "  --- Monday ---  " &&
           outlookLines()[0].color == CYD_GREEN);
    graphics.texts.clear();
    values.erase("pages4.om-weatherdesc4home");
    refreshHomeScreen();
    assert(outlookLines().size() == 1 && outlookLines()[0].value == "Loading...");

    graphics.rects.clear();
    values["alerts.nbr-alerts"] = "1";
    refreshHomeScreen();
    refreshHomeTime();
    for (const auto &rect : graphics.rects)
        assert(rect.x + rect.w <= 13 || rect.x >= 246 ||
               rect.y + rect.h <= 180 || rect.y >= 230);
    handleHomeTouch(20, 174);
    assert(alertOpened);
    assert(destination == Destination::None);
    alertOpened = false;
    handleHomeTouch(20, 180);
    assert(!alertOpened);
    assert(destination == Destination::Conditions);
    destination = Destination::None;
    graphics.texts.clear();
    values["alerts.nbr-alerts"] = "0";
    values["currentpressure"] = "1013";
    values["hours24pressure"] = "1013";
    refreshHomeScreen();
    bool conditionFits = false;
    for (const auto &text : graphics.texts)
        if (text.color == CYD_CYAN && text.font == FONT_SANS_LARGE)
        {
            int16_t x1, y1;
            uint16_t width, height;
            gfx->setFont(text.font);
            gfx->getTextBounds(text.value.c_str(), text.x, text.y,
                               &x1, &y1, &width, &height);
            conditionFits = y1 + height <= 180;
        }
    assert(conditionFits);
    values["pages.lifehacks"] = "Another fact";
    testMillis += 300000;
    graphics.rects.clear();
    refreshHomeFact();
    for (const auto &rect : graphics.rects)
        assert(rect.y >= 230);
    std::puts("Barometer widget and Home integration tests passed.");
}
