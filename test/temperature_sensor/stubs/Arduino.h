#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H

#include <cstdint>

uint32_t millis();

struct TestSerial
{
    void println(const char *message);
    void printf(const char *format, ...);
};
extern TestSerial Serial;

#endif
