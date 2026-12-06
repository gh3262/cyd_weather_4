#ifndef WIFI_SETUP_TEST_ESP_WIFI_H
#define WIFI_SETUP_TEST_ESP_WIFI_H

#include <WiFi.h>

typedef int esp_err_t;
static const esp_err_t ESP_OK = 0;
inline esp_err_t esp_wifi_scan_stop()
{
    ++WiFi.scanStops;
    if (WiFi.stopCompletes)
    {
        WiFi.scanDone = true;
        WiFi.scanResult = WIFI_SCAN_FAILED;
    }
    return ESP_OK;
}

#endif
