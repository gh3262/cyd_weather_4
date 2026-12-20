#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include <Preferences.h>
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
static int32_t adjustmentTenths;
LocalTemperatureHistory localTemperatureHistory;

static void loadAdjustment()
{
    adjustmentTenths = 0;
    Preferences preferences;
    if (!preferences.begin("cyd-temp", false))
    {
        Serial.println("DS18B20: could not open calibration storage.");
        return;
    }
    const size_t length = preferences.getBytesLength("adjustment");
    if (length != 0 &&
        (length != sizeof(adjustmentTenths) ||
         preferences.getBytes("adjustment", &adjustmentTenths, sizeof(adjustmentTenths)) !=
             sizeof(adjustmentTenths)))
    {
        adjustmentTenths = 0;
        Serial.println("DS18B20: invalid stored adjustment; using zero.");
    }
    preferences.end();
}

int32_t temperatureSensorAdjustmentTenths()
{
    return adjustmentTenths;
}

bool temperatureSensorSaveAdjustment(int32_t tenths)
{
    Preferences preferences;
    if (!preferences.begin("cyd-temp", false))
    {
        Serial.println("DS18B20: could not open calibration storage.");
        return false;
    }
    const size_t written = preferences.putBytes("adjustment", &tenths, sizeof(tenths));
    preferences.end();
    if (written != sizeof(tenths))
    {
        Serial.println("DS18B20: failed to save adjustment.");
        return false;
    }
    const double delta = (static_cast<double>(tenths) - adjustmentTenths) / 10.0;
    adjustmentTenths = tenths;
    if (delta != 0.0)
        localTemperatureHistory.adjust(delta);
    return true;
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
        localTemperatureHistory.record(NAN);
    }
}

void temperatureSensorInit()
{
    temperatureAvailable = false;
    loadAdjustment();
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
            localTemperatureHistory.record(NAN);
        }
        else
        {
            temperatureFahrenheit = celsius * 1.8f + 32.0f;
            temperatureAvailable = true;
            Serial.printf("DS18B20 temperature: %.2f F\n", temperatureFahrenheit);
            localTemperatureHistory.record(temperatureFahrenheit + adjustmentTenths / 10.0);
        }
        converting = false;
    }

    if (!converting && elapsed >= SAMPLE_INTERVAL_MS)
        startConversion();
}

bool temperatureSensorRawFahrenheit(float &fahrenheit)
{
    if (!temperatureAvailable)
        return false;
    fahrenheit = temperatureFahrenheit;
    return true;
}

bool temperatureSensorFahrenheit(float &fahrenheit)
{
    if (!temperatureSensorRawFahrenheit(fahrenheit))
        return false;
    fahrenheit += adjustmentTenths / 10.0f;
    return true;
}
