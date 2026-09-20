// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
namespace CombatWatcher
{
    void Tick(bool available);
    void Toggle();
    void ToggleFighting();
    // Casualties only: dead, dying or unconscious. Fighting characters use
    // the separate manual scan so the two reports never overlap.
    void Scan();
    void ScanFighting();
    // Drops live targets/audio, retaining the player's enabled preference.
    void Suspend();
    void Reset();
    void BeginLoad();
    void EndLoad();
}
