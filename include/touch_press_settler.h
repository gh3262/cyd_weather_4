#ifndef TOUCH_PRESS_SETTLER_H
#define TOUCH_PRESS_SETTLER_H

#include <stdint.h>

class TouchPressSettler
{
public:
    void begin(uint32_t now)
    {
        startedAt = now;
        pending = true;
    }

    bool update(bool touching, uint32_t now)
    {
        if (!touching)
        {
            pending = false;
            return false;
        }
        if (!pending || now - startedAt < 100)
            return false;
        pending = false;
        return true;
    }

private:
    uint32_t startedAt = 0;
    bool pending = false;
};

#endif
