// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// The persistent world cursor. It owns neither a modal session nor the game
// pause. It moves and speaks only in response to an explicit world command.
// Windows suspend pending reads without losing the cursor position.
namespace Explorer
{
    // Shared world-to-viewport projection [0,1], including the floating origin.
    bool ProjectWorld(float x, float y, float z, float& screenX, float& screenY);
    // outsideView is true only for a finite point outside the camera frustum.
    bool ProjectWorld(float x, float y, float z, float& screenX, float& screenY,
        bool& outsideView, std::string& failure);
    // False for an unrelated key. The cursor follows the actual camera centre;
    // an arrow ends native tracking. Never starts a mode or changes pause.
    bool HandleKey(int keyCode, bool shift, bool control, bool alt);
    // Physical key-down observer for the configurable double-Z gesture.
    // Other non-modifier keys and unavailable world input cancel the first tap.
    void ObserveWorldPress(int keyCode, bool shift, bool control, bool alt,
                           bool worldAvailable);
    void CancelLocationTap();

    // The last cursor reading's objects. Cycling selects a retained identity;
    // Enter/repeat then belong to it until another world cursor takes focus.
    bool HandleItemKey(int keyCode, bool shift, bool control, bool alt);
    void ReleaseItemFocus();

    // Finish only a reading requested by a key (including bounded ray retries).
    // Silently synchronises coordinates with the camera while available.
    // No pointer writes, camera movement or speech while idle or suspended.
    void Tick(bool available);
    void Suspend();

    // A new campaign forgets the coordinates without touching the camera,
    // gameplay controls or another window's pause ownership.
    void Reset();
}
