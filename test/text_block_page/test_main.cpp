#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "screens/text_block_page.h"
#include "screens/screen_repaint.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static_assert(TEXT_BLOCK_VISIBLE_LINES == 12, "The 4-inch screen fits 12 text lines");
static_assert(TEXT_BLOCK_FIRST_BASELINE +
                  (TEXT_BLOCK_VISIBLE_LINES - 1) * TEXT_BLOCK_LINE_SPACING +
                  TEXT_BLOCK_MAX_DESCENT <
              NAV_Y - TEXT_BLOCK_ARROW_TOP_MARGIN,
              "The last line must not overlap the overflow arrow");
static_assert(TEXT_BLOCK_FIRST_BASELINE +
                  TEXT_BLOCK_VISIBLE_LINES * TEXT_BLOCK_LINE_SPACING +
                  TEXT_BLOCK_MAX_DESCENT >=
              NAV_Y - TEXT_BLOCK_ARROW_TOP_MARGIN,
              "An additional line would overlap the overflow arrow");

AppState state = {};
TestSerial Serial;
AdafruitIOManager adafruitIOManager;
static size_t testLineCount;
static TextBlockPage renderedPage = {};
static const char *navLabel;
static const char *nav3Label;
static String feedText = "text";
static String currentSummaryText = "Current conditions";
static String yesterdaySummaryText = "Yesterday comparison";
static bool currentSummaryAvailable = true;
static bool yesterdaySummaryAvailable = true;
static std::vector<std::string> activeFeeds;
static String forecasts[14];
static bool forecastAvailable[14] = {};
static std::string renderedText;
static std::string renderedTitle;

bool AdafruitIOManager::getFeedValue(const char *key, String &value)
{
    if (std::strcmp(key, "om-current") == 0)
    {
        if (!currentSummaryAvailable)
            return false;
        value = currentSummaryText;
        return true;
    }
    if (std::strcmp(key, "pages.yesterday") == 0)
    {
        if (!yesterdaySummaryAvailable)
            return false;
        value = yesterdaySummaryText;
        return true;
    }
    if (std::strncmp(key, "nws.", 4) == 0)
    {
        const int index = std::atoi(key + 4);
        if (index < 0 || index >= 14 || !forecastAvailable[index])
            return false;
        value = forecasts[index];
        return true;
    }
    value = feedText;
    return true;
}

bool AdafruitIOManager::setActiveFeeds(const char *const *keys, size_t count)
{
    activeFeeds.clear();
    for (size_t i = 0; i < count; ++i)
        activeFeeds.push_back(keys[i]);
    return true;
}

void enterSnapshotScreen() {}
void enterHomeScreen() { state.currentScreen = SCREEN_HOME; }
void drawCurrentScreen() {}
void drawNav2(const char *label) { navLabel = label; }
void drawNav3(const char *label) { nav3Label = label; }
bool navPressed3(int x, int) { return x == 3; }

bool drawTextBlockPage(const TextBlockPage &page, size_t *lineCount)
{
    renderedPage = page;
    renderedText = page.text ? page.text : "";
    renderedTitle = page.title ? page.title : "";
    navLabel = page.button2.label;
    if (lineCount)
        *lineCount = testLineCount;
    return true;
}

bool refreshTextBlockPageText(const TextBlockPage &page, size_t *lineCount)
{
    renderedPage = page;
    renderedText = page.text ? page.text : "";
    renderedTitle = page.title ? page.title : "";
    if (lineCount)
        *lineCount = testLineCount;
    return true;
}

bool handleTextBlockPageTouch(const TextBlockPage &page, int x, int)
{
    if (x == 1 && page.backAction)
        page.backAction();
    else if ((x == 0 || x == 2) && page.button2.action)
        page.button2.action();
    else if (x == 4 && page.button4.action)
        page.button4.action();
    else
        return false;
    return true;
}

void drawSummaryScreen();
void handleSummaryTouch(int, int);
void refreshSummaryResults();
void drawForecastScreen();
void handleForecastTouch(int, int);
void refreshForecastResults();

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static void checkPage(size_t firstLine, const char *label)
{
    check(renderedPage.firstLine == firstLine, "unexpected first line");
    check(label ? navLabel && std::strcmp(navLabel, label) == 0 : !navLabel,
          "unexpected navigation label");
}

int main()
{
    testLineCount = 12;
    drawSummaryScreen();
    check(renderedPage.useContentPanel && renderedPage.backgroundColor == COLOR_BACKGROUND,
          "summary opts into the shared panel");
    check(activeFeeds.size() == 2 && activeFeeds[0] == "om-current" &&
          activeFeeds[1] == "pages.yesterday",
          "summary activates both text feeds");
    check(renderedText == "Current conditions\n\nYesterday comparison",
          "summary places the yesterday comparison below the current narrative");
    checkPage(0, nullptr);
    check(!handleTextBlockPageTouch(renderedPage, 0, 0), "12 lines do not scroll");

    testLineCount = 13;
    drawSummaryScreen();
    checkPage(0, "More");
    handleSummaryTouch(0, 0);
    checkPage(1, "Up");
    handleSummaryTouch(0, 0);
    checkPage(0, "More");

    testLineCount = 35;
    drawSummaryScreen();
    checkPage(0, "More");
    handleSummaryTouch(0, 0);
    checkPage(11, "More");
    {
        ScreenRepaintScope repaint;
        drawSummaryScreen();
        checkPage(11, "More");
    }
    handleSummaryTouch(0, 0);
    checkPage(22, "More");
    handleSummaryTouch(0, 0);
    checkPage(23, "Up");
    handleSummaryTouch(0, 0);
    checkPage(0, "More");

    testLineCount = 12;
    currentSummaryText = "Updated conditions";
    yesterdaySummaryText = "Updated comparison";
    refreshSummaryResults();
    checkPage(0, nullptr);
    check(renderedText == "Updated conditions\n\nUpdated comparison",
          "summary refresh updates both feed paragraphs");
    yesterdaySummaryAvailable = false;
    refreshSummaryResults();
    check(renderedText == "Updated conditions\n\nLoading...",
          "summary shows a loading placeholder for an unavailable second feed");
    yesterdaySummaryAvailable = true;
    currentSummaryText = "updated";
    refreshSummaryResults();
    check(renderedText == "updated\n\nUpdated comparison",
          "summary recovers when the second feed arrives");
    for (int i = 0; i < 14; ++i)
    {
        forecasts[i] = i % 2 == 0 ? "Today: Sunny" : "Tonight: Clear";
        forecastAvailable[i] = true;
    }
    forecasts[0] = "Today: Sunny\nBreezy";
    testLineCount = 13;
    drawForecastScreen();
    check(renderedPage.useContentPanel && renderedPage.backgroundColor == COLOR_BACKGROUND &&
          renderedPage.textTapAction && renderedTitle == "Forecast 1" &&
          renderedText == "Today: Sunny\nBreezy\n\n\nTonight: Clear" &&
          renderedPage.yellowSourceLineCount == 2 &&
          std::strcmp(renderedPage.button2.label, "Previous") == 0 &&
          nav3Label && std::strcmp(nav3Label, "Next") == 0 &&
          std::strcmp(renderedPage.button4.label, "Today") == 0,
          "day and night share a panel with two blank lines and yellow daytime paragraphs");
    renderedPage.textTapAction();
    check(renderedPage.firstLine == 11, "forecast advances to the next text page");
    forecasts[1] = "Tonight: Showers";
    refreshForecastResults();
    check(renderedText == "Today: Sunny\nBreezy\n\n\nTonight: Showers" &&
          renderedPage.firstLine == 0, "second feed updates the visible pair");
    for (int start = 2; start < 14; start += 2)
    {
        handleForecastTouch(3, 0);
        const std::string title = "Forecast " + std::to_string(start / 2 + 1);
        check(renderedTitle == title && renderedPage.yellowSourceLineCount == 1,
              "next advances by one complete day/night pair");
    }
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 1", "next wraps without skipping entries");
    handleForecastTouch(2, 0);
    check(renderedTitle == "Forecast 7", "previous wraps to the final pair");
    renderedPage.textTapAction();
    {
        ScreenRepaintScope repaint;
        drawForecastScreen();
        check(renderedTitle == "Forecast 7" && renderedPage.firstLine == 11 &&
              renderedText == "Today: Sunny\n\n\nTonight: Clear",
              "closing Help repaints the selected forecast and scroll position");
    }
    handleForecastTouch(4, 0);
    check(renderedTitle == "Forecast 1", "today returns to the first pair");

    forecasts[0] = "OVERNIGHT: Clear";
    for (int i = 1; i < 14; ++i)
        forecasts[i] = i % 2 ? "Tuesday: Sunny" : "Tuesday NIGHT: Clear";
    drawForecastScreen();
    check(renderedTitle == "Forecast 1" && renderedText == "OVERNIGHT: Clear" &&
          renderedPage.yellowSourceLineCount == 0,
          "first night is shown alone in white");
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 2" &&
          renderedText == "Tuesday: Sunny\n\n\nTuesday NIGHT: Clear" &&
          renderedPage.yellowSourceLineCount == 1,
          "a night-first sequence starts its next page with entries two and three");
    handleForecastTouch(2, 0);
    check(renderedTitle == "Forecast 1", "previous returns to the first night");
    handleForecastTouch(2, 0);
    check(renderedTitle == "Forecast 8" && renderedPage.yellowSourceLineCount == 1,
          "an unpaired final day remains reachable when wrapping backward");
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 1", "next wraps from the final day");

    forecasts[0] = "Monday: Sunny overnight";
    forecastAvailable[1] = false;
    drawForecastScreen();
    check(renderedText == "Monday: Sunny overnight\n\n\nLoading..." &&
          renderedPage.yellowSourceLineCount == 1,
          "later occurrence of overnight is daytime and missing partner is visible");
    forecasts[1] = "Monday Night: Rain";
    forecastAvailable[1] = true;
    refreshForecastResults();
    check(renderedTitle == "Forecast 1" &&
          renderedText == "Monday: Sunny overnight\n\n\nMonday Night: Rain",
          "partner arrival automatically completes the displayed pair");
    forecastAvailable[1] = false;
    refreshForecastResults();
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 2" && renderedText == "Loading...",
          "next can browse to a partner still loading without skipping it");
    forecastAvailable[1] = true;
    refreshForecastResults();
    check(renderedTitle == "Forecast 2" && renderedText == "Monday Night: Rain",
          "a pending forecast appears when its feed arrives");
    handleForecastTouch(2, 0);
    check(renderedTitle == "Forecast 1" &&
          renderedText == "Monday: Sunny overnight\n\n\nMonday Night: Rain",
          "previous reunites the day and night after the feed arrives");

    forecasts[1] = "Tuesday: Sunny";
    forecasts[2] = "Tuesday Night: Clear";
    refreshForecastResults();
    check(renderedTitle == "Forecast 1", "consecutive day entries are not paired");
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 2", "consecutive day entry remains accessible");
    handleForecastTouch(2, 0);
    check(renderedTitle == "Forecast 1", "previous preserves an unpaired day");

    forecasts[0] = "Tonight: Clear";
    forecasts[12] = "Saturday: Sunny";
    forecasts[13] = "Saturday Night: Rain";
    forecastAvailable[12] = false;
    forecastAvailable[13] = false;
    drawForecastScreen();
    handleForecastTouch(2, 0);
    check(renderedText == "Loading previous forecast...", "previous waits for missing feeds");
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 1" && renderedText == "Tonight: Clear",
          "next cancels a pending previous request without advancing");
    handleForecastTouch(2, 0);
    forecastAvailable[13] = true;
    refreshForecastResults();
    check(renderedText == "Loading previous forecast...", "previous waits for the potential day");
    forecasts[12] = " ";
    forecastAvailable[12] = true;
    refreshForecastResults();
    check(renderedText == "Previous forecast unavailable", "empty previous feed is visible");
    forecasts[12] = "Saturday: Sunny";
    refreshForecastResults();
    check(renderedTitle == "Forecast 8" &&
          renderedText == "Saturday: Sunny\n\n\nSaturday Night: Rain",
          "previous resumes automatically when both feeds arrive");

    for (int i = 1; i < 12; ++i)
        forecastAvailable[i] = false;
    drawForecastScreen();
    handleForecastTouch(2, 0);
    check(renderedTitle == "Forecast 8" &&
          renderedText == "Saturday: Sunny\n\n\nSaturday Night: Rain",
          "backward wrap estimates missing intermediate forecast pairs");
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 1", "next resets the estimated wrap number");

    forecasts[0] = "Monday: Sunny";
    forecasts[1] = "Monday Night: Clear";
    forecasts[2] = "Tuesday: Sunny";
    forecasts[3] = "Tuesday Night: Clear";
    forecastAvailable[1] = false;
    forecastAvailable[2] = true;
    forecastAvailable[3] = true;
    drawForecastScreen();
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 2" && renderedText == "Loading...",
          "a loading entry advances one page");
    forecastAvailable[1] = true;
    refreshForecastResults();
    handleForecastTouch(3, 0);
    check(renderedTitle == "Forecast 3" &&
          renderedText == "Tuesday: Sunny\n\n\nTuesday Night: Clear",
          "page numbers continue sequentially after a late partner arrives");
    for (int i = 0; i < 14; ++i)
        forecastAvailable[i] = true;

    state.currentScreen = SCREEN_HOME;
    enterForecastScreen();
    drawForecastScreen();
    handleForecastTouch(3, 0);
    handleForecastTouch(1, 0);
    check(state.currentScreen == SCREEN_HOME, "back returns to Home after paging");
    state.currentScreen = SCREEN_SUMMARY;
    handleSummaryTouch(4, 0);
    check(state.currentScreen == SCREEN_FORECAST, "Summary opens Forecast");
    drawForecastScreen();
    forecastAvailable[13] = false;
    handleForecastTouch(2, 0);
    check(renderedText == "Loading previous forecast...", "previous can wait before leaving Forecast");
    handleForecastTouch(1, 0);
    check(state.currentScreen == SCREEN_SUMMARY, "back returns to Summary while previous is loading");
    enterForecastScreen();
    drawForecastScreen();
    handleForecastTouch(1, 0);
    check(state.currentScreen == SCREEN_SUMMARY, "back remembers Summary on re-entry");
    state.currentScreen = SCREEN_HOME;
    enterForecastScreen();
    drawForecastScreen();
    handleForecastTouch(1, 0);
    check(state.currentScreen == SCREEN_HOME, "back updates its origin on a later Home entry");
    std::puts("Text block layout and summary paging tests passed");
    return 0;
}
