#include "app.h"
#include "local_temperature_history.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

LocalTemperatureHistory localTemperatureHistory;
AppState state = {};
TestGraphics graphics;
TestGraphics *gfx = &graphics;
TestSerial Serial;
static int homeVisits;
static int draws;
static bool sensorAvailable;
static float sensorTemperature;
static std::vector<LineChartPoint> chartPoints;
static LineChartWidgetOptions *recordedChart;

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

void drawLocalTemperatureScreen();
void enterLocalTemperatureScreen();
void refreshLocalTemperatureResults();
void handleLocalTemperatureTouch(int, int);
void clearScreen(uint16_t) { ++draws; graphics.texts.clear(); graphics.voltage.clear(); }
void titleBar(const char *) {}
void drawNav1(const char *) {}
void drawNav5(const char *) {}
void setBodyFont() { graphics.textCharacterWidth = 8; }
void setDefaultFont() { graphics.textCharacterWidth = 6; }
bool navPressed1(int x, int y) { return x == 1 && y == 1; }
void enterHomeScreen() { ++homeVisits; }
void drawCurrentScreen() { drawLocalTemperatureScreen(); }
bool temperatureSensorFahrenheit(float &fahrenheit)
{
    if (!sensorAvailable)
        return false;
    fahrenheit = sensorTemperature;
    return true;
}

static const TestGraphics::Text *findText(const char *value)
{
    for (const auto &text : graphics.texts)
        if (text.value == value)
            return &text;
    return nullptr;
}

LineChartWidgetOptions::LineChartWidgetOptions()
    : x(0), y(0), width(0), height(0), minimumX(0), maximumX(0),
      minimumY(0), maximumY(0), showAxes(true), showGrid(true), alignHorizontalGridToYTicks(false),
      showPointMarkers(false), showYScale(false), yTickInterval(0),
      yLabelInterval(0), yLabelDecimalPlaces(0), backgroundColor(0), lineColor(0),
      axisColor(0), gridColor(0), labelColor(0), zeroBarColor(0), pastForecastX(0),
      forecastBarInterval(0), referenceLineY(0), referenceLineColor(0),
      futureLineStartX(0), futureLineColor(0), rangeBarsStartAtX(false), lineWidth(1)
{
}

bool drawLineChartWidget(const LineChartWidgetOptions &options,
                         const LineChartPoint *points, size_t count)
{
    static LineChartWidgetOptions copy;
    copy = options;
    recordedChart = &copy;
    chartPoints.clear();
    if (count)
        chartPoints.assign(points, points + count);
    return true;
}

int main()
{
    localTemperatureHistory.begin(0);
    enterLocalTemperatureScreen();
    check(state.currentScreen == SCREEN_LOCAL_TEMPERATURE && chartPoints.empty() &&
          findText("Waiting for a temperature reading"), "empty page opens");
    check(recordedChart->minimumY == 0 && recordedChart->maximumY == 10 &&
          recordedChart->yTickInterval == 5 && recordedChart->yLabelInterval == 5 &&
          recordedChart->alignHorizontalGridToYTicks,
          "empty chart uses five-degree grid and labels");
    const TestGraphics::Text *current = findText("Now: -- F");
    check(current && current->color == CYD_ORANGE && current->y == 54 &&
          current->x + static_cast<int>(current->value.size() * 8) == SCREEN_WIDTH - 15,
          "unavailable current reading is orange and right aligned");
    const int initialDraws = draws;
    refreshLocalTemperatureResults();
    check(draws == initialDraws, "unchanged history does not redraw");

    localTemperatureHistory.advance(60000);
    localTemperatureHistory.record(70.0);
    localTemperatureHistory.advance(120000);
    localTemperatureHistory.record(NAN);
    refreshLocalTemperatureResults();
    check(draws == initialDraws + 1 && chartPoints.size() == 2 &&
          chartPoints[0].x == 1 && chartPoints[0].y == 70 &&
          std::isnan(chartPoints[1].y), "new samples and gaps redraw the chart");
    check(recordedChart->minimumX == 0 && recordedChart->maximumX == 2 &&
          recordedChart->minimumY == 65 && recordedChart->maximumY == 75 &&
          recordedChart->yTickInterval == 5 && recordedChart->yLabelInterval == 5 &&
          recordedChart->showPointMarkers && recordedChart->lineColor == CYD_ORANGE,
          "chart spans startup and shows an isolated valid sample");

    localTemperatureHistory.advance(180000);
    localTemperatureHistory.record(-10);
    sensorAvailable = true;
    sensorTemperature = -10;
    refreshLocalTemperatureResults();
    check(chartPoints.size() == 3 && recordedChart->minimumY == -15 &&
          recordedChart->maximumY == 75 && recordedChart->yTickInterval == 5 &&
          recordedChart->yLabelInterval == 5 && !recordedChart->showPointMarkers,
          "chart rescales for new readings");
    current = findText("Now: -10.0 F");
    check(current && current->color == CYD_ORANGE && current->y == 54 &&
          current->x + static_cast<int>(current->value.size() * 8) == SCREEN_WIDTH - 15,
          "current reading is orange and right aligned");
    check(findText("Min: -10.0 F   Max: 70.0 F") != nullptr,
          "min and max remain visible");
    sensorTemperature = 72.5f;
    refreshLocalTemperatureResults();
    check(findText("Now: 72.5 F") != nullptr,
          "current reading refreshes even without a new history entry");
    sensorAvailable = false;
    refreshLocalTemperatureResults();
    check(findText("Now: -- F") != nullptr,
          "sensor failure does not display a stale current temperature");
    sensorAvailable = true;
    sensorTemperature = 1000000000;
    localTemperatureHistory.advance(240000);
    localTemperatureHistory.record(-1000000000);
    localTemperatureHistory.record(1000000000);
    refreshLocalTemperatureResults();
    const TestGraphics::Text *summary = findText("Min: -1000000000.0 F   Max: 1000000000.0 F");
    current = findText("Now: 1000000000.0 F");
    check(summary && current && summary->y == 46 &&
          summary->x + static_cast<int>(summary->value.size() * 6) < current->x,
          "long summary uses a smaller font without overlapping current");
    check(std::fmod(recordedChart->minimumY, 5) == 0 &&
          std::fmod(recordedChart->yTickInterval, 5) == 0 &&
          std::fmod(recordedChart->minimumY, recordedChart->yLabelInterval) == 0 &&
          std::fmod(recordedChart->yLabelInterval, recordedChart->yTickInterval) == 0 &&
          (recordedChart->maximumY - recordedChart->minimumY) /
              recordedChart->yTickInterval <= recordedChart->height - 9 &&
          (recordedChart->maximumY - recordedChart->minimumY) /
              recordedChart->yLabelInterval <= (recordedChart->height - 9) / 8.0,
          "extreme ranges keep a drawable five-degree-aligned scale");

    localTemperatureHistory.begin(0);
    localTemperatureHistory.record(-40);
    localTemperatureHistory.advance(60000);
    localTemperatureHistory.record(100);
    refreshLocalTemperatureResults();
    check(recordedChart->minimumY == -50 && recordedChart->maximumY == 105 &&
          recordedChart->yTickInterval == 5 && recordedChart->yLabelInterval == 10,
          "wide ranges retain five-degree grid lines with less frequent labels");

    localTemperatureHistory.begin(0);
    localTemperatureHistory.record(-10);
    localTemperatureHistory.advance(86400000UL);
    localTemperatureHistory.record(70);
    refreshLocalTemperatureResults();
    check(recordedChart->minimumX == 0 && recordedChart->maximumX == 1440 &&
          findText("Startup") && chartPoints.size() == 2,
          "chart includes the 24-hour boundary");
    localTemperatureHistory.advance(86700000UL);
    localTemperatureHistory.record(72);
    refreshLocalTemperatureResults();
    check(recordedChart->minimumX == 5 && recordedChart->maximumX == 1445 &&
          findText("24h ago") && chartPoints.size() == 2 &&
          chartPoints[0].y == 70 &&
          findText("Min: 70.0 F   Max: 72.0 F"),
          "chart scrolls and excludes expired points from the range");
    handleLocalTemperatureTouch(1, 1);
    check(homeVisits == 1, "Back returns home");
    std::puts("Local temperature screen tests passed");
}
