// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

class MainBarGUI;

namespace Environment
{
    // Called on the HUD/UI thread. These events deliberately bypass Journal.
    void Tick(MainBarGUI* mainbar, bool canSpeak);
    std::string WeatherText();
    void Suspend();
    void Reset(const char* reason);
    void BeginLoad(const char* reason = "before load");
    void EndLoad();
}
