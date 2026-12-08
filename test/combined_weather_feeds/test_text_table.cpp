#include "app.h"
#include "screens/text_table_page.h"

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
void enterHomeScreen() {}

int main()
{
    TextTableRow rows[11];
    for (auto &row : rows)
        row = {"Label", "Value", TextTableColor::Cyan, TextTableColor::White};
    const char *secondary[] = {
        "New Moon: 12/08", "First Quarter: 12/16", "Full Moon: 12/23",
        "An exceptionally long moon phase description that exceeds the panel"
    };
    TextTablePage page = {
        "Astronomical", COLOR_PANEL_FILL, 135, rows, 11, enterHomeScreen,
        {nullptr, nullptr}, {nullptr, nullptr},
        {255, 7, secondary, 4, TextTableColor::White},
    };
    assert(drawTextTablePage(page));
    assert(graphics.roundedRects.size() == 1 && graphics.roundedOutlines.size() == 1);
    const auto &panel = graphics.roundedOutlines[0];
    assert(panel.x == 5 && panel.y == 35 && panel.width == 470 && panel.height == 246);
    assert(panel.color == COLOR_PANEL_OUTLINE);
    assert(graphics.roundedRects[0].color == COLOR_PANEL_FILL);
    assert(graphics.textRecords[0].y == 60);
    bool foundShiftedValue = false;
    bool foundClippedSecondary = false;
    for (const auto &text : graphics.textRecords)
    {
        if (text.text == "Value" && text.x == 145)
            foundShiftedValue = true;
        if (text.x == 265 && text.text.size() >= 3 &&
            text.text.compare(text.text.size() - 3, 3, "...") == 0)
        {
            int16_t x1, y1;
            uint16_t width, height;
            graphics.getTextBounds(text.text.c_str(), text.x, text.y,
                                   &x1, &y1, &width, &height);
            assert(x1 + width <= 474);
            foundClippedSecondary = true;
        }
    }
    assert(foundShiftedValue && foundClippedSecondary);

    graphics.rects.clear();
    rows[10].value = "Changed";
    secondary[3] = "Third Quarter: 12/31";
    assert(refreshTextTablePageRows(page));
    assert(graphics.rects.size() == 2);
    for (const auto &rect : graphics.rects)
    {
        assert(rect.x >= 6 && rect.x + rect.width <= 474);
        assert(rect.y >= 43 && rect.y + rect.height <= 273);
        assert(rect.color == COLOR_PANEL_FILL);
    }
    assert(graphics.roundedOutlines.size() == 1);
    std::puts("PASS: text table panel and refresh");
}
