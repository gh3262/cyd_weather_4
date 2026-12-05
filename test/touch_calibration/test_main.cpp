#include "touch_calibration_capture.h"
#include "touch_press_settler.h"
#include <assert.h>

int main()
{
    TouchCalibrationCapture capture;
    CalibrationPoint point = {0, 0};
    capture.begin(1000);
    for (uint32_t t = 1100; t <= 1240; t += 20)
        capture.sample(t, static_cast<int16_t>(3500 + (t % 3)), 2900);
    assert(!capture.finish(1249, point));
    assert(capture.finish(1250, point));
    assert(point.x >= 3500 && point.x <= 3502 && point.y == 2900);

    capture.begin(2000);
    capture.sample(2100, 1000, 1000);
    capture.sample(2120, 1000, 1000);
    assert(!capture.finish(2300, point));

    capture.begin(3000);
    for (uint32_t t = 3100; t <= 3240; t += 20)
        capture.sample(t, t == 3200 ? 1500 : 1000, 1000);
    assert(!capture.finish(3250, point));

    CalibrationPoint corners[] = {
        {3503, 2871}, {633, 3073}, {700, 600}, {3754, 572}
    };
    assert(calibrationCornersConsistent(corners));
    corners[2] = {1712, 1793};
    assert(!calibrationCornersConsistent(corners));

    TouchPressSettler settler;
    settler.begin(1000);
    assert(!settler.update(true, 1000));
    assert(!settler.update(true, 1099));
    assert(settler.update(true, 1100));
    assert(!settler.update(true, 1250));
    assert(!settler.update(true, 2000));

    settler.begin(3000);
    assert(!settler.update(false, 3050));
    assert(!settler.update(true, 3100));

    settler.begin(UINT32_MAX - 50);
    assert(!settler.update(true, 48));
    assert(settler.update(true, 49));
    return 0;
}
