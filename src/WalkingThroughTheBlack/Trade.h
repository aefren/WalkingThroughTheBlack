// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

namespace Trade
{
    // Discovers the existing paid session; never opens a shop remotely.
    void Tick(bool canQuery);
    bool IsOpen();
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
}
