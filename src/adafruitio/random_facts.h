#ifndef RANDOM_FACTS_H
#define RANDOM_FACTS_H

#include <Arduino.h>

// Uses the latest nonblank entry from a randomly selected available feed.
// False means none of the configured feeds has text cached yet.
bool chooseRandomFact(String &text);

#endif
