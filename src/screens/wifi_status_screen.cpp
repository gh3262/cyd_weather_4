#include "app.h"
#include "screens/bounded_table_text.h"
#include "screens/content_panel.h"

static const int WIFI_STATUS_TEXT_X = 15;
static const int WIFI_STATUS_Y_OFFSET = 10;

// Prints a single ping time using the same colors as the Tools page
static void printPingValue(int pingMs)
{
    if (pingMs >= 0)
    {
        gfx->setTextColor(pingMs > PING_SLOW_MS ? COLOR_WARNING : COLOR_OK);
        gfx->print(pingMs);
    }
    else
    {
        gfx->setTextColor(COLOR_ERROR);
        gfx->print("--");
    }
}

// Ping and health rows, redrawn on their own when results change
static void drawPingRows()
{
    setBodyFont();
    gfx->setTextSize(1);
    gfx->fillRect(13, 137 + WIFI_STATUS_Y_OFFSET, SCREEN_WIDTH - 26, 53,
                  COLOR_PANEL_FILL);

    gfx->setCursor(WIFI_STATUS_TEXT_X, 150 + WIFI_STATUS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Ping: ");
    gfx->setTextColor(COLOR_TEXT);
    if (state.gatewayPingMs == PING_RUNNING || state.internetPingMs == PING_RUNNING)
    {
        gfx->print("Pinging...");
    }
    else if (state.gatewayPingMs == PING_NOT_RUN && state.internetPingMs == PING_NOT_RUN)
    {
        gfx->print("--");
    }
    else
    {
        printPingValue(state.gatewayPingMs);
        gfx->setTextColor(COLOR_TEXT);
        gfx->print(" / ");
        printPingValue(state.internetPingMs);
        gfx->setTextColor(COLOR_TEXT);
        gfx->print(" ms");
    }

    // Kept above NAV_Y so it doesn't collide with the buttons
    gfx->setCursor(WIFI_STATUS_TEXT_X, 170 + WIFI_STATUS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("Health: ");
    gfx->setTextColor(COLOR_TEXT);

    if (state.internetPingMs == PING_NOT_RUN && state.gatewayPingMs == PING_NOT_RUN)
    {
        gfx->println("--");
    }
    else if (state.internetPingMs >= 0)
    {
        gfx->setTextColor(COLOR_OK);
        gfx->println("ONLINE");
    }
    else if (state.gatewayPingMs >= 0)
    {
        gfx->setTextColor(COLOR_WARNING);
        gfx->println("LOCAL ONLY");
    }
    else
    {
        gfx->setTextColor(COLOR_ERROR);
        gfx->println("OFFLINE");
    }

    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);
}

void refreshWifiStatusResults()
{
    drawPingRows();
}

void drawWifiStatusScreen()
{
    clearScreen(COLOR_BACKGROUND);

    titleBar(
        "WIFI STATUS",
        COLOR_HEADER_BG,
        COLOR_HEADER_TEXT);

    drawContentPanel();

    setBodyFont();
    gfx->setTextSize(1);

    gfx->setCursor(WIFI_STATUS_TEXT_X, 50 + WIFI_STATUS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("SSID: ");
    gfx->setTextColor(COLOR_TEXT);
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected)
    {
        const String ssid = WiFi.SSID();
        gfx->setTextWrap(false);
        drawBoundedTableText(ssid.c_str(), gfx->getCursorX(),
                             50 + WIFI_STATUS_Y_OFFSET, SCREEN_WIDTH - 13);
        gfx->setTextWrap(true);
    }
    else
        gfx->println("Not connected");

    gfx->setCursor(WIFI_STATUS_TEXT_X, 70 + WIFI_STATUS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("IP: ");
    gfx->setTextColor(COLOR_TEXT);
    if (connected)
        gfx->println(WiFi.localIP());
    else
        gfx->println("--");

    gfx->setCursor(WIFI_STATUS_TEXT_X, 90 + WIFI_STATUS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->print("RSSI: ");

    if (!connected)
        gfx->println("--");
    else
    {
        const int rssi = WiFi.RSSI();
        if (rssi > -65)
            gfx->setTextColor(COLOR_OK);
        else if (rssi > -80)
            gfx->setTextColor(COLOR_WARNING);
        else
            gfx->setTextColor(COLOR_ERROR);
        gfx->print(rssi);
        gfx->println(" dBm");
    }
    gfx->setTextColor(COLOR_TEXT);

    gfx->setCursor(WIFI_STATUS_TEXT_X, 110 + WIFI_STATUS_Y_OFFSET);
    gfx->setTextColor(COLOR_LABEL_TEXT);
    gfx->println("Uptime:");
    gfx->setTextColor(COLOR_TEXT);
    gfx->setCursor(WIFI_STATUS_TEXT_X + 10, 130 + WIFI_STATUS_Y_OFFSET);
    gfx->print(formatUptime());
    gfx->print("   ");
    gfx->println(startDateTimeString());

    drawPingRows();

    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);

    drawNav1("Back");
    drawNav2("Refresh");
    drawNav3("Scan");
    drawNav5("Home");
}

void enterWifiStatusScreen()
{
    state.currentScreen = SCREEN_WIFI_STATUS;
    drawCurrentScreen();
}

void handleWifiStatusTouch(int x, int y)
{
    if (navPressed1(x, y))
    {
        enterSystemScreen();
    }
    // Refresh button
    else if (navPressed2(x, y))
    {
        startPings();
        refreshWifiStatusResults();
    }
    else if (navPressed3(x, y))
        enterWifiSetupScreen();
}
