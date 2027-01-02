#ifdef __linux__

#include "mouse.h"

#include <realtime_check.h>
#include "scroll.h"

#include <dlfcn.h>
#include <stdlib.h>

namespace reaklik
{

// X11 is loaded when it is first used, so that building needs no X11 packages. REAPER runs in X11, or in XWayland.
typedef struct X11Display Display;
typedef unsigned long Window;

struct X11
{
    Display* display; // null until it is open
    Window root;
    bool isXWayland;
    Display* (*openDisplay)(const char* name);
    int (*closeDisplay)(Display* display);
    Window (*defaultRootWindow)(Display* display);
    int (*flush)(Display* display);
    int (*queryPointer)(
        Display* display,
        Window window,
        Window* root,
        Window* child,
        int* rootX,
        int* rootY,
        int* windowX,
        int* windowY,
        unsigned int* mask
    );
    int (*warpPointer)(
        Display* display,
        Window source,
        Window destination,
        int sourceX,
        int sourceY,
        unsigned int sourceWidth,
        unsigned int sourceHeight,
        int x,
        int y
    );
    int (*queryKeymap)(Display* display, char keys[32]);
    int (*queryExtension)(Display* display, const char* name, int* opcode, int* firstEvent, int* firstError);
    int (*fakeButtonEvent)(Display* display, unsigned int button, int isDown, unsigned long delay);
};

static X11 x11 = {};

struct X11Import
{
    void** function;
    const char* name;
};

static bool LoadFunctions(const char* libraryName, const X11Import* imports, int count)
{
    void* library = dlopen(libraryName, RTLD_NOW | RTLD_LOCAL);
    if (!library)
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        *imports[i].function = dlsym(library, imports[i].name);
        if (!*imports[i].function)
        {
            return false;
        }
    }
    return true;
}

static bool LoadX11()
{
    const X11Import imports[] = {
        {      (void**)&x11.openDisplay,       "XOpenDisplay"},
        {     (void**)&x11.closeDisplay,      "XCloseDisplay"},
        {(void**)&x11.defaultRootWindow, "XDefaultRootWindow"},
        {            (void**)&x11.flush,             "XFlush"},
        {     (void**)&x11.queryPointer,      "XQueryPointer"},
        {      (void**)&x11.warpPointer,       "XWarpPointer"},
        {      (void**)&x11.queryKeymap,       "XQueryKeymap"},
        {   (void**)&x11.queryExtension,    "XQueryExtension"},
    };
    const X11Import testImports[] = {
        {(void**)&x11.fakeButtonEvent, "XTestFakeButtonEvent"},
    };
    return LoadFunctions("libX11.so.6", imports, sizeof(imports) / sizeof(imports[0]))
        && LoadFunctions("libXtst.so.6", testImports, sizeof(testImports) / sizeof(testImports[0]));
}

// Old versions don't have the extension, and a sandbox can hide the variable.
static bool IsXWayland()
{
    int opcode = 0;
    int firstEvent = 0;
    int firstError = 0;
    const char* waylandDisplay = getenv("WAYLAND_DISPLAY"); // NOLINT(concurrency-mt-unsafe): only read, once
    return waylandDisplay || x11.queryExtension(x11.display, "XWAYLAND", &opcode, &firstEvent, &firstError);
}

const char* GetMouseProblem()
{
    if (x11.display)
    {
        return nullptr;
    }
    ALLOW_BLOCKING_HERE(); // the first click or scroll opens the display, since many users never need it
    if (!LoadX11())
    {
        return "ReaKlik needs the XTest library to click and scroll: install the package libxtst6 (Debian, Ubuntu), "
               "libXtst (Fedora) or libxtst (Arch).\n";
    }
    x11.display = x11.openDisplay(nullptr);
    if (!x11.display)
    {
        return "ReaKlik can't click and scroll: there is no connection to the X11 display.\n";
    }
    x11.root = x11.defaultRootWindow(x11.display);
    x11.isXWayland = IsXWayland();
    return nullptr;
}

static void SendButton(int button, bool isDown)
{
    x11.fakeButtonEvent(x11.display, button, isDown, 0);
    x11.flush(x11.display);
}

void SetMouseButton(int button, bool isDown)
{
    SendButton(button + 1, isDown); // X11 has the same order, from 1
}

static void SendWheelSteps(int button, int steps)
{
    for (int i = 0; i < steps; i++)
    {
        SendButton(button, true);
        SendButton(button, false);
    }
}

void SendWheel(int vertical, int horizontal)
{
    // The wheel is four more buttons in X11: up, down, left and right.
    SendWheelSteps(vertical > 0 ? 4 : 5, abs(vertical) / WHEEL_STEP);
    SendWheelSteps(horizontal < 0 ? 6 : 7, abs(horizontal) / WHEEL_STEP);
}

void GetPointer(int* x, int* y)
{
    Window root = 0;
    Window child = 0;
    int windowX = 0;
    int windowY = 0;
    unsigned int mask = 0;
    x11.queryPointer(x11.display, x11.root, &root, &child, x, y, &windowX, &windowY, &mask);
}

void SetPointer(int x, int y)
{
    // XWayland would report the new position until the mouse moves again, but leave the pointer where it is.
    if (x11.isXWayland)
    {
        return;
    }
    x11.warpPointer(x11.display, 0, x11.root, 0, 0, 0, 0, x, y);
    x11.flush(x11.display);
}

void UpdateDrag()
{
}

bool IsAnyKeyDown()
{
    char keys[32] = {0}; // one bit for each key
    x11.queryKeymap(x11.display, keys);
    for (char byte : keys)
    {
        if (byte)
        {
            return true;
        }
    }
    return false;
}

void CloseMouse()
{
    if (x11.display)
    {
        x11.closeDisplay(x11.display);
    }
    x11 = X11();
}

} // namespace reaklik

#endif
