#ifndef DETAILS_GRID_TEST_APP_H
#define DETAILS_GRID_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"

enum Screen
{
    SCREEN_DETAILS, SCREEN_HOME, SCREEN_TEMPERATURES, SCREEN_WIND,
    SCREEN_BAROMETER, SCREEN_CLOUDS, SCREEN_PRECIPITATION, SCREEN_HUMIDITY,
    SCREEN_ASTRONOMICAL, SCREEN_AQI, SCREEN_DEGREE_DAYS_SUMMARY, SCREEN_8_HOUR_OUTLOOK
};
struct AppState { Screen currentScreen; };
extern AppState state;
struct TestGraphics
{
    void fillRect(int, int, int, int, uint16_t) {}
    void fillRoundRect(int, int, int, int, int, uint16_t);
    void drawRoundRect(int, int, int, int, int, uint16_t);
};
extern TestGraphics *gfx;

void clearScreen(uint16_t);
void titleBar(const char *);
void drawButton(int, int, int, int, const char *, uint16_t, uint16_t = COLOR_BUTTON_TEXT);
void drawNav1(const char *);
void drawNav2(const char *);
void drawNav4(const char *);
void drawNav5(const char *);
bool buttonPressed(int, int, int, int, int, int);
bool navPressed1(int, int);
bool parseTemperatureFeedValue(const String &, float &);
void drawCurrentScreen();
void drawDetailsScreen();
void enterDetailsScreen();
void handleDetailsTouch(int, int);
void enterHomeScreen();
void enterTemperaturesScreen();
void enterWindScreen();
void enterBarometerScreen();
void enterCloudsScreen();
void enterPrecipitationScreen();
void enterHumidityScreen();
void enterAstronomicalScreen();
void enterAqiScreen();
void enterDegreeDaysSummaryScreen();
void enterEightHourOutlookScreen();

#endif
