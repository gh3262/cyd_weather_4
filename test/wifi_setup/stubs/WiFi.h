#ifndef WIFI_SETUP_TEST_WIFI_H
#define WIFI_SETUP_TEST_WIFI_H

#include <Arduino.h>
#include <vector>
#include <string>

enum wl_status_t { WL_DISCONNECTED, WL_CONNECTED, WL_CONNECT_FAILED };
enum wifi_auth_mode_t {
    WIFI_AUTH_OPEN, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK,
    WIFI_AUTH_WPA_WPA2_PSK, WIFI_AUTH_ENTERPRISE, WIFI_AUTH_WPA3_PSK,
    WIFI_AUTH_WPA2_WPA3_PSK
};
static const int WIFI_SCAN_RUNNING = -1;
static const int WIFI_SCAN_FAILED = -2;
static const int WIFI_STA = 1;
static const int WIFI_SCAN_DONE_BIT = 1;
struct WiFiGenericClass
{
    static int getStatusBits();
};

struct FakeNetwork
{
    const char *ssid;
    int32_t rssi;
    wifi_auth_mode_t security;
    uint8_t bssid[6];
    int32_t channel;
};

struct FakeWiFi
{
    std::vector<FakeNetwork> networks;
    wl_status_t link = WL_DISCONNECTED;
    int scanResult = WIFI_SCAN_RUNNING;
    int scanStarts = 0;
    int scanPolls = 0;
    int scanStops = 0;
    bool scanDone = false;
    bool stopCompletes = true;
    int begins = 0;
    bool failBegin = false;
    bool delayedDisconnect = false;
    wifi_auth_mode_t minSecurity = WIFI_AUTH_WPA2_PSK;
    std::string begunSsid;
    std::string begunPassword;
    uint8_t begunBssid[6] = {};
    uint8_t connectedBssid[6] = {};
    void persistent(bool) {}
    void mode(int) {}
    void setAutoReconnect(bool) {}
    void setMinSecurity(wifi_auth_mode_t security) { minSecurity = security; }
    bool disconnect(bool, bool) { if (!delayedDisconnect) link = WL_DISCONNECTED; return true; }
    int scanNetworks(bool, bool, bool, int)
    { ++scanStarts; scanDone = false; scanResult = WIFI_SCAN_RUNNING; return WIFI_SCAN_RUNNING; }
    int scanComplete() { ++scanPolls; return scanResult; }
    void scanDelete() { scanDone = false; }
    String SSID(int i) { return String(networks.at(i).ssid); }
    int32_t RSSI(int i) { return networks.at(i).rssi; }
    uint8_t *BSSID(int i) { return networks.at(i).bssid; }
    uint8_t *BSSID() { return connectedBssid; }
    int32_t channel(int i) { return networks.at(i).channel; }
    wifi_auth_mode_t encryptionType(int i) { return networks.at(i).security; }
    wl_status_t status() { return link; }
    wl_status_t begin(const char *ssid, const char *password, int32_t, const uint8_t *bssid)
    {
        ++begins;
        begunSsid = ssid;
        begunPassword = password ? password : "";
        memcpy(begunBssid, bssid, 6);
        return failBegin ? WL_CONNECT_FAILED : WL_DISCONNECTED;
    }
    void connectToBegun()
    {
        memcpy(connectedBssid, begunBssid, 6);
        link = WL_CONNECTED;
    }
};

extern FakeWiFi WiFi;
inline int WiFiGenericClass::getStatusBits() { return WiFi.scanDone ? WIFI_SCAN_DONE_BIT : 0; }
#endif
