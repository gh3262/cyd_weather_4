#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include "temperature_sensor.h"
#include "cyd_pins.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
    std::puts("Temperature sensor tests passed");
}
