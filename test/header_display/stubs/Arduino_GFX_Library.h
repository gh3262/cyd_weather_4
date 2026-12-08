#ifndef HEADER_DISPLAY_TEST_GFX_H
#define HEADER_DISPLAY_TEST_GFX_H

#include <Arduino.h>
#include <string>
#include <vector>

class Arduino_GFX
{
public:
    struct Rect { int x, y, width, height; uint16_t color; };
    struct Circle { int x, y, radius; uint16_t color; };
    struct Text { int x, y; std::string value; };
    std::vector<Rect> rectangles;
    std::vector<Circle> circles;
    std::vector<Text> texts;
    int x = 0, y = 0;
    bool begin() { return true; }
    void invertDisplay(bool) {}
    void fillScreen(uint16_t) {}
    void setFont(const void * = nullptr) {}
    void setTextSize(int) {}
    void setTextColor(uint16_t) {}
    void fillRect(int left, int top, int width, int height, uint16_t color)
    { rectangles.push_back({left, top, width, height, color}); }
    void setCursor(int left, int top) { x = left; y = top; }
    void print(const char *text) { texts.push_back({x, y, text}); }
    void fillCircle(int cx, int cy, int radius, uint16_t color)
    { circles.push_back({cx, cy, radius, color}); }
    void getTextBounds(const char *text, int left, int top, int16_t *x1, int16_t *y1,
                       uint16_t *width, uint16_t *height)
    { *x1 = left; *y1 = top; *width = static_cast<uint16_t>(strlen(text) * 6); *height = 8; }
    void fillRoundRect(int, int, int, int, int, uint16_t) {}
};

#endif
