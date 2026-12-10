#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_block_page.h"
#include "screen_repaint.h"

#include <ctype.h>

static const char *const FORECAST_FEED_KEYS[] = {
    "nws.00", "nws.01", "nws.02", "nws.03", "nws.04",
    "nws.05", "nws.06", "nws.07", "nws.08", "nws.09",
    "nws.10", "nws.11", "nws.12", "nws.13",
};

static const size_t FORECAST_COUNT =
    sizeof(FORECAST_FEED_KEYS) / sizeof(FORECAST_FEED_KEYS[0]);
static const size_t FORECAST_INITIAL_LOAD = 5;
// How many forecasts past the current one to keep loaded in the travel direction.
static const size_t FORECAST_PREFETCH = 2;

enum class ForecastFeedStatus { Loading, Ready, Empty };

struct ForecastView
{
    String text;
    size_t yellowLines = 0;
    size_t entries = 0;
    bool ready = false;
    bool waitingForNext = false;
};

static size_t forecastIndex = 0;
static size_t forecastPageNumber = 1;
static ForecastView forecastView;
static size_t forecastFirstLine = 0;
static size_t forecastLineCount = 0;
static bool forecastScrollable = false;
static bool forecastLoaded[FORECAST_COUNT] = {};
static bool pendingPrevious = false;
static bool forecastReturnToSummary = false;
static char forecastTitle[24];

static void exitForecast();
static void showPreviousForecast();
static void showNextForecast();
static void showTodayForecast();
static void showMoreForecast();

// Adds feeds to the active set; feeds already loaded are not fetched again.
static void loadForecasts(size_t start, size_t count, bool forward)
{
    bool selected[FORECAST_COUNT];
    for (size_t i = 0; i < FORECAST_COUNT; ++i)
        selected[i] = forecastLoaded[i];
    bool added = false;
    for (size_t i = 0; i < count; ++i)
    {
        const size_t index = forward
            ? (start + i) % FORECAST_COUNT
            : (start + FORECAST_COUNT - i) % FORECAST_COUNT;
        if (!selected[index])
        {
            selected[index] = true;
            added = true;
        }
    }
    if (!added)
        return;

    const char *keys[FORECAST_COUNT];
    size_t keyCount = 0;
    for (size_t i = 0; i < FORECAST_COUNT; ++i)
    {
        if (selected[i])
            keys[keyCount++] = FORECAST_FEED_KEYS[i];
    }
    if (!adafruitIOManager.setActiveFeeds(keys, keyCount))
        Serial.println("Forecast: could not activate its Adafruit IO feeds.");
    else
        for (size_t i = 0; i < FORECAST_COUNT; ++i)
            forecastLoaded[i] = selected[i];
}

// NWS period names use "Tonight", "Overnight", or "<Day> Night".
static bool isNightForecast(const String &text)
{
    const char *p = text.c_str();
    for (int word = 0; word < 2; ++word)
    {
        while (*p && isspace(static_cast<unsigned char>(*p)))
            ++p;
        const char *start = p;
        while (*p && !isspace(static_cast<unsigned char>(*p)))
            ++p;
        for (const char *candidate = start; p - candidate >= 5; ++candidate)
            if (tolower(static_cast<unsigned char>(candidate[0])) == 'n' &&
                tolower(static_cast<unsigned char>(candidate[1])) == 'i' &&
                tolower(static_cast<unsigned char>(candidate[2])) == 'g' &&
                tolower(static_cast<unsigned char>(candidate[3])) == 'h' &&
                tolower(static_cast<unsigned char>(candidate[4])) == 't')
                return true;
        if (!*p)
            break;
    }
    return false;
}

static ForecastFeedStatus readForecastFeed(size_t index, String &value)
{
    if (!adafruitIOManager.getFeedValue(FORECAST_FEED_KEYS[index], value))
        return ForecastFeedStatus::Loading;
    value.trim();
    return value.isEmpty() ? ForecastFeedStatus::Empty : ForecastFeedStatus::Ready;
}

static const char *forecastUnavailable(ForecastFeedStatus status)
{
    return status == ForecastFeedStatus::Empty ? "Forecast unavailable" : "Loading...";
}

static ForecastView readForecastView()
{
    ForecastView view;
    loadForecasts(forecastIndex, 1, true);
    String first;
    const ForecastFeedStatus status = readForecastFeed(forecastIndex, first);
    if (status != ForecastFeedStatus::Ready)
    {
        view.text = forecastUnavailable(status);
        return view;
    }
    view.text = first;
    view.ready = true;
    view.entries = 1;
    if (isNightForecast(first))
        return view;

    view.yellowLines = 1;
    for (size_t i = 0; i < first.length(); ++i)
        if (first[i] == '\n')
            ++view.yellowLines;
    if (forecastIndex + 1 == FORECAST_COUNT)
        return view;

    loadForecasts(forecastIndex + 1, 1, true);
    String next;
    const ForecastFeedStatus nextStatus = readForecastFeed(forecastIndex + 1, next);
    if (nextStatus != ForecastFeedStatus::Ready)
    {
        view.waitingForNext = true;
        view.text += "\n\n\n";
        view.text += forecastUnavailable(nextStatus);
    }
    else if (isNightForecast(next))
    {
        view.entries = 2;
        view.text += "\n\n\n";
        view.text += next;
    }
    return view;
}

static size_t estimateForecastPageNumber(size_t targetIndex)
{
    size_t pageNumber = 1;
    for (size_t index = 0; index < targetIndex; ++pageNumber)
    {
        String current;
        const ForecastFeedStatus currentStatus = readForecastFeed(index, current);
        bool paired = currentStatus == ForecastFeedStatus::Loading;
        if (currentStatus == ForecastFeedStatus::Ready && !isNightForecast(current))
        {
            String next;
            const ForecastFeedStatus nextStatus = readForecastFeed(index + 1, next);
            paired = nextStatus == ForecastFeedStatus::Loading ||
                     (nextStatus == ForecastFeedStatus::Ready && isNightForecast(next));
        }
        index += paired && index + 1 < targetIndex ? 2 : 1;
    }
    return pageNumber;
}

static TextBlockPage forecastPage()
{
    snprintf(forecastTitle, sizeof(forecastTitle), "Forecast %u",
             static_cast<unsigned>(forecastPageNumber));
    TextBlockPage page = {
        forecastTitle,
        COLOR_BACKGROUND,
        forecastView.text.c_str(),
        TextTableColor::White,
        forecastFirstLine,
        exitForecast,
        {"Previous", showPreviousForecast},
        {"Today", showTodayForecast},
        forecastScrollable ? showMoreForecast : nullptr,
        nullptr,
        0,
        true,
        forecastView.yellowLines,
        nullptr,
        0,
    };
    return page;
}

static void renderForecastPage()
{
    forecastFirstLine = 0;
    drawTextBlockPage(forecastPage(), &forecastLineCount);

    // The More button only appears when the text overflows the visible lines.
    const bool scrollable = forecastLineCount > TEXT_BLOCK_VISIBLE_LINES;
    if (scrollable != forecastScrollable)
    {
        forecastScrollable = scrollable;
        drawTextBlockPage(forecastPage(), &forecastLineCount);
    }
    drawNav3("Next");
}

static void exitForecast()
{
    if (forecastReturnToSummary)
        enterSummaryScreen();
    else
        enterHomeScreen();
}

static void drawForecastPage()
{
    forecastView = readForecastView();
    renderForecastPage();
}

static void showPreviousForecast()
{
    const size_t end = forecastIndex == 0 ? FORECAST_COUNT : forecastIndex;
    const size_t last = end - 1;
    loadForecasts(last, min(last + 1, FORECAST_PREFETCH + 1), false);
    String previous;
    ForecastFeedStatus status = readForecastFeed(last, previous);
    size_t start = last;
    if (status == ForecastFeedStatus::Ready && isNightForecast(previous) && last > 0)
    {
        String preceding;
        status = readForecastFeed(last - 1, preceding);
        if (status == ForecastFeedStatus::Ready && !isNightForecast(preceding))
            start = last - 1;
    }
    if (status != ForecastFeedStatus::Ready)
    {
        const char *message = status == ForecastFeedStatus::Empty
            ? "Previous forecast unavailable" : "Loading previous forecast...";
        if (!pendingPrevious || forecastView.text != message)
        {
            forecastView = ForecastView();
            forecastView.text = message;
            pendingPrevious = true;
            renderForecastPage();
        }
        return;
    }
    pendingPrevious = false;
    if (forecastIndex == 0)
        forecastPageNumber = estimateForecastPageNumber(start);
    else if (start == 0)
        forecastPageNumber = 1;
    else if (forecastPageNumber > 1)
        --forecastPageNumber;
    forecastIndex = start;
    drawForecastPage();
}

static void showNextForecast()
{
    if (pendingPrevious)
    {
        pendingPrevious = false;
        drawForecastPage();
        return;
    }
    const size_t advance = forecastView.ready && !forecastView.waitingForNext
        ? forecastView.entries : 1;
    forecastIndex = (forecastIndex + advance) % FORECAST_COUNT;
    if (forecastIndex == 0)
        forecastPageNumber = 1;
    else
        ++forecastPageNumber;
    loadForecasts(forecastIndex, FORECAST_PREFETCH + 1, true);
    drawForecastPage();
}

static void showTodayForecast()
{
    pendingPrevious = false;
    forecastIndex = 0;
    forecastPageNumber = 1;
    loadForecasts(0, FORECAST_PREFETCH + 1, true);
    drawForecastPage();
}

// Pages down, keeping one line of context, and wraps back to the top.
static void showMoreForecast()
{
    const size_t step = TEXT_BLOCK_VISIBLE_LINES - 1;
    forecastFirstLine = forecastFirstLine + TEXT_BLOCK_VISIBLE_LINES < forecastLineCount
        ? forecastFirstLine + step
        : 0;
    refreshTextBlockPageText(forecastPage(), &forecastLineCount);
}

void drawForecastScreen()
{
    if (ScreenRepaintScope::active())
    {
        drawTextBlockPage(forecastPage(), &forecastLineCount);
        drawNav3("Next");
        return;
    }
    pendingPrevious = false;
    for (size_t i = 0; i < FORECAST_COUNT; ++i)
        forecastLoaded[i] = false;
    loadForecasts(0, FORECAST_INITIAL_LOAD, true);

    forecastIndex = 0;
    forecastPageNumber = 1;
    forecastScrollable = false;
    drawForecastPage();
}

void enterForecastScreen()
{
    forecastReturnToSummary = state.currentScreen == SCREEN_SUMMARY;
    state.currentScreen = SCREEN_FORECAST;
    drawCurrentScreen();
}

void handleForecastTouch(int x, int y)
{
    if (navPressed3(x, y))
    {
        showNextForecast();
        return;
    }
    handleTextBlockPageTouch(forecastPage(), x, y);
}

void refreshForecastResults()
{
    if (pendingPrevious)
    {
        showPreviousForecast();
        return;
    }
    ForecastView updated = readForecastView();
    if (updated.text != forecastView.text ||
        updated.yellowLines != forecastView.yellowLines ||
        updated.entries != forecastView.entries ||
        updated.ready != forecastView.ready ||
        updated.waitingForNext != forecastView.waitingForNext)
    {
        forecastView = updated;
        renderForecastPage();
    }
}
