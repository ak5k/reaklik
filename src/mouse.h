#pragma once

namespace reaklik
{

enum MouseButton
{
    MOUSE_LEFT,
    MOUSE_MIDDLE,
    MOUSE_RIGHT,
    MOUSE_BUTTON_COUNT,
};

// The smallest wheel movement that the system can send, see WHEEL_STEP
#ifdef __linux__
#define WHEEL_GRANULARITY 120
#else
#define WHEEL_GRANULARITY 1
#endif

// These act like the real mouse: whatever is under the pointer gets the events. Positions are in the system's own
// screen coordinates, from the top left. Each system has its own mouse_*.cpp.

// Returns null when events can be sent, otherwise what the user has to do first.
const char* GetMouseProblem();

void SetMouseButton(int button, bool isDown);

// Positive is up and right.
void SendWheel(int vertical, int horizontal);

void GetPointer(int* x, int* y);
void SetPointer(int x, int y);

// Call regularly while a button is held, for systems that don't turn pointer movement into dragging by themselves.
void UpdateDrag();

// Whether any key of the keyboard is physically down
bool IsAnyKeyDown();

// Frees what the functions above opened.
void CloseMouse();

} // namespace reaklik
