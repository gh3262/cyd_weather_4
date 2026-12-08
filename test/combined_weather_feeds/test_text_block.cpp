#include "app.h"
#include "screens/text_block_page.h"

#include <cassert>
#include <cstring>

TestSerial Serial;
static TestGraphics graphics;
TestGraphics *gfx = &graphics;

void clearScreen(uint16_t) {}
void titleBar(const char *) {}
void setDefaultFont() {}
void drawNav1(const char *) {}
void drawNav2(const char *) {}
void drawNav4(const char *) {}
void drawNav5(const char *) {}
bool navPressed1(int, int) { return false; }
bool navPressed2(int, int) { return false; }
bool navPressed4(int, int) { return false; }
bool navPressed5(int, int) { return false; }
bool buttonPressed(int, int, int, int, int, int) { return false; }
void enterHomeScreen() {}
uint16_t textTableColorValue(TextTableColor color)
{
    return color == TextTableColor::Yellow ? CYD_YELLOW :
           color == TextTableColor::Cyan ? CYD_CYAN : COLOR_TEXT;
}

int main()
{
    const std::string wideWord(51, 'W');
    TextBlockPage page = {
        "Summary", COLOR_BACKGROUND, wideWord.c_str(), TextTableColor::White,
        0, enterHomeScreen, {nullptr, nullptr}, {nullptr, nullptr}, nullptr,
        nullptr, 0, false, 0, nullptr, 0,
    };
    size_t lines = 0;
    assert(drawTextBlockPage(page, &lines) && lines == 1);
    assert(graphics.roundedRects.empty());
    assert(graphics.rects.back().x == 0 && graphics.rects.back().width == SCREEN_WIDTH);

    page.useContentPanel = true;
    graphics.textRecords.clear();
    assert(refreshTextBlockPageText(page, &lines) && lines == 2);
    assert(graphics.roundedRects.back().x == 5 && graphics.roundedRects.back().y == 35);
    assert(graphics.roundedRects.back().width == 470 && graphics.roundedRects.back().height == 246);
    assert(graphics.roundedRects.back().color == COLOR_PANEL_FILL);
    assert(graphics.roundedOutlines.back().color == COLOR_PANEL_OUTLINE);
    assert(graphics.textRecords.front().x == 15 && graphics.textRecords.front().y == 52);
    for (const auto &text : graphics.textRecords)
        assert(text.x >= 15 && text.x + 9 <= SCREEN_WIDTH - 15);

    page.useContentPanel = false;
    assert(refreshTextBlockPageText(page, &lines) && lines == 1);

    page.useContentPanel = true;
    page.text = "one\ntwo\nthree\nfour\nfive\nsix\nseven\neight\nnine\nten\neleven\ntwelve\nthirteen";
    graphics.textRecords.clear();
    assert(refreshTextBlockPageText(page, &lines) && lines == 13);
    assert(graphics.textRecords.back().y == 261);
    assert(!graphics.triangles.empty());
    const auto &arrow = graphics.triangles.back();
    assert(arrow.y0 == 269 && arrow.y1 == 269 && arrow.y2 == 275);
    assert(arrow.x0 > 5 && arrow.x1 < 474);
    const size_t panels = graphics.roundedRects.size();
    page.firstLine = 1;
    graphics.textRecords.clear();
    assert(refreshTextBlockPageText(page, &lines) && lines == 13);
    assert(graphics.roundedRects.size() == panels + 1 &&
           graphics.roundedOutlines.size() == panels + 1);
    assert(graphics.textRecords.front().text == "t" && graphics.textRecords.front().y == 52);

    page.firstLine = 0;
    const std::string colored = std::string(51, 'W') + "\nDay line\n\n\nNight";
    page.text = colored.c_str();
    page.yellowSourceLineCount = 2;
    graphics.textRecords.clear();
    assert(refreshTextBlockPageText(page, &lines) && lines == 6);
    for (const auto &text : graphics.textRecords)
        assert(text.color == (text.y <= 90 ? CYD_YELLOW : COLOR_TEXT));
    assert(graphics.textRecords.back().text == "t" &&
           graphics.textRecords.back().color == COLOR_TEXT);
    page.firstLine = 1;
    graphics.textRecords.clear();
    assert(refreshTextBlockPageText(page, &lines));
    assert(graphics.textRecords.front().color == CYD_YELLOW &&
           graphics.textRecords.back().color == COLOR_TEXT);
    std::puts("PASS: text block panel, wrapping, and scrolling");
}
