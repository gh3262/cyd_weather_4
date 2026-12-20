#ifndef LOCAL_TEMPERATURE_HISTORY_H
#define LOCAL_TEMPERATURE_HISTORY_H

#include "widgets/line_chart_widget.h"
#include <stdint.h>
#include <string.h>
#include <math.h>

class LocalTemperatureHistory
{
public:
    static const size_t WINDOW_MINUTES = 24 * 60;
    static const size_t CAPACITY = WINDOW_MINUTES + 1;

    void begin(uint32_t now)
    {
        count_ = 0;
        elapsedMs_ = now;
        lastMs_ = now;
        ++revision_;
    }

    void advance(uint32_t now)
    {
        elapsedMs_ += static_cast<uint32_t>(now - lastMs_);
        lastMs_ = now;
        const double cutoff = elapsedMinutes() - WINDOW_MINUTES;
        size_t expired = 0;
        while (expired < count_ && points_[expired].x < cutoff)
            ++expired;
        if (expired)
        {
            count_ -= expired;
            memmove(points_, points_ + expired, count_ * sizeof(points_[0]));
            ++revision_;
        }
    }

    void record(double fahrenheit)
    {
        if (count_ == CAPACITY)
        {
            --count_;
            memmove(points_, points_ + 1, count_ * sizeof(points_[0]));
        }
        points_[count_++] = {elapsedMinutes(), fahrenheit};
        ++revision_;
    }

    void adjust(double delta)
    {
        for (size_t i = 0; i < count_; ++i)
            if (isfinite(points_[i].y))
                points_[i].y += delta;
        ++revision_;
    }

    const LineChartPoint *points() const { return points_; }
    size_t size() const { return count_; }
    double elapsedMinutes() const { return elapsedMs_ / 60000.0; }
    uint32_t revision() const { return revision_; }

private:
    LineChartPoint points_[CAPACITY] = {};
    size_t count_ = 0;
    uint64_t elapsedMs_ = 0;
    uint32_t lastMs_ = 0;
    uint32_t revision_ = 0;
};

extern LocalTemperatureHistory localTemperatureHistory;

#endif
