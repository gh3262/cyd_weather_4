#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H

#include <cstdint>

constexpr int OUTPUT = 1;
constexpr int HIGH = 1;
constexpr int LOW = 0;

void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);

struct TestSerial
{
    void println(const char *message);
};
extern TestSerial Serial;

#endif
