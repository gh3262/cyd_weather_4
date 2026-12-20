#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <stdint.h>

void temperatureSensorInit();
void temperatureSensorUpdate();
bool temperatureSensorRawFahrenheit(float &fahrenheit);
bool temperatureSensorFahrenheit(float &fahrenheit);
int32_t temperatureSensorAdjustmentTenths();
bool temperatureSensorSaveAdjustment(int32_t tenths);

#endif
