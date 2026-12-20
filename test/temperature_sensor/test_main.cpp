#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include "temperature_sensor.h"
#include "local_temperature_history.h"
#include "cyd_pins.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

static uint32_t now;
static int requests;
static int reads;
static int logs;
static float temperature;
static bool waitForConversion = true;
static bool sensorPresent = true;
static bool requestSucceeds = true;
static char lastLog[128];
TestSerial Serial;
bool testPreferencesOpen = true;
bool testPreferencesWrite = true;
bool testPreferencesHasValue = false;
bool testPreferencesRead = true;
int32_t testPreferencesValue = 0;

static void check(bool condition, const char *message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

uint32_t millis() { return now; }
void TestSerial::println(const char *message)
{
    std::snprintf(lastLog, sizeof(lastLog), "%s", message);
    ++logs;
}
void TestSerial::printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    std::vsnprintf(lastLog, sizeof(lastLog), format, args);
    va_end(args);
    ++logs;
}
OneWire::OneWire(int pin) { check(pin == TEMPERATURE_SENSOR_PIN && pin == 25, "use GPIO25"); }
DallasTemperature::DallasTemperature(OneWire *wire) { check(wire != nullptr, "provide OneWire bus"); }
void DallasTemperature::begin() {}
void DallasTemperature::setWaitForConversion(bool wait) { waitForConversion = wait; }
bool DallasTemperature::getAddress(uint8_t *address, uint8_t index)
{
    check(index == 0, "read the first sensor");
    address[0] = 0x28;
    return sensorPresent;
}
DallasTemperature::request_t DallasTemperature::requestTemperaturesByAddress(const uint8_t *address)
{
    check(address[0] == 0x28, "request conversion from discovered sensor");
    ++requests;
    return {requestSucceeds};
}
float DallasTemperature::getTempC(const uint8_t *address)
{
    check(address[0] == 0x28, "read the sensor that started conversion");
    ++reads;
    return temperature;
}

int main()
{
    now = UINT32_MAX - 500;
    temperature = 25.0f;
    temperatureSensorInit();
    float fahrenheit = 0;
    check(!temperatureSensorFahrenheit(fahrenheit), "reading is initially unavailable");
    check(requests == 1 && !waitForConversion, "start non-blocking conversion");
    now += 749;
    temperatureSensorUpdate();
    check(reads == 0 && logs == 0, "wait for conversion across timer rollover");
    ++now;
    temperatureSensorUpdate();
    check(reads == 1 && std::strcmp(lastLog, "DS18B20 temperature: 77.00 F\n") == 0,
          "convert and log Fahrenheit");
    check(temperatureSensorFahrenheit(fahrenheit) && fahrenheit == 77.0f,
          "publish the converted reading");
    check(localTemperatureHistory.size() == 1 &&
          localTemperatureHistory.points()[0].y == 77.0,
          "record the first successful conversion");
    now += 59249;
    temperatureSensorUpdate();
    check(requests == 1 && reads == 1, "do not sample early");
    ++now;
    temperatureSensorUpdate();
    check(requests == 2 && reads == 1, "start next conversion after 60 seconds");
    temperature = DEVICE_DISCONNECTED_C;
    now += 750;
    temperatureSensorUpdate();
    check(reads == 2 && std::strcmp(lastLog, "DS18B20: sensor unavailable or read failed.") == 0,
          "report sensor read failure without printing a temperature");
    check(!temperatureSensorFahrenheit(fahrenheit), "invalidate a failed reading");
    check(localTemperatureHistory.size() == 2 &&
          std::isnan(localTemperatureHistory.points()[1].y),
          "record a gap for a failed conversion");
    temperature = -40.0f;
    now += 59250;
    temperatureSensorUpdate();
    now += 750;
    temperatureSensorUpdate();
    check(requests == 3 && reads == 3 &&
          std::strcmp(lastLog, "DS18B20 temperature: -40.00 F\n") == 0,
          "retry and log negative temperatures after recovery");
    check(temperatureSensorFahrenheit(fahrenheit) && fahrenheit == -40.0f,
          "publish the recovered reading");
    check(localTemperatureHistory.size() == 3 &&
          localTemperatureHistory.points()[2].y == -40.0 &&
          localTemperatureHistory.points()[2].x > localTemperatureHistory.points()[1].x,
          "retain recovery and elapsed time across millis rollover");
    sensorPresent = false;
    now += 59250;
    temperatureSensorUpdate();
    check(requests == 3 && std::strcmp(lastLog, "DS18B20: sensor unavailable or read failed.") == 0,
          "report a missing sensor at conversion start");
    check(!temperatureSensorFahrenheit(fahrenheit), "invalidate when the sensor disappears");
    sensorPresent = true;
    requestSucceeds = false;
    now += 60000;
    temperatureSensorUpdate();
    check(requests == 4 && reads == 3 &&
          std::strcmp(lastLog, "DS18B20: sensor unavailable or read failed.") == 0,
          "report a failed conversion request");
    requestSucceeds = true;
    now += 60000;
    temperatureSensorUpdate();
    now += 750;
    temperatureSensorUpdate();
    check(requests == 5 && reads == 4 &&
          std::strcmp(lastLog, "DS18B20 temperature: -40.00 F\n") == 0,
          "retry after a failed conversion request");
    check(localTemperatureHistory.size() == 6 &&
          std::isnan(localTemperatureHistory.points()[3].y) &&
          std::isnan(localTemperatureHistory.points()[4].y) &&
          localTemperatureHistory.points()[5].y == -40.0,
          "retain missing sensors, request failures and repeated readings");

    const uint32_t revisionBeforeAdjustment = localTemperatureHistory.revision();
    check(temperatureSensorSaveAdjustment(15) && testPreferencesValue == 15 &&
          temperatureSensorAdjustmentTenths() == 15,
          "save positive adjustment in tenths");
    check(localTemperatureHistory.revision() != revisionBeforeAdjustment,
          "calibration change signals chart history refresh");
    check(temperatureSensorRawFahrenheit(fahrenheit) && fahrenheit == -40.0f &&
          temperatureSensorFahrenheit(fahrenheit) && fahrenheit == -38.5f,
          "raw reading stays unchanged while displayed reading is adjusted");
    check(localTemperatureHistory.points()[0].y == 78.5 &&
          std::isnan(localTemperatureHistory.points()[1].y) &&
          localTemperatureHistory.points()[5].y == -38.5,
          "saved adjustment updates earlier history without filling gaps");
    testPreferencesWrite = false;
    const uint32_t revisionBeforeFailure = localTemperatureHistory.revision();
    check(!temperatureSensorSaveAdjustment(-20) &&
          temperatureSensorAdjustmentTenths() == 15 &&
          localTemperatureHistory.points()[0].y == 78.5 &&
          localTemperatureHistory.revision() == revisionBeforeFailure,
          "failed save leaves active calibration and history unchanged");
    testPreferencesWrite = true;
    testPreferencesOpen = false;
    check(!temperatureSensorSaveAdjustment(-20) &&
          temperatureSensorAdjustmentTenths() == 15 &&
          localTemperatureHistory.points()[0].y == 78.5,
          "storage open failure leaves active calibration and history unchanged");
    testPreferencesOpen = true;
    check(temperatureSensorSaveAdjustment(-20) &&
          temperatureSensorFahrenheit(fahrenheit) && fahrenheit == -42.0f &&
          localTemperatureHistory.points()[0].y == 75.0,
          "negative adjustment is applied to current and historical readings");
    check(temperatureSensorSaveAdjustment(0), "reset active adjustment for restart test");
    testPreferencesValue = -20;
    temperatureSensorInit();
    check(temperatureSensorAdjustmentTenths() == -20,
          "saved adjustment is restored on restart");
    now += 750;
    temperatureSensorUpdate();
    check(temperatureSensorFahrenheit(fahrenheit) && fahrenheit == -42.0f &&
          localTemperatureHistory.size() == 1 &&
          localTemperatureHistory.points()[0].y == -42.0,
          "new samples use the restored adjustment");
    sensorPresent = false;
    now += 59250;
    temperatureSensorUpdate();
    check(temperatureSensorAdjustmentTenths() == -20,
          "sensor failure does not alter saved calibration");
    sensorPresent = true;
    testPreferencesRead = false;
    temperatureSensorInit();
    check(temperatureSensorAdjustmentTenths() == 0 &&
          std::strcmp(lastLog, "DS18B20: invalid stored adjustment; using zero.") == 0,
          "invalid saved data is logged and resets adjustment to zero");
    testPreferencesRead = true;

    LocalTemperatureHistory longHistory;
    uint32_t clock = UINT32_MAX - 30000;
    longHistory.begin(clock);
    for (int i = 0; i < 1600; ++i)
    {
        clock += 60000;
        longHistory.advance(clock);
        longHistory.record(i == 158 ? NAN : static_cast<double>(i));
    }
    check(longHistory.size() == LocalTemperatureHistory::CAPACITY &&
          longHistory.points()[0].y == 159 &&
          longHistory.points()[LocalTemperatureHistory::CAPACITY - 1].y == 1599 &&
          longHistory.points()[LocalTemperatureHistory::CAPACITY - 1].x -
              longHistory.points()[0].x == 1440.0,
          "keep the last 24 hours including the exact boundary across rollover");
    clock += 1;
    longHistory.advance(clock);
    check(longHistory.size() == LocalTemperatureHistory::CAPACITY - 1 &&
          longHistory.points()[0].y == 160,
          "expire the boundary reading immediately after 24 hours");
    clock += 86400000UL;
    longHistory.advance(clock);
    check(longHistory.size() == 0, "a long pause expires all old readings");
    longHistory.begin(0);
    check(longHistory.size() == 0, "new startup clears history");
    for (size_t i = 0; i <= LocalTemperatureHistory::CAPACITY; ++i)
        longHistory.record(static_cast<double>(i));
    check(longHistory.size() == LocalTemperatureHistory::CAPACITY &&
          longHistory.points()[0].y == 1 &&
          longHistory.points()[LocalTemperatureHistory::CAPACITY - 1].y ==
              LocalTemperatureHistory::CAPACITY,
          "capacity remains bounded even for unusually frequent readings");
    std::puts("Temperature sensor tests passed");
}
