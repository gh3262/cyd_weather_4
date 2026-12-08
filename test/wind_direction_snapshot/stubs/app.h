#ifndef WIND_SNAPSHOT_TEST_APP_H
#define WIND_SNAPSHOT_TEST_APP_H

#include <Arduino.h>
#include <WiFi.h>
#include <vector>

using std::max;
static const double PI = 3.14159265358979323846;
static const uint16_t CYD_WHITE = 0xffff;
static const uint16_t CYD_RED = 0xf800;
static const uint16_t CYD_YELLOW = 0xffe0;
static const uint16_t CYD_CYAN = 0x07ff;
static const uint16_t CYD_GRAY = 0x8410;
static const uint16_t CYD_DARK_GRAY = 0x4208;
static const uint16_t CYD_LIGHT_GRAY = 0xc618;
static const uint16_t COLOR_TEXT = CYD_WHITE;
static const uint16_t COLOR_BACKGROUND = 0;
static const uint16_t COLOR_PANEL_FILL = 0x000f;
static const uint16_t COLOR_PANEL_OUTLINE = 0x867f;
static const uint16_t COLOR_WARNING = CYD_YELLOW;
static const int FONT_MONO_SMALL = 1;
static const int SCREEN_WIDTH = 480;
static const int SCREEN_HEIGHT = 320;
static const int HEADER_HEIGHT = 30;
static const int NAV_Y = 286;
static const int SCREEN_WIND_DIRECTION = 1;
struct AppState { int currentScreen = 0; };
extern AppState state;

struct TestGraphics
{
    struct Rect { int x, y, width, height; uint16_t color; };
    struct Circle { int x, y, radius; };
    struct Point { int x, y; };
    struct Text { std::string value; int x, y, font; };
    std::vector<std::string> printed;
    std::vector<Text> texts;
    std::vector<Rect> panels;
    std::vector<Rect> outlines;
    std::vector<Circle> circles;
    std::vector<Point> points;
    int cursorX = 0, cursorY = 0, font = 0;
    size_t redraws = 0;
    size_t petals = 0;
    size_t averages = 0;
    uint16_t arrowColor = 0;
    void setFont(int value) { font = value; }
    void setTextSize(int) {}
    void setTextColor(uint16_t) {}
    void fillRect(int, int, int, int, uint16_t) { ++redraws; printed.clear(); }
    void fillRoundRect(int x, int y, int w, int h, int, uint16_t color)
    { ++redraws; printed.clear(); texts.clear(); circles.clear(); points.clear(); panels.push_back({x, y, w, h, color}); }
    void drawRoundRect(int x, int y, int w, int h, int, uint16_t color)
    { outlines.push_back({x, y, w, h, color}); }
    void setCursor(int x, int y) { cursorX = x; cursorY = y; }
    int getCursorX() { return cursorX; }
    int getCursorY() { return cursorY; }
    void print(const char *text)
    {
        printed.emplace_back(text);
        texts.push_back({text, cursorX, cursorY, font});
        cursorX += static_cast<int>(std::strlen(text)) * (font == FONT_MONO_SMALL ? 11 : 6);
    }
    void print(const String &text) { print(text.c_str()); }
    void print(char text) { const char value[] = {text, '\0'}; print(value); }
    void print(int number) { print(std::to_string(number).c_str()); }
    void drawCircle(int x, int y, int radius, uint16_t) { circles.push_back({x, y, radius}); }
    void drawLine(int x0, int y0, int x1, int y1, uint16_t)
    { points.push_back({x0, y0}); points.push_back({x1, y1}); }
    void fillArc(int x, int y, int radius, int, double, double, uint16_t color)
    {
        circles.push_back({x, y, radius});
        if (color == 0x2AD4)
            ++petals;
    }
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color)
    {
        points.push_back({x0, y0}); points.push_back({x1, y1}); points.push_back({x2, y2});
        if (color == CYD_RED)
            ++averages;
    }
    void fillCircle(int x, int y, int radius, uint16_t color)
    { circles.push_back({x, y, radius}); arrowColor = color; }
};
extern TestGraphics *gfx;
void drawCurrentScreen();
void clearScreen(uint16_t);
void titleBar(const char *);
void setDefaultFont();
void drawNav1(const char *);
void drawNav3(const char *);
void drawNav4(const char *);
void drawNav5(const char *);
bool navPressed1(int, int);
bool navPressed3(int, int);
bool navPressed4(int, int);
void enterWindScreen();
void enterWindDailyScreen();
void enterWindHistoryScreen();
void drawWindDirectionScreen();
void refreshWindDirectionResults();
void leaveWindDirectionScreen();
void handleWindDirectionTouch(int, int);

#endif
