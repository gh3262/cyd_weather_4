#include "app.h"
#include "wifi/wifi_connection.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

FakeWiFi WiFi;
std::vector<uint8_t> testSavedNetwork;
bool testStorageFails = false;
uint32_t testMillis = 0;
TestSerial Serial;
AppState state = {SCREEN_WIFI_STATUS, 10, 20};
TestGraphics graphics;
TestGraphics *gfx = &graphics;

struct Button { int x, y, w, h; std::string label; uint16_t color; };
static std::vector<Button> buttons;

void clearScreen(uint16_t) { graphics.written.clear(); buttons.clear(); }
void titleBar(const char *) {}
void setDefaultFont() {}
void setBodyFont() {}
void drawButton(int x, int y, int w, int h, const char *label, uint16_t color)
{ buttons.push_back({x, y, w, h, label, color}); }
void drawNav1(const char *) {}
void drawNav2(const char *) {}
void drawNav3(const char *) {}
void drawNav4(const char *) {}
void drawNav5(const char *) {}
bool buttonPressed(int x, int y, int left, int top, int width, int height)
{ return x >= left && x < left + width && y >= top && y < top + height; }
bool navPressed1(int x, int y) { return buttonPressed(x, y, NAV_X1, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed2(int x, int y) { return buttonPressed(x, y, NAV_X2, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed3(int x, int y) { return buttonPressed(x, y, NAV_X3, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
bool navPressed4(int x, int y) { return buttonPressed(x, y, NAV_X4, NAV_Y, NAV_WIDTH, NAV_HEIGHT); }
void drawCurrentScreen()
{
    if (state.currentScreen == SCREEN_WIFI_SETUP)
        drawWifiSetupScreen();
    else
        leaveWifiSetupScreen();
}
void enterWifiStatusScreen() { state.currentScreen = SCREEN_WIFI_STATUS; drawCurrentScreen(); }

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static void addNetwork(const char *ssid, int rssi, wifi_auth_mode_t security, uint8_t id)
{
    FakeNetwork network = {ssid, rssi, security, {0, 0, 0, 0, 0, id}, 6};
    WiFi.networks.push_back(network);
}

static void completeScan()
{
    WiFi.scanResult = static_cast<int>(WiFi.networks.size());
    WiFi.scanDone = true;
    wifiConnectionUpdate();
}

static void seedSaved(const char *ssid, const char *password)
{
    struct Saved { uint32_t magic; char ssid[33]; char password[65]; } saved = {};
    saved.magic = 0x43595731;
    std::strcpy(saved.ssid, ssid);
    std::strcpy(saved.password, password);
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&saved);
    testSavedNetwork.assign(bytes, bytes + sizeof(saved));
}

static void tap(int x, int y) { handleWifiSetupTouch(x, y); }
static void key(int row, int col) { tap(6 + col * 47, 93 + row * 30); }
static void nav(int x) { tap(x + 1, NAV_Y + 1); }

static void testFallback()
{
    seedSaved("Saved", "savedpass");
    addNetwork("Saved", -70, WIFI_AUTH_WPA2_PSK, 1);
    addNetwork("KnownWeak", -60, WIFI_AUTH_WPA2_PSK, 2);
    addNetwork("KnownStrong", -40, WIFI_AUTH_WPA_PSK, 3);
    wifiConnectionInit();
    check(wifiConnectionState() == WifiConnectionState::AutoScanning, "boot scan starts asynchronously");
    completeScan();
    check(WiFi.begunSsid == "Saved" && wifiConnectionState() == WifiConnectionState::AutoSaved,
          "saved network has startup priority");
    testMillis += 20000;
    wifiConnectionUpdate();
    check(WiFi.begunSsid == "KnownStrong" &&
          wifiConnectionState() == WifiConnectionState::AutoConfigured &&
          WiFi.minSecurity == WIFI_AUTH_WPA_PSK,
          "saved connection failure falls back to strongest configured network");
    WiFi.connectToBegun();
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::Idle && !wifiTakeStartupFailure(),
          "fallback success completes startup");
}

static void testOffline()
{
    wifiConnectionInit();
    completeScan();
    check(wifiTakeStartupFailure() && !wifiTakeStartupFailure(),
          "offline startup failure reported once");
    testMillis += 10000;
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::AutoScanning, "automatic retry is asynchronous");
}

static void testSlowScan()
{
    addNetwork("KnownStrong", -40, WIFI_AUTH_WPA2_PSK, 1);
    wifiConnectionInit();
    WiFi.scanResult = WIFI_SCAN_FAILED;
    testMillis = 7000;
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::AutoScanning && WiFi.scanPolls == 0,
          "do not query the library's short timeout before the driver completes");
    completeScan();
    check(wifiConnectionState() == WifiConnectionState::AutoConfigured &&
          WiFi.begunSsid == "KnownStrong" && WiFi.scanPolls == 1,
          "a scan completing after six seconds still connects");
}

static void testScanTimeout()
{
    wifiConnectionInit();
    testMillis = 19999;
    wifiConnectionUpdate();
    check(WiFi.scanStops == 0 && !wifiTakeStartupFailure(),
          "an active scan is not stopped before its deadline");
    testMillis = 20000;
    wifiConnectionUpdate();
    check(WiFi.scanStops == 1 && wifiConnectionState() == WifiConnectionState::AutoScanning,
          "a timed-out scan is stopped without blocking");
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::Idle && wifiTakeStartupFailure(),
          "a stopped scan reports startup failure");
    testMillis += 10000;
    wifiConnectionUpdate();
    check(WiFi.scanStarts == 2 && wifiConnectionState() == WifiConnectionState::AutoScanning,
          "automatic retry starts a new scan after timeout");
}

static void testScanStopWithoutEvent()
{
    wifiConnectionInit();
    WiFi.stopCompletes = false;
    testMillis = 20000;
    wifiConnectionUpdate();
    testMillis = 22999;
    wifiConnectionUpdate();
    check(WiFi.scanPolls == 0, "wait for the stopped scan's completion event");
    testMillis = 23000;
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::Idle && wifiTakeStartupFailure(),
          "a missing completion event does not hang startup indefinitely");
}

static void testKeyboard()
{
    addNetwork("Cafe", -45, WIFI_AUTH_WPA2_PSK, 1);
    addNetwork("Open", -55, WIFI_AUTH_OPEN, 2);
    for (int i = 0; i < 5; ++i)
        addNetwork("Other", -65, WIFI_AUTH_WPA2_PSK, static_cast<uint8_t>(3 + i));
    wifiConnectionInit();
    enterWifiSetupScreen();
    completeScan();
    updateWifiSetupScreen();
    check(buttons.size() == 6, "network list is paginated");
    for (const Button &button : buttons)
        check(button.x >= 0 && button.x + button.w <= SCREEN_WIDTH &&
              button.y >= HEADER_HEIGHT && button.y + button.h < NAV_Y,
              "network buttons fit the content area");
    nav(NAV_X4);
    check(buttons.size() == 1, "next page displays remaining network");
    nav(NAV_X2);
    tap(10, 44);
    bool printable[127] = {};
    for (const Button &button : buttons)
        if (button.label.size() == 1)
            printable[static_cast<unsigned char>(button.label[0])] = true;
    key(1, 0);                 // a
    tap(6, 247);              // uppercase
    for (const Button &button : buttons)
        if (button.label.size() == 1)
            printable[static_cast<unsigned char>(button.label[0])] = true;
    key(2, 4);                 // B
    tap(95, 247);             // symbols
    for (const Button &button : buttons)
        if (button.label.size() == 1)
            printable[static_cast<unsigned char>(button.label[0])] = true;
    for (int c = 33; c <= 126; ++c)
        check(printable[c], "keyboard exposes every printable non-space ASCII character");
    key(0, 2); key(1, 0); key(1, 2); key(1, 4); key(1, 6);
    key(3, 6); key(3, 7); key(3, 9); key(2, 3);
    check(graphics.written.find("***********") != std::string::npos,
          "password is masked by default");
    check(graphics.written.find("aB3!#%&<>?+") == std::string::npos,
          "masked password is not displayed");
    nav(NAV_X2);
    check(graphics.written.find("aB3!#%&<>?+") != std::string::npos, "Show reveals password");
    nav(NAV_X2);
    nav(NAV_X4);
    check(state.gatewayPingMs == PING_NOT_RUN && state.internetPingMs == PING_NOT_RUN,
          "switching networks clears stale ping results");
    wifiConnectionUpdate();
    check(WiFi.begunSsid == "Cafe" && WiFi.begunPassword == "aB3!#%&<>?+",
          "keyboard submits exact case, digits, and symbols");
    check(testSavedNetwork.empty(), "credentials are not saved before connection");
    WiFi.link = WL_CONNECTED;
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::ManualConnecting,
          "a different connected BSSID cannot commit credentials");
    WiFi.connectToBegun();
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    check(wifiConnectionState() == WifiConnectionState::ManualConnected && !testSavedNetwork.empty(),
          "successful selected connection is saved");
    check(graphics.written.find("aB3!#%&<>?+") == std::string::npos,
          "password is cleared after successful connection");
    nav(NAV_X4);
    check(state.currentScreen == SCREEN_WIFI_STATUS, "Done returns to WiFi status");
    wifiConnectionInit();
    completeScan();
    check(WiFi.begunSsid == "Cafe" && WiFi.begunPassword == "aB3!#%&<>?+",
          "saved credentials are loaded for a subsequent startup");
}

static void testKnownNetworks()
{
    seedSaved("KnownStrong", "savedpass");
    addNetwork("KnownStrong", -40, WIFI_AUTH_WPA2_PSK, 1);
    addNetwork("KnownWeak", -50, WIFI_AUTH_WPA2_PSK, 2);
    addNetwork("Unknown", -60, WIFI_AUTH_WPA2_PSK, 3);
    addNetwork("KnownWeak", -70, WIFI_AUTH_OPEN, 4);
    addNetwork("KnownWeak", -80, WIFI_AUTH_ENTERPRISE, 5);
    addNetwork("LongKey", -85, WIFI_AUTH_WPA2_PSK, 6);
    addNetwork("Empty", -90, WIFI_AUTH_WPA2_PSK, 7);
    wifiConnectionInit();
    enterWifiSetupScreen();
    completeScan();
    updateWifiSetupScreen();
    check(buttons.size() == 6 &&
          buttons[0].color == CYD_DARK_RED && buttons[1].color == CYD_DARK_RED &&
          buttons[2].color == COLOR_BUTTON && buttons[3].color == COLOR_BUTTON &&
          buttons[4].color == COLOR_BUTTON && buttons[5].color == CYD_DARK_RED,
          "only supported secured networks with passwords are highlighted");
    tap(10, 219);
    nav(NAV_X4);
    wifiConnectionUpdate();
    check(WiFi.begunSsid == "LongKey" && WiFi.begunPassword.size() == 64,
          "the full 64-character configured key is prefilled");
    nav(NAV_X1);
    completeScan();
    updateWifiSetupScreen();
    nav(NAV_X4);
    check(buttons.size() == 1 && buttons[0].color == COLOR_BUTTON,
          "an empty configured password is not highlighted");
    nav(NAV_X2);
    tap(10, 44);
    check(graphics.written.find("*********") != std::string::npos &&
          graphics.written.find("savedpass") == std::string::npos,
          "saved password is prefilled and masked");
    nav(NAV_X2);
    check(graphics.written.find("savedpass") != std::string::npos &&
          graphics.written.find("knownpass2") == std::string::npos,
          "saved credentials take precedence over hardcoded credentials");
    nav(NAV_X2);
    nav(NAV_X4);
    wifiConnectionUpdate();
    check(WiFi.begunPassword == "savedpass", "prefilled password can connect unchanged");
    testMillis += 20000;
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    tap(338, 247);
    key(2, 1);
    nav(NAV_X4);
    wifiConnectionUpdate();
    check(WiFi.begunPassword == "savedpasx", "prefilled password can be edited and retried");
    WiFi.connectToBegun();
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    check(std::strcmp(wifiKnownNetworkPassword("KnownStrong"), "savedpasx") == 0,
          "successful password change replaces the saved password");
    nav(NAV_X1);
    completeScan();
    updateWifiSetupScreen();
    tap(10, 79);
    nav(NAV_X4);
    wifiConnectionUpdate();
    check(WiFi.begunSsid == "KnownWeak" && WiFi.begunPassword == "knownpass1",
          "hardcoded password is prefilled when no saved override matches");
}

static void testFailure()
{
    seedSaved("Saved", "savedpass");
    const std::vector<uint8_t> previous = testSavedNetwork;
    addNetwork("Open", -40, WIFI_AUTH_OPEN, 1);
    wifiConnectionInit();
    enterWifiSetupScreen();
    completeScan();
    updateWifiSetupScreen();
    tap(10, 44);
    wifiConnectionUpdate();
    check(WiFi.begunSsid == "Open" && WiFi.begunPassword.empty(), "open network skips password");
    testMillis += 20000;
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    check(wifiConnectionState() == WifiConnectionState::ManualFailed && testSavedNetwork == previous,
          "failed connection preserves saved network");
    nav(NAV_X4);
    wifiConnectionUpdate();
    WiFi.connectToBegun();
    testStorageFails = true;
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    check(wifiConnectionState() == WifiConnectionState::ManualSaveFailed && testSavedNetwork == previous,
          "storage failure is surfaced without replacing saved credentials");
}

static void testCancellation()
{
    wifiConnectionInit();
    enterWifiSetupScreen();
    nav(NAV_X1);
    check(wifiConnectionState() == WifiConnectionState::CancellingScan, "leaving waits for in-flight scan");
    completeScan();
    check(wifiConnectionState() == WifiConnectionState::Idle, "cancelled scan is discarded");
    check(!wifiTakeStartupFailure(), "manual setup cancels initial automatic attempt");
}

static void testDisconnect()
{
    addNetwork("Open", -40, WIFI_AUTH_OPEN, 1);
    wifiConnectionInit();
    WiFi.link = WL_CONNECTED;
    WiFi.delayedDisconnect = true;
    enterWifiSetupScreen();
    completeScan();
    updateWifiSetupScreen();
    tap(10, 44);
    wifiConnectionUpdate();
    check(WiFi.begins == 0 && testSavedNetwork.empty() &&
          wifiConnectionState() == WifiConnectionState::ManualDisconnecting,
          "wait for the old connection to disconnect before starting or saving");
    WiFi.link = WL_DISCONNECTED;
    wifiConnectionUpdate();
    check(WiFi.begins == 1 && wifiConnectionState() == WifiConnectionState::ManualConnecting,
          "start selected connection after disconnect");
    WiFi.connectToBegun();
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::ManualConnected,
          "save only after the selected network connects");
}

static void testErrors()
{
    addNetwork("Enterprise", -40, WIFI_AUTH_ENTERPRISE, 1);
    addNetwork("Open", -50, WIFI_AUTH_OPEN, 2);
    wifiConnectionInit();
    enterWifiSetupScreen();
    WiFi.scanResult = WIFI_SCAN_FAILED;
    WiFi.scanDone = true;
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    check(wifiConnectionState() == WifiConnectionState::ManualScanFailed,
          "scan failure is reported");
    nav(NAV_X3);
    completeScan();
    updateWifiSetupScreen();
    tap(10, 44);
    check(WiFi.begins == 0 && graphics.written.find("Unsupported security") != std::string::npos,
          "unsupported enterprise network is rejected");
    WiFi.failBegin = true;
    tap(10, 79);
    wifiConnectionUpdate();
    updateWifiSetupScreen();
    check(wifiConnectionState() == WifiConnectionState::ManualFailed && testSavedNetwork.empty(),
          "immediate connection failure is reported without saving");
    nav(NAV_X1);
    completeScan();
    updateWifiSetupScreen();
    WiFi.failBegin = false;
    tap(10, 79);
    wifiConnectionUpdate();
    check(wifiConnectionState() == WifiConnectionState::ManualConnecting,
          "a new connection starts after failure");
    nav(NAV_X1);
    check(wifiConnectionState() == WifiConnectionState::ManualScanning && testSavedNetwork.empty(),
          "Back cancels an in-progress connection without saving");
}

int main(int argc, char **argv)
{
    check(argc == 2, "scenario required");
    check(!wifiPasswordValid("short") && wifiPasswordValid("12345678") &&
          wifiPasswordValid("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef") &&
          !wifiPasswordValid("g123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"),
          "WPA password limits and hex key validation");
    if (std::strcmp(argv[1], "fallback") == 0) testFallback();
    else if (std::strcmp(argv[1], "offline") == 0) testOffline();
    else if (std::strcmp(argv[1], "slow") == 0) testSlowScan();
    else if (std::strcmp(argv[1], "scan-timeout") == 0) testScanTimeout();
    else if (std::strcmp(argv[1], "scan-stop") == 0) testScanStopWithoutEvent();
    else if (std::strcmp(argv[1], "keyboard") == 0) testKeyboard();
    else if (std::strcmp(argv[1], "known") == 0) testKnownNetworks();
    else if (std::strcmp(argv[1], "failure") == 0) testFailure();
    else if (std::strcmp(argv[1], "cancel") == 0) testCancellation();
    else if (std::strcmp(argv[1], "disconnect") == 0) testDisconnect();
    else if (std::strcmp(argv[1], "errors") == 0) testErrors();
    else check(false, "unknown scenario");
    std::puts("WiFi setup test passed");
    return 0;
}
