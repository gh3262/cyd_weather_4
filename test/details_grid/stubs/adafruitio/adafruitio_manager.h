#ifndef DETAILS_GRID_TEST_MANAGER_H
#define DETAILS_GRID_TEST_MANAGER_H

#include <Arduino.h>

struct AdafruitIOManager
{
    bool setActiveFeeds(const char *const *, size_t) { return true; }
    bool getFeedValue(const char *, String &value) { value = "70"; return true; }
};
extern AdafruitIOManager adafruitIOManager;

#endif
