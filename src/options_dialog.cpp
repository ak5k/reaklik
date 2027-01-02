#include "options_dialog.h"

#include "reaklik.h"
#include "resource.h"

#ifdef _WIN32
#include <commctrl.h>
#endif
#include <reaper_plugin_functions.h>
#include <realtime_check.h>

namespace reaklik
{

struct OptionsDialog
{
    HWND window; // null while it is closed
    const Settings* settings;
    void (*changeSetting)(int setting, int value);
};

static OptionsDialog dialog = {nullptr, nullptr, nullptr};

struct CheckBox
{
    int control;
    int setting;
};

static const CheckBox CHECK_BOXES[] = {
    {          IDC_ENABLED,           SETTING_ENABLED},
    {         IDC_VERTICAL,          SETTING_VERTICAL},
    {       IDC_HORIZONTAL,        SETTING_HORIZONTAL},
    {  IDC_INVERT_VERTICAL,   SETTING_INVERT_VERTICAL},
    {IDC_INVERT_HORIZONTAL, SETTING_INVERT_HORIZONTAL},
};

static void ShowSpeed()
{
    SetDlgItemInt(dialog.window, IDC_SPEED_TEXT, dialog.settings->values[SETTING_SPEED], FALSE);
}

static INT_PTR CALLBACK OnDialogMessage(HWND window, UINT message, WPARAM wParam, LPARAM)
{
    switch (message)
    {
    case WM_INITDIALOG:
        dialog.window = window;
        SendDlgItemMessage(window, IDC_SPEED, TBM_SETRANGE, TRUE, MAKELPARAM(SPEED_MIN, SPEED_MAX));
        UpdateOptions();
        return 1;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDCANCEL)
        {
            DestroyWindow(window);
        }
        for (const CheckBox& box : CHECK_BOXES)
        {
            if (LOWORD(wParam) == box.control)
            {
                dialog.changeSetting(box.setting, IsDlgButtonChecked(window, box.control) ? 1 : 0);
            }
        }
        return 0;
    case WM_HSCROLL:
    {
        int speed = (int)SendDlgItemMessage(window, IDC_SPEED, TBM_GETPOS, 0, 0);
        if (speed != dialog.settings->values[SETTING_SPEED])
        {
            dialog.changeSetting(SETTING_SPEED, speed);
        }
        ShowSpeed();
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        dialog.window = nullptr;
        return 0;
    default:
        return 0;
    }
}

void ShowOptions(const Settings* settings, void (*changeSetting)(int setting, int value))
{
    dialog.settings = settings;
    dialog.changeSetting = changeSetting;
    if (!dialog.window)
    {
        ALLOW_BLOCKING_HERE(); // a window can't be made without
        CreateDialogParam(hInstance, MAKEINTRESOURCE(IDD_OPTIONS), GetMainHwnd(), OnDialogMessage, 0);
    }
    ShowWindow(dialog.window, SW_SHOW);
    SetForegroundWindow(dialog.window);
}

void UpdateOptions()
{
    if (!dialog.window)
    {
        return;
    }
    for (const CheckBox& box : CHECK_BOXES)
    {
        CheckDlgButton(dialog.window, box.control, dialog.settings->values[box.setting] ? BST_CHECKED : BST_UNCHECKED);
    }
    int speed = dialog.settings->values[SETTING_SPEED];
    if (SendDlgItemMessage(dialog.window, IDC_SPEED, TBM_GETPOS, 0, 0) != speed)
    {
        SendDlgItemMessage(dialog.window, IDC_SPEED, TBM_SETPOS, TRUE, speed);
    }
    ShowSpeed();
}

void CloseOptions()
{
    if (dialog.window)
    {
        DestroyWindow(dialog.window);
    }
}

} // namespace reaklik
