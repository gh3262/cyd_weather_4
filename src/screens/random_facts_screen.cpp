#include "app.h"

#include "adafruitio/adafruitio_manager.h"
#include "adafruitio/random_facts.h"
#include "screens/text_block_page.h"
#include "screen_repaint.h"

static String factText;
static const size_t FACT_COUNT = 4;
static String displayedFacts[FACT_COUNT];
static TextBlockColorRange factColors[FACT_COUNT];
static size_t factColorCount = 0;
static size_t factFirstLine = 0;
static size_t factLineCount = 0;
static bool factScrollable = false;
static bool forceFactRender = true;

static void showMoreFacts();

static TextBlockPage factsPage()
{
    TextBlockPage page = {
        "Random Facts", COLOR_BACKGROUND, factText.c_str(), TextTableColor::White,
        factFirstLine, enterHomeScreen, {nullptr, nullptr}, {nullptr, nullptr},
        factScrollable ? showMoreFacts : nullptr, nullptr, 0, true, 0,
        factColors, factColorCount,
    };
    return page;
}

static void drawFactsPage()
{
    factFirstLine = 0;
    drawTextBlockPage(factsPage(), &factLineCount);
    const bool scrollable = factLineCount > TEXT_BLOCK_VISIBLE_LINES;
    if (scrollable != factScrollable)
    {
        factScrollable = scrollable;
        drawTextBlockPage(factsPage(), &factLineCount);
    }
}

static void showMoreFacts()
{
    factFirstLine = factFirstLine + TEXT_BLOCK_VISIBLE_LINES < factLineCount
        ? factFirstLine + TEXT_BLOCK_VISIBLE_LINES - 1 : 0;
    refreshTextBlockPageText(factsPage(), &factLineCount);
}

void refreshRandomFactsResults()
{
    const char *const keys[FACT_COUNT] = {
        FACT_WEATHER_FEED, FACT_HISTORY_FEED, FACT_LIFE_HACK_FEED, FACT_USELESS_FEED};
    const char *const loading[FACT_COUNT] = {
        "Loading weather fact...", "Loading history...", "Loading life hack...", "Loading useless fact..."};
    const char *const empty[FACT_COUNT] = {
        "No weather fact available", "No history available", "No life hack available", "No useless fact available"};
    const TextTableColor colors[FACT_COUNT] = {
        TextTableColor::Cyan, TextTableColor::White, TextTableColor::Yellow, TextTableColor::Pink};
    String values[FACT_COUNT];
    bool changed = forceFactRender;
    size_t length = 2 * (FACT_COUNT - 1);
    for (size_t i = 0; i < FACT_COUNT; ++i)
    {
        if (!adafruitIOManager.getFeedValue(keys[i], values[i]))
            values[i] = loading[i];
        else
        {
            values[i] = sanitizeTextBlockSource(values[i].c_str());
            if (values[i].isEmpty())
                values[i] = empty[i];
        }
        changed = changed || values[i] != displayedFacts[i];
        length += values[i].length();
    }
    if (!changed)
        return;

    String formatted;
    if (!formatted.reserve(length))
    {
        Serial.println("Random Facts: could not allocate page text.");
        if (forceFactRender)
        {
            factText = "Could not load facts";
            factColorCount = 0;
            drawFactsPage();
        }
        return;
    }

    size_t sourceLine = 0;
    for (size_t i = 0; i < FACT_COUNT; ++i)
    {
        if (i > 0)
        {
            formatted += "\n\n";
            sourceLine += 2;
        }
        size_t lines = 1;
        for (size_t j = 0; j < values[i].length(); ++j)
            if (values[i][j] == '\n')
                ++lines;
        factColors[i] = {sourceLine, lines, colors[i]};
        formatted += values[i];
        sourceLine += lines - 1;
        displayedFacts[i] = std::move(values[i]);
    }
    factText = std::move(formatted);
    factColorCount = FACT_COUNT;
    forceFactRender = false;
    drawFactsPage();
}

void drawRandomFactsScreen()
{
    if (ScreenRepaintScope::active())
    {
        drawTextBlockPage(factsPage(), &factLineCount);
        return;
    }
    if (!adafruitIOManager.setActiveFeeds(nullptr, 0))
        Serial.println("Random Facts: could not deactivate page-specific feeds.");
    factScrollable = false;
    forceFactRender = true;
    refreshRandomFactsResults();
}

void enterRandomFactsScreen()
{
    state.currentScreen = SCREEN_RANDOM_FACTS;
    drawCurrentScreen();
}

void handleRandomFactsTouch(int x, int y)
{
    handleTextBlockPageTouch(factsPage(), x, y);
}
