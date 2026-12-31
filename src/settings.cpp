#include "settings.h"

#include "reaklik.h"

#include <stdio.h>
#include <stdlib.h>

#include <reaper_plugin_functions.h>

#define SECTION STRINGIZE(PROJECT_NAME)

namespace reaklik
{

struct SettingInfo
{
    const char* key;
    int defaultValue;
    int lowest;
    int highest;
};

static const SettingInfo SETTING_INFOS[SETTING_COUNT] = {
    {          "enabled",   1,         0,         1},
    {         "vertical",   1,         0,         1},
    {       "horizontal",   0,         0,         1},
    {  "invert_vertical",   0,         0,         1},
    {"invert_horizontal",   0,         0,         1},
    {            "speed", 100, SPEED_MIN, SPEED_MAX},
};

void LoadSettings(Settings* settings)
{
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        const SettingInfo* info = &SETTING_INFOS[i];
        const char* text = GetExtState(SECTION, info->key);
        char* end = nullptr;
        long value = strtol(text, &end, 10);
        bool isValid = end != text && *end == 0 && value >= info->lowest && value <= info->highest;
        settings->values[i] = isValid ? value : info->defaultValue;
    }
}

void SaveSettings(const Settings* settings)
{
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        char text[16] = "";
        snprintf(text, sizeof(text), "%d", settings->values[i]);
        SetExtState(SECTION, SETTING_INFOS[i].key, text, true);
    }
}

} // namespace reaklik
