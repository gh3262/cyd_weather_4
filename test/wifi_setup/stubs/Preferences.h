#ifndef WIFI_SETUP_TEST_PREFERENCES_H
#define WIFI_SETUP_TEST_PREFERENCES_H

#include <Arduino.h>
#include <vector>

extern std::vector<uint8_t> testSavedNetwork;
extern bool testStorageFails;

class Preferences
{
public:
    bool begin(const char *, bool) { return !testStorageFails; }
    size_t getBytesLength(const char *) { return testSavedNetwork.size(); }
    size_t getBytes(const char *, void *data, size_t length)
    {
        if (length != testSavedNetwork.size())
            return 0;
        memcpy(data, testSavedNetwork.data(), length);
        return length;
    }
    size_t putBytes(const char *, const void *data, size_t length)
    {
        if (testStorageFails)
            return 0;
        const uint8_t *bytes = static_cast<const uint8_t *>(data);
        testSavedNetwork.assign(bytes, bytes + length);
        return length;
    }
    void end() {}
};
#endif
