#include "reaklik.h"
#include "testing/fake_reaper.h"

#include <gtest/gtest.h>

class ReaKlikTest : public testing::Test
{
protected:
    void SetUp() override
    {
        ResetFakeReaper();
        ASSERT_EQ(LoadFakePlugin(), 1);
    }

    void TearDown() override
    {
        UnloadFakePlugin();
    }
};

TEST_F(ReaKlikTest, EnableActionToggles)
{
    int command = FindFakeAction(ACTION_ID("enable"));
    EXPECT_EQ(GetFakeToggleState(command), 1);
    EXPECT_TRUE(RunFakeAction(command, 63));
    EXPECT_EQ(GetFakeToggleState(command), 0);
    EXPECT_TRUE(RunFakeAction(command, 127));
    EXPECT_TRUE(RunFakeAction(command, 0)); // the MIDI button is released
    EXPECT_EQ(GetFakeToggleState(command), 1);
}

TEST_F(ReaKlikTest, OtherActionsAreNotHandled)
{
    EXPECT_FALSE(RunFakeAction(1, 63));
    EXPECT_EQ(GetFakeToggleState(1), -1);
}
