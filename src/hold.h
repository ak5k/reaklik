#pragma once

namespace reaklik
{

enum HoldSource
{
    HOLD_NONE, // nothing that can be released, such as a toolbar button or a script
    HOLD_KEY,
    HOLD_MIDI,
};

// What the user presses to run an action
struct Hold
{
    int source;
    int key;
    int device;
    int status;   // of the MIDI message
    int number;   // of the note or controller
    int sequence; // of the key press, or of the last MIDI event that was checked
};

// Follows the keyboard. REAPER doesn't tell an action when its key is released.
void StartKeyWatch();
void StopKeyWatch();

// Call these inside the action, with its value.
bool IsKeyRepeat(int value);
Hold FindHold(int value);

// Call it regularly while the hold lasts. It remembers which MIDI events it has seen.
bool IsReleased(Hold* hold);

} // namespace reaklik
