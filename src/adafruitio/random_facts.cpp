#include "random_facts.h"
#include "adafruitio_manager.h"
#include <esp_system.h>

// Register additional feeds in feed_catalog.cpp/csv as well.
static const char *const FACT_FEEDS[] = {
    "pages.lifehacks",
    "pages.todayfact",
    "pages.uselessfacts",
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
