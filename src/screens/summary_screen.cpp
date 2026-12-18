#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "screens/text_block_page.h"
#include "screen_repaint.h"

static const char *const SUMMARY_FEED_KEYS[] = {"om-current", "pages.yesterday"};

static String summaryText;
static size_t summaryFirstLine = 0;
static size_t summaryLineCount = 0;
static bool summaryScrollable = false;

static void toggleSummaryPage();

static TextBlockPage summaryPage()
{
    TextBlockPage page = {
        "Summary",
        COLOR_BACKGROUND,
        summaryText.c_str(),
        TextTableColor::White,
        summaryFirstLine,
        enterSnapshotScreen,
        {nullptr, nullptr},
        {"Forecast", enterForecastScreen},
        nullptr,
        nullptr,
        0,
        true,
        0,
        nullptr,
        0,
    };
    if (summaryScrollable)
    {
        const bool atEnd = summaryFirstLine + TEXT_BLOCK_VISIBLE_LINES >= summaryLineCount;
        page.button2 = {atEnd ? "Up" : "More", toggleSummaryPage};
    }
    return page;
}

static String readFeed(const char *feedKey)
{
    String value;
    if (!adafruitIOManager.getFeedValue(feedKey, value))
        return "Loading...";
    return value;
}

static String readSummaryFeed()
{
    String value = readFeed("om-current");
    value += "\n\n";
    value += readFeed("pages.yesterday");
    return value;
}

static void drawSummaryPage()
{
    drawTextBlockPage(summaryPage(), &summaryLineCount);

    // Scroll buttons only appear when the text overflows the visible lines.
    const bool scrollable = summaryLineCount > TEXT_BLOCK_VISIBLE_LINES;
    if (scrollable != summaryScrollable)
    {
        summaryScrollable = scrollable;
        drawTextBlockPage(summaryPage(), &summaryLineCount);
    }
}

static void toggleSummaryPage()
{
    const size_t lastStart = summaryLineCount > TEXT_BLOCK_VISIBLE_LINES
        ? summaryLineCount - TEXT_BLOCK_VISIBLE_LINES
        : 0;
    if (summaryFirstLine >= lastStart)
        summaryFirstLine = 0;
    else
        summaryFirstLine = min(summaryFirstLine + TEXT_BLOCK_VISIBLE_LINES - 1, lastStart);
    refreshTextBlockPageText(summaryPage(), &summaryLineCount);
    drawNav2(summaryFirstLine >= lastStart ? "Up" : "More");
}

void drawSummaryScreen()
{
    if (ScreenRepaintScope::active())
    {
        drawSummaryPage();
        return;
    }
    if (!adafruitIOManager.setActiveFeeds(
            SUMMARY_FEED_KEYS,
            sizeof(SUMMARY_FEED_KEYS) / sizeof(SUMMARY_FEED_KEYS[0])))
    {
        Serial.println("Summary: could not activate its Adafruit IO feeds.");
    }
    summaryText = readSummaryFeed();
    summaryFirstLine = 0;
    summaryScrollable = false;
    drawSummaryPage();
}

void enterSummaryScreen()
{
    state.currentScreen = SCREEN_SUMMARY;
    drawCurrentScreen();
}

void handleSummaryTouch(int x, int y)
{
    handleTextBlockPageTouch(summaryPage(), x, y);
}

void refreshSummaryResults()
{
    const String text = readSummaryFeed();
    if (text == summaryText)
        return;

    summaryText = text;
    summaryFirstLine = 0;
    drawSummaryPage();
}
