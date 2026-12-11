#ifndef CYD_LED_H
#define CYD_LED_H

#include <stdint.h>
#include "battery/battery_monitor.h"

void ledInit();
void ledSetEnabled(bool enabled);
void ledUpdateStatus(uint32_t now, bool wifiConnected, BatteryStatus battery, bool weatherAlert);
void ledOff();
void ledRed();
void ledGreen();
void ledBlue();
void ledYellow();
void ledMagenta();
void ledCyan();
void ledWhite();

#endif
