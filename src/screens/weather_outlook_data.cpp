#include "weather_outlook_data.h"
#include "cyd_pins.h"
#include <cstring>

bool weatherOutlookColor(const char *name, uint16_t &color)
{
    struct NamedColor { const char *name; uint16_t value; };
    static const NamedColor colors[] = {
        {"CYD_BLACK", CYD_BLACK}, {"CYD_WHITE", CYD_WHITE},
        {"CYD_RED", CYD_RED}, {"CYD_BRIGHTRED", CYD_BRIGHTRED},
        {"CYD_DARK_RED", CYD_DARK_RED}, {"CYD_GREEN", CYD_GREEN},
        {"CYD_LIGHT_GREEN", CYD_LIGHT_GREEN},
        {"CYD_DARK_GREEN", CYD_DARK_GREEN}, {"CYD_OLIVE_GREEN", CYD_OLIVE_GREEN},
        {"CYD_BLUE", CYD_BLUE}, {"CYD_YELLOW", CYD_YELLOW},
        {"CYD_LIGHT_YELLOW", CYD_LIGHT_YELLOW},
        {"CYD_DARK_YELLOW", CYD_DARK_YELLOW},
        {"CYD_CYAN", CYD_CYAN}, {"CYD_LIGHT_CYAN", CYD_LIGHT_CYAN},
        {"CYD_DARK_CYAN", CYD_DARK_CYAN}, {"CYD_MAGENTA", CYD_MAGENTA},
        {"CYD_ORANGE", CYD_ORANGE}, {"CYD_LIGHT_ORANGE", CYD_LIGHT_ORANGE},
        {"CYD_GRAY", CYD_GRAY},
        {"CYD_PINK", CYD_PINK}, {"CYD_BROWN", CYD_BROWN},
        {"CYD_PURPLE", CYD_PURPLE}, {"CYD_DARK_PURPLE", CYD_DARK_PURPLE},
        {"CYD_NAVY", CYD_NAVY}, {"CYD_LIGHT_GRAY", CYD_LIGHT_GRAY},
        {"CYD_LIGHTGRAY", CYD_LIGHT_GRAY}, {"CYD_DARK_GRAY", CYD_DARK_GRAY},
        {"CYD_SKY_BLUE", CYD_SKY_BLUE},
    };
    for (const NamedColor &entry : colors)
    {
        if (strcmp(name, entry.name) == 0)
        {
            color = entry.value;
            return true;
        }
    }
    return false;
}

const char *validateWeatherOutlook(JsonDocument &document)
{
    if (!document.is<JsonArray>())
        return "expected an array";
    for (JsonVariantConst entry : document.as<JsonArrayConst>())
    {
        if (!entry.is<JsonObjectConst>() ||
            !entry["wthr"].is<const char *>() ||
            !entry["clr"].is<const char *>())
            return "expected wthr and clr strings";
        const char *text = entry["wthr"].as<const char *>();
        uint16_t color;
        if (!*text)
            return "empty weather description";
        if (!weatherOutlookColor(entry["clr"].as<const char *>(), color))
            return "unknown color";
    }
    return nullptr;
}
