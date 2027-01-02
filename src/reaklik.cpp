#include "reaklik.h"

#include "hold.h"
#include "mouse.h"
#include "options_dialog.h"
#include "scroll.h"
#include "settings.h"

#include <reaper_plugin_functions.h>
#include <realtime_check.h>

namespace reaklik
{

REAPER_PLUGIN_HINSTANCE hInstance = nullptr;

// --- Actions ----------------------------------------------------------------

enum Action
{
    ACTION_LEFT_CLICK, // the clicks are in the order of MouseButton
    ACTION_MIDDLE_CLICK,
    ACTION_RIGHT_CLICK,
    ACTION_SCROLL_HELD,
    ACTION_SCROLL_TOGGLE,
    ACTION_ENABLE, // the toggles are in the order of Setting
    ACTION_VERTICAL,
    ACTION_HORIZONTAL,
    ACTION_INVERT_VERTICAL,
    ACTION_INVERT_HORIZONTAL,
    ACTION_OPTIONS,
    ACTION_COUNT,
};

#define HELD_ACTION_COUNT (ACTION_SCROLL_HELD + 1) // the first actions last as long as their key or button is down

static custom_action_register_t actions[ACTION_COUNT] = {
    {0,          ACTION_ID("left_click"),                                       DISPLAY_NAME ": Left click", nullptr},
    {0,        ACTION_ID("middle_click"),                                     DISPLAY_NAME ": Middle click", nullptr},
    {0,         ACTION_ID("right_click"),                                      DISPLAY_NAME ": Right click", nullptr},
    {0,         ACTION_ID("scroll_held"), DISPLAY_NAME ": Scroll with mouse movement (while shortcut held)", nullptr},
    {0,       ACTION_ID("scroll_toggle"),                DISPLAY_NAME ": Toggle scroll with mouse movement", nullptr},
    {0,              ACTION_ID("enable"),                                   DISPLAY_NAME ": Toggle enabled", nullptr},
    {0,   ACTION_ID("scroll_vertically"),                        DISPLAY_NAME ": Toggle vertical scrolling", nullptr},
    {0, ACTION_ID("scroll_horizontally"),                      DISPLAY_NAME ": Toggle horizontal scrolling", nullptr},
    {0,     ACTION_ID("invert_vertical"),                 DISPLAY_NAME ": Toggle invert vertical scrolling", nullptr},
    {0,   ACTION_ID("invert_horizontal"),               DISPLAY_NAME ": Toggle invert horizontal scrolling", nullptr},
    {0,             ACTION_ID("options"),                                       DISPLAY_NAME ": Options...", nullptr},
};

static int commandIds[ACTION_COUNT] = {0}; // all 0 while the plug-in is idle

static int FindAction(int command)
{
    for (int i = 0; i < ACTION_COUNT; i++)
    {
        if (command != 0 && commandIds[i] == command)
        {
            return i;
        }
    }
    return -1;
}

// --- State ------------------------------------------------------------------

// REAPER's own timer runs about 30 times a second, which looks choppy.
#define TICK_MILLISECONDS 15

struct State
{
    Hold holds[HELD_ACTION_COUNT]; // HOLD_NONE when the action isn't held
    bool isScrollToggled;
    bool isPointerHeld;
    int pointerX; // where the pointer stays while scrolling
    int pointerY;
    int lastX;
    int lastY;
    ScrollRemainder remainder;
    UINT_PTR timer; // 0 when it isn't running
    bool hasShownProblem;
};

static State state = {};
static Settings settings = {};

// --- Clicking and scrolling -------------------------------------------------

static void UpdateScroll()
{
    bool isScrolling = state.isScrollToggled || state.holds[ACTION_SCROLL_HELD].source != HOLD_NONE;
    if (!isScrolling)
    {
        state.isPointerHeld = false;
        return;
    }

    if (!state.isPointerHeld)
    {
        state.isPointerHeld = true;
        state.remainder = {0., 0.};
        GetPointer(&state.pointerX, &state.pointerY);
        state.lastX = state.pointerX;
        state.lastY = state.pointerY;
        return;
    }

    int x = 0;
    int y = 0;
    GetPointer(&x, &y);
    int movementX = x - state.lastX;
    int movementY = y - state.lastY;
    if (movementX == 0 && movementY == 0)
    {
        return;
    }
    SetPointer(state.pointerX, state.pointerY);
    GetPointer(&state.lastX, &state.lastY); // not every system lets us move the pointer

    WheelMovement wheel = ComputeWheel(&settings, movementX, movementY, WHEEL_GRANULARITY, &state.remainder);
    if (wheel.vertical != 0 || wheel.horizontal != 0)
    {
        SendWheel(wheel.vertical, wheel.horizontal);
    }
}

static void EndHold(int action)
{
    if (state.holds[action].source == HOLD_NONE)
    {
        return;
    }
    state.holds[action].source = HOLD_NONE;
    if (action < MOUSE_BUTTON_COUNT)
    {
        SetMouseButton(action, false);
    }
}

static void EndReleasedHolds()
{
    for (int i = 0; i < HELD_ACTION_COUNT; i++)
    {
        if (state.holds[i].source != HOLD_NONE && IsReleased(&state.holds[i]))
        {
            EndHold(i);
        }
    }
}

static void UpdateTimer();

static void CALLBACK OnTick(HWND, UINT, UINT_PTR, DWORD) REALTIME_CHECKED
{
    EndReleasedHolds();
    for (int i = 0; i < MOUSE_BUTTON_COUNT; i++)
    {
        if (state.holds[i].source != HOLD_NONE)
        {
            UpdateDrag();
            break;
        }
    }
    UpdateScroll();
    UpdateTimer();
}

// The timer runs only while something is held or scrolling.
static void UpdateTimer()
{
    bool isNeeded = state.isScrollToggled;
    for (int i = 0; i < HELD_ACTION_COUNT; i++)
    {
        isNeeded = isNeeded || state.holds[i].source != HOLD_NONE;
    }

    if (isNeeded && state.timer == 0)
    {
        state.timer = SetTimer(nullptr, 0, TICK_MILLISECONDS, OnTick);
    }
    if (!isNeeded && state.timer != 0)
    {
        KillTimer(nullptr, state.timer);
        state.timer = 0;
    }
}

static void SetScrollToggled(bool isToggled)
{
    if (state.isScrollToggled == isToggled)
    {
        return;
    }
    state.isScrollToggled = isToggled;
    RefreshToolbar2(0, commandIds[ACTION_SCROLL_TOGGLE]);
}

static void StopEverything()
{
    for (int i = 0; i < HELD_ACTION_COUNT; i++)
    {
        EndHold(i);
    }
    SetScrollToggled(false);
    UpdateScroll();
    UpdateTimer();
}

static bool CanUseMouse()
{
    const char* problem = GetMouseProblem();
    if (problem && !state.hasShownProblem)
    {
        ShowConsoleMsg(problem);
    }
    state.hasShownProblem = problem != nullptr;
    return problem == nullptr;
}

static void RunHeldAction(int action, int value)
{
    EndReleasedHolds(); // a quick second press can come before the next tick
    if (state.holds[action].source != HOLD_NONE)
    {
        return;
    }
    Hold hold = FindHold(value);
    state.holds[action] = hold;
    if (action < MOUSE_BUTTON_COUNT)
    {
        SetMouseButton(action, true);
        if (hold.source == HOLD_NONE) // its release will never come
        {
            SetMouseButton(action, false);
        }
    }
}

static bool IsSettingAction(int action)
{
    return action >= ACTION_ENABLE && action <= ACTION_INVERT_HORIZONTAL;
}

static void ChangeSetting(int setting, int value)
{
    settings.values[setting] = value;
    SaveSetting(&settings, setting);
    int action = ACTION_ENABLE + setting;
    if (IsSettingAction(action))
    {
        RefreshToolbar2(0, commandIds[action]);
    }
    if (!settings.values[SETTING_ENABLED])
    {
        StopEverything();
    }
    UpdateOptions();
}

static void RunAction(int action, int value)
{
    if (IsSettingAction(action))
    {
        int setting = action - ACTION_ENABLE;
        ChangeSetting(setting, !settings.values[setting]);
        return;
    }
    if (action == ACTION_OPTIONS)
    {
        ShowOptions(&settings, ChangeSetting);
        return;
    }

    if (!settings.values[SETTING_ENABLED] || !CanUseMouse())
    {
        return;
    }
    if (action == ACTION_SCROLL_TOGGLE)
    {
        SetScrollToggled(!state.isScrollToggled);
    }
    if (action < HELD_ACTION_COUNT)
    {
        RunHeldAction(action, value);
    }
    UpdateScroll();
    UpdateTimer();
}

// --- REAPER callbacks -------------------------------------------------------

// Called when any action is triggered. Returns true if we handled it.
static bool OnAction(KbdSectionInfo*, int command, int value, int /*value2*/, int relativeMode, HWND) REALTIME_CHECKED
{
    int action = FindAction(command);
    if (action < 0)
    {
        return false;
    }

    // The value is 0 when a MIDI button is released, and relative for knobs and the mouse wheel.
    if (value != 0 && relativeMode == 0 && !IsKeyRepeat(value))
    {
        RunAction(action, value);
    }
    return true;
}

// Returns 1 (on), 0 (off), or -1 (not our command, or no toggle).
static int GetToggleState(int command) REALTIME_CHECKED
{
    int action = FindAction(command);
    if (action == ACTION_SCROLL_TOGGLE)
    {
        return state.isScrollToggled ? 1 : 0;
    }
    if (IsSettingAction(action))
    {
        return settings.values[action - ACTION_ENABLE];
    }
    return -1;
}

// --- Plugin lifecycle -------------------------------------------------------

static void UnregisterActions()
{
    for (int i = 0; i < ACTION_COUNT; i++)
    {
        if (commandIds[i] != 0)
        {
            plugin_register("-custom_action", &actions[i]);
        }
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
    state = State();
    LoadSettings(&settings);
    StartKeyWatch();
    plugin_register("toggleaction", (void*)GetToggleState);
    plugin_register("hookcommand2", (void*)OnAction);
}

// Called on unload.
void Unregister()
{
    if (commandIds[0] == 0)
    {
        return;
    }
    CloseOptions();
    StopEverything();
    plugin_register("-hookcommand2", (void*)OnAction);
    plugin_register("-toggleaction", (void*)GetToggleState);
    StopKeyWatch();
    UnregisterActions();
    CloseMouse();
}

} // namespace reaklik
