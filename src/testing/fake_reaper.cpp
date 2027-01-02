#include "fake_reaper.h"

#include "fake_mouse.h"

#include <string.h>

#include <gtest/gtest.h>
#include <reaper_plugin_functions.h>

FakeReaper fakeReaper;

static const char* FakeGetExtState(const char* section, const char* key)
{
    return fakeReaper.extState[std::string(section) + "/" + key].c_str();
}

static void FakeSetExtState(const char* section, const char* key, const char* value, bool persist)
{
    EXPECT_TRUE(persist) << key;
    fakeReaper.extState[std::string(section) + "/" + key] = value;
}

static HWND FakeGetMainHwnd()
{
    return nullptr;
}

static double Faketime_precise()
{
    return fakeReaper.time;
}

static void FakeRefreshToolbar2(int section, int command)
{
    EXPECT_EQ(section, 0);
    EXPECT_NE(command, 0);
    fakeReaper.toolbarRefreshCount++;
}

static int
FakeMIDI_GetRecentInputEvent(int index, char* buffer, int* size, int* time, int* device, double* position, int* loops)
{
    const std::vector<FakeMidiEvent>& events = fakeReaper.midiEvents;
    if (index >= (int)events.size())
    {
        return 0;
    }
    int event = (int)events.size() - 1 - index;
    memcpy(buffer, events[event].bytes, 3);
    *size = 3;
    *time = -(int)((fakeReaper.time - events[event].time) * 48000.);
    *device = events[event].device;
    *position = -1.;
    *loops = 0;
    return 0x40000001 + event;
}

static UINT_PTR WINAPI FakeSetTimer(HWND, UINT_PTR, UINT, TIMERPROC callback)
{
    EXPECT_EQ(fakeReaper.tickCallback, nullptr) << "The timer is already running.";
    fakeReaper.tickCallback = (void*)callback;
    return 1;
}

static BOOL WINAPI FakeKillTimer(HWND, UINT_PTR)
{
    EXPECT_NE(fakeReaper.tickCallback, nullptr) << "The timer isn't running.";
    fakeReaper.tickCallback = nullptr;
    return TRUE;
}

#ifdef _WIN32
// Calls to a DLL go through these pointers. The linker takes them from here instead of from user32.lib.
extern "C"
{
void* __imp_SetTimer = (void*)FakeSetTimer;
void* __imp_KillTimer = (void*)FakeKillTimer;
}
#endif

static const std::vector<FakeFunction> FAKE_FUNCTIONS = {
    FAKE(GetExtState),
    FAKE(GetMainHwnd),
    FAKE(SetExtState),
    FAKE(MIDI_GetRecentInputEvent),
    FAKE(RefreshToolbar2),
    FAKE(time_precise),
};

void ResetFakeReaper()
{
    fakeReaper = FakeReaper();
    ResetFakeHost(FAKE_FUNCTIONS);
    ResetFakeMouse();
#ifndef _WIN32
    SetTimer = FakeSetTimer; // SWELL's functions are pointers, which REAPER sets
    KillTimer = FakeKillTimer;
#endif
}

int GetFakeToggleState(int command)
{
    typedef int (*ToggleFunction)(int);
    ToggleFunction getToggleState = (ToggleFunction)FindFakeRegistration("toggleaction");
    return getToggleState ? getToggleState(command) : -1;
}

static void SendFakeKeyMessage(int key, UINT messageType)
{
    accelerator_register_t* accelerator = (accelerator_register_t*)FindFakeRegistration("accelerator");
    ASSERT_NE(accelerator, nullptr);
    MSG message = {};
    message.message = messageType;
    message.wParam = key;
    EXPECT_EQ(accelerator->translateAccel(&message, accelerator), 0) << "REAPER doesn't get the key.";
}

void PressFakeKey(int key, int command)
{
    fakeMouse.isAnyKeyDown = true;
    SendFakeKeyMessage(key, WM_KEYDOWN);
    RunFakeAction(command, 63);
}

void ReleaseFakeKey(int key)
{
    fakeMouse.isAnyKeyDown = false;
    SendFakeKeyMessage(key, WM_KEYUP);
}

void SendFakeMidi(int device, int status, int number, int value, int command)
{
    FakeMidiEvent event = {};
    event.device = device;
    event.time = fakeReaper.time;
    event.bytes[0] = status;
    event.bytes[1] = number;
    event.bytes[2] = value;
    fakeReaper.midiEvents.push_back(event);
    fakeReaper.time += 0.01;
    int type = status & 0xf0;
    if (type == 0xb0 || (type == 0x90 && value > 0))
    {
        RunFakeAction(command, value);
    }
}

void RunFakeTick()
{
    fakeReaper.time += 0.015;
    if (fakeReaper.tickCallback)
    {
        ((TIMERPROC)fakeReaper.tickCallback)(nullptr, WM_TIMER, 1, 0);
    }
}
