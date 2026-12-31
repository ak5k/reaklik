#pragma once

#include <string>

// Replaces mouse_*.cpp, so that the tests don't touch the real mouse.
struct FakeMouse
{
    std::string buttonEvents; // such as "left down, left up, "
    int wheelVertical;        // sums
    int wheelHorizontal;
    int x;
    int y;
    bool isAnyKeyDown;
    bool isPointerStuck; // the system doesn't let programs move the pointer
    const char* problem;
};

extern FakeMouse fakeMouse;

void ResetFakeMouse();
