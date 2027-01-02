#include "hold.h"

#include "mouse.h"

#include <string.h>

#include <WDL/wdltypes.h>
//
#include <reaper_plugin_functions.h>
#include <realtime_check.h>

namespace reaklik
{

#define KEY_COUNT 256

// The value of an action that a key, a toolbar button or a script runs
#define KEY_VALUE 63

// REAPER runs the action of a key right after the key watch has seen it.
#define KEY_TO_ACTION_SECONDS 0.05

// The longest delay before a held key repeats is 1 second in Windows. A key that comes later is a new press, whose
// release before it went to another program.
#define KEY_REPEAT_SECONDS 1.2

// An action runs within milliseconds of its MIDI message; this is 0.5 seconds at 48 kHz.
#define MIDI_MAX_AGE_SAMPLES 24000

struct KeyWatch
{
    bool isDown[KEY_COUNT];
    int pressCount; // without repeats
    int lastPress[KEY_COUNT];
    int lastKey;
    double lastTime;
    bool isRepeat; // of the last key
};

static KeyWatch keyWatch = {};

static bool IsModifier(int key)
{
    return key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || key == VK_LWIN;
}

static int WatchKey(MSG* message, accelerator_register_t*) REALTIME_CHECKED
{
    int key = (int)message->wParam;
    if (key <= 0 || key >= KEY_COUNT || IsModifier(key))
    {
        return 0;
    }

    if (message->message == WM_KEYDOWN || message->message == WM_SYSKEYDOWN)
    {
        double now = time_precise();
        keyWatch.isRepeat =
            keyWatch.isDown[key] && keyWatch.lastKey == key && now - keyWatch.lastTime < KEY_REPEAT_SECONDS;
        if (!keyWatch.isDown[key])
        {
            keyWatch.lastPress[key] = ++keyWatch.pressCount;
        }
        keyWatch.isDown[key] = true;
        keyWatch.lastKey = key;
        keyWatch.lastTime = now;
    }
    else if (message->message == WM_KEYUP || message->message == WM_SYSKEYUP)
    {
        keyWatch.isDown[key] = false;
    }
    return 0; // REAPER handles the key as usual
}

static accelerator_register_t accelerator = {WatchKey, true, nullptr};

void StartKeyWatch()
{
    keyWatch = KeyWatch();
    plugin_register("<accelerator", &accelerator); // < is before other plug-ins, which may keep a key to themselves
}

void StopKeyWatch()
{
    plugin_register("-accelerator", &accelerator);
}

static bool IsFromKey(int value)
{
    return value == KEY_VALUE && keyWatch.lastKey != 0 && time_precise() - keyWatch.lastTime < KEY_TO_ACTION_SECONDS;
}

bool IsKeyRepeat(int value)
{
    return IsFromKey(value) && keyWatch.isRepeat;
}

struct MidiEvent
{
    int sequence; // 0 when there is no event
    int device;
    int ageSamples;
    int status;
    int number;
    int value;
};

// Index 0 is the latest event.
static MidiEvent GetMidiEvent(int index)
{
    unsigned char bytes[256] = {0};
    int size = sizeof(bytes);
    int time = 0;
    int device = 0;
    double projectPosition = 0.;
    int loopCount = 0;
    int sequence = MIDI_GetRecentInputEvent(index, (char*)bytes, &size, &time, &device, &projectPosition, &loopCount);
    MidiEvent event = {sequence, device, -time, bytes[0], bytes[1], bytes[2]};
    return event;
}

static bool IsNoteOrController(const MidiEvent* event)
{
    int type = event->status & 0xf0;
    return type == 0x90 || type == 0xb0;
}

Hold FindHold(int value)
{
    Hold hold = {HOLD_NONE, 0, 0, 0, 0, 0};
    if (IsFromKey(value))
    {
        hold.source = HOLD_KEY;
        hold.key = keyWatch.lastKey;
        hold.sequence = keyWatch.lastPress[hold.key];
        return hold;
    }

    for (int i = 0;; i++)
    {
        MidiEvent event = GetMidiEvent(i);
        if (event.sequence == 0 || event.ageSamples > MIDI_MAX_AGE_SAMPLES)
        {
            return hold;
        }
        if (!IsNoteOrController(&event) || event.value != value)
        {
            continue;
        }
        hold.source = HOLD_MIDI;
        hold.device = event.device;
        hold.status = event.status;
        hold.number = event.number;
        hold.sequence = event.sequence;
        return hold;
    }
}

static bool IsMidiReleased(Hold* hold)
{
    int checkedSequence = hold->sequence;
    int noteOffStatus = 0x80 | (hold->status & 0x0f);
    bool isNote = (hold->status & 0xf0) == 0x90;
    for (int i = 0;; i++)
    {
        MidiEvent event = GetMidiEvent(i);
        if (event.sequence == 0 || event.sequence == checkedSequence)
        {
            return false;
        }
        if (i == 0)
        {
            hold->sequence = event.sequence;
        }
        if (event.device != hold->device || event.number != hold->number)
        {
            continue;
        }
        if (event.status == hold->status && event.value == 0)
        {
            return true;
        }
        if (isNote && event.status == noteOffStatus)
        {
            return true;
        }
    }
}

bool IsReleased(Hold* hold)
{
    switch (hold->source)
    {
    case HOLD_KEY:
        // A menu, a drag or another program can get the release instead of the key watch, so also ask the system.
        if (!IsAnyKeyDown())
        {
            memset(keyWatch.isDown, 0, sizeof(keyWatch.isDown));
        }
        return !keyWatch.isDown[hold->key] || keyWatch.lastPress[hold->key] != hold->sequence;
    case HOLD_MIDI:
        return IsMidiReleased(hold);
    default:
        return true;
    }
}

} // namespace reaklik
