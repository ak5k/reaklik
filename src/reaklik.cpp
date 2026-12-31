#include "reaklik.h"

#include "settings.h"

#include <stdio.h>

#include <reaper_plugin_functions.h>

namespace reaklik
{

REAPER_PLUGIN_HINSTANCE hInstance = nullptr;

// --- Actions ----------------------------------------------------------------

enum Action
{
    ACTION_ENABLE,
    ACTION_COUNT
};

static custom_action_register_t actions[ACTION_COUNT] = {
    {0, ACTION_ID("enable"), DISPLAY_NAME ": Enable", nullptr},
};

static int commandIds[ACTION_COUNT] = {0}; // all 0 while the plug-in is idle

static Settings settings = {};

static int FindAction(int command)
{
    for (int i = 0; i < ACTION_COUNT; i++)
        if (command != 0 && commandIds[i] == command)
            return i;
    return -1;
}

// --- REAPER callbacks -------------------------------------------------------

// Called when any action is triggered. Returns true if we handled it.
static bool OnAction(KbdSectionInfo*, int command, int value, int /*value2*/, int /*relativeMode*/, HWND)
{
    int action = FindAction(command);
    if (action < 0)
        return false;

    // REAPER runs the action again with 0 when a MIDI button is released.
    if (value == 0)
        return true;

    if (action == ACTION_ENABLE)
    {
        settings.values[SETTING_ENABLED] = !settings.values[SETTING_ENABLED];
        SaveSettings(&settings);
    }
    return true;
}

// Returns 1 (on), 0 (off), or -1 (not our command, or no toggle).
static int GetToggleState(int command)
{
    if (FindAction(command) == ACTION_ENABLE)
        return settings.values[SETTING_ENABLED];
    return -1;
}

// --- Plugin lifecycle -------------------------------------------------------

static void UnregisterActions()
{
    for (int i = 0; i < ACTION_COUNT; i++)
    {
        if (commandIds[i] != 0)
            plugin_register("-custom_action", &actions[i]);
        commandIds[i] = 0;
    }
}

// Called on load.
void Register()
{
    for (int i = 0; i < ACTION_COUNT; i++)
    {
        commandIds[i] = plugin_register("custom_action", &actions[i]);
        if (commandIds[i] == 0)
        {
            ShowConsoleMsg(DISPLAY_NAME " is not loaded: another copy of it is already loaded.\n");
            UnregisterActions();
            return;
        }
    }
    LoadSettings(&settings);
    plugin_register("toggleaction", (void*)GetToggleState);
    plugin_register("hookcommand2", (void*)OnAction);
}

// Called on unload.
void Unregister()
{
    if (commandIds[0] == 0)
        return;
    plugin_register("-hookcommand2", (void*)OnAction);
    plugin_register("-toggleaction", (void*)GetToggleState);
    UnregisterActions();
}

} // namespace reaklik
