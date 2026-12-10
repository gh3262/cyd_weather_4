#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "cyd_led.h"
#include "cyd_pins.h"

static Adafruit_NeoPixel pixel(1, NEOPIXEL_PIN, NEO_RGB + NEO_KHZ800);
static bool pixelReady = false;
static bool pixelColorSet = false;
static uint32_t previousColor = 0;
static bool ledEnabled = true;
static bool requestedRed = false;
static bool requestedGreen = false;
static bool requestedBlue = false;

static void updateLedOutput()
{
    const bool red = ledEnabled && requestedRed;
    const bool green = ledEnabled && requestedGreen;
    const bool blue = ledEnabled && requestedBlue;
    digitalWrite(LED_RED, red ? LOW : HIGH);
    digitalWrite(LED_GREEN, green ? LOW : HIGH);
    digitalWrite(LED_BLUE, blue ? LOW : HIGH);

    const uint32_t color = pixel.Color(red ? 255/5 : 0, green ? 255/5 : 0, blue ? 255/5 : 0);
    if (pixelReady && (!pixelColorSet || color != previousColor))
    {
        pixel.setPixelColor(0, color);
        pixel.show();
        previousColor = color;
        pixelColorSet = true;
    }
}

static void setLedColor(bool red, bool green, bool blue)
{
    requestedRed = red;
    requestedGreen = green;
    requestedBlue = blue;
    updateLedOutput();
}

void ledSetEnabled(bool enabled)
{
    if (ledEnabled == enabled)
        return;
    ledEnabled = enabled;
    updateLedOutput();
}

void ledInit()
{
    pinMode(LED_RED, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_BLUE, OUTPUT);
    pixel.begin();
    pixelReady = pixel.getPixels() != nullptr;
    pixelColorSet = false;
    ledEnabled = true;
    if (!pixelReady)
        Serial.println("NeoPixel: pixel buffer allocation failed.");
    ledOff();
}

void ledOff()     { setLedColor(false, false, false); }
void ledRed()     { setLedColor(true,  false, false); }
void ledGreen()   { setLedColor(false, true,  false); }
void ledBlue()    { setLedColor(false, false, true); }
void ledYellow()  { setLedColor(true,  true,  false); }
void ledMagenta() { setLedColor(true,  false, true); }
void ledCyan()    { setLedColor(false, true,  true); }
void ledWhite()   { setLedColor(true,  true,  true); }
