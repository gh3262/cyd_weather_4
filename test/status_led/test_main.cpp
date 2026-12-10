#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "cyd_led.h"
#include "cyd_pins.h"

#include <cstdio>
#include <cstdlib>

static int pins[40];
static int modes[40];
static bool allocationFailed;
static int errorLogs;
static int shows;
static uint32_t displayedColor;
static uint32_t pendingColor;
static uint8_t pixelBuffer[3];
TestSerial Serial;

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

void pinMode(int pin, int mode) { modes[pin] = mode; }
void digitalWrite(int pin, int value) { pins[pin] = value; }
void TestSerial::println(const char *) { ++errorLogs; }
Adafruit_NeoPixel::Adafruit_NeoPixel(int count, int pin, int type)
{
    check(count == 1 && pin == NEOPIXEL_PIN && type == NEO_RGB + NEO_KHZ800,
          "configure one RGB 800 kHz pixel on GPIO32");
}
void Adafruit_NeoPixel::begin() {}
uint8_t *Adafruit_NeoPixel::getPixels() { return allocationFailed ? nullptr : pixelBuffer; }
uint32_t Adafruit_NeoPixel::Color(uint8_t red, uint8_t green, uint8_t blue)
{
    return (static_cast<uint32_t>(red) << 16) | (static_cast<uint32_t>(green) << 8) | blue;
}
void Adafruit_NeoPixel::setPixelColor(int index, uint32_t color)
{
    check(index == 0, "write only the single pixel");
    pendingColor = color;
}
void Adafruit_NeoPixel::show() { displayedColor = pendingColor; ++shows; }

static void checkColor(void (*setColor)(), bool red, bool green, bool blue)
{
    const int previousShows = shows;
    setColor();
    check(pins[LED_RED] == (red ? LOW : HIGH) &&
          pins[LED_GREEN] == (green ? LOW : HIGH) &&
          pins[LED_BLUE] == (blue ? LOW : HIGH), "onboard LED matches requested color");
    const uint32_t expected = (red ? 0x330000u : 0u) |
                              (green ? 0x003300u : 0u) |
                              (blue ? 0x000033u : 0u);
    check(displayedColor == expected && shows == previousShows + 1,
          "NeoPixel mirrors the onboard LED");
    setColor();
    check(shows == previousShows + 1, "unchanged color is not retransmitted");
}

int main()
{
    ledInit();
    check(modes[LED_RED] == OUTPUT && modes[LED_GREEN] == OUTPUT &&
          modes[LED_BLUE] == OUTPUT, "initialize onboard LED pins");
    check(shows == 1 && displayedColor == 0 &&
          pins[LED_RED] == HIGH && pins[LED_GREEN] == HIGH && pins[LED_BLUE] == HIGH,
          "both LEDs start off");
    checkColor(ledRed, true, false, false);
    checkColor(ledGreen, false, true, false);
    checkColor(ledBlue, false, false, true);
    checkColor(ledYellow, true, true, false);
    checkColor(ledMagenta, true, false, true);
    checkColor(ledCyan, false, true, true);
    checkColor(ledWhite, true, true, true);
    checkColor(ledOff, false, false, false);

    ledMagenta();
    const uint32_t savedColor = displayedColor;
    ledSetEnabled(false);
    check(displayedColor == 0 && pins[LED_RED] == HIGH &&
          pins[LED_GREEN] == HIGH && pins[LED_BLUE] == HIGH,
          "sleep turns off both LEDs");
    ledSetEnabled(true);
    check(displayedColor == savedColor && pins[LED_RED] == LOW &&
          pins[LED_GREEN] == HIGH && pins[LED_BLUE] == LOW,
          "wake restores the previous color");

    ledSetEnabled(false);
    const int sleepingShows = shows;
    ledGreen();
    ledBlue();
    check(shows == sleepingShows && displayedColor == 0 &&
          pins[LED_RED] == HIGH && pins[LED_GREEN] == HIGH && pins[LED_BLUE] == HIGH,
          "status changes stay dark while sleeping");
    ledSetEnabled(true);
    check(displayedColor == 0x000033u && pins[LED_RED] == HIGH &&
          pins[LED_GREEN] == HIGH && pins[LED_BLUE] == LOW,
          "wake displays the latest status color");

    ledSetEnabled(false);
    ledOff();
    ledSetEnabled(true);
    check(displayedColor == 0 && pins[LED_RED] == HIGH &&
          pins[LED_GREEN] == HIGH && pins[LED_BLUE] == HIGH,
          "wake preserves an off status");

    allocationFailed = true;
    ledInit();
    const int previousShows = shows;
    ledRed();
    check(errorLogs == 1 && shows == previousShows && pins[LED_RED] == LOW,
          "allocation failure is logged and onboard LED still works");
    allocationFailed = false;
    ledInit();
    check(shows == previousShows + 1 && displayedColor == 0,
          "reinitialization resets the NeoPixel");
    std::puts("Status LED tests passed");
}
