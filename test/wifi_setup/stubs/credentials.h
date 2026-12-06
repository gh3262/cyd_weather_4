#ifndef WIFI_SETUP_TEST_CREDENTIALS_H
#define WIFI_SETUP_TEST_CREDENTIALS_H
#include <stddef.h>
struct WiFiCredential { const char *ssid; const char *password; };
static const WiFiCredential wifiNetworks[] = {
    {"KnownWeak", "knownpass1"}, {"KnownStrong", "knownpass2"},
    {"LongKey", "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"},
    {"Empty", ""}
};
static const size_t WIFI_NETWORK_COUNT = sizeof(wifiNetworks) / sizeof(wifiNetworks[0]);
#endif
