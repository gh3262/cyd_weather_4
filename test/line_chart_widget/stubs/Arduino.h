#ifndef CHART_TEST_ARDUINO_H
#define CHART_TEST_ARDUINO_H

#include <stddef.h>
#include <stdint.h>
#include <ctime>

#if defined(_WIN32)
inline struct tm *localtime_r(const time_t *value, struct tm *result)
{
    const struct tm *local = std::localtime(value);
    if (!local)
        return nullptr;
    *result = *local;
    return result;
}
#endif

struct RecordingSerial
{
    size_t errors = 0;
    void println(const char *) { ++errors; }
};

extern RecordingSerial Serial;

#endif
