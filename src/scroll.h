#pragma once

#include "settings.h"

namespace reaklik
{

// One step of a mouse wheel, as WHEEL_DELTA in Windows
#define WHEEL_STEP 120

// Mouse movement for one wheel step at 100 % speed
#define PIXELS_PER_STEP 40

// The part of the movement that was too small to send yet
struct ScrollRemainder
{
    double vertical;
    double horizontal;
};

struct WheelMovement
{
    int vertical;   // positive is up, away from the user
    int horizontal; // positive is right
};

// Turns mouse movement in pixels, positive right and down, into wheel movement in multiples of granularity.
WheelMovement
ComputeWheel(const Settings* settings, int movementX, int movementY, int granularity, ScrollRemainder* remainder);

} // namespace reaklik
