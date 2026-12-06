#include "wifi_connection.h"

#include <Preferences.h>
#include <esp_wifi.h>
#include <cstring>

#include "credentials.h"

static const uint32_t CONNECT_TIMEOUT_MS = 20000;
static const uint32_t DISCONNECT_TIMEOUT_MS = 5000;
static const uint32_t RETRY_INTERVAL_MS = 10000;
static const uint32_t SCAN_TIMEOUT_MS = 20000;
static const uint32_t SCAN_STOP_WAIT_MS = 3000;
static const uint32_t SAVED_MAGIC = 0x43595731;

struct SavedNetwork
{
    uint32_t magic;
    char ssid[33];
    char password[65];
};

struct Candidate
{
    const char *ssid;
    const char *password;
    int32_t rssi;
    int32_t channel;
    uint8_t bssid[6];
    wifi_auth_mode_t security;
    bool found;
};

static SavedNetwork saved = {};
static WifiNetworkSelection manualNetwork = {};
static char manualPassword[65] = {};
static WifiConnectionState currentState = WifiConnectionState::Idle;
static Candidate configured = {};
static uint32_t startedAt;
static uint32_t lastRetry;
static uint32_t scanStartedAt;
static uint32_t scanStopStartedAt;
static bool scanStopping = false;
static bool startupAttempt = true;
static bool startupFailure = false;
static bool haveSaved = false;
static int manualCount = 0;

static void clearPassword(char *buffer, size_t length)
{
    volatile char *p = buffer;
    while (length--)
        *p++ = 0;
}

bool wifiPasswordValid(const char *password)
{
    if (!password)
        return false;
    const size_t length = strlen(password);
    if (length < 8 || length > 64)
        return false;
    for (size_t i = 0; i < length; ++i)
    {
        const unsigned char c = static_cast<unsigned char>(password[i]);
        if (c < 32 || c > 126 ||
            (length == 64 && !((c >= '0' && c <= '9') ||
                                (c >= 'a' && c <= 'f') ||
                                (c >= 'A' && c <= 'F'))))
            return false;
    }
    return true;
}

static void loadSavedNetwork()
{
    Preferences preferences;
    if (!preferences.begin("cyd-wifi", false))
    {
        Serial.println("WiFi: could not open saved-network storage.");
        return;
    }
    const size_t length = preferences.getBytesLength("network");
    if (length == sizeof(saved) &&
        preferences.getBytes("network", &saved, sizeof(saved)) == sizeof(saved) &&
        saved.magic == SAVED_MAGIC &&
        memchr(saved.ssid, '\0', sizeof(saved.ssid)) &&
        memchr(saved.password, '\0', sizeof(saved.password)) &&
        saved.ssid[0] &&
        (!saved.password[0] || wifiPasswordValid(saved.password)))
        haveSaved = true;
    else if (length != 0)
        Serial.println("WiFi: saved network is invalid.");
    preferences.end();
    if (!haveSaved)
        clearPassword(reinterpret_cast<char *>(&saved), sizeof(saved));
}

static bool saveManualNetwork()
{
    SavedNetwork next = {};
    next.magic = SAVED_MAGIC;
    memcpy(next.ssid, manualNetwork.ssid, sizeof(next.ssid));
    memcpy(next.password, manualPassword, sizeof(next.password));
    Preferences preferences;
    if (!preferences.begin("cyd-wifi", false))
    {
        Serial.println("WiFi: could not open saved-network storage for writing.");
        clearPassword(reinterpret_cast<char *>(&next), sizeof(next));
        return false;
    }
    const bool success = preferences.putBytes("network", &next, sizeof(next)) == sizeof(next);
    preferences.end();
    if (success)
    {
        saved = next;
        haveSaved = true;
    }
    else
        Serial.println("WiFi: failed to save network.");
    clearPassword(reinterpret_cast<char *>(&next), sizeof(next));
    return success;
}

static void finishAutomaticAttempt()
{
    currentState = WifiConnectionState::Idle;
    lastRetry = millis();
    if (startupAttempt)
    {
        startupFailure = true;
        startupAttempt = false;
    }
}

static bool startScan(WifiConnectionState scanState)
{
    const int result = WiFi.scanNetworks(true, false, false, 300);
    if (result != WIFI_SCAN_RUNNING && result < 0)
    {
        Serial.printf("WiFi: scan could not start (%d).\n", result);
        return false;
    }
    currentState = scanState;
    scanStartedAt = millis();
    scanStopping = false;
    return true;
}

static bool beginCandidate(const Candidate &candidate, WifiConnectionState nextState)
{
    WiFi.setMinSecurity(candidate.security == WIFI_AUTH_WPA_PSK
                            ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_WPA2_PSK);
    const wl_status_t result = WiFi.begin(candidate.ssid, candidate.password,
                                          candidate.channel, candidate.bssid);
    if (result == WL_CONNECT_FAILED)
    {
        Serial.println("WiFi: connection could not be started.");
        return false;
    }
    startedAt = millis();
    currentState = nextState;
    return true;
}

static void updateCandidate(Candidate &candidate, const char *ssid, const char *password,
                            int index, int32_t rssi)
{
    if (candidate.found && candidate.rssi >= rssi)
        return;
    const uint8_t *bssid = WiFi.BSSID(index);
    if (!bssid)
        return;
    candidate.ssid = ssid;
    candidate.password = password;
    candidate.rssi = rssi;
    candidate.channel = WiFi.channel(index);
    candidate.security = WiFi.encryptionType(index);
    memcpy(candidate.bssid, bssid, sizeof(candidate.bssid));
    candidate.found = true;
}

static void completeAutomaticScan(int count)
{
    Candidate preferred = {};
    configured = {};
    for (int i = 0; i < count && i < 256; ++i)
    {
        const String ssid = WiFi.SSID(i);
        const int32_t rssi = WiFi.RSSI(i);
        if (haveSaved && ssid == saved.ssid)
            updateCandidate(preferred, saved.ssid, saved.password, i, rssi);
        for (size_t j = 0; j < WIFI_NETWORK_COUNT; ++j)
        {
            if (ssid == wifiNetworks[j].ssid)
                updateCandidate(configured, wifiNetworks[j].ssid,
                                wifiNetworks[j].password, i, rssi);
        }
    }
    WiFi.scanDelete();
    if (preferred.found && beginCandidate(preferred, WifiConnectionState::AutoSaved))
        return;
    if (configured.found && beginCandidate(configured, WifiConnectionState::AutoConfigured))
        return;
    Serial.println("WiFi: no configured connection could be started.");
    finishAutomaticAttempt();
}

void wifiConnectionInit()
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    loadSavedNetwork();
    if (!startScan(WifiConnectionState::AutoScanning))
        finishAutomaticAttempt();
}

void wifiConnectionUpdate()
{
    if (currentState == WifiConnectionState::AutoScanning ||
        currentState == WifiConnectionState::ManualScanning ||
        currentState == WifiConnectionState::CancellingScan)
    {
        // The Arduino ESP32 scanComplete() timeout and scan-done callback
        // access the same timer concurrently. Wait until the callback has
        // published its results before asking the library for the count.
        const bool done = (WiFiGenericClass::getStatusBits() & WIFI_SCAN_DONE_BIT) != 0;
        if (!done)
        {
            if (!scanStopping && millis() - scanStartedAt >= SCAN_TIMEOUT_MS)
            {
                Serial.println("WiFi: scan timed out; stopping scan.");
                const esp_err_t error = esp_wifi_scan_stop();
                if (error != ESP_OK)
                    Serial.printf("WiFi: could not stop scan (%d).\n", static_cast<int>(error));
                scanStopping = true;
                scanStopStartedAt = millis();
            }
            if (!scanStopping || millis() - scanStopStartedAt < SCAN_STOP_WAIT_MS)
                return;
        }
        const int result = WiFi.scanComplete();
        if (result == WIFI_SCAN_RUNNING && !scanStopping)
            return;
        if (currentState == WifiConnectionState::CancellingScan)
        {
            WiFi.scanDelete();
            currentState = WifiConnectionState::Idle;
            lastRetry = millis();
        }
        else if (scanStopping || result < 0)
        {
            if (!scanStopping)
                Serial.printf("WiFi: scan failed (%d) after %lu ms.\n",
                              result, static_cast<unsigned long>(millis() - scanStartedAt));
            else if (!done)
                Serial.println("WiFi: scan stop did not report completion.");
            WiFi.scanDelete();
            if (currentState == WifiConnectionState::ManualScanning)
                currentState = WifiConnectionState::ManualScanFailed;
            else
                finishAutomaticAttempt();
        }
        else if (currentState == WifiConnectionState::ManualScanning)
        {
            manualCount = result > 256 ? 256 : result;
            currentState = WifiConnectionState::ManualResults;
        }
        else
            completeAutomaticScan(result);
        return;
    }

    if (currentState == WifiConnectionState::ManualDisconnecting)
    {
        if (WiFi.status() != WL_CONNECTED)
        {
            WiFi.setMinSecurity(manualNetwork.security == WIFI_AUTH_WPA_PSK
                                    ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_WPA2_PSK);
            const wl_status_t result = WiFi.begin(manualNetwork.ssid, manualPassword,
                                                  manualNetwork.channel, manualNetwork.bssid);
            if (result == WL_CONNECT_FAILED)
            {
                Serial.println("WiFi: manual connection could not be started.");
                clearPassword(manualPassword, sizeof(manualPassword));
                currentState = WifiConnectionState::ManualFailed;
            }
            else
            {
                startedAt = millis();
                currentState = WifiConnectionState::ManualConnecting;
            }
        }
        else if (millis() - startedAt >= DISCONNECT_TIMEOUT_MS)
        {
            Serial.println("WiFi: previous connection did not disconnect.");
            clearPassword(manualPassword, sizeof(manualPassword));
            currentState = WifiConnectionState::ManualFailed;
        }
        return;
    }

    if (currentState == WifiConnectionState::AutoSaved ||
        currentState == WifiConnectionState::AutoConfigured ||
        currentState == WifiConnectionState::ManualConnecting)
    {
        const uint8_t *connectedBssid = WiFi.BSSID();
        const bool connected = WiFi.status() == WL_CONNECTED &&
            (currentState != WifiConnectionState::ManualConnecting ||
             (connectedBssid && memcmp(connectedBssid, manualNetwork.bssid, 6) == 0));
        if (connected)
        {
            startupAttempt = false;
            if (currentState == WifiConnectionState::ManualConnecting)
            {
                currentState = saveManualNetwork() ? WifiConnectionState::ManualConnected
                                                  : WifiConnectionState::ManualSaveFailed;
                clearPassword(manualPassword, sizeof(manualPassword));
            }
            else
                currentState = WifiConnectionState::Idle;
        }
        else if (millis() - startedAt >= CONNECT_TIMEOUT_MS)
        {
            const WifiConnectionState previous = currentState;
            Serial.println("WiFi: connection timed out.");
            WiFi.disconnect(false, false);
            if (previous == WifiConnectionState::AutoSaved && configured.found &&
                beginCandidate(configured, WifiConnectionState::AutoConfigured))
                return;
            if (previous == WifiConnectionState::ManualConnecting)
            {
                clearPassword(manualPassword, sizeof(manualPassword));
                currentState = WifiConnectionState::ManualFailed;
            }
            else
                finishAutomaticAttempt();
        }
        return;
    }

    if (currentState == WifiConnectionState::Idle &&
        WiFi.status() != WL_CONNECTED && millis() - lastRetry >= RETRY_INTERVAL_MS)
    {
        lastRetry = millis();
        if (!startScan(WifiConnectionState::AutoScanning))
            finishAutomaticAttempt();
    }
}

WifiConnectionState wifiConnectionState() { return currentState; }

bool wifiTakeStartupFailure()
{
    const bool failed = startupFailure;
    startupFailure = false;
    return failed;
}

bool wifiStartManualScan()
{
    startupAttempt = false;
    startupFailure = false;
    if (currentState == WifiConnectionState::AutoScanning ||
        currentState == WifiConnectionState::CancellingScan)
    {
        currentState = WifiConnectionState::ManualScanning;
        return true;
    }
    if (currentState == WifiConnectionState::AutoSaved ||
        currentState == WifiConnectionState::AutoConfigured ||
        currentState == WifiConnectionState::ManualDisconnecting ||
        currentState == WifiConnectionState::ManualConnecting)
        WiFi.disconnect(false, false);
    clearPassword(manualPassword, sizeof(manualPassword));
    manualCount = 0;
    if (!startScan(WifiConnectionState::ManualScanning))
    {
        currentState = WifiConnectionState::ManualScanFailed;
        return false;
    }
    return true;
}

int wifiManualNetworkCount() { return manualCount; }

bool wifiSelectNetwork(int index, WifiNetworkSelection &network)
{
    if (currentState != WifiConnectionState::ManualResults ||
        index < 0 || index >= manualCount)
        return false;
    const String ssid = WiFi.SSID(index);
    const uint8_t *bssid = WiFi.BSSID(index);
    if (ssid.isEmpty() || ssid.length() > 32 || !bssid)
        return false;
    memset(&network, 0, sizeof(network));
    memcpy(network.ssid, ssid.c_str(), ssid.length());
    memcpy(network.bssid, bssid, sizeof(network.bssid));
    network.channel = WiFi.channel(index);
    network.security = WiFi.encryptionType(index);
    return true;
}

const char *wifiKnownNetworkPassword(const char *ssid)
{
    if (!ssid || !ssid[0])
        return nullptr;
    if (haveSaved && saved.password[0] && strcmp(saved.ssid, ssid) == 0)
        return saved.password;
    for (size_t i = 0; i < WIFI_NETWORK_COUNT; ++i)
    {
        const WiFiCredential &credential = wifiNetworks[i];
        if (credential.ssid && credential.password && credential.password[0] &&
            strcmp(credential.ssid, ssid) == 0 &&
            strlen(credential.password) < sizeof(manualPassword))
            return credential.password;
    }
    return nullptr;
}

bool wifiStartManualConnection(const WifiNetworkSelection &network, const char *password)
{
    const bool open = network.security == WIFI_AUTH_OPEN;
    const bool supported = open || network.security == WIFI_AUTH_WPA_PSK ||
        network.security == WIFI_AUTH_WPA2_PSK ||
        network.security == WIFI_AUTH_WPA_WPA2_PSK ||
        network.security == WIFI_AUTH_WPA3_PSK ||
        network.security == WIFI_AUTH_WPA2_WPA3_PSK;
    if (!supported || !network.ssid[0] || (!open && !wifiPasswordValid(password)))
        return false;
    manualNetwork = network;
    clearPassword(manualPassword, sizeof(manualPassword));
    if (!open)
        memcpy(manualPassword, password, strlen(password) + 1);
    WiFi.scanDelete();
    manualCount = 0;
    if (WiFi.status() == WL_CONNECTED && !WiFi.disconnect(false, false))
    {
        Serial.println("WiFi: could not disconnect the previous network.");
        clearPassword(manualPassword, sizeof(manualPassword));
        currentState = WifiConnectionState::ManualFailed;
        return false;
    }
    startedAt = millis();
    currentState = WifiConnectionState::ManualDisconnecting;
    return true;
}

void wifiLeaveManualSetup()
{
    if (currentState == WifiConnectionState::ManualScanning)
        currentState = WifiConnectionState::CancellingScan;
    else if (currentState == WifiConnectionState::ManualDisconnecting ||
             currentState == WifiConnectionState::ManualConnecting)
    {
        WiFi.disconnect(false, false);
        currentState = WifiConnectionState::Idle;
        lastRetry = millis();
    }
    else if (currentState == WifiConnectionState::ManualResults ||
             currentState == WifiConnectionState::ManualFailed ||
             currentState == WifiConnectionState::ManualConnected ||
             currentState == WifiConnectionState::ManualSaveFailed ||
             currentState == WifiConnectionState::ManualScanFailed)
    {
        WiFi.scanDelete();
        currentState = WifiConnectionState::Idle;
        lastRetry = millis();
    }
    clearPassword(manualPassword, sizeof(manualPassword));
    manualCount = 0;
}
