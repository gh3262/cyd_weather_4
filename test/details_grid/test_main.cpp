#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "widgets/thermometer_widget.h"
#include <cassert>
#include <string>
#include <vector>

AppState state = {SCREEN_DETAILS};
TestSerial Serial;
TestGraphics graphics;
TestGraphics *gfx = &graphics;
AdafruitIOManager adafruitIOManager;

struct Button { int x, y, width, height; std::string label; };
static std::vector<Button> buttons;
static std::vector<std::string> navLabels;
static int panelCalls = 0;

void TestGraphics::fillRoundRect(int x, int y, int width, int height, int radius, uint16_t color)
{
    assert(x == 5 && y == HEADER_HEIGHT + 5 && width == SCREEN_WIDTH - 10);
    assert(y + height == NAV_Y - 5 && radius == 8 && color == COLOR_PANEL_FILL);
    ++panelCalls;
}
void TestGraphics::drawRoundRect(int x, int y, int width, int height, int radius, uint16_t color)
{
    assert(x == 5 && y == HEADER_HEIGHT + 5 && width == SCREEN_WIDTH - 10);
    assert(y + height == NAV_Y - 5 && radius == 8 && color == COLOR_PANEL_OUTLINE);
    ++panelCalls;
}

void clearScreen(uint16_t) { buttons.clear(); navLabels.clear(); }
void titleBar(const char *) {}
void drawButton(int x, int y, int width, int height, const char *label, uint16_t, uint16_t)
{ buttons.push_back({x, y, width, height, label}); }
void drawNav1(const char *label) { navLabels.emplace_back(label); }
void drawNav2(const char *label) { navLabels.emplace_back(label); }
void drawNav4(const char *label) { navLabels.emplace_back(label); }
void drawNav5(const char *label) { navLabels.emplace_back(label); }
bool buttonPressed(int tx, int ty, int x, int y, int width, int height)
{ return tx >= x && tx <= x + width && ty >= y && ty <= y + height; }
bool navPressed1(int x, int y)
{ return buttonPressed(x, y, NAV_X1, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool parseTemperatureFeedValue(const String &, float &value) { value = 70; return true; }
void drawCurrentScreen() { drawDetailsScreen(); }
void enterHomeScreen() { state.currentScreen = SCREEN_HOME; }
void enterTemperaturesScreen() { state.currentScreen = SCREEN_TEMPERATURES; }
void enterWindScreen() { state.currentScreen = SCREEN_WIND; }
void enterBarometerScreen() { state.currentScreen = SCREEN_BAROMETER; }
void enterCloudsScreen() { state.currentScreen = SCREEN_CLOUDS; }
void enterPrecipitationScreen() { state.currentScreen = SCREEN_PRECIPITATION; }
void enterHumidityScreen() { state.currentScreen = SCREEN_HUMIDITY; }
void enterAstronomicalScreen() { state.currentScreen = SCREEN_ASTRONOMICAL; }
void enterAqiScreen() { state.currentScreen = SCREEN_AQI; }
void enterDegreeDaysSummaryScreen() { state.currentScreen = SCREEN_DEGREE_DAYS_SUMMARY; }
void enterEightHourOutlookScreen() { state.currentScreen = SCREEN_8_HOUR_OUTLOOK; }

ThermometerWidgetOptions::ThermometerWidgetOptions()
    : x(0), y(HEADER_HEIGHT), width(80), height(NAV_Y - HEADER_HEIGHT),
      minimumTemperature(0), maximumTemperature(100), temperature(50),
      showCelsiusScale(false), hasApparentTemperature(false), apparentTemperature(50),
      backgroundColor(0), outlineColor(0), tickColor(0), freezingColor(0),
      temperatureColor(0), apparentColor(0), labelColor(0) {}
bool drawThermometerWidget(const ThermometerWidgetOptions &options)
{
    assert(options.x == 333 && options.width == 134 && options.showCelsiusScale);
    assert(options.y == HEADER_HEIGHT + 10 && options.height == NAV_Y - HEADER_HEIGHT - 20);
    assert(options.backgroundColor == COLOR_PANEL_FILL);
    return true;
}

int main()
{
    enterDetailsScreen();
    assert(panelCalls == 2);
    assert(buttons.size() == 10);
    assert((navLabels == std::vector<std::string>{"Back", "Home"}));
    const char *labels[] = {
        "Temperature", "Wind", "Barometer", "Clouds", "Precipitation", "Humidity", "Astronomical", "AQI",
        "Degree Days", "Conditions"
    };
    const Screen targets[] = {
        SCREEN_TEMPERATURES, SCREEN_WIND, SCREEN_BAROMETER, SCREEN_CLOUDS,
        SCREEN_PRECIPITATION, SCREEN_HUMIDITY, SCREEN_ASTRONOMICAL, SCREEN_AQI,
        SCREEN_DEGREE_DAYS_SUMMARY, SCREEN_8_HOUR_OUTLOOK
    };
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        const Button &button = buttons[i];
        assert(button.label == labels[i]);
        assert(button.x == (i % 2 == 0 ? 14 : 167));
        assert(button.y == 44 + static_cast<int>(i / 2) * 47);
        assert(button.width == 149 && button.height == 43);
        assert(button.x + button.width < 320 && button.y + button.height < NAV_Y);
        state.currentScreen = SCREEN_DETAILS;
        handleDetailsTouch(button.x + button.width / 2, button.y + button.height / 2);
        assert(state.currentScreen == targets[i]);
    }
    state.currentScreen = SCREEN_DETAILS;
    handleDetailsTouch(NAV_X2 + NAV_WIDTH / 2, NAV_Y + NAV_HEIGHT / 2);
    assert(state.currentScreen == SCREEN_DETAILS);
    handleDetailsTouch(NAV_X4 + NAV_WIDTH / 2, NAV_Y + NAV_HEIGHT / 2);
    assert(state.currentScreen == SCREEN_DETAILS);
    handleDetailsTouch(NAV_X1 + NAV_WIDTH / 2, NAV_Y + NAV_HEIGHT / 2);
    assert(state.currentScreen == SCREEN_HOME);
    std::puts("PASS: Details grid layout and navigation");
}
