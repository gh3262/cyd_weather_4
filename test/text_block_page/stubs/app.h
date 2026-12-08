#ifndef TEXT_BLOCK_TEST_APP_H
#define TEXT_BLOCK_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"

enum Screen { SCREEN_HOME, SCREEN_SUMMARY, SCREEN_FORECAST };
struct AppState { Screen currentScreen; };
extern AppState state;

void enterSnapshotScreen();
void enterHomeScreen();
void enterSummaryScreen();
void enterForecastScreen();
void drawCurrentScreen();
void drawNav2(const char *label);
void drawNav3(const char *label);
bool navPressed3(int x, int y);

#endif
