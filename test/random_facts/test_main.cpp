#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "adafruitio/random_facts.h"
#include "widgets/thermometer_widget.h"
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
static uint32_t revision = 0, rng = 1;
static size_t randomCalls = 0;
static bool alertOpened = false;
static std::vector<std::string> activeFeeds;
uint32_t esp_random() { ++randomCalls; rng = rng * 1664525U + 1013904223U; return rng; }
bool AdafruitIOManager::getFeedValue(const char *key, String &value) const
{
    auto found = values.find(key);
    if (found == values.end())
        return false;
    value = found->second;
    return true;
}
uint32_t AdafruitIOManager::getCacheRevision() const { return revision; }
bool AdafruitIOManager::setActiveFeeds(const char *const keys[], size_t count)
{
    activeFeeds.clear();
    for (size_t i = 0; i < count; ++i)
        activeFeeds.emplace_back(keys[i]);
    return true;
}
void drawCurrentScreen() { drawHomeScreen(); }
void enterAlertsScreen() { alertOpened = true; }
void enterSnapshotScreen() {}
void enterForecastScreen() {}
void enterDetailsScreen() {}
void enterSystemScreen() {}

static std::vector<TestGraphics::Text> factLines()
{
    std::vector<TestGraphics::Text> lines;
    for (const auto &text : gfx->texts)
        if (text.y >= NAV_Y - 29 && text.x < 320)
        {
            assert(text.font == nullptr && text.size == 1);
            assert(text.x == 6 && text.x + text.value.size() * 6 <= 320 - 6);
            assert(text.y + 8 <= NAV_Y - 2);
            lines.push_back(text);
        }
    return lines;
}

int main()
{
    String text = "unchanged";
    assert(!chooseRandomFact(text) && text == "unchanged");
    values["pages.lifehacks"] = " \r\n ";
    values["pages.todayfact"] = "  Today fact  ";
    assert(chooseRandomFact(text) && text == "Today fact");
    values["pages.lifehacks"] = "Life hack";
    values["pages.uselessfacts"] = "Useless fact";
    std::map<std::string, int> selected;
    for (int i = 0; i < 9000; ++i)
    {
        assert(chooseRandomFact(text));
        ++selected[text.c_str()];
    }
    assert(selected.size() == 3);
    for (const auto &entry : selected)
        assert(entry.second > 2600 && entry.second < 3400);

    values.clear();
    drawHomeScreen();
    assert(factLines().empty());
    values["pages.lifehacks"] =
        "Drinking chocolate milk has been proven to help relieve muscle soreness after a workout.";
    ++revision;
    refreshHomeFact();
    auto lines = factLines();
    assert(lines.size() == 2);
    assert(lines[0].value + " " + lines[1].value == values["pages.lifehacks"].c_str());
    const size_t calls = randomCalls;
    gfx->texts.clear();
    values["pages.lifehacks"] = "New fact";
    ++revision;
    testMillis = 299999;
    refreshHomeFact();
    assert(randomCalls == calls && factLines().empty());
    testMillis = 300000;
    refreshHomeFact();
    assert(factLines().size() == 1 && factLines()[0].value == "New fact");
    gfx->texts.clear();
    refreshHomeFact();
    assert(factLines().empty());

    values["pages.lifehacks"] = std::string(250, 'x');
    drawHomeScreen();
    lines = factLines();
    assert(lines.size() == 3 && lines[0].value.size() == 51);
    assert(lines[1].value.size() == 51 && lines[2].value.substr(48) == "...");
    values["pages.lifehacks"] = std::string(51, 'x') + " " + std::string(51, 'y') + " " +
        std::string(45, 'y') + std::string(6, ' ') + "more";
    drawHomeScreen();
    assert(factLines()[2].value == std::string(45, 'y') + "...");
    values["pages.lifehacks"] =
        std::string(35, 'a') + " first line " +
        std::string(35, 'b') + " second line Third line stays complete.";
    drawHomeScreen();
    lines = factLines();
    assert(lines.size() == 3);
    assert(lines[0].value + " " + lines[1].value + " " + lines[2].value ==
           values["pages.lifehacks"].c_str());
    assert(lines[1].y == lines[0].y + 9 && lines[2].y == lines[1].y + 9);
    values["pages.lifehacks"] = std::string(153, 'x');
    drawHomeScreen();
    assert(factLines().size() == 3 && factLines()[2].value == std::string(51, 'x'));
    gfx->texts.clear();
    gfx->rects.clear();
    values["pages.lifehacks"] = "Short replacement";
    testMillis += 300000;
    refreshHomeFact();
    assert(factLines().size() == 1 && factLines()[0].value == "Short replacement");
    assert(gfx->rects.size() == 1 && gfx->rects[0].y == NAV_Y - 29 &&
           gfx->rects[0].h == 27 && gfx->rects[0].w == 320);

    // Alert/weather redraws must not erase or overlap the fact strip.
    values["alerts.nbr-alerts"] = "2";
    gfx->rects.clear();
    refreshHomeScreen();
    for (const auto &rect : gfx->rects)
        assert(rect.y + rect.h <= NAV_Y - 31);
    handleHomeTouch(20, 170);
    assert(alertOpened);
    alertOpened = false;
    handleHomeTouch(240, 244);
    assert(!alertOpened);

    values["alerts.nbr-alerts"] = "0";
    values["feed-avg"] = "72";
    values["currentpressure"] = "1025";
    values["hours24pressure"] = "1025";
    testTime = "09:05 AM";
    drawHomeScreen();
    const auto temperature = gfx->texts[0];
    const auto time = gfx->texts[1];
    const auto condition = gfx->texts[2];
    assert(time.value == "9:05 AM" && time.x + 2 == 6);
    assert(time.y - 34 == HEADER_HEIGHT + 6);
    assert(temperature.value == "72 F" && temperature.x + 2 == 6);
    assert(temperature.y - 34 == time.y - 34 + 60);
    assert(condition.value != "--" && condition.x + 2 == 6);
    assert(condition.y - 25 == temperature.y - 34 + 60);
    assert(condition.y - 25 + 35 < NAV_Y - 20);
    gfx->texts.clear();
    gfx->rects.clear();
    refreshHomeTime();
    assert(gfx->texts[0].value == "9:05 AM");
    assert(gfx->rects[0].y + gfx->rects[0].h == temperature.y - 34);
    testTime = "12:05 PM";
    refreshHomeTime();
    assert(gfx->texts.back().value == "12:05 PM");
    testTime = "No Time";
    refreshHomeTime();
    assert(gfx->texts.back().value == "No Time");

    assert(std::find(activeFeeds.begin(), activeFeeds.end(),
                     "currenttemperatureapparent") != activeFeeds.end());
    assert(gfx->roundRects.size() == 1 && gfx->circles.size() == 1);
    const auto bulb = gfx->circles[0];
    assert(std::fabs((bulb.radius * 2 + 1) - gfx->roundRects[0].w * 1.15f) <= 1.0f);
    assert(bulb.x - bulb.radius >= 320 && bulb.y + bulb.radius < NAV_Y);
    gfx->rects.clear();
    gfx->roundRects.clear();
    refreshHomeScreen();
    assert(gfx->rects.empty() && gfx->roundRects.empty());
    values["currenttemperatureapparent"] = "80";
    refreshHomeScreen();
    assert(gfx->roundRects.size() == 1);
    assert(gfx->rects[0].x == 320 && gfx->rects[0].w == 160);
    assert(gfx->rects[0].y == HEADER_HEIGHT &&
           gfx->rects[0].h == NAV_Y - HEADER_HEIGHT);
    assert(gfx->rects.size() == 3); // Clear, actual fill, apparent fill.
    gfx->rects.clear();
    gfx->roundRects.clear();
    values["feed-avg"] = "73";
    refreshHomeScreen();
    assert(gfx->roundRects.size() == 1);
    assert(gfx->rects[0].x == 0 && gfx->rects[0].w == 320);
    gfx->rects.clear();
    refreshHomeTime();
    assert(gfx->rects[0].x + gfx->rects[0].w <= 320);
    values["pages.lifehacks"] = "Another fact";
    drawHomeScreen();
    for (const auto &rect : gfx->rects)
        assert(rect.x >= 320 || rect.x + rect.w <= 320);
    values.erase("feed-avg");
    gfx->roundRects.clear();
    refreshHomeScreen();
    assert(gfx->roundRects.empty());
    values["feed-avg"] = "72";

    // A page entry selects again, including across millis rollover.
    testMillis = UINT32_MAX - 100;
    values["pages.lifehacks"] = "Before rollover";
    drawHomeScreen();
    gfx->texts.clear();
    values["pages.lifehacks"] = "After rollover";
    testMillis += 299999;
    refreshHomeFact();
    assert(factLines().empty());
    ++testMillis;
    refreshHomeFact();
    assert(factLines()[0].value == "After rollover");
    for (int width : {56, 80, 160})
    {
        for (int height : {80, NAV_Y - HEADER_HEIGHT})
        {
            ThermometerWidgetOptions options;
            options.width = width;
            options.height = height;
            options.showCelsiusScale = width >= 80;
            gfx->circles.clear();
            gfx->roundRects.clear();
            assert(drawThermometerWidget(options));
            const auto circle = gfx->circles[0];
            const auto tube = gfx->roundRects[0];
            const int diameter = circle.radius * 2 + 1;
            assert(diameter > tube.w);
            assert(std::fabs(diameter - tube.w * 1.15f) <= 1.0f);
            assert(circle.x - circle.radius >= options.x);
            assert(circle.x + circle.radius < options.x + options.width);
            assert(circle.y + circle.radius < options.y + options.height);
        }
    }
    std::puts("Random fact selection and Home layout/timer tests passed.");
}
