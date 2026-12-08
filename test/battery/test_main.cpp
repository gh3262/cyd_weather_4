#include "app.h"
#include "battery/battery_history.h"
#include "widgets/line_chart_widget.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

BatteryHistory batteryHistory;
AppState state = {};
TestGraphics graphics;
TestGraphics *gfx = &graphics;
TestSerial Serial;
static uint32_t voltage = 4120;
static int voltageReads;
static int toolsVisits;
#ifndef BATTERY_REAL_CHART
static std::vector<LineChartPoint> chartPoints;
static LineChartWidgetOptions *recordedChart;
#endif

void clearScreen(uint16_t) { graphics.voltage.clear(); }
void titleBar(const char *) {}
void drawNav1(const char *) {}
void drawNav5(const char *) {}
void setBodyFont() {}
void setDefaultFont() {}
bool navPressed1(int x, int y) { return x == 1 && y == 1; }
uint32_t batteryVoltageMillivolts() { ++voltageReads; return voltage; }
void enterToolsScreen() { ++toolsVisits; }
void drawBatteryScreen();
void enterBatteryScreen();
void handleBatteryTouch(int, int);
void drawCurrentScreen() { drawBatteryScreen(); }

#ifndef BATTERY_REAL_CHART
LineChartWidgetOptions::LineChartWidgetOptions()
    : x(0), y(0), width(SCREEN_WIDTH), height(0), minimumX(0), maximumX(0),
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
    chartPoints.assign(points, points + count);
    return true;
}
#endif

int main()
{
    BatteryHistory history;
    history.begin(1000, 4000);
    check(!history.due(60999) && history.due(61000), "one-minute boundary");
    history.record(61000, 4010);
    history.record(241000, 4040);
    check(history.size() == 5 && history.at(0) == 4000 && history.at(1) == 4010 &&
          history.at(2) == BatteryHistory::MISSING && history.at(3) == BatteryHistory::MISSING &&
          history.at(4) == 4040, "delayed samples leave gaps");

    history.begin(UINT32_MAX - 30000, 4100);
    check(history.due(29999), "sampling handles millis rollover");
    history.record(29999, 4110);
    check(history.size() == 2 && history.at(1) == 4110, "rollover sample recorded");

    history.begin(0, 0);
    for (size_t i = 1; i <= BatteryHistory::CAPACITY; ++i)
        history.record(static_cast<uint32_t>(i * BatteryHistory::INTERVAL_MS),
                       static_cast<uint16_t>(i));
    check(history.size() == BatteryHistory::CAPACITY && history.at(0) == 1 &&
          history.at(BatteryHistory::CAPACITY - 1) == BatteryHistory::CAPACITY,
          "ring retains the latest 24 hours in order");
    history.record(static_cast<uint32_t>((BatteryHistory::CAPACITY * 2 + 1) *
                                         BatteryHistory::INTERVAL_MS), 4200);
    check(history.size() == BatteryHistory::CAPACITY &&
          history.at(0) == BatteryHistory::MISSING &&
          history.at(BatteryHistory::CAPACITY - 1) == 4200,
          "long delays discard old readings and leave gaps");

    batteryHistory.begin(0, 4000);
    batteryHistory.record(180000, 4200);
    enterBatteryScreen();
    check(state.currentScreen == SCREEN_BATTERY && voltageReads == 1 &&
          graphics.voltage == "Voltage: 4.120 V", "page opens with current voltage");
#ifndef BATTERY_REAL_CHART
    check(chartPoints.size() == 4 && chartPoints[0].x == -3 &&
          chartPoints[0].y == 4.0 && std::isnan(chartPoints[1].y) &&
          std::isnan(chartPoints[2].y) && chartPoints[3].x == 0 &&
          chartPoints[3].y == 4.2, "chart preserves readings and gaps");
    check(recordedChart->minimumX == -1439 && recordedChart->maximumX == 0 &&
          recordedChart->minimumY < 4.0 && recordedChart->maximumY > 4.2,
          "chart has a 24-hour axis and fits the readings");
#else
    check(graphics.pixels == 2, "actual chart draws both readings around the gap");
#endif
    voltage = 3982;
    drawBatteryScreen();
    check(voltageReads == 2 && graphics.voltage == "Voltage: 3.982 V",
          "redraw takes a fresh voltage reading");
    handleBatteryTouch(1, 1);
    check(toolsVisits == 1, "Back returns to Tools");
#ifdef BATTERY_REAL_CHART
    batteryHistory.begin(0, 0);
    for (size_t i = 1; i < BatteryHistory::CAPACITY; ++i)
        batteryHistory.record(static_cast<uint32_t>(i * BatteryHistory::INTERVAL_MS),
                              static_cast<uint16_t>(i == 1 ? 6600 : 4000));
    const int previousPixels = graphics.pixels;
    drawBatteryScreen();
    check(graphics.pixels - previousPixels == static_cast<int>(BatteryHistory::CAPACITY),
          "actual chart renders all 24 hours over the full ADC voltage range");
#endif
    std::puts("Battery tests passed");
    return 0;
}
