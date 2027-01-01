#include "settings.h"
#include "testing/fake_reaper.h"

#include <gtest/gtest.h>

using namespace reaklik;

class SettingsTest : public testing::Test
{
protected:
    void SetUp() override
    {
        ResetFakeReaper();
        ASSERT_EQ(LoadFakePlugin(), 1); // imports the API
    }

    void TearDown() override
    {
        UnloadFakePlugin();
    }
};

TEST_F(SettingsTest, FirstStartGetsTheDefaults)
{
    Settings settings = {};
    LoadSettings(&settings);
    EXPECT_EQ(settings.values[SETTING_ENABLED], 0);
    EXPECT_EQ(settings.values[SETTING_VERTICAL], 1);
    EXPECT_EQ(settings.values[SETTING_HORIZONTAL], 0);
    EXPECT_EQ(settings.values[SETTING_INVERT_VERTICAL], 0);
    EXPECT_EQ(settings.values[SETTING_INVERT_HORIZONTAL], 0);
    EXPECT_EQ(settings.values[SETTING_SPEED], 100);
}

TEST_F(SettingsTest, SavedSettingsComeBack)
{
    const int values[SETTING_COUNT] = {1, 0, 1, 1, 1, 250};
    Settings saved = {};
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        saved.values[i] = values[i];
    }
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        SaveSetting(&saved, i);
    }
    Settings loaded = {};
    LoadSettings(&loaded);
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        EXPECT_EQ(loaded.values[i], saved.values[i]) << i;
    }
}

TEST_F(SettingsTest, UnreadableSettingsGetTheDefaults)
{
    const char* texts[] = {"", "fast", "50x", "0", "-20", "99999999999999999999"};
    for (const char* text : texts)
    {
        SCOPED_TRACE(text);
        fakeReaper.extState["reaklik/speed"] = text;
        Settings settings = {};
        LoadSettings(&settings);
        EXPECT_EQ(settings.values[SETTING_SPEED], 100);
    }
}
