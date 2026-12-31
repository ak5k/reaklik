#pragma once

namespace reaklik
{

enum Setting
{
    SETTING_ENABLED,
    SETTING_VERTICAL,
    SETTING_HORIZONTAL,
    SETTING_INVERT_VERTICAL,
    SETTING_INVERT_HORIZONTAL,
    SETTING_SPEED, // percent
    SETTING_COUNT,
};

#define SPEED_MIN 10
#define SPEED_MAX 500

struct Settings
{
    int values[SETTING_COUNT]; // on and off are 1 and 0
};

// REAPER keeps the settings over restarts. A missing or unreadable one gets its default.
void LoadSettings(Settings* settings);
void SaveSetting(const Settings* settings, int setting);

} // namespace reaklik
