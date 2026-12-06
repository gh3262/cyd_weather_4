#ifndef TEXT_BLOCK_TEST_MANAGER_H
#define TEXT_BLOCK_TEST_MANAGER_H

#include <Arduino.h>

class AdafruitIOManager
{
public:
    bool setActiveFeeds(const char *const *, size_t) { return true; }
    bool getFeedValue(const char *, String &value);
};

extern AdafruitIOManager adafruitIOManager;

#endif
