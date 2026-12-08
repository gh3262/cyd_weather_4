#ifndef SYSTEM_SCREEN_TEST_ESP32PING_H
#define SYSTEM_SCREEN_TEST_ESP32PING_H

struct TestPing
{
    bool ping(const IPAddress &, int) { return true; }
    int averageTime() { return 1; }
};
extern TestPing Ping;

#endif
