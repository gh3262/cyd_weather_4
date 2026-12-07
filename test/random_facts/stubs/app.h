#ifndef FACT_TEST_APP_H
#define FACT_TEST_APP_H
#include <Arduino.h>
#include <vector>
#include <cmath>
using std::max;

enum Screen { SCREEN_HOME };
struct AppState { Screen currentScreen; };
extern AppState state;
static const int SCREEN_WIDTH = 480, SCREEN_HEIGHT = 320;
static const int HEADER_HEIGHT = 30, NAV_Y = 286;
static const int FONT_SMALL = 1, FONT_NORMAL = 2;
static const void *const FONT_EXTRA_LARGE = reinterpret_cast<void *>(1);
static const void *const FONT_SANS_LARGE = reinterpret_cast<void *>(2);
static const uint16_t COLOR_BACKGROUND = 0, COLOR_TEXT = 1;
static const uint16_t COLOR_HEADER_BG = 2, COLOR_HEADER_TEXT = 3;
static const uint16_t CYD_RED = 4, CYD_WHITE = 5, CYD_CYAN = 6;
static const uint16_t CYD_NAVY = COLOR_BACKGROUND;

struct TestGraphics
{
    struct Text { std::string value; int x, y, size; const void *font; };
    struct Rect { int x, y, w, h; };
    std::vector<Text> texts;
    std::vector<Rect> rects;
    std::vector<Rect> roundRects;
    struct Circle { int x, y, radius; };
    std::vector<Circle> circles;
    int x = 0, y = 0, size = 1;
    const void *font = nullptr;
    bool wrap = true;
    void setFont(const void *value = nullptr) { font = value; }
    void setTextSize(int value) { size = value; }
    void setTextColor(uint16_t) {}
    void setTextWrap(bool value) { wrap = value; }
    void setCursor(int left, int top) { x = left; y = top; }
    void fillRect(int left, int top, int w, int h, uint16_t)
    { rects.push_back({left, top, w, h}); }
    void getTextBounds(const char *text, int left, int top, int16_t *x1,
                       int16_t *y1, uint16_t *w, uint16_t *h)
    {
        *x1 = left + (font ? 2 : 0);
        *y1 = top - (font == FONT_EXTRA_LARGE ? 34 : font ? 25 : 0);
        *w = strlen(text) * 6;
        *h = font == FONT_EXTRA_LARGE ? 47 : font ? 35 : 8;
    }
    void print(const char *text) { texts.push_back({text, x, y, size, font}); }
    void print(const String &text) { print(text.c_str()); }
    void print(int value) { print(String(value)); }
    void drawRoundRect(int left, int top, int w, int h, int, uint16_t)
    { roundRects.push_back({left, top, w, h}); }
    void drawLine(int, int, int, int, uint16_t) {}
    void fillCircle(int left, int top, int radius, uint16_t)
    { circles.push_back({left, top, radius}); }
    void drawCircle(int, int, int, uint16_t) {}
};
extern TestGraphics *gfx;
void drawHomeScreen();
void refreshHomeScreen();
void refreshHomeFact();
void refreshHomeTime();
void handleHomeTouch(int, int);
void drawCurrentScreen();
void enterAlertsScreen();
void enterSnapshotScreen();
void enterForecastScreen();
void enterDetailsScreen();
void enterSystemScreen();
inline void clearScreen(uint16_t)
{
    gfx->texts.clear();
    gfx->rects.clear();
    gfx->roundRects.clear();
    gfx->circles.clear();
}
inline void titleBar(const char *, uint16_t, uint16_t) {}
inline void setDefaultFont() { gfx->setFont(nullptr); }
extern const char *testTime;
inline const char *currentTimeString() { return testTime; }
inline bool parseTemperatureFeedValue(const String &value, float &temperature)
{
    String trimmed = value;
    trimmed.trim();
    char *end = nullptr;
    temperature = std::strtof(trimmed.c_str(), &end);
    return end != trimmed.c_str() && *end == '\0' && std::isfinite(temperature);
}
inline void drawButton(int x, int y, int w, int h, const char *,
                       uint16_t, uint16_t) { gfx->fillRect(x, y, w, h, 0); }
inline bool buttonPressed(int x, int y, int left, int top, int w, int h)
{ return x >= left && x < left + w && y >= top && y < top + h; }
inline void drawNav1(const char *) {}
inline void drawNav2(const char *) {}
inline void drawNav4(const char *) {}
inline void drawNav5(const char *) {}
inline bool navPressed1(int, int) { return false; }
inline bool navPressed2(int, int) { return false; }
inline bool navPressed4(int, int) { return false; }
inline bool navPressed5(int, int) { return false; }
#endif
