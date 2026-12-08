#include "app.h"
#include "battery/battery_charge.h"
#include "battery/battery_history.h"
#include "screens/content_panel.h"
#include "widgets/line_chart_widget.h"

#include <math.h>
#include <memory>
#include <new>

void drawBatteryScreen()
{
    clearScreen(COLOR_BACKGROUND);
    titleBar("BATTERY");
    drawContentPanel();
    drawNav1("Back");
    drawNav5("Home");

    const uint32_t millivolts = batteryVoltageMillivolts();
    char voltage[32];
    snprintf(voltage, sizeof(voltage), "Voltage: %lu.%03lu V (%u%%)",
             static_cast<unsigned long>(millivolts / 1000),
             static_cast<unsigned long>(millivolts % 1000),
             batteryChargePercent(millivolts));
    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setCursor(15, 54);
    gfx->print(voltage);

    const size_t count = batteryHistory.size();
    std::unique_ptr<LineChartPoint[]> points(new (std::nothrow) LineChartPoint[count]);
    if (!points && count != 0)
    {
        Serial.println("Battery: insufficient memory for chart.");
        gfx->setCursor(15, 100);
        gfx->print("Not enough memory for chart");
        return;
    }

    double minimum = millivolts / 1000.0;
    double maximum = minimum;
    for (size_t i = 0; i < count; ++i)
    {
        const uint16_t reading = batteryHistory.at(i);
        const double value = reading == BatteryHistory::MISSING ? NAN : reading / 1000.0;
        points[i] = {static_cast<double>(i) - static_cast<double>(count - 1), value};
        if (isfinite(value))
        {
            minimum = fmin(minimum, value);
            maximum = fmax(maximum, value);
        }
    }

    LineChartWidgetOptions chart;
    chart.x = 12;
    chart.y = 65;
    chart.width = SCREEN_WIDTH - 24;
    chart.height = NAV_Y - chart.y - 24;
    chart.backgroundColor = COLOR_PANEL_FILL;
    chart.minimumX = -static_cast<double>(BatteryHistory::CAPACITY - 1);
    chart.maximumX = 0;
    chart.minimumY = fmax(0.0, minimum - 0.1);
    chart.maximumY = maximum + 0.1;
    const double range = chart.maximumY - chart.minimumY;
    chart.yTickInterval = range > 2.0 ? 0.5 : range > 1.0 ? 0.2 : 0.1;
    chart.yLabelInterval = chart.yTickInterval;
    chart.yLabelDecimalPlaces = 1;
    chart.showYScale = true;
    chart.showPointMarkers = count == 1;
    if (!drawLineChartWidget(chart, points.get(), count))
    {
        Serial.println("Battery: could not draw chart.");
        setBodyFont();
        gfx->setCursor(15, 100);
        gfx->print("Could not draw history");
        return;
    }

    setDefaultFont();
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setCursor(12, NAV_Y - 18);
    gfx->print("24h ago");
    gfx->setCursor(SCREEN_WIDTH - 30, NAV_Y - 18);
    gfx->print("Now");
}

void enterBatteryScreen()
{
    state.currentScreen = SCREEN_BATTERY;
    drawCurrentScreen();
}

void handleBatteryTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterToolsScreen();
}
