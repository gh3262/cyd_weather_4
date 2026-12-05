#ifndef TOUCH_CALIBRATION_CAPTURE_H
#define TOUCH_CALIBRATION_CAPTURE_H

#include <stdint.h>
#include <stdlib.h>

struct CalibrationPoint
{
    int16_t x;
    int16_t y;
};

class TouchCalibrationCapture
{
public:
    void begin(uint32_t now)
    {
        start = now;
        lastSample = now;
        count = 0;
    }

    void sample(uint32_t now, int16_t x, int16_t y)
    {
        if (now - start < 100 || now - lastSample < 20 || count == capacity)
            return;
        lastSample = now;
        xs[count] = x;
        ys[count] = y;
        ++count;
    }

    bool finish(uint32_t now, CalibrationPoint &point)
    {
        if (now - start < 250 || count < 6)
            return false;
        sort(xs);
        sort(ys);
        if (xs[count - 1] - xs[0] > 180 || ys[count - 1] - ys[0] > 180)
            return false;
        point.x = xs[count / 2];
        point.y = ys[count / 2];
        return true;
    }

private:
    void sort(int16_t *values)
    {
        for (uint8_t i = 1; i < count; ++i)
        {
            const int16_t value = values[i];
            uint8_t j = i;
            while (j > 0 && values[j - 1] > value)
            {
                values[j] = values[j - 1];
                --j;
            }
            values[j] = value;
        }
    }

    static const uint8_t capacity = 16;
    int16_t xs[capacity];
    int16_t ys[capacity];
    uint32_t start = 0;
    uint32_t lastSample = 0;
    uint8_t count = 0;
};

inline bool calibrationCornersConsistent(const CalibrationPoint *points)
{
    const int left = (static_cast<int>(points[0].x) + points[3].x) / 2;
    const int right = (static_cast<int>(points[1].x) + points[2].x) / 2;
    const int top = (static_cast<int>(points[0].y) + points[1].y) / 2;
    const int bottom = (static_cast<int>(points[2].y) + points[3].y) / 2;
    const int xSpan = abs(right - left);
    const int ySpan = abs(bottom - top);
    return xSpan > 500 && ySpan > 500 &&
           abs(points[0].x - points[3].x) <= xSpan / 8 &&
           abs(points[1].x - points[2].x) <= xSpan / 8 &&
           abs(points[0].y - points[1].y) <= ySpan / 8 &&
           abs(points[2].y - points[3].y) <= ySpan / 8;
}

#endif
