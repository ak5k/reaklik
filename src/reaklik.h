#pragma once

#include "config.h"

#include <WDL/wdltypes.h>
//
#include <reaper_plugin.h>

#define STRINGIZE_ARGUMENT(x) #x
#define STRINGIZE(x)          STRINGIZE_ARGUMENT(x)

#define DISPLAY_NAME "ReaKlik"

// The name of an action in REAPER's shortcuts and scripts
#define ACTION_ID(name) STRINGIZE(PROJECT_VENDOR) "_" STRINGIZE(PROJECT_NAME) "_" name

namespace reaklik
{

extern REAPER_PLUGIN_HINSTANCE hInstance; // used for dialogs

void Register();
void Unregister();

} // namespace reaklik
