#include "fake_reaper.h"

#include "fake_mouse.h"

#include <string.h>

#include <gtest/gtest.h>
#include <reaper_plugin_functions.h>

FakeReaper fakeReaper;

static void FakeShowConsoleMsg(const char* message)
{
    if (message[0] == 0) // an empty text clears the console
    {
        fakeReaper.console.clear();
    }
    fakeReaper.console += message;
}

static int Fakeplugin_register(const char* name, void* pointer)
{
    bool isUnregistering = name[0] == '-';
    // < only puts it before others of its type.
    const char* type = isUnregistering || name[0] == '<' ? name + 1 : name;
    FakeRegistration registration = {type, pointer, "", 0};
    if (registration.type == "custom_action")
    {
        custom_action_register_t* action = (custom_action_register_t*)pointer;
        registration.pointer = nullptr;
        registration.idStr = action->idStr;
    }

    std::vector<FakeRegistration>& registrations = fakeReaper.registrations;
    int index = 0;
    while (index < (int)registrations.size()
           && (registrations[index].type != registration.type
               || registrations[index].pointer != registration.pointer
               || registrations[index].idStr != registration.idStr))
    {
        index++;
    }
    bool isRegistered = index < (int)registrations.size();

    if (isUnregistering)
    {
        if (!isRegistered)
        {
            ADD_FAILURE() << "There is nothing registered for " << type << " " << registration.idStr;
            return 0;
        }
        registrations.erase(registrations.begin() + index);
        return 1;
    }

    if (isRegistered)
    {
        if (registration.type != "custom_action") // another copy of the plug-in may have the same action
        {
            ADD_FAILURE() << type << " is already registered.";
        }
        return 0;
    }
    if (registration.type == "custom_action")
    {
        registration.commandId = fakeReaper.nextCommandId++;
    }
    registrations.push_back(registration);
    return registration.commandId ? registration.commandId : 1;
}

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

struct FakeFunction
{
    const char* name;
    void* pointer;
};

#define FAKE(name) {#name, (void*)Fake##name}

static const FakeFunction FAKE_FUNCTIONS[] = {
    FAKE(ShowConsoleMsg),
    FAKE(GetExtState),
    FAKE(GetMainHwnd),
    FAKE(SetExtState),
    FAKE(MIDI_GetRecentInputEvent),
    FAKE(RefreshToolbar2),
    FAKE(plugin_register),
    FAKE(time_precise),
};

static void* GetFakeFunction(const char* name)
{
    if (fakeReaper.missingFunctions.count(name))
    {
        return nullptr;
    }
    for (const FakeFunction& function : FAKE_FUNCTIONS)
    {
        if (strcmp(function.name, name) == 0)
        {
            return function.pointer;
        }
    }
    return FindFakeRegistration((std::string("API_") + name).c_str());
}

void ResetFakeReaper()
{
    fakeReaper = FakeReaper();
    ResetFakeMouse();
#ifndef _WIN32
    SetTimer = FakeSetTimer; // SWELL's functions are pointers, which REAPER sets
    KillTimer = FakeKillTimer;
#endif
}

int LoadFakePlugin()
{
    reaper_plugin_info_t info = {REAPER_PLUGIN_VERSION, nullptr, Fakeplugin_register, GetFakeFunction};
    return REAPER_PLUGIN_ENTRYPOINT(nullptr, &info);
}

void UnloadFakePlugin()
{
    REAPER_PLUGIN_ENTRYPOINT(nullptr, nullptr);
}

std::vector<std::string> GetFakeFunctionNames()
{
    std::vector<std::string> names;
    for (const FakeFunction& function : FAKE_FUNCTIONS)
    {
        names.push_back(function.name);
    }
    return names;
}

void* FindFakeRegistration(const char* type)
{
    for (const FakeRegistration& registration : fakeReaper.registrations)
    {
        if (registration.type == type)
        {
            return registration.pointer;
        }
    }
    return nullptr;
}

int FindFakeAction(const char* idStr)
{
    for (const FakeRegistration& registration : fakeReaper.registrations)
    {
        if (registration.type == "custom_action" && registration.idStr == idStr)
        {
            return registration.commandId;
        }
    }
    return 0;
}

int GetFakeToggleState(int command)
{
    typedef int (*ToggleFunction)(int);
    ToggleFunction getToggleState = (ToggleFunction)FindFakeRegistration("toggleaction");
    return getToggleState ? getToggleState(command) : -1;
}

bool RunFakeAction(int command, int value)
{
    typedef bool (*Hook)(KbdSectionInfo*, int, int, int, int, HWND);
    Hook hook = (Hook)FindFakeRegistration("hookcommand2");
    return hook && hook(nullptr, command, value, -1, 0, nullptr);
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
