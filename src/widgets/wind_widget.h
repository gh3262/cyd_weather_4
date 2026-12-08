#ifndef WIND_WIDGET_H
#define WIND_WIDGET_H

#include <Arduino.h>

static const int WIND_WIDGET_DIAMETER = 85;
static const int WIND_WIDGET_BACKGROUND_DIAMETER = 90;

// x/y locate the top-left of the brown background circle.
// speed is rounded mph (0-999), or -1 when unavailable.
// bearing is the direction wind comes from (0-360), or NAN when unavailable.
bool drawWindWidget(int x, int y, int speed, float bearing, uint16_t backgroundColor);

#endif
