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
        {255, 7, secondary, 4, TextTableColor::White, nullptr, 0, nullptr},
        nullptr,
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

    TextTableRow temperatureRows[11] = {};
    for (auto &row : temperatureRows)
        row = {"", "", TextTableColor::White, TextTableColor::White};
    temperatureRows[0].value = "CURRENTLY";
    temperatureRows[2] = {"Temperature", "50 F (10 C)",
                          TextTableColor::Cyan, TextTableColor::White};
    const char *forecastLabels[] = {
        "", "", "1h", "2h", "6h", "12h", "24h", "", "D1", "D2", "D5"
    };
    const char *forecastValues[] = {
        "FORECAST", "", "51 F (10 C)", "50 F (10 C)", "42 F (5 C)",
        "35 F (2 C)", "47 F (8 C)", "DAILY MIN/MAX",
        "31.7 / 47.2 F", "29.8 / 51 F",
        "47.3 / 60.2 F"
    };
    TextTableColor forecastColors[] = {
        TextTableColor::White, TextTableColor::White,
        TextTableColor::Cyan, TextTableColor::Cyan, TextTableColor::Cyan,
        TextTableColor::Cyan, TextTableColor::Cyan, TextTableColor::White,
        TextTableColor::Cyan, TextTableColor::Cyan, TextTableColor::Cyan
    };
    TextTableRowOffsets offsets[] = {
        {-30, -30}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
        {0, 0}, {0, -30}, {0, 0}, {0, 0}, {0, 0}
    };
    TextTablePage temperatures = {
        "Temperatures", COLOR_PANEL_FILL, 130, temperatureRows, 11, enterHomeScreen,
        {nullptr, nullptr}, {nullptr, nullptr},
        {280, 0, forecastValues, 11, TextTableColor::White, forecastLabels, 330,
         forecastColors},
        offsets,
    };
    graphics.textRecords.clear();
    assert(drawTextTablePage(temperatures));
    bool currentHeader = false, forecastHeader = false, currentValue = false;
    bool firstLabel = false, longLabel = false, firstValue = false;
    bool dailyHeader = false, dailyLabel = false, dailyValue = false, lastValue = false;
    for (const auto &text : graphics.textRecords)
    {
        if (text.text == "CURRENTLY")
            currentHeader = text.x == 110 && text.y == 60 && text.color == CYD_WHITE;
        if (text.text == "FORECAST")
            forecastHeader = text.x == 310 && text.y == 60 && text.color == CYD_WHITE;
        if (text.text == "50 F (10 C)" && text.x == 140)
            currentValue = text.y == 98;
        if (text.text == "1h")
            firstLabel = text.x + 18 == 320 && text.y == 98 && text.color == CYD_CYAN;
        if (text.text == "12h")
            longLabel = text.x + 27 == 320 && text.y == 155 && text.color == CYD_CYAN;
        if (text.text == "51 F (10 C)")
            firstValue = text.x == 340 && text.y == 98 && text.color == CYD_CYAN;
        if (text.text == "DAILY MIN/MAX")
            dailyHeader = text.x == 310 && text.y == 193 && text.color == CYD_WHITE;
        if (text.text == "D1") dailyLabel = text.y == 212 && text.color == CYD_CYAN;
        if (text.text == "31.7 / 47.2 F")
            dailyValue = text.x == 340 && text.y == 212 && text.color == CYD_CYAN;
        if (text.text == "47.3 / 60.2 F")
            lastValue = text.x == 340 && text.y == 250 && text.color == CYD_CYAN;
    }
    assert(currentHeader && forecastHeader && currentValue);
    assert(firstLabel && longLabel && firstValue && dailyHeader && dailyLabel &&
           dailyValue && lastValue);

    graphics.rects.clear();
    graphics.textRecords.clear();
    forecastValues[2] = "52 F (11 C)";
    assert(refreshTextTablePageRows(temperatures));
    assert(graphics.rects.size() == 1 && graphics.rects[0].x == 290 &&
           graphics.rects[0].width == 184);
    bool redrawnLabel = false, redrawnValue = false;
    for (const auto &text : graphics.textRecords)
    {
        if (text.text == "1h") redrawnLabel = text.color == CYD_CYAN;
        if (text.text == "52 F (11 C)")
            redrawnValue = text.x == 340 && text.y == 98 && text.color == CYD_CYAN;
    }
    assert(redrawnLabel && redrawnValue);
    graphics.rects.clear();
    graphics.textRecords.clear();
    offsets[0] = {0, 0};
    assert(refreshTextTablePageRows(temperatures));
    assert(graphics.rects.size() == 2);
    currentHeader = false;
    forecastHeader = false;
    for (const auto &text : graphics.textRecords)
    {
        if (text.text == "CURRENTLY") currentHeader = text.x == 140 && text.y == 60;
        if (text.text == "FORECAST") forecastHeader = text.x == 340 && text.y == 60;
    }
    assert(currentHeader && forecastHeader);
    graphics.rects.clear();
    graphics.textRecords.clear();
    forecastColors[2] = TextTableColor::White;
    assert(refreshTextTablePageRows(temperatures));
    assert(graphics.rects.size() == 1 && graphics.rects[0].x == 290);
    redrawnLabel = false;
    redrawnValue = false;
    for (const auto &text : graphics.textRecords)
    {
        if (text.text == "1h") redrawnLabel = text.color == CYD_WHITE;
        if (text.text == "52 F (11 C)") redrawnValue = text.color == CYD_WHITE;
    }
    assert(redrawnLabel && redrawnValue);
    graphics.rects.clear();
    graphics.textRecords.clear();
    forecastLabels[2] = "2h";
    assert(refreshTextTablePageRows(temperatures));
    assert(graphics.rects.size() == 1 && graphics.rects[0].x == 290);
    redrawnLabel = false;
    redrawnValue = false;
    for (const auto &text : graphics.textRecords)
    {
        if (text.text == "2h") redrawnLabel = true;
        if (text.text == "52 F (11 C)") redrawnValue = true;
    }
    assert(redrawnLabel && redrawnValue);
    graphics.rects.clear();
    graphics.textRecords.clear();
    offsets[7].secondaryValue = -1000;
    assert(!refreshTextTablePageRows(temperatures));
    assert(graphics.rects.empty() && graphics.textRecords.empty());
    offsets[7].secondaryValue = -30;
    std::puts("PASS: text table panel and refresh");
}
