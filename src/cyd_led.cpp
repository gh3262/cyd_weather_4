#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "cyd_led.h"
#include "cyd_pins.h"

static Adafruit_NeoPixel pixel(1, NEOPIXEL_PIN, NEO_RGB + NEO_KHZ800);
static bool pixelReady = false;
static bool pixelColorSet = false;
static uint32_t previousColor = 0;
static bool ledEnabled = true;
static uint32_t startupColor = 0;
static uint32_t desiredColor = 0;
static bool statusControlActive = false;
static bool batteryMode = false;
static bool wifiWasConnected = false;
static uint32_t wifiChangedAt = 0;

static const uint8_t NORMAL_BRIGHTNESS = 255 / 10;
static const uint32_t WIFI_STABLE_MS = 5000;
static const uint32_t WIFI_OUTAGE_MS = 30000;
static const uint32_t WIFI_FLASH_CYCLE_MS = 5000;
static const uint32_t BATTERY_FLASH_MS = 1000;
static const uint32_t ALERT_FLASH_MS = 150;

static void updateLedOutput()
{
    const uint32_t color = ledEnabled ? desiredColor : 0;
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
    startupColor = pixel.Color(red ? NORMAL_BRIGHTNESS : 0,
                               green ? NORMAL_BRIGHTNESS : 0,
                               blue ? NORMAL_BRIGHTNESS : 0);
    if (!statusControlActive)
    {
        desiredColor = startupColor;
        updateLedOutput();
    }
}

void ledUpdateStatus(uint32_t now, bool wifiConnected, BatteryStatus battery, bool weatherAlert)
{
    statusControlActive = true;
    if (wifiConnected != wifiWasConnected)
    {
        wifiWasConnected = wifiConnected;
        wifiChangedAt = now;
    }
    if (!batteryMode && wifiConnected &&
        static_cast<uint32_t>(now - wifiChangedAt) >= WIFI_STABLE_MS)
        batteryMode = true;

    if (weatherAlert)
        desiredColor = (now / ALERT_FLASH_MS) % 2 == 0 ? pixel.Color(255, 0, 0) : 0;
    else if (!batteryMode)
        desiredColor = startupColor;
    else
    {
        const uint32_t disconnectedFor = static_cast<uint32_t>(now - wifiChangedAt);
        const uint32_t outagePhase = (disconnectedFor - WIFI_OUTAGE_MS) % WIFI_FLASH_CYCLE_MS;
        const bool wifiFlash = !wifiConnected && disconnectedFor >= WIFI_OUTAGE_MS &&
            outagePhase < 750;
        if (wifiFlash)
            desiredColor = ((outagePhase >= 150 && outagePhase < 300) ||
                            (outagePhase >= 450 && outagePhase < 600))
                ? pixel.Color(NORMAL_BRIGHTNESS, 0, 0) : 0;
        else
        {
            switch (battery)
            {
            case BatteryStatus::Green: desiredColor = pixel.Color(0, NORMAL_BRIGHTNESS, 0); break;
            case BatteryStatus::Yellow: desiredColor = pixel.Color(NORMAL_BRIGHTNESS, NORMAL_BRIGHTNESS, 0); break;
            case BatteryStatus::Red: desiredColor = pixel.Color(NORMAL_BRIGHTNESS, 0, 0); break;
            case BatteryStatus::Critical:
                desiredColor = (now / BATTERY_FLASH_MS) % 2 == 0
                    ? pixel.Color(NORMAL_BRIGHTNESS, 0, 0) : 0;
                break;
            }
        }
    }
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
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_BLUE, HIGH);
    pinMode(LED_RED, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_BLUE, OUTPUT);
    pixel.begin();
    pixelReady = pixel.getPixels() != nullptr;
    pixelColorSet = false;
    ledEnabled = true;
    statusControlActive = false;
    batteryMode = false;
    wifiWasConnected = false;
    wifiChangedAt = 0;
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
