#pragma once

#include "settings.h"

namespace reaklik
{

// Opens the options window, or brings it to the front. changeSetting is called for each change that the user makes.
void ShowOptions(const Settings* settings, void (*changeSetting)(int setting, int value));

// Shows settings that changed elsewhere, if the window is open.
void UpdateOptions();

void CloseOptions();

} // namespace reaklik
