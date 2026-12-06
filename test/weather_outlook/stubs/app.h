#ifndef WEATHER_OUTLOOK_TEST_APP_H
#define WEATHER_OUTLOOK_TEST_APP_H

#include "../../combined_weather_feeds/stubs/app.h"
#include "cyd_pins.h"

static const Screen SCREEN_8_HOUR_OUTLOOK = static_cast<Screen>(21);
static const Screen SCREEN_HOME = static_cast<Screen>(22);
bool navPressed5(int, int);
void enterHomeScreen();
void drawEightHourOutlookScreen();
void enterEightHourOutlookScreen();
void handleEightHourOutlookTouch(int, int);
void refreshEightHourOutlookResults();

#endif
