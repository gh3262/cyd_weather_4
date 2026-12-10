#ifndef TEST_ADAFRUIT_NEOPIXEL_H
#define TEST_ADAFRUIT_NEOPIXEL_H

#include <cstdint>

constexpr int NEO_RGB = 1;
constexpr int NEO_KHZ800 = 2;

class Adafruit_NeoPixel
{
public:
    Adafruit_NeoPixel(int count, int pin, int type);
    void begin();
    uint8_t *getPixels();
    uint32_t Color(uint8_t red, uint8_t green, uint8_t blue);
    void setPixelColor(int index, uint32_t color);
    void show();
};

#endif
