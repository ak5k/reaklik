#include "reaklik.h"
#include "testing/fake_reaper.h"

#include <gtest/gtest.h>

TEST(PluginEntryTest, LoadRegistersTheActions)
{
    ResetFakeReaper();
    EXPECT_EQ(LoadFakePlugin(), 1);
    EXPECT_NE(FindFakeRegistration("hookcommand2"), nullptr);
    EXPECT_NE(FindFakeAction(ACTION_ID("enable")), 0);
    EXPECT_EQ(fakeReaper.console, "");
    UnloadFakePlugin();
}

TEST(PluginEntryTest, UnloadUnregistersEverything)
{
    ResetFakeReaper();
    ASSERT_EQ(LoadFakePlugin(), 1);
    UnloadFakePlugin();
    for (const FakeRegistration& registration : fakeReaper.registrations)
    {
        ADD_FAILURE() << registration.type << " " << registration.idStr << " is still registered.";
    }
}

TEST(PluginEntryTest, LoadNamesTheFunctionThatReaperLacks)
{
    for (const std::string& name : GetFakeFunctionNames())
    {
        SCOPED_TRACE(name);
        ResetFakeReaper();
        fakeReaper.missingFunctions.insert(name);
        EXPECT_EQ(LoadFakePlugin(), 1); // idle
        EXPECT_TRUE(fakeReaper.registrations.empty());
        UnloadFakePlugin();
        if (name == "ShowConsoleMsg") // which reports the others
        {
            continue;
        }
        EXPECT_NE(fakeReaper.console.find("\"" + name + "\""), std::string::npos) << fakeReaper.console;
    }
}

TEST(PluginEntryTest, SecondCopyOfThePluginStaysIdleAndSaysSo)
{
    ResetFakeReaper();
    fakeReaper.registrations.push_back({"custom_action", nullptr, ACTION_ID("enable"), 40000});
    EXPECT_EQ(LoadFakePlugin(), 1);
    EXPECT_EQ(fakeReaper.registrations.size(), 1u);
    EXPECT_NE(fakeReaper.console.find(DISPLAY_NAME), std::string::npos) << fakeReaper.console;
    UnloadFakePlugin();
    EXPECT_EQ(fakeReaper.registrations.size(), 1u);
}
