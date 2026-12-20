#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include <math.h>
#include "cyd_pins.h"
#include "temperature_sensor.h"
#include "local_temperature_history.h"

static const uint32_t SAMPLE_INTERVAL_MS = 60000;
static const uint32_t CONVERSION_TIME_MS = 750;

static OneWire bus(TEMPERATURE_SENSOR_PIN);
static DallasTemperature sensor(&bus);
static DeviceAddress sensorAddress;
static uint32_t conversionStartedMs;
static bool converting;
static bool temperatureAvailable;
static float temperatureFahrenheit;
LocalTemperatureHistory localTemperatureHistory;

static void recordTemperature(double fahrenheit)
{
    if (!localTemperatureHistory.stopped() &&
        !localTemperatureHistory.record(fahrenheit))
        Serial.println("DS18B20: history stopped; insufficient memory.");
}

static void startConversion()
{
    const bool found = sensor.getAddress(sensorAddress, 0);
    converting = found && sensor.requestTemperaturesByAddress(sensorAddress).result;
    conversionStartedMs = millis();
    if (!converting)
    {
        temperatureAvailable = false;
        Serial.println("DS18B20: sensor unavailable or read failed.");
        recordTemperature(NAN);
    }
}

void temperatureSensorInit()
{
    temperatureAvailable = false;
    localTemperatureHistory.begin(millis());
    sensor.begin();
    sensor.setWaitForConversion(false);
    startConversion();
}

void temperatureSensorUpdate()
{
    localTemperatureHistory.advance(millis());
    const uint32_t elapsed = static_cast<uint32_t>(millis() - conversionStartedMs);
    if (converting && elapsed >= CONVERSION_TIME_MS)
    {
        const float celsius = sensor.getTempC(sensorAddress);
        if (celsius == DEVICE_DISCONNECTED_C || !isfinite(celsius))
        {
            temperatureAvailable = false;
            Serial.println("DS18B20: sensor unavailable or read failed.");
            recordTemperature(NAN);
        }
        else
        {
            temperatureFahrenheit = celsius * 1.8f + 32.0f;
            temperatureAvailable = true;
            Serial.printf("DS18B20 temperature: %.2f F\n", temperatureFahrenheit);
            recordTemperature(temperatureFahrenheit);
        }
        converting = false;
    }

    if (!converting && elapsed >= SAMPLE_INTERVAL_MS)
        startConversion();
}

bool temperatureSensorFahrenheit(float &fahrenheit)
{
    if (!temperatureAvailable)
        return false;
    fahrenheit = temperatureFahrenheit;
    return true;
}
