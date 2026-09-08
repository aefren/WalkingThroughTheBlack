// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// The dialog cursor and the paused lists can overlap while a closing key is
// still held. They must share ONE snapshot of native gameplay input: saving
// each other's temporary false value leaves the world disabled afterwards.
// All calls run on the UI thread. Owners keep their own key-release delays.
namespace GameplayInput
{
    enum Owner { Screen = 1, List = 2 };

    // Idempotent per owner. Only the first owner captures the original value.
    void Hold(Owner owner);
    // Only the last owner restores it. Does not undo a native window's enable.
    void Release(Owner owner);
    bool HeldBy(Owner owner);
}
