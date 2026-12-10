#ifndef BATTERY_CHARGE_H
#define BATTERY_CHARGE_H

#include <stdint.h>

inline unsigned int batteryChargePercent(uint32_t millivolts)
{
    struct Point { uint16_t millivolts; uint8_t percent; };
    static const Point points[] = {
        {3300, 0}, {3500, 8}, {3600, 23}, {3700, 40},
        {3800, 60}, {3900, 80}, {4100, 100},
    };
    if (millivolts <= points[0].millivolts)
        return points[0].percent;
    for (unsigned int i = 1; i < sizeof(points) / sizeof(points[0]); ++i)
    {
        if (millivolts <= points[i].millivolts)
        {
            const uint32_t span = points[i].millivolts - points[i - 1].millivolts;
            const uint32_t offset = millivolts - points[i - 1].millivolts;
            const uint32_t rise = points[i].percent - points[i - 1].percent;
            return points[i - 1].percent + (offset * rise + span / 2) / span;
        }
    }
    return 100;
}

#endif
