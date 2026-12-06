#ifndef WIFI_CONNECTION_H
#define WIFI_CONNECTION_H

#include <Arduino.h>
#include <WiFi.h>

enum class WifiConnectionState
{
    Idle,
    AutoScanning,
    AutoSaved,
    AutoConfigured,
    ManualScanning,
    ManualResults,
    ManualDisconnecting,
    ManualConnecting,
    ManualFailed,
    ManualConnected,
    ManualSaveFailed,
    ManualScanFailed,
    CancellingScan
};

struct WifiNetworkSelection
{
    char ssid[33];
    uint8_t bssid[6];
    int32_t channel;
    wifi_auth_mode_t security;
};

void wifiConnectionInit();
void wifiConnectionUpdate();
WifiConnectionState wifiConnectionState();
bool wifiTakeStartupFailure();
bool wifiStartManualScan();
int wifiManualNetworkCount();
bool wifiSelectNetwork(int index, WifiNetworkSelection &network);
// The returned password remains owned by the connection manager.
const char *wifiKnownNetworkPassword(const char *ssid);
bool wifiStartManualConnection(const WifiNetworkSelection &network, const char *password);
void wifiLeaveManualSetup();
bool wifiPasswordValid(const char *password);

#endif
