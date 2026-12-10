#include "screen_help.h"

#include <cstdio>
#include <cstring>

static const int PANEL_WIDTH = SCREEN_WIDTH * 4 / 5;
static const int PANEL_HEIGHT = (NAV_Y - HEADER_HEIGHT) * 4 / 5;
static const int PANEL_X = (SCREEN_WIDTH - PANEL_WIDTH) / 2;
static const int PANEL_Y = HEADER_HEIGHT + (NAV_Y - HEADER_HEIGHT - PANEL_HEIGHT) / 2;
static const int TEXT_X = PANEL_X + 12;
static const int TEXT_WIDTH = PANEL_WIDTH - 24;
static const int FIRST_BASELINE = PANEL_Y + 60;
static const int LINE_SPACING = 19;
static const int FOOTER_Y = PANEL_Y + PANEL_HEIGHT - 40;
static const int VISIBLE_LINES = (FOOTER_Y - 8 - FIRST_BASELINE) / LINE_SPACING + 1;
static const int BUTTON_WIDTH = 80;
static const int BUTTON_HEIGHT = 32;
static const int RIGHT_BUTTON_X = PANEL_X + PANEL_WIDTH - BUTTON_WIDTH - 10;

static const ScreenHelpText *visibleHelp = nullptr;
static Screen helpScreen = SCREEN_HOME;
static size_t firstOffset = 0;
static size_t nextOffset = 0;
static size_t pageNumber = 0;

static_assert(VISIBLE_LINES > 0, "Help panel must fit body text");

// Independent of the text-page cache so Help cannot disturb its scroll/layout.
static size_t nextLine(const char *text, size_t offset, char (&line)[96])
{
    while (text[offset] == ' ')
        ++offset;
    size_t length = 0;
    size_t lastSpace = 0;
    while (text[offset + length] && text[offset + length] != '\n')
    {
        line[length] = text[offset + length];
        line[length + 1] = '\0';
        int16_t x1, y1;
        uint16_t width, height;
        gfx->getTextBounds(line, 0, 0, &x1, &y1, &width, &height);
        if (x1 + width > TEXT_WIDTH)
            break;
        if (line[length] == ' ')
            lastSpace = length;
        ++length;
        if (length == sizeof(line) - 1)
            break;
    }
    if (text[offset + length] && text[offset + length] != '\n' && lastSpace)
    {
        length = lastSpace;
        line[length] = '\0';
        offset += length + 1;
        while (text[offset] == ' ')
            ++offset;
        return offset;
    }
    line[length] = '\0';
    offset += length;
    return text[offset] == '\n' ? offset + 1 : offset;
}

static size_t pageEnd(size_t offset, bool draw)
{
    char line[96];
    for (int row = 0; row < VISIBLE_LINES && visibleHelp->text[offset]; ++row)
    {
        offset = nextLine(visibleHelp->text, offset, line);
        if (draw)
        {
            gfx->setCursor(TEXT_X, FIRST_BASELINE + row * LINE_SPACING);
            gfx->print(line);
        }
    }
    return offset;
}

static void drawHelp()
{
    gfx->fillRoundRect(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, 12, CYD_WHITE);
    gfx->drawRoundRect(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, 12, CYD_DARK_GRAY);
    setBodyFont();
    gfx->setTextSize(1);
    gfx->setTextColor(CYD_BLACK);
    gfx->setTextWrap(false);
    gfx->setCursor(TEXT_X, PANEL_Y + 28);
    gfx->print(visibleHelp->title);
    nextOffset = pageEnd(firstOffset, true);

    drawButton(RIGHT_BUTTON_X, PANEL_Y + 8, BUTTON_WIDTH, BUTTON_HEIGHT,
               "Close", CYD_DARK_GRAY, CYD_WHITE);
    if (pageNumber)
        drawButton(TEXT_X, FOOTER_Y, BUTTON_WIDTH, BUTTON_HEIGHT,
                   "Previous", CYD_DARK_GRAY, CYD_WHITE);
    if (visibleHelp->text[nextOffset])
        drawButton(RIGHT_BUTTON_X, FOOTER_Y, BUTTON_WIDTH, BUTTON_HEIGHT,
                   "More", CYD_DARK_GRAY, CYD_WHITE);
    setDefaultFont();
    char label[24];
    std::snprintf(label, sizeof(label), "Page %u", static_cast<unsigned>(pageNumber + 1));
    centerText(label, FOOTER_Y + 10, CYD_BLACK, 1);
    gfx->setTextWrap(true);
    gfx->setTextColor(COLOR_TEXT);
    gfx->setTextSize(2);
}

bool screenHelpVisible() { return visibleHelp != nullptr; }
Screen screenHelpScreen() { return helpScreen; }
void dismissScreenHelp() { visibleHelp = nullptr; }

bool handleScreenHelpTouch(Screen screen, int x, int y)
{
    if (!visibleHelp)
    {
        const ScreenHelpText *text = screenHelpText(screen);
        if (!text)
            return false;
        if (!buttonPressed(x, y, 0, 0, SCREEN_WIDTH / 3, HEADER_HEIGHT))
            return false;
        visibleHelp = text;
        helpScreen = screen;
        firstOffset = 0;
        pageNumber = 0;
        drawHelp();
        return true;
    }
    if (touchInRect(x, y, 0, NAV_Y, SCREEN_WIDTH, NAV_HEIGHT))
    {
        dismissScreenHelp();
        return false;
    }
    if (buttonPressed(x, y, RIGHT_BUTTON_X, PANEL_Y + 8, BUTTON_WIDTH, BUTTON_HEIGHT))
        dismissScreenHelp();
    else if (pageNumber &&
             buttonPressed(x, y, TEXT_X, FOOTER_Y, BUTTON_WIDTH, BUTTON_HEIGHT))
    {
        --pageNumber;
        firstOffset = 0;
        setBodyFont();
        gfx->setTextSize(1);
        for (size_t page = 0; page < pageNumber; ++page)
            firstOffset = pageEnd(firstOffset, false);
        drawHelp();
    }
    else if (visibleHelp->text[nextOffset] &&
             buttonPressed(x, y, RIGHT_BUTTON_X, FOOTER_Y, BUTTON_WIDTH, BUTTON_HEIGHT))
    {
        firstOffset = nextOffset;
        ++pageNumber;
        drawHelp();
    }
    return true;
}
