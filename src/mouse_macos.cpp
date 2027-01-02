#ifdef __APPLE__

#include "mouse.h"

#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>

#include <dlfcn.h>
#include <math.h>

#include <realtime_check.h>

namespace reaklik
{

// Pixels that macOS scrolls for one step of a wheel. SWELL and most programs count 10 pixels as a line.
#define PIXELS_PER_WHEEL_STEP 30.

#define KEY_CODE_COUNT 128

// macOS counts the clicks of a double click only for real mice. These are the limits for our own clicks.
#define DOUBLE_CLICK_SECONDS 0.5
#define DOUBLE_CLICK_PIXELS  4.

struct MouseState
{
    bool isDown[MOUSE_BUTTON_COUNT];
    CGPoint lastPoint;
    int lastButton;
    int clickCount;
    CGPoint clickPoint;
    CFAbsoluteTime clickTime;
    double verticalRemainder; // pixels
    double horizontalRemainder;
};

static MouseState mouse = {};

static CGPoint GetPoint()
{
    ALLOW_BLOCKING_HERE(); // macOS wants an object for this
    CGEventRef event = CGEventCreate(nullptr);
    CGPoint point = CGEventGetLocation(event);
    CFRelease(event);
    return point;
}

// Calls a function that macOS has only since 10.15. Before, the permission for Accessibility includes this one.
static bool HasPermission(const char* functionName, bool isAsking)
{
    ALLOW_BLOCKING_HERE(); // macOS wants an object for this
    bool (*function)() = (bool (*)())dlsym(RTLD_DEFAULT, functionName);
    if (function)
    {
        return function();
    }
    // Since macOS 10.9. Before, there is no permission for a single app.
    Boolean (*isProcessTrusted)(CFDictionaryRef) =
        (Boolean (*)(CFDictionaryRef))dlsym(RTLD_DEFAULT, "AXIsProcessTrustedWithOptions");
    const void** promptOption = (const void**)dlsym(RTLD_DEFAULT, "kAXTrustedCheckOptionPrompt");
    if (!isProcessTrusted || !promptOption)
    {
        return true;
    }
    const void* values[] = {isAsking ? kCFBooleanTrue : kCFBooleanFalse};
    CFDictionaryRef options = CFDictionaryCreate(
        nullptr,
        promptOption,
        values,
        1,
        &kCFTypeDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks
    );
    bool isTrusted = isProcessTrusted(options);
    CFRelease(options);
    return isTrusted;
}

const char* GetMouseProblem()
{
    if (HasPermission("CGPreflightPostEventAccess", false))
    {
        return nullptr;
    }
    HasPermission("CGRequestPostEventAccess", true); // shows the system's own question the first time
    return "ReaKlik needs your permission to click and scroll: turn on REAPER in System Settings > Privacy & Security "
           "> "
           "Accessibility, then restart REAPER.\n";
}

static void PostMouse(CGEventType type, int button, CGPoint point)
{
    ALLOW_BLOCKING_HERE(); // macOS wants an object for this
    static const CGMouseButton buttonCodes[] = {kCGMouseButtonLeft, kCGMouseButtonCenter, kCGMouseButtonRight};
    CGEventRef event = CGEventCreateMouseEvent(nullptr, type, point, buttonCodes[button]);
    if (!event)
    {
        return;
    }
    CGEventSetIntegerValueField(event, kCGMouseEventClickState, mouse.clickCount);
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
}

static void CountClick(int button, CGPoint point)
{
    CFAbsoluteTime now = CFAbsoluteTimeGetCurrent();
    bool isNear = fabs(point.x - mouse.clickPoint.x) <= DOUBLE_CLICK_PIXELS
               && fabs(point.y - mouse.clickPoint.y) <= DOUBLE_CLICK_PIXELS;
    bool isNext = button == mouse.lastButton && isNear && now - mouse.clickTime < DOUBLE_CLICK_SECONDS;
    mouse.clickCount = isNext ? mouse.clickCount + 1 : 1;
    mouse.lastButton = button;
    mouse.clickPoint = point;
    mouse.clickTime = now;
}

void SetMouseButton(int button, bool isDown)
{
    static const CGEventType downTypes[] = {kCGEventLeftMouseDown, kCGEventOtherMouseDown, kCGEventRightMouseDown};
    static const CGEventType upTypes[] = {kCGEventLeftMouseUp, kCGEventOtherMouseUp, kCGEventRightMouseUp};
    CGPoint point = GetPoint();
    if (isDown)
    {
        CountClick(button, point);
    }
    mouse.isDown[button] = isDown;
    mouse.lastPoint = point;
    PostMouse(isDown ? downTypes[button] : upTypes[button], button, point);
}

static int TakeWholePixels(double* pixels)
{
    int whole = (int)*pixels;
    *pixels -= whole;
    return whole;
}

void SendWheel(int vertical, int horizontal)
{
    ALLOW_BLOCKING_HERE(); // macOS wants an object for this
    mouse.verticalRemainder += vertical * PIXELS_PER_WHEEL_STEP / 120.;
    mouse.horizontalRemainder -= horizontal * PIXELS_PER_WHEEL_STEP / 120.; // positive is left in macOS
    int verticalPixels = TakeWholePixels(&mouse.verticalRemainder);
    int horizontalPixels = TakeWholePixels(&mouse.horizontalRemainder);
    if (verticalPixels == 0 && horizontalPixels == 0)
    {
        return;
    }
    CGEventRef event =
        CGEventCreateScrollWheelEvent(nullptr, kCGScrollEventUnitPixel, 2, verticalPixels, horizontalPixels);
    if (!event)
    {
        return;
    }
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
}

void GetPointer(int* x, int* y)
{
    CGPoint point = GetPoint();
    *x = (int)floor(point.x);
    *y = (int)floor(point.y);
}

void SetPointer(int x, int y)
{
    CGWarpMouseCursorPosition(CGPointMake(x, y));
    CGAssociateMouseAndMouseCursorPosition(true); // otherwise macOS ignores the mouse for a moment after the warp
}

void UpdateDrag()
{
    static const CGEventType dragTypes[] = {
        kCGEventLeftMouseDragged,
        kCGEventOtherMouseDragged,
        kCGEventRightMouseDragged,
    };
    CGPoint point = GetPoint();
    if (CGPointEqualToPoint(point, mouse.lastPoint))
    {
        return;
    }
    mouse.lastPoint = point;
    for (int i = 0; i < MOUSE_BUTTON_COUNT; i++)
    {
        if (mouse.isDown[i])
        {
            PostMouse(dragTypes[i], i, point);
        }
    }
}

bool IsAnyKeyDown()
{
    for (int key = 0; key < KEY_CODE_COUNT; key++)
    {
        if (CGEventSourceKeyState(kCGEventSourceStateCombinedSessionState, (CGKeyCode)key))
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
