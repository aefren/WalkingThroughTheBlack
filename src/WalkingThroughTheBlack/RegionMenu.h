// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

namespace RegionMenu
{
    void Open(float x, float z);
    bool IsOpen();
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Tick(bool eligible);
    void Reset();
}
