// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include "SonarCategories.h"

// Spoken checkboxes controlling the detail of the next Alt+End view query.
// Preferences belong to the player and survive HUD/campaign resets.
namespace SonarSettings
{
    bool Detailed(SonarCategories::Filter category);
    bool DetailedTowns();
    bool IsOpen();
    void Open();
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
}
