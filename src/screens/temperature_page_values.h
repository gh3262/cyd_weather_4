#ifndef TEMPERATURE_PAGE_VALUES_H
#define TEMPERATURE_PAGE_VALUES_H

#include <ArduinoJson.h>
#include <array>
#include <string.h>
#include <math.h>

struct TemperaturePageValues
{
    std::array<float, 11> numeric;
    std::array<std::array<char, 32>, 3> daily;
};

// Validate all 14 values before replacing any part of the snapshot.
inline const char *parseTemperaturePageValues(const char *json,
                                              TemperaturePageValues &values)
{
    JsonDocument document;
    const DeserializationError error = deserializeJson(document, json);
    if (error)
        return error.c_str();
    if (!document.is<JsonArray>() ||
        document.size() != values.numeric.size() + values.daily.size())
        return "expected an array of 14 temperature values";

    TemperaturePageValues parsed = {};
    for (size_t i = 0; i < parsed.numeric.size(); ++i)
    {
        const JsonVariantConst value = document[i];
        if (!value.is<float>())
            return "expected 11 numeric temperatures";
        parsed.numeric[i] = value.as<float>();
        if (!isfinite(parsed.numeric[i]))
            return "temperature is not finite";
    }

    for (size_t i = 0; i < parsed.daily.size(); ++i)
    {
        const JsonVariantConst value = document[parsed.numeric.size() + i];
        if (!value.is<const char *>())
            return "expected three string daily temperature ranges";
        const char *text = value.as<const char *>();
        const size_t length = strlen(text);
        if (length >= parsed.daily[i].size())
            return "daily temperature is too long";
        memcpy(parsed.daily[i].data(), text, length + 1);
    }

    values = parsed;
    return nullptr;
}

#endif
