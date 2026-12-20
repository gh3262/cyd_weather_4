#ifndef TEST_TEMPERATURE_PREFERENCES_H
#define TEST_TEMPERATURE_PREFERENCES_H

#include <cstddef>
#include <cstdint>

extern bool testPreferencesOpen;
extern bool testPreferencesWrite;
extern bool testPreferencesHasValue;
extern bool testPreferencesRead;
extern int32_t testPreferencesValue;

class Preferences
{
public:
    bool begin(const char *, bool) { return testPreferencesOpen; }
    void end() {}
    size_t getBytesLength(const char *) { return testPreferencesHasValue ? sizeof(int32_t) : 0; }
    size_t getBytes(const char *, void *data, size_t length)
    {
        if (!testPreferencesRead || !testPreferencesHasValue || length != sizeof(testPreferencesValue))
            return 0;
        *static_cast<int32_t *>(data) = testPreferencesValue;
        return length;
    }
    size_t putBytes(const char *, const void *data, size_t length)
    {
        if (!testPreferencesWrite || length != sizeof(testPreferencesValue))
            return 0;
        testPreferencesValue = *static_cast<const int32_t *>(data);
        testPreferencesHasValue = true;
        return length;
    }
};

#endif
