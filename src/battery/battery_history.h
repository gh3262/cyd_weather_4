#ifndef BATTERY_HISTORY_H
#define BATTERY_HISTORY_H

#include <stddef.h>
#include <stdint.h>

class BatteryHistory
{
public:
    static const size_t CAPACITY = 24 * 60;
    static const uint16_t MISSING = UINT16_MAX;
    static const uint32_t INTERVAL_MS = 60000;

    void begin(uint32_t now, uint16_t millivolts)
    {
        start_ = 0;
        count_ = 0;
        lastIntervalMs_ = now;
        append(millivolts);
    }

    bool due(uint32_t now) const
    {
        return static_cast<uint32_t>(now - lastIntervalMs_) >= INTERVAL_MS;
    }

    void record(uint32_t now, uint16_t millivolts)
    {
        const uint32_t intervals = static_cast<uint32_t>(now - lastIntervalMs_) / INTERVAL_MS;
        if (intervals == 0)
            return;
        lastIntervalMs_ += intervals * INTERVAL_MS;
        size_t missing = intervals - 1;
        if (missing >= CAPACITY)
        {
            start_ = 0;
            count_ = 0;
            missing = CAPACITY - 1;
        }
        while (missing-- > 0)
            append(MISSING);
        append(millivolts);
    }

    size_t size() const { return count_; }
    uint16_t at(size_t index) const { return readings_[(start_ + index) % CAPACITY]; }

private:
    void append(uint16_t value)
    {
        if (count_ == CAPACITY)
        {
            readings_[start_] = value;
            start_ = (start_ + 1) % CAPACITY;
        }
        else
        {
            readings_[(start_ + count_) % CAPACITY] = value;
            ++count_;
        }
    }

    uint16_t readings_[CAPACITY] = {};
    size_t start_ = 0;
    size_t count_ = 0;
    uint32_t lastIntervalMs_ = 0;
};

extern BatteryHistory batteryHistory;

#endif
