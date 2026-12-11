#include "random_facts.h"
#include "adafruitio_manager.h"
#include <esp_system.h>

const char *const FACT_HISTORY_FEED = "pages.todayfact";
const char *const FACT_LIFE_HACK_FEED = "pages.lifehacks";
const char *const FACT_USELESS_FEED = "pages.uselessfacts";
const char *const FACT_WEATHER_FEED = "pages.weather-facts";

// Register additional feeds in feed_catalog.cpp/csv as well.
static const char *const FACT_FEEDS[] = {
    FACT_LIFE_HACK_FEED,
    FACT_HISTORY_FEED,
    FACT_USELESS_FEED,
    FACT_WEATHER_FEED,
};

bool chooseRandomFact(String &text)
{
    String selected;
    size_t available = 0;
    for (const char *key : FACT_FEEDS)
    {
        String candidate;
        if (!adafruitIOManager.getFeedValue(key, candidate))
            continue;
        candidate.trim();
        if (candidate.isEmpty())
            continue;

        ++available;
        // Reservoir sampling gives each available feed equal probability.
        if (esp_random() % available == 0)
            selected = std::move(candidate);
    }
    if (available == 0)
        return false;
    text = std::move(selected);
    return true;
}
