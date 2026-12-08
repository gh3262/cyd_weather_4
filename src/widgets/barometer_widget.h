#ifndef BAROMETER_WIDGET_H
#define BAROMETER_WIDGET_H

#include <Arduino.h>

enum class BarometerTrend { Unknown, Rising, Falling, Steady };

static const int BAROMETER_WIDGET_SIZE = 91;

// Pressure is whole hPa, or -1 when unavailable.
bool drawBarometerWidget(int x, int y, int pressure, BarometerTrend trend,
                         uint16_t backgroundColor);

#endif
