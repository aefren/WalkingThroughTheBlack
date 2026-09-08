// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "GameplayInput.h"
#include "Game.h"
#include "Log.h"

namespace
{
    unsigned g_owners = 0;
    bool g_savedEnabled = true;

    const char* Name(GameplayInput::Owner owner)
    {
        return owner == GameplayInput::Screen ? "screen" : "list";
    }
}

namespace GameplayInput
{
    bool HeldBy(Owner owner)
    {
        return (g_owners & static_cast<unsigned>(owner)) != 0;
    }

    void Hold(Owner owner)
    {
        if (::key == NULL) return;
        const bool alreadyHeld = HeldBy(owner);
        if (g_owners == 0) g_savedEnabled = ::key->controlEnabled;
        g_owners |= static_cast<unsigned>(owner);
        ::key->controlEnabled = false;
        if (!alreadyHeld)
            Log::Write(std::string("Gameplay input: held by ") + Name(owner) +
                "; original " + (g_savedEnabled ? "enabled." : "disabled."));
    }

    void Release(Owner owner)
    {
        if (!HeldBy(owner)) return;
        g_owners &= ~static_cast<unsigned>(owner);
        if (::key != NULL)
        {
            if (g_owners != 0) ::key->controlEnabled = false;
            else if (!::key->controlEnabled) ::key->controlEnabled = g_savedEnabled;
        }
        Log::Write(std::string("Gameplay input: released by ") + Name(owner) +
            (g_owners != 0 ? "; another owner still holds input." :
             (::key == NULL ? "; input unavailable." :
              (::key->controlEnabled ? "; restored enabled." : "; restored disabled."))));
    }
}
