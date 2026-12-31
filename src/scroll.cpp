#include "scroll.h"

namespace reaklik
{

static int TakeWhole(double* amount, int granularity)
{
    int whole = (int)(*amount / granularity) * granularity;
    *amount -= whole;
    return whole;
}

WheelMovement
ComputeWheel(const Settings* settings, int movementX, int movementY, int granularity, ScrollRemainder* remainder)
{
    const int* values = settings->values;
    double unitsPerPixel = (double)WHEEL_STEP / PIXELS_PER_STEP * values[SETTING_SPEED] / 100.;
    if (values[SETTING_VERTICAL])
    {
        remainder->vertical += movementY * unitsPerPixel * (values[SETTING_INVERT_VERTICAL] ? 1 : -1);
    }
    if (values[SETTING_HORIZONTAL])
    {
        remainder->horizontal += movementX * unitsPerPixel * (values[SETTING_INVERT_HORIZONTAL] ? -1 : 1);
    }

    WheelMovement wheel = {0, 0};
    wheel.vertical = TakeWhole(&remainder->vertical, granularity);
    wheel.horizontal = TakeWhole(&remainder->horizontal, granularity);
    return wheel;
}

} // namespace reaklik
