#include "fake_mouse.h"

#include "mouse.h"

#include <realtime_check.h>

FakeMouse fakeMouse;

void ResetFakeMouse()
{
    fakeMouse = FakeMouse();
}

namespace reaklik
{

const char* GetMouseProblem()
{
    return fakeMouse.problem;
}

void SetMouseButton(int button, bool isDown)
{
    ALLOW_BLOCKING_HERE(); // only a fake
    static const char* const names[] = {"left", "middle", "right"};
    fakeMouse.buttonEvents += std::string(names[button]) + (isDown ? " down, " : " up, ");
}

void SendWheel(int vertical, int horizontal)
{
    fakeMouse.wheelVertical += vertical;
    fakeMouse.wheelHorizontal += horizontal;
}

void GetPointer(int* x, int* y)
{
    *x = fakeMouse.x;
    *y = fakeMouse.y;
}

void SetPointer(int x, int y)
{
    if (fakeMouse.isPointerStuck)
    {
        return;
    }
    fakeMouse.x = x;
    fakeMouse.y = y;
}

void UpdateDrag()
{
}

bool IsAnyKeyDown()
{
    return fakeMouse.isAnyKeyDown;
}

void CloseMouse()
{
}

} // namespace reaklik
