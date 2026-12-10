#ifndef TEST_DALLAS_TEMPERATURE_H
#define TEST_DALLAS_TEMPERATURE_H

#include <cstdint>

#define DEVICE_DISCONNECTED_C -127.0f

class OneWire;
typedef uint8_t DeviceAddress[8];

class DallasTemperature
{
public:
    struct request_t { bool result; };
    explicit DallasTemperature(OneWire *bus);
    void begin();
    void setWaitForConversion(bool wait);
    bool getAddress(uint8_t *address, uint8_t index);
    request_t requestTemperaturesByAddress(const uint8_t *address);
    float getTempC(const uint8_t *address);
};

#endif
