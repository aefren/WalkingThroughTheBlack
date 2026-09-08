// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class hand;

namespace TargetInfo
{
    // Read only: never selects the target in Kenshi or opens its inventory.
    // Alt+A lends its existing modal session; world targets take their own.
    void Open(const hand& target, bool borrowed = false);
    bool IsOpen();
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
}
