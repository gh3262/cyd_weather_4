#include "text_table_page.h"

#include "app.h"

static const size_t TEXT_TABLE_MAX_ROWS = 11;
static const int TEXT_TABLE_GUTTER_WIDTH = 20;
static const int TEXT_TABLE_FIRST_BASELINE = 50;
static const int TEXT_TABLE_ROW_SPACING = 19;
static const int TEXT_TABLE_ROW_ASCENT = 14;

struct RenderedTableRow
{
    String label;
    String value;
    String secondaryValue;
    TextTableColor labelColor;
    TextTableColor valueColor;
    TextTableColor secondaryColor;
};

static RenderedTableRow renderedRows[TEXT_TABLE_MAX_ROWS];
static bool tableCacheValid = false;
static size_t renderedRowCount = 0;
static int renderedValueColumnX = 0;
static uint16_t renderedBackgroundColor = 0;
static int renderedSecondaryX = 0;
static size_t renderedSecondaryFirstRow = 0;
static size_t renderedSecondaryCount = 0;

uint16_t textTableColorValue(TextTableColor color)
{
    switch (color)
    {
    case TextTableColor::White:
        return CYD_WHITE;
    case TextTableColor::Yellow:
        return CYD_YELLOW;
    case TextTableColor::Cyan:
        return CYD_CYAN;
    case TextTableColor::Pink:
        return CYD_PINK;
    }
    return CYD_WHITE;
}

static bool isValidButton(const TextTableButton &button)
{
    return (button.label == nullptr) == (button.action == nullptr);
}

static bool isValidSecondaryColumn(const TextTablePage &page)
{
    const TextTableColumn &column = page.secondaryColumn;
    return column.count == 0 ||
           (column.values &&
            column.x > page.valueColumnX &&
            column.x < SCREEN_WIDTH &&
            column.firstRow < page.rowCount &&
            column.count <= page.rowCount - column.firstRow);
}

static const char *secondaryValueForRow(const TextTablePage &page, size_t row)
{
    const TextTableColumn &column = page.secondaryColumn;
    if (row < column.firstRow || row - column.firstRow >= column.count)
        return nullptr;
    const char *value = column.values[row - column.firstRow];
    return value ? value : "";
}

static bool isValidPage(const TextTablePage &page)
{
    return page.title &&
           page.backAction &&
           page.rowCount <= TEXT_TABLE_MAX_ROWS &&
           page.valueColumnX > TEXT_TABLE_GUTTER_WIDTH &&
           page.valueColumnX < SCREEN_WIDTH &&
           (page.rowCount == 0 || page.rows) &&
           isValidSecondaryColumn(page) &&
           isValidButton(page.button2) &&
           isValidButton(page.button4);
}

bool refreshTextTablePageRows(const TextTablePage &page)
{
    if (page.valueColumnX <= TEXT_TABLE_GUTTER_WIDTH ||
        page.valueColumnX >= SCREEN_WIDTH ||
        page.rowCount > TEXT_TABLE_MAX_ROWS ||
        (page.rowCount > 0 && !page.rows) ||
        !isValidSecondaryColumn(page))
    {
        Serial.println("Text table: invalid row definition.");
        return false;
    }

    const TextTableColumn &secondary = page.secondaryColumn;
    const int secondaryX = secondary.count ? secondary.x : 0;
    const size_t secondaryFirstRow = secondary.count ? secondary.firstRow : 0;
    const bool reset = !tableCacheValid ||
        renderedRowCount != page.rowCount ||
        renderedValueColumnX != page.valueColumnX ||
        renderedBackgroundColor != page.backgroundColor ||
        renderedSecondaryX != secondaryX ||
        renderedSecondaryFirstRow != secondaryFirstRow ||
        renderedSecondaryCount != secondary.count;
    if (reset)
    {
        gfx->fillRect(
            0, HEADER_HEIGHT, SCREEN_WIDTH, NAV_Y - HEADER_HEIGHT,
            page.backgroundColor);
    }
    setBodyFont();
    gfx->setTextSize(1);
    for (size_t i = 0; i < page.rowCount; ++i)
    {
        const TextTableRow &row = page.rows[i];
        const char *label = row.label ? row.label : "";
        const char *value = row.value ? row.value : "";
        const char *secondaryValue = secondaryValueForRow(page, i);
        RenderedTableRow &previous = renderedRows[i];
        const bool labelChanged = reset || previous.label != label ||
            previous.labelColor != row.labelColor;
        const bool valueChanged = reset || previous.value != value ||
            previous.valueColor != row.valueColor;
        const bool secondaryChanged = secondaryValue &&
            (reset || previous.secondaryValue != secondaryValue ||
             previous.secondaryColor != secondary.color);
        if (!labelChanged && !valueChanged && !secondaryChanged)
            continue;

        const int baseline = TEXT_TABLE_FIRST_BASELINE +
                             static_cast<int>(i) * TEXT_TABLE_ROW_SPACING;
        // Primary redraws stop at the secondary column so its value survives.
        const int primaryRight = secondaryValue ? secondary.x : SCREEN_WIDTH;

        if (!reset && (labelChanged || valueChanged))
        {
            const int clearX = labelChanged ? 0 : page.valueColumnX;
            gfx->fillRect(
                clearX, baseline - TEXT_TABLE_ROW_ASCENT,
                primaryRight - clearX, TEXT_TABLE_ROW_SPACING,
                page.backgroundColor);
        }
        if (!reset && secondaryChanged)
        {
            gfx->fillRect(
                secondary.x, baseline - TEXT_TABLE_ROW_ASCENT,
                SCREEN_WIDTH - secondary.x, TEXT_TABLE_ROW_SPACING,
                page.backgroundColor);
        }

        if (labelChanged)
        {
            int16_t x1, y1;
            uint16_t width, height;
            gfx->getTextBounds(label, 0, 0, &x1, &y1, &width, &height);
            gfx->setTextColor(textTableColorValue(row.labelColor));
            const int labelRight = page.valueColumnX - TEXT_TABLE_GUTTER_WIDTH;
            gfx->setCursor(labelRight - (x1 + width) + 1, baseline);
            gfx->print(label);
        }

        // A label change clears the primary row, including its value.
        if (labelChanged || valueChanged)
        {
            gfx->setTextColor(textTableColorValue(row.valueColor));
            gfx->setCursor(page.valueColumnX, baseline);
            gfx->print(value);
        }
        if (secondaryChanged)
        {
            gfx->setTextColor(textTableColorValue(secondary.color));
            gfx->setCursor(secondary.x, baseline);
            gfx->print(secondaryValue);
        }

        previous.label = label;
        previous.value = value;
        previous.secondaryValue = secondaryValue ? secondaryValue : "";
        previous.labelColor = row.labelColor;
        previous.valueColor = row.valueColor;
        previous.secondaryColor = secondary.color;
    }
    renderedRowCount = page.rowCount;
    renderedValueColumnX = page.valueColumnX;
    renderedBackgroundColor = page.backgroundColor;
    renderedSecondaryX = secondaryX;
    renderedSecondaryFirstRow = secondaryFirstRow;
    renderedSecondaryCount = secondary.count;
    tableCacheValid = true;

    gfx->setTextColor(COLOR_TEXT);
    setDefaultFont();
    gfx->setTextSize(2);
    return true;
}

bool drawTextTablePage(const TextTablePage &page)
{
    if (!isValidPage(page))
    {
        Serial.println("Text table: invalid page definition.");
        return false;
    }

    clearScreen(page.backgroundColor);
    tableCacheValid = false;
    titleBar(page.title);

    if (!refreshTextTablePageRows(page))
        return false;

    drawNav1("Back");
    if (page.button2.label)
        drawNav2(page.button2.label);
    if (page.button4.label)
        drawNav4(page.button4.label);
    drawNav5("Home");
    return true;
}

bool handleTextTablePageTouch(const TextTablePage &page, int x, int y)
{
    if (!page.backAction || !isValidButton(page.button2) ||
        !isValidButton(page.button4))
    {
        Serial.println("Text table: invalid page button definition.");
        return false;
    }

    if (navPressed1(x, y))
        page.backAction();
    else if (page.button2.action && navPressed2(x, y))
        page.button2.action();
    else if (page.button4.action && navPressed4(x, y))
        page.button4.action();
    else if (navPressed5(x, y))
        enterHomeScreen();
    else
        return false;

    return true;
}
