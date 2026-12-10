#include "app.h"
#include "wifi/wifi_connection.h"

#include <ctype.h>
#include <cstring>

static const int LIST_TOP = 43;
static const int LIST_ROW_HEIGHT = 35;
static const int LIST_ROWS = 6;
static const int KEY_TOP = 92;
static const int KEY_ROW_HEIGHT = 30;
static const int KEY_WIDTH = 47;
static const int KEY_HEIGHT = 27;
static const int CONTROL_Y = 246;

static const char *const LETTER_ROWS[] = {
    "qwertyuiop", "asdfghjkl", "zxcvbnm", "", ""
};
static const char *const SYMBOL_ROWS[] = {
    "1234567890", "!@#$%^&*()", "-_=+[]{}\\|", ";:'\",.<>/?", "`~"
};

static bool active = false;
static bool keyboard = false;
static bool upper = false;
static bool symbols = false;
static bool reveal = false;
static char password[65] = {};
static size_t passwordLength = 0;
static int firstNetwork = 0;
static WifiNetworkSelection selected = {};
static const char *message = nullptr;
static WifiConnectionState lastState = WifiConnectionState::Idle;

static void clearPassword()
{
    volatile char *p = password;
    for (size_t i = 0; i < sizeof(password); ++i)
        p[i] = 0;
    passwordLength = 0;
    reveal = false;
}

void leaveWifiSetupScreen()
{
    if (!active)
        return;
    wifiLeaveManualSetup();
    clearPassword();
    memset(&selected, 0, sizeof(selected));
    active = false;
    keyboard = false;
    message = nullptr;
}

static bool supportedSecurity(wifi_auth_mode_t security)
{
    return security == WIFI_AUTH_OPEN || security == WIFI_AUTH_WPA_PSK ||
        security == WIFI_AUTH_WPA2_PSK || security == WIFI_AUTH_WPA_WPA2_PSK ||
        security == WIFI_AUTH_WPA3_PSK || security == WIFI_AUTH_WPA2_WPA3_PSK;
}

static bool connectionInProgress(WifiConnectionState status)
{
    return status == WifiConnectionState::ManualDisconnecting ||
        status == WifiConnectionState::ManualConnecting;
}

static void drawMessage(const char *text, uint16_t color = COLOR_TEXT)
{
    setDefaultFont();
    gfx->setTextSize(1);
    gfx->setTextColor(color);
    gfx->setCursor(8, keyboard ? 78 : 268);
    gfx->print(text);
}

static void drawNetworkList()
{
    const WifiConnectionState status = wifiConnectionState();
    if (status == WifiConnectionState::ManualScanning)
        drawMessage("Scanning... please wait.");
    else if (status == WifiConnectionState::ManualScanFailed)
        drawMessage("Scan failed. Tap Scan to retry.", COLOR_ERROR);
    else if (status == WifiConnectionState::ManualResults)
    {
        const int count = wifiManualNetworkCount();
        if (count == 0)
            drawMessage("No networks found. Tap Scan to retry.");
        for (int row = 0; row < LIST_ROWS && firstNetwork + row < count; ++row)
        {
            const int index = firstNetwork + row;
            const String ssid = WiFi.SSID(index);
            const wifi_auth_mode_t security = WiFi.encryptionType(index);
            const bool known = security != WIFI_AUTH_OPEN &&
                supportedSecurity(security) && wifiKnownNetworkPassword(ssid.c_str());
            char label[70];
            char name[34];
            size_t j = 0;
            for (size_t i = 0; i < ssid.length() && j < sizeof(name) - 1; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(ssid.c_str()[i]);
                name[j++] = c >= 32 && c < 127 ? static_cast<char>(c) : '?';
            }
            name[j] = '\0';
            bool shortened = false;
            setBodyFont();
            gfx->setTextSize(1);
            while (true)
            {
                snprintf(label, sizeof(label), "%s%s  %ld dBm  %s",
                         name[0] ? name : "(hidden)", shortened ? "..." : "",
                         static_cast<long>(WiFi.RSSI(index)),
                         security == WIFI_AUTH_OPEN ? "Open" : "Secured");
                int16_t x1, y1;
                uint16_t width, height;
                gfx->getTextBounds(label, 0, 0, &x1, &y1, &width, &height);
                if (width <= SCREEN_WIDTH - 30 || j == 0)
                    break;
                name[--j] = '\0';
                shortened = true;
            }
            drawButton(5, LIST_TOP + row * LIST_ROW_HEIGHT, SCREEN_WIDTH - 10,
                       LIST_ROW_HEIGHT - 3, label, known ? CYD_DARK_RED : COLOR_BUTTON);
        }
        if (message)
            drawMessage(message, COLOR_ERROR);
    }

    drawNav1("Back");
    if (firstNetwork > 0 && status == WifiConnectionState::ManualResults)
        drawNav2("Prev");
    if (status != WifiConnectionState::ManualScanning)
        drawNav3("Scan");
    if (status == WifiConnectionState::ManualResults &&
        firstNetwork + LIST_ROWS < wifiManualNetworkCount())
        drawNav4("Next");
    drawNav5("Home");
}

static void drawPassword()
{
    setDefaultFont();
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setCursor(8, 42);
    gfx->print("Network: ");
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(selected.ssid);
         *p; ++p)
        gfx->write(*p >= 32 && *p < 127 ? *p : '?');

    gfx->setCursor(8, 61);
    gfx->print("Password: ");
    const size_t first = passwordLength > 50 ? passwordLength - 50 : 0;
    for (size_t i = first; i < passwordLength; ++i)
        gfx->write(reveal ? password[i] : '*');

    const WifiConnectionState status = wifiConnectionState();
    if (connectionInProgress(status))
        drawMessage("Connecting...");
    else if (status == WifiConnectionState::ManualFailed)
        drawMessage("Connection failed. Check password and retry.", COLOR_ERROR);
    else if (status == WifiConnectionState::ManualConnected)
        drawMessage("Connected and saved.");
    else if (status == WifiConnectionState::ManualSaveFailed)
        drawMessage("Connected, but could not save network.", COLOR_ERROR);

    if (status != WifiConnectionState::ManualConnected &&
        status != WifiConnectionState::ManualSaveFailed)
    {
        const char *const *rows = symbols ? SYMBOL_ROWS : LETTER_ROWS;
        for (int row = 0; row < 5; ++row)
        {
            for (int col = 0; rows[row][col]; ++col)
            {
                char label[2] = {rows[row][col], '\0'};
                if (!symbols && upper)
                    label[0] = static_cast<char>(toupper(static_cast<unsigned char>(label[0])));
                drawButton(5 + col * KEY_WIDTH, KEY_TOP + row * KEY_ROW_HEIGHT,
                           KEY_WIDTH - 2, KEY_HEIGHT, label);
            }
        }
        drawButton(5, CONTROL_Y, 85, 32, upper ? "lower" : "UPPER");
        drawButton(94, CONTROL_Y, 75, 32, symbols ? "ABC" : "123");
        drawButton(173, CONTROL_Y, 160, 32, "Space");
        drawButton(337, CONTROL_Y, 138, 32, "Backspace");
    }

    drawNav1("Back");
    if (status != WifiConnectionState::ManualConnected &&
        status != WifiConnectionState::ManualSaveFailed)
    {
        drawNav2(reveal ? "Hide" : "Show");
        drawNav3("Clear");
        if (!connectionInProgress(status))
            drawNav4("Connect");
    }
    else
        drawNav4("Done");
    drawNav5("Home");
    if (message && !connectionInProgress(status))
        drawMessage(message, COLOR_ERROR);
}

void drawWifiSetupScreen()
{
    clearScreen(COLOR_BACKGROUND);
    titleBar(keyboard ? "WIFI PASSWORD" : "WIFI NETWORKS");
    if (keyboard)
        drawPassword();
    else
        drawNetworkList();
}

void enterWifiSetupScreen()
{
    active = true;
    keyboard = false;
    upper = false;
    symbols = false;
    firstNetwork = 0;
    message = nullptr;
    clearPassword();
    wifiStartManualScan();
    lastState = wifiConnectionState();
    state.currentScreen = SCREEN_WIFI_SETUP;
    drawCurrentScreen();
}

void updateWifiSetupScreen()
{
    const WifiConnectionState status = wifiConnectionState();
    if (status == lastState)
        return;
    lastState = status;
    if (status == WifiConnectionState::ManualConnected ||
        status == WifiConnectionState::ManualSaveFailed)
        clearPassword();
    drawCurrentScreen();
}

static void startConnection()
{
    if (selected.security != WIFI_AUTH_OPEN && !wifiPasswordValid(password))
    {
        message = "Use 8-63 ASCII characters or 64 hex digits.";
        return;
    }
    message = nullptr;
    if (!wifiStartManualConnection(selected, password))
        message = "Could not start connection.";
    else
    {
        state.gatewayPingMs = PING_NOT_RUN;
        state.internetPingMs = PING_NOT_RUN;
    }
    lastState = wifiConnectionState();
}

static void restartScan()
{
    keyboard = false;
    firstNetwork = 0;
    message = nullptr;
    clearPassword();
    wifiStartManualScan();
    lastState = wifiConnectionState();
}

void handleWifiSetupTouch(int x, int y)
{
    const WifiConnectionState status = wifiConnectionState();
    if (navPressed1(x, y))
    {
        if (keyboard)
            restartScan();
        else
        {
            enterWifiStatusScreen();
            return;
        }
    }
    else if (!keyboard)
    {
        if (status == WifiConnectionState::ManualResults && firstNetwork > 0 &&
            navPressed2(x, y))
            firstNetwork -= LIST_ROWS;
        else if (status != WifiConnectionState::ManualScanning && navPressed3(x, y))
            restartScan();
        else if (status == WifiConnectionState::ManualResults &&
                 firstNetwork + LIST_ROWS < wifiManualNetworkCount() && navPressed4(x, y))
            firstNetwork += LIST_ROWS;
        else if (status == WifiConnectionState::ManualResults)
        {
            for (int row = 0; row < LIST_ROWS && firstNetwork + row < wifiManualNetworkCount(); ++row)
            {
                if (!buttonPressed(x, y, 5, LIST_TOP + row * LIST_ROW_HEIGHT,
                                   SCREEN_WIDTH - 10, LIST_ROW_HEIGHT - 3))
                    continue;
                if (!wifiSelectNetwork(firstNetwork + row, selected))
                    message = "This network cannot be selected.";
                else if (!supportedSecurity(selected.security))
                    message = "Unsupported security (e.g. enterprise or WEP).";
                else
                {
                    keyboard = true;
                    clearPassword();
                    message = nullptr;
                    if (selected.security == WIFI_AUTH_OPEN)
                        startConnection();
                    else
                    {
                        const char *knownPassword = wifiKnownNetworkPassword(selected.ssid);
                        if (knownPassword)
                        {
                            passwordLength = strlen(knownPassword);
                            memcpy(password, knownPassword, passwordLength + 1);
                        }
                    }
                }
                break;
            }
        }
    }
    else if (status == WifiConnectionState::ManualConnected ||
             status == WifiConnectionState::ManualSaveFailed)
    {
        if (navPressed4(x, y))
        {
            enterWifiStatusScreen();
            return;
        }
    }
    else if (navPressed2(x, y))
        reveal = !reveal;
    else if (navPressed3(x, y))
        clearPassword();
    else if (!connectionInProgress(status) && navPressed4(x, y))
        startConnection();
    else if (!connectionInProgress(status))
    {
        const char *const *rows = symbols ? SYMBOL_ROWS : LETTER_ROWS;
        bool handled = false;
        for (int row = 0; row < 5 && !handled; ++row)
        {
            for (int col = 0; rows[row][col]; ++col)
            {
                if (!buttonPressed(x, y, 5 + col * KEY_WIDTH, KEY_TOP + row * KEY_ROW_HEIGHT,
                                   KEY_WIDTH - 2, KEY_HEIGHT))
                    continue;
                if (passwordLength < sizeof(password) - 1)
                {
                    char c = rows[row][col];
                    if (!symbols && upper)
                        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
                    password[passwordLength++] = c;
                    password[passwordLength] = '\0';
                    message = nullptr;
                }
                else
                    message = "Password is limited to 64 characters.";
                handled = true;
                break;
            }
        }
        if (!handled && buttonPressed(x, y, 5, CONTROL_Y, 85, 32))
            upper = !upper;
        else if (!handled && buttonPressed(x, y, 94, CONTROL_Y, 75, 32))
            symbols = !symbols;
        else if (!handled && buttonPressed(x, y, 173, CONTROL_Y, 160, 32))
        {
            if (passwordLength < sizeof(password) - 1)
            {
                password[passwordLength++] = ' ';
                password[passwordLength] = '\0';
                message = nullptr;
            }
            else
                message = "Password is limited to 64 characters.";
        }
        else if (!handled && buttonPressed(x, y, 337, CONTROL_Y, 138, 32) &&
                 passwordLength > 0)
            password[--passwordLength] = '\0';
    }
    drawCurrentScreen();
}
