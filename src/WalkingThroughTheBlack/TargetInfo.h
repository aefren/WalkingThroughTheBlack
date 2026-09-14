// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class hand;

namespace TargetInfo
{
    // Native left-click selection, followed by a text snapshot of the target.
    // Alt+A lends its existing modal session; world targets take their own.
    void Open(const hand& target, bool borrowed = false);
    bool IsOpen();
    void Tick(bool canQuery);
    // Restore the native HUD to the controlled character without changing the
    // group that receives orders. UI thread only; never fabricates HUD owners.
    bool SelectPlayer();
    void BeginLoad();
    void EndLoad();
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
}
