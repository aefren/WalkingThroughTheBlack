// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
namespace HostileWatcher
{
    void Tick(bool available);
    void Toggle();
    void Scan();
    // Drops live targets/audio, retaining the player's enabled preference.
    void Suspend();
    void Reset();
    void BeginLoad();
    void EndLoad();
}
