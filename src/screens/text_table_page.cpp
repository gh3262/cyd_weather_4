#include "text_table_page.h"

#include "app.h"
#include "screens/bounded_table_text.h"

static const size_t TEXT_TABLE_MAX_ROWS = 11;
static const int TEXT_TABLE_GUTTER_WIDTH = 20;
static const int TEXT_TABLE_FIRST_BASELINE = 50;
static const int TEXT_TABLE_ROW_SPACING = 19;
static const int TEXT_TABLE_ROW_ASCENT = 14;
static const int TEXT_TABLE_PANEL_X = 5;
static const int TEXT_TABLE_PANEL_Y = HEADER_HEIGHT + 5;
static const int TEXT_TABLE_PANEL_WIDTH = SCREEN_WIDTH - 10;
static const int TEXT_TABLE_PANEL_HEIGHT = NAV_Y - 5 - TEXT_TABLE_PANEL_Y;
static const int TEXT_TABLE_PANEL_RADIUS = 8;
static const int TEXT_TABLE_PANEL_LEFT = TEXT_TABLE_PANEL_X + 1;
static const int TEXT_TABLE_PANEL_RIGHT = SCREEN_WIDTH - TEXT_TABLE_PANEL_X - 1;
static const int TEXT_TABLE_PANEL_TOP = TEXT_TABLE_PANEL_Y + TEXT_TABLE_PANEL_RADIUS;
static const int TEXT_TABLE_PANEL_BOTTOM = NAV_Y - 5 - TEXT_TABLE_PANEL_RADIUS;
static const int TEXT_TABLE_COLUMN_OFFSET = 10;

struct RenderedTableRow
{
    String label;
    String value;
    String secondaryLabel;
    String secondaryValue;
    TextTableColor labelColor;
    TextTableColor valueColor;
    TextTableColor secondaryColor;
    int valueX;
    int secondaryValueX;
};

static RenderedTableRow renderedRows[TEXT_TABLE_MAX_ROWS];
static bool tableCacheValid = false;
static size_t renderedRowCount = 0;
static int renderedValueColumnX = 0;
static uint16_t renderedBackgroundColor = 0;
static int renderedSecondaryX = 0;
static size_t renderedSecondaryFirstRow = 0;
static size_t renderedSecondaryCount = 0;
static int renderedSecondaryValueColumnX = 0;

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
            column.x + TEXT_TABLE_COLUMN_OFFSET < TEXT_TABLE_PANEL_RIGHT &&
            column.firstRow < page.rowCount &&
            column.count <= page.rowCount - column.firstRow &&
            (!column.labels ||
             (column.valueColumnX - TEXT_TABLE_GUTTER_WIDTH >= column.x &&
              column.valueColumnX + TEXT_TABLE_COLUMN_OFFSET < TEXT_TABLE_PANEL_RIGHT)));
}

static const char *secondaryValueForRow(const TextTablePage &page, size_t row)
{
    const TextTableColumn &column = page.secondaryColumn;
    if (row < column.firstRow || row - column.firstRow >= column.count)
        return nullptr;
    const char *value = column.values[row - column.firstRow];
    return value ? value : "";
}

static bool hasValidRowOffsets(const TextTablePage &page)
{
    if (!page.rowOffsets)
        return true;
    for (size_t i = 0; i < page.rowCount; ++i)
    {
        const bool hasSecondary = secondaryValueForRow(page, i) != nullptr;
        const int right = hasSecondary
            ? page.secondaryColumn.x + TEXT_TABLE_COLUMN_OFFSET : TEXT_TABLE_PANEL_RIGHT;
        const int valueX = page.valueColumnX + TEXT_TABLE_COLUMN_OFFSET +
            page.rowOffsets[i].value;
        if (valueX < TEXT_TABLE_PANEL_LEFT || valueX >= right)
            return false;
        if (hasSecondary)
        {
            const TextTableColumn &column = page.secondaryColumn;
            const int secondaryX = (column.labels ? column.valueColumnX : column.x) +
                TEXT_TABLE_COLUMN_OFFSET + page.rowOffsets[i].secondaryValue;
            if (secondaryX < column.x + TEXT_TABLE_COLUMN_OFFSET ||
                secondaryX >= TEXT_TABLE_PANEL_RIGHT)
                return false;
        }
    }
    return true;
}

static bool isValidPage(const TextTablePage &page)
{
    return page.title &&
           page.backAction &&
           page.rowCount <= TEXT_TABLE_MAX_ROWS &&
           page.valueColumnX > TEXT_TABLE_GUTTER_WIDTH &&
           page.valueColumnX + TEXT_TABLE_COLUMN_OFFSET < TEXT_TABLE_PANEL_RIGHT &&
           (page.rowCount == 0 || page.rows) &&
           isValidSecondaryColumn(page) &&
           hasValidRowOffsets(page) &&
           isValidButton(page.button2) &&
           isValidButton(page.button4);
}

bool refreshTextTablePageRows(const TextTablePage &page)
{
    if (page.valueColumnX <= TEXT_TABLE_GUTTER_WIDTH ||
        page.valueColumnX + TEXT_TABLE_COLUMN_OFFSET >= TEXT_TABLE_PANEL_RIGHT ||
        page.rowCount > TEXT_TABLE_MAX_ROWS ||
        (page.rowCount > 0 && !page.rows) ||
        !isValidSecondaryColumn(page) ||
        !hasValidRowOffsets(page))
    {
        Serial.println("Text table: invalid row definition.");
        return false;
    }

    const TextTableColumn &secondary = page.secondaryColumn;
    const int secondaryX = secondary.count ? secondary.x : 0;
    const size_t secondaryFirstRow = secondary.count ? secondary.firstRow : 0;
    const int secondaryValueColumnX = secondary.count && secondary.labels
        ? secondary.valueColumnX + TEXT_TABLE_COLUMN_OFFSET
        : secondaryX + TEXT_TABLE_COLUMN_OFFSET;
    const bool reset = !tableCacheValid ||
        renderedRowCount != page.rowCount ||
        renderedValueColumnX != page.valueColumnX ||
        renderedBackgroundColor != page.backgroundColor ||
        renderedSecondaryX != secondaryX ||
        renderedSecondaryFirstRow != secondaryFirstRow ||
        renderedSecondaryCount != secondary.count ||
        renderedSecondaryValueColumnX != secondaryValueColumnX;
    const int valueColumnX = page.valueColumnX + TEXT_TABLE_COLUMN_OFFSET;
    if (reset)
    {
        gfx->fillRect(TEXT_TABLE_PANEL_LEFT, TEXT_TABLE_PANEL_TOP,
                      TEXT_TABLE_PANEL_RIGHT - TEXT_TABLE_PANEL_LEFT,
                      TEXT_TABLE_PANEL_BOTTOM - TEXT_TABLE_PANEL_TOP,
                      page.backgroundColor);
    }
    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextWrap(false);
    for (size_t i = 0; i < page.rowCount; ++i)
    {
        const TextTableRow &row = page.rows[i];
        const char *label = row.label ? row.label : "";
        const char *value = row.value ? row.value : "";
        const char *secondaryValue = secondaryValueForRow(page, i);
        const char *secondaryLabel = secondaryValue && secondary.labels
            ? secondary.labels[i - secondary.firstRow] : "";
        if (!secondaryLabel)
            secondaryLabel = "";
        const TextTableColor secondaryColor = secondaryValue && secondary.rowColors
            ? secondary.rowColors[i - secondary.firstRow] : secondary.color;
        const int rowValueX = valueColumnX + (page.rowOffsets ? page.rowOffsets[i].value : 0);
        const int rowSecondaryValueX = secondaryValueColumnX +
            (page.rowOffsets ? page.rowOffsets[i].secondaryValue : 0);
        RenderedTableRow &previous = renderedRows[i];
        const bool labelChanged = reset || previous.label != label ||
            previous.labelColor != row.labelColor;
        const bool valuePositionChanged = reset || previous.valueX != rowValueX;
        const bool valueChanged = reset || previous.value != value ||
            previous.valueColor != row.valueColor || valuePositionChanged;
        const bool secondaryChanged = secondaryValue &&
            (reset || previous.secondaryValue != secondaryValue ||
             previous.secondaryLabel != secondaryLabel ||
             previous.secondaryColor != secondaryColor ||
             previous.secondaryValueX != rowSecondaryValueX);
        if (!labelChanged && !valueChanged && !secondaryChanged)
            continue;

        const int baseline = TEXT_TABLE_FIRST_BASELINE + 10 +
                             static_cast<int>(i) * TEXT_TABLE_ROW_SPACING;
        // Primary redraws stop at the secondary column so its value survives.
        const int primaryRight = secondaryValue
            ? secondary.x + TEXT_TABLE_COLUMN_OFFSET : TEXT_TABLE_PANEL_RIGHT;

        if (!reset && (labelChanged || valueChanged))
        {
            const int clearX = labelChanged || valuePositionChanged
                ? TEXT_TABLE_PANEL_LEFT : rowValueX;
            gfx->fillRect(
                clearX, baseline - TEXT_TABLE_ROW_ASCENT,
                primaryRight - clearX, TEXT_TABLE_ROW_SPACING,
                page.backgroundColor);
        }
        if (!reset && secondaryChanged)
        {
            gfx->fillRect(
                secondary.x + TEXT_TABLE_COLUMN_OFFSET, baseline - TEXT_TABLE_ROW_ASCENT,
                TEXT_TABLE_PANEL_RIGHT - secondary.x - TEXT_TABLE_COLUMN_OFFSET,
                TEXT_TABLE_ROW_SPACING,
                page.backgroundColor);
        }

        if (labelChanged || valuePositionChanged)
        {
            int16_t x1, y1;
            uint16_t width, height;
            gfx->getTextBounds(label, 0, 0, &x1, &y1, &width, &height);
            gfx->setTextColor(textTableColorValue(row.labelColor));
            const int labelRight = valueColumnX - TEXT_TABLE_GUTTER_WIDTH;
            gfx->setCursor(labelRight - (x1 + width) + 1, baseline);
            gfx->print(label);
        }

        // A label change clears the primary row, including its value.
        if (labelChanged || valueChanged)
        {
            gfx->setTextColor(textTableColorValue(row.valueColor));
            drawBoundedTableText(value, rowValueX, baseline, primaryRight);
        }
        if (secondaryChanged)
        {
            gfx->setTextColor(textTableColorValue(secondaryColor));
            if (secondary.labels)
            {
                int16_t x1, y1;
                uint16_t width, height;
                gfx->getTextBounds(secondaryLabel, 0, 0, &x1, &y1, &width, &height);
                const int labelRight = secondaryValueColumnX - TEXT_TABLE_GUTTER_WIDTH;
                const int labelX = max(secondary.x + TEXT_TABLE_COLUMN_OFFSET,
                                       labelRight - (x1 + width) + 1);
                drawBoundedTableText(secondaryLabel, labelX, baseline, labelRight + 1);
            }
            drawBoundedTableText(secondaryValue, rowSecondaryValueX,
                                 baseline, TEXT_TABLE_PANEL_RIGHT);
        }

        previous.label = label;
        previous.value = value;
        previous.secondaryLabel = secondaryLabel;
        previous.secondaryValue = secondaryValue ? secondaryValue : "";
        previous.labelColor = row.labelColor;
        previous.valueColor = row.valueColor;
        previous.secondaryColor = secondaryColor;
        previous.valueX = rowValueX;
        previous.secondaryValueX = rowSecondaryValueX;
    }
    renderedRowCount = page.rowCount;
    renderedValueColumnX = page.valueColumnX;
    renderedBackgroundColor = page.backgroundColor;
    renderedSecondaryX = secondaryX;
    renderedSecondaryFirstRow = secondaryFirstRow;
    renderedSecondaryCount = secondary.count;
    renderedSecondaryValueColumnX = secondaryValueColumnX;
    tableCacheValid = true;

    gfx->setTextColor(COLOR_TEXT);
    gfx->setTextWrap(true);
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

    clearScreen(COLOR_BACKGROUND);
    tableCacheValid = false;
    titleBar(page.title);

    gfx->fillRoundRect(TEXT_TABLE_PANEL_X, TEXT_TABLE_PANEL_Y,
                       TEXT_TABLE_PANEL_WIDTH, TEXT_TABLE_PANEL_HEIGHT,
                       TEXT_TABLE_PANEL_RADIUS, page.backgroundColor);
    gfx->drawRoundRect(TEXT_TABLE_PANEL_X, TEXT_TABLE_PANEL_Y,
                       TEXT_TABLE_PANEL_WIDTH, TEXT_TABLE_PANEL_HEIGHT,
                       TEXT_TABLE_PANEL_RADIUS, COLOR_PANEL_OUTLINE);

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
