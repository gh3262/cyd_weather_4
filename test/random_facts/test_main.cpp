#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "adafruitio/random_facts.h"
#include "widgets/thermometer_widget.h"
#include "widgets/wind_widget.h"
#include <cassert>
#include <cstring>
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
static uint32_t revision = 0, rng = 1;
static size_t randomCalls = 0;
static bool alertOpened = false;
static bool localTemperatureOpened = false;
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
void enterRandomFactsScreen() {}
void enterWindScreen() {}
void enterTemperaturesScreen() {}
void enterLocalTemperatureScreen() { localTemperatureOpened = true; }
void enterBarometerScreen() {}
void enterEightHourOutlookScreen() {}
void enterSnapshotScreen() {}
void enterForecastScreen() {}
void enterDetailsScreen() {}
void enterSystemScreen() {}

static std::vector<TestGraphics::Text> factLines()
{
    std::vector<TestGraphics::Text> lines;
    for (const auto &text : gfx->texts)
        if (text.y >= NAV_Y - 29 && text.x < 340)
        {
            assert(text.font == nullptr && text.size == 1);
            assert(text.x == 6 && text.x + text.value.size() * 6 <= 340 - 6);
            assert(text.y + 8 <= NAV_Y - 2);
            lines.push_back(text);
        }
    return lines;
}

int main(int argc, char **argv)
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
    bool foundLocalTemperature = false;
    for (const auto &entry : gfx->texts)
        if (entry.color == CYD_ORANGE && entry.value == "-- F")
        {
            foundLocalTemperature = true;
            int16_t x1, y1;
            uint16_t width, height;
            gfx->setFont(entry.font);
            gfx->setTextSize(entry.size);
            gfx->getTextBounds(entry.value.c_str(), entry.x, entry.y, &x1, &y1, &width, &height);
            handleHomeTouch(x1 + width / 2, y1 + height / 2);
            assert(localTemperatureOpened);
            localTemperatureOpened = false;
            handleHomeTouch(x1 - 1, y1 + height / 2);
            assert(!localTemperatureOpened);
            break;
        }
    assert(foundLocalTemperature);
    if (argc == 2 && std::strcmp(argv[1], "--local-temperature-touch-only") == 0)
    {
        testSensorAvailable = true;
        testSensorFahrenheit = -40;
        values["feed-avg"] = "-100";
        drawHomeScreen();
        bool foundUpdatedTemperature = false;
        for (const auto &entry : gfx->texts)
            if (entry.color == CYD_ORANGE && entry.value == "-40 F")
            {
                foundUpdatedTemperature = true;
                int16_t x1, y1;
                uint16_t width, height;
                gfx->setFont(entry.font);
                gfx->setTextSize(entry.size);
                gfx->getTextBounds(entry.value.c_str(), entry.x, entry.y,
                                   &x1, &y1, &width, &height);
                handleHomeTouch(x1 + width / 2, y1 + height / 2);
                assert(localTemperatureOpened);
                break;
            }
        assert(foundUpdatedTemperature);
        return 0;
    }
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
    assert(lines.size() == 3 && lines[0].value.size() == 54);
    assert(lines[1].value.size() == 54 && lines[2].value.substr(51) == "...");
    values["pages.lifehacks"] = std::string(54, 'x') + " " + std::string(54, 'y') + " " +
        std::string(48, 'y') + std::string(6, ' ') + "more";
    drawHomeScreen();
    assert(factLines()[2].value == std::string(48, 'y') + "...");
    values["pages.lifehacks"] =
        std::string(38, 'a') + " first line " +
        std::string(38, 'b') + " second line Third line stays complete.";
    drawHomeScreen();
    lines = factLines();
    assert(lines.size() == 3);
    assert(lines[0].value + " " + lines[1].value + " " + lines[2].value ==
           values["pages.lifehacks"].c_str());
    assert(lines[1].y == lines[0].y + 9 && lines[2].y == lines[1].y + 9);
    values["pages.lifehacks"] = std::string(162, 'x');
    drawHomeScreen();
    assert(factLines().size() == 3 && factLines()[2].value == std::string(54, 'x'));
    gfx->texts.clear();
    gfx->rects.clear();
    values["pages.lifehacks"] = "Short replacement";
    testMillis += 300000;
    refreshHomeFact();
    assert(factLines().size() == 1 && factLines()[0].value == "Short replacement");
    assert(gfx->rects.size() == 1 && gfx->rects[0].y == NAV_Y - 29 &&
           gfx->rects[0].h == 27 && gfx->rects[0].w == 340);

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
    assert(gfx->texts.back().font == FONT_SANS_LARGE);
    assert(gfx->texts.back().x + 2 + 8 * 20 < 251);
    testTime = "No Time";
    refreshHomeTime();
    assert(gfx->texts.back().value == "No Time");

    assert(std::find(activeFeeds.begin(), activeFeeds.end(),
                     "currenttemperatureapparent") != activeFeeds.end());
    assert(gfx->roundRects.size() == 1 && gfx->circles.size() == 2);
    const auto bulb = gfx->circles[0];
    assert(gfx->roundRects[0].x == 402 && bulb.x == 411);
    assert(gfx->circles[1].x == 296);
    assert(bulb.x == 401 + 10 && gfx->circles[1].x == 276 + 20);
    assert(std::fabs((bulb.radius * 2 + 1) - gfx->roundRects[0].w * 1.15f) <= 1.0f);
    assert(bulb.x - bulb.radius >= 320 && bulb.y + bulb.radius < NAV_Y);
    gfx->rects.clear();
    gfx->roundRects.clear();
    refreshHomeScreen();
    assert(gfx->rects.empty() && gfx->roundRects.empty());
    values["currenttemperatureapparent"] = "80";
    refreshHomeScreen();
    assert(gfx->roundRects.size() == 1);
    assert(gfx->rects[0].x == 342 && gfx->rects[0].w == 138);
    assert(gfx->rects[0].y == HEADER_HEIGHT &&
           gfx->rects[0].h == NAV_Y - HEADER_HEIGHT);
    assert(gfx->rects.size() == 3); // Clear, actual fill, apparent fill.
    gfx->rects.clear();
    gfx->roundRects.clear();
    values["feed-avg"] = "73";
    refreshHomeScreen();
    assert(gfx->roundRects.size() == 1);
    assert(gfx->rects[0].x == 0 && gfx->rects[0].w == 245);
    gfx->rects.clear();
    refreshHomeTime();
    assert(gfx->rects[0].x + gfx->rects[0].w <= 245);
    values["pages.lifehacks"] = "Another fact";
    drawHomeScreen();
    for (const auto &rect : gfx->rects)
        assert(rect.x >= 342 || rect.x + rect.w <= 342);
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
    // The standalone dial has an 85-pixel outline on a brown background,
    // four five-pixel cardinal ticks and four three-pixel diagonal ticks,
    // and an arrow whose tip follows compass bearings.
    const int expectedTipX[] = {0, 34, 0, -34};
    const int expectedTipY[] = {-34, 0, 34, 0};
    for (int i = 0; i < 4; ++i)
    {
        clearScreen(0);
        assert(drawWindWidget(231, 35, 12, i * 90.0f, CYD_BROWN));
        assert(gfx->outlines.size() == 1 && gfx->outlines[0].radius == 42);
        assert(gfx->circles.size() == 1 && gfx->circles[0].radius == 45);
        assert(gfx->circles[0].x == 276 && gfx->circles[0].y == 80 &&
               gfx->circles[0].color == CYD_BROWN);
        assert(gfx->lines.size() == 9 && gfx->triangles.size() == 1);
        for (size_t tick = 0; tick < 4; ++tick)
        {
            const auto line = gfx->lines[tick];
            assert(std::abs(line.x1 - line.x0) + std::abs(line.y1 - line.y0) + 1 == 5);
        }
        for (size_t tick = 4; tick < 8; ++tick)
        {
            const auto line = gfx->lines[tick];
            assert(std::abs(line.x1 - line.x0) + 1 == 3);
            assert(std::abs(line.y1 - line.y0) + 1 == 3);
        }
        const auto tip = gfx->triangles[0];
        assert(tip.x0 == 276 + expectedTipX[i] && tip.y0 == 80 + expectedTipY[i]);
        const auto speed = gfx->texts[0];
        assert(speed.value == "12" && speed.x + 12 == 276 && speed.y + 8 == 80);
        assert(gfx->rects.back().color == CYD_BROWN);
        for (const auto &rect : gfx->rects)
            assert(rect.x >= 231 && rect.x + rect.w <= 322 &&
                   rect.y >= 35 && rect.y + rect.h <= 126);
    }
    clearScreen(0);
    assert(drawWindWidget(231, 35, -1, NAN, CYD_BROWN));
    assert(gfx->triangles.empty() && gfx->texts[0].value == "--");
    clearScreen(0);
    assert(!drawWindWidget(231, 35, -2, 0, CYD_BROWN));
    assert(gfx->rects.empty());

    values["currentwindspeed"] = "12.6";
    values["currentwinddirection"] = " ne ";
    drawHomeScreen();
    assert(std::find(activeFeeds.begin(), activeFeeds.end(), "currentwindspeed") != activeFeeds.end());
    assert(std::find(activeFeeds.begin(), activeFeeds.end(), "currentwinddirection") != activeFeeds.end());
    assert(gfx->texts.back().value == "13");
    assert(gfx->triangles.size() == 1);
    assert(gfx->triangles[0].x0 > 296 && gfx->triangles[0].y0 < 80);
    gfx->rects.clear();
    refreshHomeTime();
    for (const auto &rect : gfx->rects)
        assert(rect.x + rect.w <= 245);
    gfx->rects.clear();
    gfx->triangles.clear();
    refreshHomeScreen();
    assert(gfx->rects.empty() && gfx->triangles.empty());
    values["currentwinddirection"] = "S";
    refreshHomeScreen();
    assert(gfx->rects[0].x == 251 && gfx->rects[0].y == HEADER_HEIGHT + 5);
    assert(gfx->triangles.size() == 1 && gfx->triangles[0].y0 > 80);
    gfx->rects.clear();
    values["feed-avg"] = "73";
    values["currentpressure"] = "1030";
    refreshHomeScreen();
    for (const auto &rect : gfx->rects)
        assert(rect.x >= 342 || rect.x + rect.w <= 245);
    gfx->triangles.clear();
    values["currentwinddirection"] = "bad direction";
    values["currentwindspeed"] = "-1";
    refreshHomeScreen();
    assert(gfx->triangles.empty() && gfx->texts.back().value == "--");
    values["currentwinddirection"] = "W";
    values["currentwindspeed"] = "0";
    refreshHomeScreen();
    assert(gfx->texts.back().value == "0" && gfx->triangles.back().x0 < 296);
    std::puts("Random fact selection and Home layout/timer tests passed.");
}
