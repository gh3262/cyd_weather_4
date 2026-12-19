#ifndef WEATHER_OUTLOOK_TEST_APP_H
#define WEATHER_OUTLOOK_TEST_APP_H

#include "../../combined_weather_feeds/stubs/app.h"
#include "cyd_pins.h"

static const Screen SCREEN_8_HOUR_OUTLOOK = static_cast<Screen>(21);
static const Screen SCREEN_HOME = static_cast<Screen>(22);
static const Screen SCREEN_CONDITIONS_CHART = static_cast<Screen>(23);
static const int NAV_HEIGHT = 30;
static const int NAV_WIDTH = 94;
static const int NAV_X2 = 97;
bool navPressed5(int, int);
void enterHomeScreen();
void drawEightHourOutlookScreen();
void enterEightHourOutlookScreen();
void handleEightHourOutlookTouch(int, int);
void refreshEightHourOutlookResults();
void enterConditionsChartScreen();
void drawConditionsChartScreen();
void handleConditionsChartTouch(int, int);
void refreshConditionsChartResults();

#endif
