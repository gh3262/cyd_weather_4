#ifndef TEXT_BLOCK_PAGE_H
#define TEXT_BLOCK_PAGE_H

#include <Arduino.h>

#include "cyd_theme.h"
#include "screens/text_table_page.h"

static const int TEXT_BLOCK_FIRST_BASELINE = 50;
static const int TEXT_BLOCK_LINE_SPACING = 19;
// FreeSans9pt7b extends at most four pixels below the baseline. Leave room
// for the overflow arrow above the navigation buttons as well.
static const int TEXT_BLOCK_MAX_DESCENT = 4;
static const int TEXT_BLOCK_ARROW_TOP_MARGIN = 9;
static const size_t TEXT_BLOCK_VISIBLE_LINES =
    (NAV_Y - TEXT_BLOCK_ARROW_TOP_MARGIN - 1 - TEXT_BLOCK_MAX_DESCENT -
     TEXT_BLOCK_FIRST_BASELINE) / TEXT_BLOCK_LINE_SPACING + 1;
static_assert(TEXT_BLOCK_VISIBLE_LINES > 1, "Text block must fit at least two lines");

struct TextBlockColorRange
{
    size_t firstSourceLine;
    size_t sourceLineCount;
    TextTableColor color;
};

struct TextBlockPage
{
    const char *title;
    uint16_t backgroundColor;
    const char *text;
    TextTableColor textColor;
    // First wrapped line to show; lets a page scroll through long text.
    size_t firstLine;
    void (*backAction)();
    TextTableButton button2;
    TextTableButton button4;
    // Optional action when the text area is tapped (e.g. page down).
    void (*textTapAction)();
    const size_t *cyanSourceLines;
    size_t cyanSourceLineCount;
    bool useContentPanel;
    // Initial source paragraphs to draw in yellow, including wrapped lines.
    size_t yellowSourceLineCount;
    const TextBlockColorRange *colorRanges;
    size_t colorRangeCount;
};

// lineCount (optional) receives the total number of wrapped lines.
// The most recent text layout is cached; scrolling reuses its line offsets.
String sanitizeTextBlockSource(const char *text);
bool drawTextBlockPage(const TextBlockPage &page, size_t *lineCount = nullptr);
bool refreshTextBlockPageText(const TextBlockPage &page, size_t *lineCount = nullptr);
bool handleTextBlockPageTouch(const TextBlockPage &page, int x, int y);

#endif
