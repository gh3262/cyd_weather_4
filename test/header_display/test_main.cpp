#define CYD_HELPERS_H
#define CYD_TIME_H

#include <Arduino.h>
#include <cassert>

inline void backlightInit() {}
inline const char *currentDateString() { return "12/08/2026"; }
inline const char *currentTimeString() { return "10:00 AM"; }

#include "cyd_display.h"

const int FreeSans9pt7b = 0;
const int FreeSans12pt7b = 0;
const int FreeSansBold24pt7b = 0;
uint32_t testMillis = 0;
BatteryMonitor batteryMonitor;
bool headerAlertActive = true;
static Arduino_GFX graphics;
Arduino_GFX *gfx = &graphics;

int main()
{
    batteryMonitor.record(0, 4000);
    titleBar("Title");
    assert(graphics.circles.size() == 2);
    const auto alert = graphics.circles[0];
    const auto battery = graphics.circles[1];
    assert(alert.x == 369 && alert.y == 14 && alert.radius == 8 &&
           alert.color == CYD_BRIGHTRED);
    assert(battery.x == 469 && battery.y == 14 && battery.radius == 8 &&
           battery.color == CYD_GREEN);
    assert(graphics.texts.size() == 3 &&
           graphics.texts[1].value == "12/08/2026" && graphics.texts[1].x == 388 &&
           graphics.texts[2].value == "10:00 AM" && graphics.texts[2].x == 388);
    assert(graphics.texts[1].x + static_cast<int>(graphics.texts[1].value.size()) * 6 <
           battery.x - battery.radius);

    graphics.rectangles.clear();
    graphics.circles.clear();
    drawClock();
    assert(graphics.rectangles.size() == 1 && graphics.circles.empty());
    const auto &clear = graphics.rectangles[0];
    assert(clear.x > alert.x + alert.radius &&
           clear.x + clear.width <= battery.x - battery.radius);

    batteryMonitor.record(0, 3850);
    drawBatteryIndicator(0);
    assert(graphics.circles.back().color == CYD_YELLOW);
    batteryMonitor.record(0, 3400);
    drawBatteryIndicator(500);
    assert(graphics.circles.back().color == CYD_RED);
    batteryMonitor.record(0, 3399);
    drawBatteryIndicator(0);
    assert(graphics.circles.back().color == CYD_RED);
    drawBatteryIndicator(500);
    assert(graphics.circles.back().color == COLOR_HEADER_BG);
    drawBatteryIndicator(1000);
    assert(graphics.circles.back().color == CYD_RED);

    headerAlertActive = false;
    graphics.circles.clear();
    testMillis = 500;
    titleBar("Title");
    assert(graphics.circles.size() == 1 &&
           graphics.circles[0].x == BATTERY_INDICATOR_X &&
           graphics.circles[0].color == COLOR_HEADER_BG);
    std::puts("PASS: header indicator and clock layout");
}
