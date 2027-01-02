#include <load_reaper_api.h>

#include "reaklik.h"

extern "C"
{
REAPER_PLUGIN_DLL_EXPORT int REAPER_PLUGIN_ENTRYPOINT(REAPER_PLUGIN_HINSTANCE instance, reaper_plugin_info_t* rec)
{
    if (!rec)
    {
        reaklik::Unregister();
        return 0;
    }

    // Stays loaded but idle when it can't start: REAPER 7.86 crashes on quit after an entry point returned 0.
    if (rec->caller_version == REAPER_PLUGIN_VERSION && LoadReaperApi(DISPLAY_NAME, rec->GetFunc))
    {
        reaklik::hInstance = instance;
        reaklik::Register();
    }
    return 1;
}
}

// The dialog resources for macOS and Linux
#ifndef _WIN32
#include <WDL/swell/swell-dlggen.h>
//
#include "resource.h"
// As the generated file has it, but in parentheses for clang-tidy
#define SWELL_DLG_FLAGS_AUTOGEN (SWELL_DLG_WS_FLIPPED | SWELL_DLG_WS_NOAUTOSIZE)
// WDL's macros leave out the last fields of each control.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include "res.rc_mac_dlg"
#pragma GCC diagnostic pop
#endif
