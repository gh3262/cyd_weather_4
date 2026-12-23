#ifndef CYD_PINS_H
#define CYD_PINS_H
//
// AITRIP 4.0-inch ESP32-32E CYD Pin Definitions
//
// ESP32-32E 320x480 board with ST7796S display and XPT2046 touch.
//
// ====================================================
// TFT Display (ST7796S)
// ====================================================
#define TFT_BL      27
#define TFT_DC      2
#define TFT_CS      15
#define TFT_SCK     14
#define TFT_MOSI    13
#define TFT_MISO    12
// Not connected
#define TFT_RST     -1
// ====================================================
// Touch Controller (XPT2046)
// ====================================================
#define TOUCH_CS    33
#define TOUCH_IRQ   36
#define TOUCH_SCK   TFT_SCK
#define TOUCH_MOSI  TFT_MOSI
#define TOUCH_MISO  TFT_MISO
// Raw calibration values
#define TOUCH_X_MIN 250
#define TOUCH_X_MAX 3760
#define TOUCH_Y_MIN 250
#define TOUCH_Y_MAX 3700
// ====================================================
// microSD Card
// ====================================================
#define SD_CS       5
#define SD_SCK      18
#define SD_MOSI     23
#define SD_MISO     19
// ====================================================
// Audio
// ====================================================
#define SPEAKER_PIN      26
#define AUDIO_ENABLE_PIN 4
// ====================================================
// Battery Voltage ADC
// ====================================================
#define BATTERY_ADC 34
// ====================================================
// DS18B20 Temperature Sensor
// ====================================================
#define TEMPERATURE_SENSOR_PIN 25
// ====================================================
// RGB Status LED
// Common-Anode
// LOW  = ON
// HIGH = OFF
// ====================================================
#define LED_RED     22
#define LED_GREEN   16
#define LED_BLUE    17
// Single WS2812-compatible NeoPixel data input
#define NEOPIXEL_PIN 32
// ====================================================
// Common Colors (RGB565)
// ====================================================
#define CYD_BLACK       0x0000
#define CYD_WHITE       0xFFFF
#define CYD_RED         0xF800
#define CYD_BRIGHTRED   0xFBAE
#define CYD_DARK_RED    0x8000
#define CYD_GREEN       0x07E0
#define CYD_LIGHT_GREEN  0x97EE
#define CYD_DARK_GREEN  0x03E0
#define CYD_OLIVE_GREEN 0x02E0
#define CYD_BLUE        0x001F
#define CYD_YELLOW      0xFFE0
#define CYD_LIGHT_YELLOW 0xFFF1
#define CYD_DARK_YELLOW  0xEEE0
#define CYD_CYAN        0x07FF
#define CYD_LIGHT_CYAN  0x77FF
#define CYD_DARK_CYAN   0x05FF
#define CYD_MAGENTA     0xF81F
#define CYD_ORANGE      0xFD20
#define CYD_LIGHT_ORANGE 0xFE51
#define CYD_GRAY        0x8410
#define CYD_PINK        0xFE9F
#define CYD_BROWN       0xA145
#define CYD_PURPLE      0x8010
#define CYD_DARK_PURPLE 0x600D
#define CYD_NAVY        0x000F
#define CYD_LIGHT_GRAY  0xC618
#define CYD_DARK_GRAY   0x4208
#define CYD_SKY_BLUE    0x867D
#endif
