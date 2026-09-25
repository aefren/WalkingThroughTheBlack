// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>

class RootObject;

namespace Descriptions
{
    // The game's item tooltip, or its authored description for world objects.
    // Empty means no description. No game object is retained.
    std::string Read(RootObject* object);

    // Opens a frozen, arrow-key navigable copy of the same tooltip. The guide
    // is followed by the authored description and then the native tooltip
    // rows. If another accessible list already owns Modal, this menu borrows
    // its pause and returns to it on Back; world objects acquire their own.
    // False means the object had no readable tooltip content.
    bool Open(RootObject* object);
    bool IsOpen();
    void HandleKey(int keyCode, bool shift, bool control, bool alt);
    void Tick(bool canQuery);
    void Reset();
}
