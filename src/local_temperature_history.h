#ifndef LOCAL_TEMPERATURE_HISTORY_H
#define LOCAL_TEMPERATURE_HISTORY_H

#include "widgets/line_chart_widget.h"
#include <stdint.h>
#include <stdlib.h>

class LocalTemperatureHistory
{
public:
    LocalTemperatureHistory() = default;
    LocalTemperatureHistory(const LocalTemperatureHistory &) = delete;
    LocalTemperatureHistory &operator=(const LocalTemperatureHistory &) = delete;
    ~LocalTemperatureHistory() { free(points_); }

    void begin(uint32_t now)
    {
        free(points_);
        points_ = nullptr;
        count_ = capacity_ = 0;
        elapsedMs_ = now;
        lastMs_ = now;
        stopped_ = false;
        ++revision_;
    }

    void advance(uint32_t now)
    {
        elapsedMs_ += static_cast<uint32_t>(now - lastMs_);
        lastMs_ = now;
    }

    bool record(double fahrenheit)
    {
        if (stopped_)
            return false;
        if (count_ == capacity_)
        {
            const size_t increment = 128;
            if (capacity_ > SIZE_MAX / sizeof(LineChartPoint) - increment)
            {
                stopped_ = true;
                ++revision_;
                return false;
            }
            const size_t capacity = capacity_ + increment;
            void *memory = realloc(points_, capacity * sizeof(LineChartPoint));
            if (!memory)
            {
                stopped_ = true;
                ++revision_;
                return false;
            }
            points_ = static_cast<LineChartPoint *>(memory);
            capacity_ = capacity;
        }
        points_[count_++] = {elapsedMs_ / 60000.0, fahrenheit};
        ++revision_;
        return true;
    }

    const LineChartPoint *points() const { return points_; }
    size_t size() const { return count_; }
    uint32_t revision() const { return revision_; }
    bool stopped() const { return stopped_; }

private:
    LineChartPoint *points_ = nullptr;
    size_t count_ = 0;
    size_t capacity_ = 0;
    uint64_t elapsedMs_ = 0;
    uint32_t lastMs_ = 0;
    uint32_t revision_ = 0;
    bool stopped_ = false;
};

extern LocalTemperatureHistory localTemperatureHistory;

#endif
