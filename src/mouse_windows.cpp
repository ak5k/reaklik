#ifdef _WIN32

#include "mouse.h"

#include <windows.h>

// Windows has horizontal wheels since Vista, so the SDK for XP lacks this.
#ifndef MOUSEEVENTF_HWHEEL
#define MOUSEEVENTF_HWHEEL 0x01000
#endif

namespace reaklik
{

static void SendMouse(DWORD flags, int amount)
{
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags;
    input.mi.mouseData = (DWORD)amount;
    SendInput(1, &input, sizeof(input));
}

const char* GetMouseProblem()
{
    return nullptr;
}

void SetMouseButton(int button, bool isDown)
{
    // Windows swaps the buttons of left-handed users after SendInput.
    if (GetSystemMetrics(SM_SWAPBUTTON) && button != MOUSE_MIDDLE)
    {
        button = button == MOUSE_LEFT ? MOUSE_RIGHT : MOUSE_LEFT;
    }

    static const DWORD downFlags[] = {MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_RIGHTDOWN};
    static const DWORD upFlags[] = {MOUSEEVENTF_LEFTUP, MOUSEEVENTF_MIDDLEUP, MOUSEEVENTF_RIGHTUP};
    SendMouse(isDown ? downFlags[button] : upFlags[button], 0);
}

void SendWheel(int vertical, int horizontal)
{
    if (vertical != 0)
    {
        SendMouse(MOUSEEVENTF_WHEEL, vertical);
    }
    if (horizontal != 0)
    {
        SendMouse(MOUSEEVENTF_HWHEEL, horizontal);
    }
}

void GetPointer(int* x, int* y)
{
    POINT point = {0, 0};
    GetCursorPos(&point);
    *x = point.x;
    *y = point.y;
}

void SetPointer(int x, int y)
{
    SetCursorPos(x, y);
}

void UpdateDrag()
{
}

bool IsAnyKeyDown()
{
    for (int key = VK_BACK; key < 0xff; key++) // the codes before VK_BACK are mouse buttons
    {
        if (GetAsyncKeyState(key) & 0x8000)
        {
            return true;
        }
    }
    return false;
}

void CloseMouse()
{
}

} // namespace reaklik

#endif
