#include "screen_help.h"

// Edit these ASCII paragraphs and rebuild/upload. Blank lines separate topics.
static const ScreenHelpText HOME_HELP = {
    "Home",
    R"(Current weather, wind and pressure share this page with the clock and a rotating fact.

Tap a weather widget for its related page. The orange temperature is the indoor sensor when available.

Help draft: add any other Home shortcuts or symbols here.)",
};

static const ScreenHelpText FORECAST_HELP = {
    "Forecast",
    R"(The forecast pairs daytime and nighttime periods when both are available. Daytime text is yellow.

Use Previous and Next to change periods. Today returns to the first forecast.

Tap long forecast text to read more. Closing Help keeps your period and reading position.

Help draft: add forecast source, update timing and any local notes here.)",
};

static const ScreenHelpText CLOUD_LEVELS_HELP = {
    "Cloud Levels",
    R"(White bars show overall cloud cover. Blue, green and red lines show low, middle and high cloud cover.

All values are percentages, from 0 to 100. Missing readings leave gaps.

The feed covers the past 12 hours and next 12 hours. The yellow Now line marks the current local hour.

The page refreshes hourly while open. Stale means the retained data may be out of date.)",
};

static const ScreenHelpText WIFI_HELP = {
    "WiFi Setup",
    R"(Choose a network, then enter its password and tap Connect. Successful connections are saved.

UPPER/lower and 123/ABC change the keyboard. Space inserts a space; Backspace removes the last character.

Show/Hide controls password visibility. Clear removes the whole password.

Help draft: add notes about supported networks here. Never put passwords in Help text.)",
};

static const ScreenHelpText SYSTEM_HELP = {
    "System",
    R"(This page shows memory use, firmware size and device information.

Free Heap is available working memory. Min Heap is the lowest free heap since startup. Largest Block is the biggest single allocation currently possible.

Help draft: describe the other system values and controls here.)",
};

static const ScreenHelpText PLACEHOLDER_HELP = {
    "Page Help",
    R"(Help for this page is being written.

This space can explain what the page shows, its colors and units, the time range and how its buttons work.

Edit screen_help_text.cpp to add a description for this page, then rebuild and upload.)",
};

const ScreenHelpText *screenHelpText(Screen screen)
{
    switch (screen)
    {
    case SCREEN_HOME: return &HOME_HELP;
    case SCREEN_FORECAST: return &FORECAST_HELP;
    case SCREEN_CLOUD_LEVELS: return &CLOUD_LEVELS_HELP;
    case SCREEN_WIFI_SETUP: return &WIFI_HELP;
    case SCREEN_SYSTEM: return &SYSTEM_HELP;
    case SCREEN_TOUCH_CALIBRATION: return nullptr;
    default: return &PLACEHOLDER_HELP;
    }
}
