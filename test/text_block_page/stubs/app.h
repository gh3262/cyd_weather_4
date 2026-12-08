#ifndef TEXT_BLOCK_TEST_APP_H
#define TEXT_BLOCK_TEST_APP_H

#include <Arduino.h>
#include "cyd_theme.h"

enum Screen { SCREEN_SUMMARY, SCREEN_FORECAST };
struct AppState { Screen currentScreen; };
extern AppState state;

void enterSnapshotScreen();
void enterForecastScreen();
void drawCurrentScreen();
void drawNav2(const char *label);

#endif
