#include "app.h"
#include "adafruitio/adafruitio_manager.h"
#include "screens/text_block_page.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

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
static String feedText = "text";

bool AdafruitIOManager::getFeedValue(const char *, String &value)
{
    value = feedText;
    return true;
}

void enterSnapshotScreen() {}
void drawCurrentScreen() {}
void drawNav2(const char *label) { navLabel = label; }

bool drawTextBlockPage(const TextBlockPage &page, size_t *lineCount)
{
    renderedPage = page;
    navLabel = page.button2.label;
    if (lineCount)
        *lineCount = testLineCount;
    return true;
}

bool refreshTextBlockPageText(const TextBlockPage &page, size_t *lineCount)
{
    renderedPage = page;
    if (lineCount)
        *lineCount = testLineCount;
    return true;
}

bool handleTextBlockPageTouch(const TextBlockPage &page, int, int)
{
    if (!page.button2.action)
        return false;
    page.button2.action();
    return true;
}

void drawSummaryScreen();
void handleSummaryTouch(int, int);
void refreshSummaryResults();
void drawForecastScreen();
void handleForecastTouch(int, int);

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
    handleSummaryTouch(0, 0);
    checkPage(22, "More");
    handleSummaryTouch(0, 0);
    checkPage(23, "Up");
    handleSummaryTouch(0, 0);
    checkPage(0, "More");

    testLineCount = 12;
    feedText = "updated";
    refreshSummaryResults();
    checkPage(0, nullptr);
    feedText = "Tonight: Clear";
    testLineCount = 13;
    drawForecastScreen();
    check(renderedPage.useContentPanel && renderedPage.backgroundColor == COLOR_BACKGROUND &&
          renderedPage.textTapAction, "night forecast uses the shared panel and supports paging");
    renderedPage.textTapAction();
    check(renderedPage.firstLine == 11, "forecast advances to the next text page");
    feedText = "Today: Sunny";
    handleForecastTouch(0, 0);
    check(renderedPage.useContentPanel && renderedPage.backgroundColor == COLOR_BACKGROUND &&
          renderedPage.firstLine == 0, "day forecast uses the shared panel and starts at the top");
    std::puts("Text block layout and summary paging tests passed");
    return 0;
}
