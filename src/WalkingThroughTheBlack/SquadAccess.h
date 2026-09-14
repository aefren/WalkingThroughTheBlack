// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class SquadManagementScreen;
namespace SquadAccess
{
    bool IsOpen();
    void Open(bool embedded = false, bool returnToTabs = false);
    bool IsEditing();
    void Tick(bool eligible);
    void HandleKey(int code, bool shift, bool control, bool alt);
    // Observe native world shortcuts; never send or consume a game command.
    bool ObserveWorldKey(int code, bool shift, bool control, bool alt);
    void WorldTick(bool eligible);
    void Reset();
    void BeginLoad();
    void EndLoad();
    // Revalidate our pending native confirmation immediately before its callback.
    bool AllowDismiss(SquadManagementScreen* screen, int result);
}
