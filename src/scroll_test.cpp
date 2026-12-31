#include "scroll.h"

#include <gtest/gtest.h>

using namespace reaklik;

static Settings MakeSettings(int vertical, int horizontal, int speed)
{
    Settings settings = {};
    settings.values[SETTING_VERTICAL] = vertical;
    settings.values[SETTING_HORIZONTAL] = horizontal;
    settings.values[SETTING_SPEED] = speed;
    return settings;
}

TEST(ScrollTest, MovingDownScrollsDownAndRightScrollsRight)
{
    Settings settings = MakeSettings(1, 1, 100);
    ScrollRemainder remainder = {0., 0.};
    WheelMovement wheel = ComputeWheel(&settings, 40, 80, 1, &remainder);
    EXPECT_EQ(wheel.vertical, -240);
    EXPECT_EQ(wheel.horizontal, 120);
}

TEST(ScrollTest, InvertTurnsEachDirectionSeparately)
{
    Settings settings = MakeSettings(1, 1, 100);
    settings.values[SETTING_INVERT_VERTICAL] = 1;
    ScrollRemainder remainder = {0., 0.};
    WheelMovement wheel = ComputeWheel(&settings, 40, 40, 1, &remainder);
    EXPECT_EQ(wheel.vertical, 120);
    EXPECT_EQ(wheel.horizontal, 120);

    settings.values[SETTING_INVERT_VERTICAL] = 0;
    settings.values[SETTING_INVERT_HORIZONTAL] = 1;
    wheel = ComputeWheel(&settings, 40, 40, 1, &remainder);
    EXPECT_EQ(wheel.vertical, -120);
    EXPECT_EQ(wheel.horizontal, -120);
}

TEST(ScrollTest, DirectionThatIsOffIsIgnored)
{
    Settings settings = MakeSettings(1, 0, 100);
    ScrollRemainder remainder = {0., 0.};
    WheelMovement wheel = ComputeWheel(&settings, 500, 40, 1, &remainder);
    EXPECT_EQ(wheel.vertical, -120);
    EXPECT_EQ(wheel.horizontal, 0);

    settings.values[SETTING_HORIZONTAL] = 1; // what was ignored doesn't come later
    EXPECT_EQ(ComputeWheel(&settings, 0, 0, 1, &remainder).horizontal, 0);
}

TEST(ScrollTest, SpeedScalesTheMovement)
{
    ScrollRemainder remainder = {0., 0.};
    Settings fast = MakeSettings(1, 0, 200);
    EXPECT_EQ(ComputeWheel(&fast, 0, 40, 1, &remainder).vertical, -240);
    Settings slow = MakeSettings(1, 0, 50);
    EXPECT_EQ(ComputeWheel(&slow, 0, 40, 1, &remainder).vertical, -60);
}

TEST(ScrollTest, SlowMovementAddsUpToTheSameAsFastMovement)
{
    Settings settings = MakeSettings(1, 0, 10); // 0.3 units per pixel
    ScrollRemainder remainder = {0., 0.};
    int sum = 0;
    for (int i = 0; i < 405; i++)
    {
        sum += ComputeWheel(&settings, 0, 1, 1, &remainder).vertical;
    }
    EXPECT_EQ(sum, -121);
}

TEST(ScrollTest, CoarseWheelMovesInWholeSteps)
{
    Settings settings = MakeSettings(1, 0, 100);
    ScrollRemainder remainder = {0., 0.};
    EXPECT_EQ(ComputeWheel(&settings, 0, 39, WHEEL_STEP, &remainder).vertical, 0);
    EXPECT_EQ(ComputeWheel(&settings, 0, 42, WHEEL_STEP, &remainder).vertical, -240);
    EXPECT_EQ(ComputeWheel(&settings, 0, -41, WHEEL_STEP, &remainder).vertical, 120);
}
