#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include <stdint.h>

enum class BatteryStatus { Green, Yellow, Red, Critical };

inline BatteryStatus batteryStatus(uint32_t millivolts)
{
    if (millivolts > 3850)
        return BatteryStatus::Green;
    if (millivolts >= 3650)
        return BatteryStatus::Yellow;
    if (millivolts >= 3400)
        return BatteryStatus::Red;
    return BatteryStatus::Critical;
}

class BatteryMonitor
{
public:
    static const uint32_t SAMPLE_INTERVAL_MS = 5000;
    static const uint32_t FLASH_INTERVAL_MS = 500;

    void record(uint32_t now, uint32_t millivolts)
    {
        lastSampleMs_ = now;
        millivolts_ = millivolts;
    }

    bool due(uint32_t now) const
    {
        return static_cast<uint32_t>(now - lastSampleMs_) >= SAMPLE_INTERVAL_MS;
    }

    BatteryStatus status() const { return batteryStatus(millivolts_); }
    bool visible(uint32_t now) const
    {
        return status() != BatteryStatus::Critical ||
            (now / FLASH_INTERVAL_MS) % 2 == 0;
    }

private:
    uint32_t lastSampleMs_ = 0;
    uint32_t millivolts_ = 0;
};

#endif
