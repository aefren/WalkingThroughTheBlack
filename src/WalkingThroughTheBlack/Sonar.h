// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// Phase 2's cursor over the world.
//
// Unlike the Phase 1 cursor this does not traverse MyGUI: nearby world objects
// are not widgets. Open takes one frozen snapshot around the selected player
// character; arrows move through that snapshot and Escape releases it.
namespace Sonar
{
    bool IsOpen();
    void Tick();
    void Open();
    void HandleKey(int keyCode);

    // Releases any pause/input ownership without speaking. Called when Kenshi
    // replaces the in-game HUD, including game load and return to title.
    void Reset();
}
