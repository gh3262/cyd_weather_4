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

static const uint32_t RED = 0x190000;
static const uint32_t GREEN = 0x001900;
static const uint32_t BLUE = 0x000019;
static const uint32_t YELLOW = RED | GREEN;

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

static void checkOnboardOff()
{
    check(pins[LED_RED] == HIGH && pins[LED_GREEN] == HIGH && pins[LED_BLUE] == HIGH,
          "onboard LED remains off");
}

static void update(uint32_t now, bool connected, BatteryStatus battery, bool alert, uint32_t color)
{
    ledUpdateStatus(now, connected, battery, alert);
    check(displayedColor == color, "NeoPixel shows expected status and brightness");
    checkOnboardOff();
}

int main()
{
    ledInit();
    check(modes[LED_RED] == OUTPUT && modes[LED_GREEN] == OUTPUT &&
          modes[LED_BLUE] == OUTPUT, "initialize onboard LED pins");
    check(shows == 1 && displayedColor == 0, "NeoPixel starts off");
    checkOnboardOff();
    ledBlue();
    check(displayedColor == BLUE, "startup displays the network color at 10% brightness");
    ledUpdateStatus(100, false, BatteryStatus::Yellow, false);
    ledRed();
    update(101, false, BatteryStatus::Yellow, false, RED);
    ledGreen();
    update(200, true, BatteryStatus::Yellow, false, GREEN);
    update(5199, true, BatteryStatus::Yellow, false, GREEN);
    update(5200, true, BatteryStatus::Yellow, false, YELLOW);
    const int stableShows = shows;
    ledBlue();
    update(5201, true, BatteryStatus::Yellow, false, YELLOW);
    check(shows == stableShows, "network updates do not overwrite battery or retransmit unchanged color");
    update(5202, true, BatteryStatus::Green, false, GREEN);
    update(5203, true, BatteryStatus::Red, false, RED);
    update(6000, true, BatteryStatus::Critical, false, RED);
    update(7000, true, BatteryStatus::Critical, false, 0);
    update(8000, true, BatteryStatus::Critical, false, RED);

    update(8100, false, BatteryStatus::Green, false, GREEN);
    update(38099, false, BatteryStatus::Green, false, GREEN);
    update(38100, false, BatteryStatus::Green, false, 0);
    update(38250, false, BatteryStatus::Green, false, RED);
    update(38400, false, BatteryStatus::Green, false, 0);
    update(38550, false, BatteryStatus::Green, false, RED);
    update(38700, false, BatteryStatus::Green, false, 0);
    update(38850, false, BatteryStatus::Green, false, GREEN);
    update(43100, false, BatteryStatus::Red, false, 0);
    update(43250, false, BatteryStatus::Red, false, RED);
    update(43400, false, BatteryStatus::Red, false, 0);
    update(43401, true, BatteryStatus::Yellow, false, YELLOW);
    update(44000, false, BatteryStatus::Green, false, GREEN);
    update(45000, true, BatteryStatus::Green, false, GREEN);
    update(46000, false, BatteryStatus::Green, false, GREEN);
    update(74000, false, BatteryStatus::Green, false, GREEN);

    update(74100, false, BatteryStatus::Green, true, 0xff0000);
    update(74250, false, BatteryStatus::Green, true, 0);
    update(74400, false, BatteryStatus::Green, true, 0xff0000);
    ledSetEnabled(false);
    check(displayedColor == 0, "sleep turns off the NeoPixel even during an alert");
    const int sleepingShows = shows;
    update(74550, false, BatteryStatus::Critical, true, 0);
    update(74700, false, BatteryStatus::Critical, true, 0);
    check(shows == sleepingShows, "updates while asleep do not light or retransmit the pixel");
    ledSetEnabled(true);
    check(displayedColor == 0xff0000, "wake restores the current alert phase");
    update(76200, false, BatteryStatus::Green, true, 0xff0000);
    update(76350, false, BatteryStatus::Green, true, 0);
    update(76500, true, BatteryStatus::Yellow, false, YELLOW);

    allocationFailed = true;
    ledInit();
    const int previousShows = shows;
    ledRed();
    update(100, false, BatteryStatus::Green, false, displayedColor);
    check(errorLogs == 1 && shows == previousShows, "allocation failure is logged and not transmitted");
    checkOnboardOff();
    allocationFailed = false;
    ledInit();
    check(shows == previousShows + 1 && displayedColor == 0, "reinitialization resets the NeoPixel");

    ledBlue();
    update(UINT32_MAX - 1000, true, BatteryStatus::Yellow, false, BLUE);
    update(3998, true, BatteryStatus::Yellow, false, BLUE);
    update(3999, true, BatteryStatus::Yellow, false, YELLOW);

    ledInit();
    ledBlue();
    update(100, true, BatteryStatus::Yellow, false, BLUE);
    ledRed();
    update(5099, false, BatteryStatus::Yellow, false, RED);
    ledGreen();
    update(7000, true, BatteryStatus::Yellow, false, GREEN);
    update(11999, true, BatteryStatus::Yellow, false, GREEN);
    update(12000, true, BatteryStatus::Yellow, false, YELLOW);
    update(UINT32_MAX - 10000, false, BatteryStatus::Green, false, GREEN);
    update(19998, false, BatteryStatus::Green, false, GREEN);
    update(19999, false, BatteryStatus::Green, false, 0);
    update(20149, false, BatteryStatus::Green, false, RED);
    std::puts("Status LED tests passed");
}
