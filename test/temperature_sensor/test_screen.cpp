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
void setBodyFont() {}
void setDefaultFont() {}
bool navPressed1(int x, int y) { return x == 1 && y == 1; }
void enterHomeScreen() { ++homeVisits; }
void drawCurrentScreen() { drawLocalTemperatureScreen(); }

LineChartWidgetOptions::LineChartWidgetOptions()
    : x(0), y(0), width(0), height(0), minimumX(0), maximumX(0),
      minimumY(0), maximumY(0), showAxes(true), showGrid(true),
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
          graphics.voltage == "Waiting for a temperature reading", "empty page opens");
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
          recordedChart->minimumY < 70 && recordedChart->maximumY > 70 &&
          recordedChart->showPointMarkers && recordedChart->lineColor == CYD_ORANGE,
          "chart spans startup and shows an isolated valid sample");

    localTemperatureHistory.advance(180000);
    localTemperatureHistory.record(-10);
    refreshLocalTemperatureResults();
    check(chartPoints.size() == 3 && recordedChart->minimumY < -10 &&
          recordedChart->maximumY > 70 && !recordedChart->showPointMarkers,
          "chart rescales for new readings");
    handleLocalTemperatureTouch(1, 1);
    check(homeVisits == 1, "Back returns home");
    std::puts("Local temperature screen tests passed");
}
