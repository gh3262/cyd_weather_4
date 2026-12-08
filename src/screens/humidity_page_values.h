#ifndef HUMIDITY_PAGE_VALUES_H
#define HUMIDITY_PAGE_VALUES_H

#include "screens/weather_page_values.h"

using HumidityPageValues = WeatherPageValues<24>;

inline const char *parseHumidityPageValues(const char *json,
                                           HumidityPageValues &values)
{
    HumidityPageValues parsed;
    const char *error = parseWeatherPageValues(json, parsed, 1, 1);
    if (error)
        return error;

    for (size_t row = 0; row < 12; ++row)
    {
        const size_t index = row < 6 ? row * 3 : 18 + row - 6;
        const double humidity = std::strtod(parsed[index].data(), nullptr);
        if (humidity < 0 || humidity > 100)
            return "humidity must be between 0 and 100";
    }

    values = parsed;
    return nullptr;
}

#endif
