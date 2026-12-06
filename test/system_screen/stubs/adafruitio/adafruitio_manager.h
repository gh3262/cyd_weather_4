#ifndef SYSTEM_SCREEN_TEST_MANAGER_H
#define SYSTEM_SCREEN_TEST_MANAGER_H

#include <Arduino.h>

class AdafruitIOManager
{
public:
    bool getWorkerStackHeadroom(size_t &) { return false; }
};

extern AdafruitIOManager adafruitIOManager;

#endif
