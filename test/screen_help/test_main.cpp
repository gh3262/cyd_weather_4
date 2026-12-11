#include "screens/screen_help.h"
#include "screens/screen_repaint.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>

static TestGraphics graphics;
TestGraphics *gfx = &graphics;
static size_t checks = 0;

static void check(bool condition, const char *message)
{
    ++checks;
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static std::string normalized(const std::string &text)
{
    std::string result;
    for (unsigned char c : text)
    {
        if (std::isspace(c))
        {
            if (!result.empty() && result.back() != ' ')
                result += ' ';
        }
        else
            result += static_cast<char>(c);
    }
    if (!result.empty() && result.back() == ' ')
        result.pop_back();
    return result;
}

static const TestGraphics::Button *findButton(const char *label)
{
    for (const auto &button : graphics.buttons)
        if (button.label == label)
            return &button;
    return nullptr;
}

static bool tapButton(Screen screen, const char *label)
{
    const auto *button = findButton(label);
    if (!button)
        return false;
    const int x = button->x + button->width / 2;
    const int y = button->y + button->height / 2;
    graphics.reset();
    return handleScreenHelpTouch(screen, x, y);
}

static std::string pageBody()
{
    std::string text;
    for (const auto &item : graphics.texts)
    {
        if (item.font != 1 || item.y < 115)
            continue;
        int16_t x1, y1;
        uint16_t width, height;
        setBodyFont();
        gfx->getTextBounds(item.value.c_str(), item.x, item.y, &x1, &y1, &width, &height);
        check(item.color == CYD_BLACK && x1 >= 60 && x1 + width <= 420 &&
              y1 >= 102 && y1 + height < 219,
              "wrapped Help text stays inside the body, above its paging buttons");
        text += item.value + " ";
    }
    return text;
}

static void checkButtonSection(const char *text)
{
    const std::string description = text;
    const std::string heading = "\n\nButtons:\n----------\n";
    const size_t start = description.find(heading);
    check(start != std::string::npos, "each Help page ends with the standard Buttons heading");
    size_t lineStart = start + heading.size();
    check(lineStart < description.size(), "each Help page lists its buttons");
    while (lineStart < description.size())
    {
        const size_t end = description.find('\n', lineStart);
        const std::string line = description.substr(lineStart, end - lineStart);
        const size_t colon = line.find(": ");
        check(colon != std::string::npos && colon > 0 && colon + 2 < line.size(),
              "each final section line has a button name and brief description");
        for (size_t i = 0; i < colon; ++i)
            check(!std::islower(static_cast<unsigned char>(line[i])),
                  "button names are entirely uppercase");
        if (end == std::string::npos)
            break;
        lineStart = end + 1;
    }
}

int main()
{
    check(!handleScreenHelpTouch(SCREEN_HOME, 200, 15) && !screenHelpVisible(),
          "only the left third of the header opens Help");
    check(!handleScreenHelpTouch(SCREEN_HOME, 10, 100),
          "ordinary page touches pass through when Help is closed");
    check(!handleScreenHelpTouch(SCREEN_TOUCH_CALIBRATION, 10, 15) &&
          !screenHelpVisible(), "calibration targets do not open Help");

    for (int index = 0; index < SCREEN_COUNT; ++index)
    {
        const Screen screen = static_cast<Screen>(index);
        if (screen == SCREEN_TOUCH_CALIBRATION)
            continue;
        check(screenHelpText(screen) != nullptr, "every supported page has its own Help entry");
        checkButtonSection(screenHelpText(screen)->text);
        graphics.reset();
        check(handleScreenHelpTouch(screen, 10, 15) && screenHelpVisible() &&
              screenHelpScreen() == screen, "header tap opens the requested page Help");
        check(graphics.rectangles.size() == 1, "Help draws one primitive panel");
        const auto panel = graphics.rectangles[0];
        check(panel.x == 48 && panel.y == 56 && panel.width == 384 &&
              panel.height == 204 && panel.color == CYD_WHITE &&
              panel.y >= HEADER_HEIGHT && panel.y + panel.height < NAV_Y,
              "white Help panel covers 80 percent of content without covering header or nav");
        check(gfx->font == 0 && gfx->textSize == 2 && gfx->wrap,
              "Help restores shared display font, size and wrapping");
        std::string allText = pageBody();
        check(handleScreenHelpTouch(screen, 20, 100) && screenHelpVisible(),
              "modal Help consumes touches outside the panel");

        if (findButton("More"))
        {
            const std::string firstPage = pageBody();
            check(tapButton(screen, "More"), "More advances Help");
            check(tapButton(screen, "Previous") && pageBody() == firstPage,
                  "Previous restores the same wrapped Help text");
        }
        size_t pages = 1;
        while (findButton("More"))
        {
            check(tapButton(screen, "More"), "additional Help text is reachable");
            allText += pageBody();
            check(++pages < 20, "Help pagination always advances");
        }
        check(normalized(allText) == normalized(screenHelpText(screen)->text),
              "paging exposes every word of Help without omission or duplication");
        check(tapButton(screen, "Close") && !screenHelpVisible(),
              "Close dismisses without passing its touch to the page");
    }
    for (int x : {40, 140, 240, 340, 440})
    {
        handleScreenHelpTouch(SCREEN_HOME, 10, 15);
        check(!handleScreenHelpTouch(SCREEN_HOME, x, NAV_Y + 10) &&
              !screenHelpVisible(), "navigation dismisses Help and passes through");
    }
    {
        ScreenRepaintScope outer;
        check(ScreenRepaintScope::active(), "Help restoration enables repaint-only mode");
        { ScreenRepaintScope inner; }
        check(ScreenRepaintScope::active(), "nested repaint keeps the outer mode active");
    }
    check(!ScreenRepaintScope::active(), "ordinary page entry is restored after repaint");
    std::printf("PASS: %zu screen Help checks\n", checks);
}
