// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

namespace SettingsMenu
{
    bool IsOpen();
    void Open();
    void Tick();
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
}
