#pragma once

#include <testing/fake_plugin_host.h>

#include <map>
#include <string>
#include <vector>

struct FakeMidiEvent
{
    int device;
    double time;
    unsigned char bytes[3];
};

// Models what the comments of the REAPER SDK say. Add the API functions that your plug-in uses to the list in
// fake_reaper.cpp. A call that breaks a rule of the SDK fails the test.
struct FakeReaper
{
    double time = 100.; // of time_precise, in seconds
    std::vector<FakeMidiEvent> midiEvents;
    void* tickCallback = nullptr; // of SetTimer
    int toolbarRefreshCount = 0;
    std::map<std::string, std::string> extState; // by "section/key"
};

extern FakeReaper fakeReaper;

void ResetFakeReaper();

// The state that the plug-in reports for this action, as in "toggleaction"
int GetFakeToggleState(int command);

// What the user does

// As measured in REAPER 7.86: the key watch sees a key before its action runs, and holding the key repeats both. A MIDI
// message runs the action only when its value isn't the end of a note.
void PressFakeKey(int key, int command);
void ReleaseFakeKey(int key);
void SendFakeMidi(int device, int status, int number, int value, int command);

// Lets the timer of SetTimer run once, if there is one.
void RunFakeTick();
