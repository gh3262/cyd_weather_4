#include "app.h"
#include "local_temperature_history.h"
#include "screens/content_panel.h"
#include "temperature_sensor.h"
#include <math.h>

static uint32_t renderedRevision;
static bool renderedTemperatureAvailable;
static float renderedTemperature;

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
    if (!isfinite(minimum))
        snprintf(summary, sizeof(summary), "Waiting for a temperature reading");
    else
        snprintf(summary, sizeof(summary), "Min: %.1f F   Max: %.1f F", minimum, maximum);

    float currentTemperature = 0;
    const bool currentAvailable = temperatureSensorFahrenheit(currentTemperature);
    char current[32];
    if (currentAvailable)
        snprintf(current, sizeof(current), "Now: %.1f F", currentTemperature);
    else
        snprintf(current, sizeof(current), "Now: -- F");
    int16_t currentX, currentY, summaryX, summaryY;
    uint16_t currentWidth, currentHeight, summaryWidth, summaryHeight;
    gfx->getTextBounds(current, 0, 0, &currentX, &currentY, &currentWidth, &currentHeight);
    gfx->getTextBounds(summary, 0, 0, &summaryX, &summaryY, &summaryWidth, &summaryHeight);
    const int currentLeft = SCREEN_WIDTH - 15 - currentWidth;
    if (15 + summaryWidth + 8 > currentLeft)
    {
        setDefaultFont();
        gfx->setCursor(15, 46);
    }
    gfx->print(summary);

    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_ORANGE);
    gfx->setCursor(currentLeft - currentX, 54);
    gfx->print(current);

    LineChartWidgetOptions chart;
    chart.x = 12;
    chart.y = 65;
    chart.width = SCREEN_WIDTH - 24;
    chart.height = NAV_Y - chart.y - 24;
    chart.backgroundColor = COLOR_PANEL_FILL;
    chart.lineColor = CYD_ORANGE;
    const double elapsedMinutes = localTemperatureHistory.elapsedMinutes();
    chart.minimumX = fmax(0.0, elapsedMinutes - LocalTemperatureHistory::WINDOW_MINUTES);
    chart.maximumX = fmax(1.0, elapsedMinutes);
    chart.minimumY = isfinite(minimum) ? floor((minimum - 1.0) / 5.0) * 5.0 : 0.0;
    chart.maximumY = isfinite(maximum) ? ceil((maximum + 1.0) / 5.0) * 5.0 : 10.0;
    // Match the widget's Y-scale margins and reserve one label slot for rounding.
    const int plotHeight = chart.height - 9;
    const double labelSlots = floor(plotHeight / 8.0) - 1.0;
    chart.yLabelInterval = fmax(5.0,
        ceil((chart.maximumY - chart.minimumY) / labelSlots / 5.0) * 5.0);
    chart.minimumY = floor(chart.minimumY / chart.yLabelInterval) * chart.yLabelInterval;
    const double range = chart.maximumY - chart.minimumY;
    chart.yTickInterval = range / 5.0 <= plotHeight ? 5.0 : chart.yLabelInterval;
    chart.showYScale = true;
    chart.alignHorizontalGridToYTicks = true;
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
    gfx->print(chart.minimumX > 0 ? "24h ago" : "Startup");
    gfx->setCursor(SCREEN_WIDTH - 72, NAV_Y - 18);
    char elapsed[24];
    const unsigned long minutes = static_cast<unsigned long>(elapsedMinutes);
    snprintf(elapsed, sizeof(elapsed), "%luh %02lum", minutes / 60, minutes % 60);
    gfx->print(elapsed);
    renderedRevision = localTemperatureHistory.revision();
    renderedTemperatureAvailable = currentAvailable;
    renderedTemperature = currentTemperature;
}

void refreshLocalTemperatureResults()
{
    float currentTemperature = 0;
    const bool currentAvailable = temperatureSensorFahrenheit(currentTemperature);
    if (renderedRevision != localTemperatureHistory.revision() ||
        currentAvailable != renderedTemperatureAvailable ||
        (currentAvailable && currentTemperature != renderedTemperature))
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
