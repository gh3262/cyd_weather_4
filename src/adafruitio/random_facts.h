#ifndef RANDOM_FACTS_H
#define RANDOM_FACTS_H

#include <Arduino.h>

extern const char *const FACT_HISTORY_FEED;
extern const char *const FACT_LIFE_HACK_FEED;
extern const char *const FACT_USELESS_FEED;
extern const char *const FACT_WEATHER_FEED;

// Uses the latest nonblank entry from a randomly selected available feed.
// False means none of the configured feeds has text cached yet.
bool chooseRandomFact(String &text);

#endif
