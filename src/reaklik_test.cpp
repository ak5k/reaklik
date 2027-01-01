#include "reaklik.h"
#include "testing/fake_mouse.h"
#include "testing/fake_reaper.h"

#include <gtest/gtest.h>

#define NOTE_ON    0x90
#define NOTE_OFF   0x80
#define CONTROLLER 0xb0

class ReaKlikTest : public testing::Test
{
protected:
    int left = 0;
    int right = 0;
    int scrollHeld = 0;
    int scrollToggle = 0;
    int enable = 0;

    void SetUp() override
    {
        ResetFakeReaper();
        fakeReaper.extState["reaklik/enabled"] = "1"; // it is off at the first start
        ASSERT_EQ(LoadFakePlugin(), 1);
        left = FindFakeAction(ACTION_ID("left_click"));
        right = FindFakeAction(ACTION_ID("right_click"));
        scrollHeld = FindFakeAction(ACTION_ID("scroll_held"));
        scrollToggle = FindFakeAction(ACTION_ID("scroll_toggle"));
        enable = FindFakeAction(ACTION_ID("enable"));
    }

    void TearDown() override
    {
        UnloadFakePlugin();
        EXPECT_EQ(fakeReaper.tickCallback, nullptr) << "The timer still runs.";
    }
};

// --- Clicks -----------------------------------------------------------------

TEST_F(ReaKlikTest, KeyHoldsTheMouseButtonUntilItIsReleased)
{
    PressFakeKey('K', left);
    RunFakeTick();
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, ");
    ReleaseFakeKey('K');
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
    EXPECT_EQ(fakeReaper.tickCallback, nullptr);
}

TEST_F(ReaKlikTest, RepeatingKeyClicksOnce)
{
    PressFakeKey('K', left);
    fakeReaper.time += 0.5;
    for (int i = 0; i < 5; i++)
    {
        PressFakeKey('K', left);
        RunFakeTick();
    }
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, ");
}

TEST_F(ReaKlikTest, QuickDoubleTapClicksTwiceEvenBeforeTheNextTick)
{
    PressFakeKey('K', left);
    ReleaseFakeKey('K');
    PressFakeKey('K', left);
    ReleaseFakeKey('K');
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, left down, left up, ");
}

TEST_F(ReaKlikTest, KeyWhoseReleaseIsNotSeenStillReleasesTheMouseButtonAndClicksAgain)
{
    PressFakeKey('K', right);
    fakeMouse.isAnyKeyDown = false; // a menu or a drag got the message
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "right down, right up, ");

    fakeReaper.time += 0.3; // within the time of a key repeat
    PressFakeKey('K', right);
    EXPECT_EQ(fakeMouse.buttonEvents, "right down, right up, right down, ");
}

TEST_F(ReaKlikTest, ControllerHoldsTheMouseButtonUntilItsValueIsZero)
{
    SendFakeMidi(4, CONTROLLER, 20, 127, left);
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, ");
    SendFakeMidi(4, CONTROLLER, 20, 0, left);
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
}

TEST_F(ReaKlikTest, NoteHoldsTheMouseButtonUntilEitherKindOfNoteOff)
{
    SendFakeMidi(4, NOTE_ON, 60, 100, left);
    RunFakeTick();
    SendFakeMidi(4, NOTE_OFF, 60, 0, left);
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");

    SendFakeMidi(4, NOTE_ON, 60, 63, left); // a velocity that a key also has
    RunFakeTick();
    SendFakeMidi(4, NOTE_ON, 60, 0, left);
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, left down, left up, ");
}

TEST_F(ReaKlikTest, OtherMidiMessagesDoNotReleaseTheMouseButton)
{
    SendFakeMidi(4, NOTE_ON, 60, 100, left);
    SendFakeMidi(4, NOTE_OFF, 61, 0, 0);
    SendFakeMidi(5, NOTE_OFF, 60, 0, 0);
    SendFakeMidi(4, NOTE_OFF | 1, 60, 0, 0); // another channel
    SendFakeMidi(4, CONTROLLER, 60, 0, 0);
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, ");
    SendFakeMidi(4, NOTE_OFF, 60, 0, 0);
    SendFakeMidi(4, CONTROLLER, 1, 99, 0); // the release isn't the latest event
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
}

TEST_F(ReaKlikTest, ToolbarOrScriptClicksAtOnce)
{
    SendFakeMidi(4, NOTE_ON, 60, 63, 0); // long ago
    fakeReaper.time += 10.;
    RunFakeAction(left, 63);
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
    EXPECT_EQ(fakeReaper.tickCallback, nullptr);
}

TEST_F(ReaKlikTest, TwoMouseButtonsAreHeldSeparately)
{
    SendFakeMidi(4, NOTE_ON, 60, 100, left);
    PressFakeKey('R', right);
    RunFakeTick();
    SendFakeMidi(4, NOTE_OFF, 60, 0, left);
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, right down, left up, ");
    ReleaseFakeKey('R');
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, right down, left up, right up, ");
}

TEST_F(ReaKlikTest, MiddleClickPressesTheMiddleButton)
{
    RunFakeAction(FindFakeAction(ACTION_ID("middle_click")), 63);
    EXPECT_EQ(fakeMouse.buttonEvents, "middle down, middle up, ");
}

TEST_F(ReaKlikTest, UnloadReleasesTheMouseButton)
{
    PressFakeKey('K', left);
    UnloadFakePlugin();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
}

TEST_F(ReaKlikTest, RelativeKnobDoesNotClick)
{
    typedef bool (*Hook)(KbdSectionInfo*, int, int, int, int, HWND);
    Hook hook = (Hook)FindFakeRegistration("hookcommand2");
    EXPECT_TRUE(hook(nullptr, left, 1, -1, 1, nullptr));
    EXPECT_EQ(fakeMouse.buttonEvents, "");
}

// --- Scrolling --------------------------------------------------------------

TEST_F(ReaKlikTest, HeldScrollTurnsMovementIntoWheelAndKeepsThePointerInPlace)
{
    fakeMouse.x = 300;
    fakeMouse.y = 200;
    PressFakeKey('S', scrollHeld);
    fakeMouse.y += 40;
    RunFakeTick();
    EXPECT_EQ(fakeMouse.wheelVertical, -120);
    EXPECT_EQ(fakeMouse.y, 200);
    fakeMouse.y -= 80;
    RunFakeTick();
    EXPECT_EQ(fakeMouse.wheelVertical, 120);

    ReleaseFakeKey('S');
    RunFakeTick();
    fakeMouse.y += 40;
    RunFakeTick();
    EXPECT_EQ(fakeMouse.wheelVertical, 120);
    EXPECT_EQ(fakeMouse.y, 240);
    EXPECT_EQ(fakeMouse.buttonEvents, "");
}

TEST_F(ReaKlikTest, ToggledScrollLastsUntilTheNextPress)
{
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 0);
    RunFakeAction(scrollToggle, 127);
    RunFakeAction(scrollToggle, 0);
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 1);
    EXPECT_EQ(fakeReaper.toolbarRefreshCount, 1);
    fakeMouse.y += 40;
    RunFakeTick();
    EXPECT_EQ(fakeMouse.wheelVertical, -120);

    RunFakeAction(scrollToggle, 127);
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 0);
    EXPECT_EQ(fakeReaper.tickCallback, nullptr);
}

TEST_F(ReaKlikTest, HeldKeyOfAToggleTogglesOnce)
{
    PressFakeKey('T', scrollToggle);
    fakeReaper.time += 0.5;
    PressFakeKey('T', scrollToggle);
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 1);
}

TEST_F(ReaKlikTest, ScrollsAlsoWhereThePointerCannotBeMovedBack)
{
    fakeMouse.isPointerStuck = true;
    RunFakeAction(scrollToggle, 63);
    for (int i = 0; i < 3; i++)
    {
        fakeMouse.y += 40;
        RunFakeTick();
    }
    EXPECT_EQ(fakeMouse.wheelVertical, -360);
}

TEST_F(ReaKlikTest, ScrollWhileHeldNeedsSomethingThatCanBeReleased)
{
    RunFakeAction(scrollHeld, 63); // from a toolbar
    EXPECT_EQ(fakeReaper.tickCallback, nullptr);
}

TEST_F(ReaKlikTest, ClicksWorkWhileScrolling)
{
    RunFakeAction(scrollToggle, 63);
    PressFakeKey('K', left);
    fakeMouse.y += 40;
    RunFakeTick();
    ReleaseFakeKey('K');
    RunFakeTick();
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
    EXPECT_EQ(fakeMouse.wheelVertical, -120);
    EXPECT_NE(fakeReaper.tickCallback, nullptr);
}

// --- Enable -----------------------------------------------------------------

TEST_F(ReaKlikTest, EnableActionToggles)
{
    EXPECT_EQ(GetFakeToggleState(enable), 1);
    EXPECT_TRUE(RunFakeAction(enable, 63));
    EXPECT_EQ(GetFakeToggleState(enable), 0);
    EXPECT_TRUE(RunFakeAction(enable, 127));
    EXPECT_TRUE(RunFakeAction(enable, 0)); // the MIDI button is released
    EXPECT_EQ(GetFakeToggleState(enable), 1);
}

TEST_F(ReaKlikTest, DisableReleasesEverythingAndStopsClicksAndScrolling)
{
    PressFakeKey('K', left);
    RunFakeAction(scrollToggle, 127);
    RunFakeAction(enable, 127);
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 0);
    EXPECT_EQ(fakeReaper.tickCallback, nullptr);

    RunFakeAction(right, 127);
    RunFakeAction(scrollToggle, 127);
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 0);
}

TEST_F(ReaKlikTest, EnableIsRememberedAfterARestart)
{
    for (int isEnabled = 0; isEnabled <= 1; isEnabled++)
    {
        RunFakeAction(FindFakeAction(ACTION_ID("enable")), 63);
        UnloadFakePlugin();
        ASSERT_EQ(LoadFakePlugin(), 1);
        EXPECT_EQ(GetFakeToggleState(FindFakeAction(ACTION_ID("enable"))), isEnabled);
    }
}

TEST_F(ReaKlikTest, ToggleActionsChangeTheScrolling)
{
    RunFakeAction(FindFakeAction(ACTION_ID("scroll_vertically")), 63);   // off
    RunFakeAction(FindFakeAction(ACTION_ID("scroll_horizontally")), 63); // on
    RunFakeAction(FindFakeAction(ACTION_ID("invert_horizontal")), 63);   // on
    EXPECT_EQ(GetFakeToggleState(FindFakeAction(ACTION_ID("scroll_vertically"))), 0);
    EXPECT_EQ(GetFakeToggleState(FindFakeAction(ACTION_ID("scroll_horizontally"))), 1);
    EXPECT_EQ(GetFakeToggleState(FindFakeAction(ACTION_ID("invert_horizontal"))), 1);
    EXPECT_EQ(GetFakeToggleState(FindFakeAction(ACTION_ID("invert_vertical"))), 0);

    RunFakeAction(scrollToggle, 63);
    fakeMouse.x += 40;
    fakeMouse.y += 40;
    RunFakeTick();
    EXPECT_EQ(fakeMouse.wheelVertical, 0);
    EXPECT_EQ(fakeMouse.wheelHorizontal, -120);
}

TEST_F(ReaKlikTest, MissingPermissionIsShownOnceAndNothingIsClicked)
{
    fakeMouse.problem = "Allow it first.\n";
    RunFakeAction(left, 127);
    RunFakeAction(left, 127);
    RunFakeAction(scrollToggle, 127);
    EXPECT_EQ(fakeReaper.console, "Allow it first.\n");
    EXPECT_EQ(fakeMouse.buttonEvents, "");
    EXPECT_EQ(GetFakeToggleState(scrollToggle), 0);

    fakeMouse.problem = nullptr;
    RunFakeAction(left, 127);
    EXPECT_EQ(fakeMouse.buttonEvents, "left down, left up, ");
}

TEST_F(ReaKlikTest, OtherActionsAreNotHandled)
{
    EXPECT_FALSE(RunFakeAction(1, 63));
    EXPECT_EQ(GetFakeToggleState(1), -1);
    EXPECT_EQ(GetFakeToggleState(left), -1);
}
