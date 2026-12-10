#ifndef TEST_TEMPERATURE_SENSOR_H
#define TEST_TEMPERATURE_SENSOR_H

extern bool testSensorAvailable;
extern float testSensorFahrenheit;

inline bool temperatureSensorFahrenheit(float &fahrenheit)
{
    if (!testSensorAvailable)
        return false;
    fahrenheit = testSensorFahrenheit;
    return true;
}

#endif
