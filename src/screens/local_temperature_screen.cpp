#include "app.h"
#include "local_temperature_history.h"
#include "screens/content_panel.h"
#include <math.h>

static uint32_t renderedRevision;

void drawLocalTemperatureScreen()
{
    clearScreen(COLOR_BACKGROUND);
    titleBar("LOCAL TEMPERATURE");
    drawContentPanel();
    drawNav1("Back");
    drawNav5("Home");

    const size_t count = localTemperatureHistory.size();
    const LineChartPoint *points = localTemperatureHistory.points();
    double minimum = INFINITY;
    double maximum = -INFINITY;
    size_t validCount = 0;
    for (size_t i = 0; i < count; ++i)
        if (isfinite(points[i].y))
        {
            ++validCount;
            minimum = fmin(minimum, points[i].y);
            maximum = fmax(maximum, points[i].y);
        }

    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setCursor(15, 54);
    char summary[96];
    if (localTemperatureHistory.stopped())
        snprintf(summary, sizeof(summary), "History stopped: insufficient memory");
    else if (!isfinite(minimum))
        snprintf(summary, sizeof(summary), "Waiting for a temperature reading");
    else
        snprintf(summary, sizeof(summary), "Min: %.1f F   Max: %.1f F", minimum, maximum);
    gfx->print(summary);

    LineChartWidgetOptions chart;
    chart.x = 12;
    chart.y = 65;
    chart.width = SCREEN_WIDTH - 24;
    chart.height = NAV_Y - chart.y - 24;
    chart.backgroundColor = COLOR_PANEL_FILL;
    chart.lineColor = CYD_ORANGE;
    chart.minimumX = 0;
    chart.maximumX = count ? fmax(1.0, points[count - 1].x) : 1.0;
    chart.minimumY = isfinite(minimum) ? floor(minimum - 1.0) : 0.0;
    chart.maximumY = isfinite(maximum) ? ceil(maximum + 1.0) : 10.0;
    const double range = chart.maximumY - chart.minimumY;
    chart.yTickInterval = range > 100 ? 20 : range > 50 ? 10 : range > 20 ? 5 : range > 10 ? 2 : 1;
    chart.yLabelInterval = chart.yTickInterval;
    chart.showYScale = true;
    chart.showPointMarkers = validCount == 1;
    if (!drawLineChartWidget(chart, points, count))
    {
        Serial.println("Local temperature: could not draw chart.");
        setBodyFont();
        gfx->setCursor(15, 100);
        gfx->print("Could not draw history");
    }

    setDefaultFont();
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setCursor(12, NAV_Y - 18);
    gfx->print("Startup");
    gfx->setCursor(SCREEN_WIDTH - 72, NAV_Y - 18);
    char elapsed[24];
    const unsigned long minutes = count ? static_cast<unsigned long>(points[count - 1].x) : 0;
    snprintf(elapsed, sizeof(elapsed), "%luh %02lum", minutes / 60, minutes % 60);
    gfx->print(elapsed);
    renderedRevision = localTemperatureHistory.revision();
}

void refreshLocalTemperatureResults()
{
    if (renderedRevision != localTemperatureHistory.revision())
        drawLocalTemperatureScreen();
}

void enterLocalTemperatureScreen()
{
    state.currentScreen = SCREEN_LOCAL_TEMPERATURE;
    drawCurrentScreen();
}

void handleLocalTemperatureTouch(int x, int y)
{
    if (navPressed1(x, y))
        enterHomeScreen();
}
