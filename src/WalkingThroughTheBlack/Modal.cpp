// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Modal.h"
#include "Game.h"
#include "Log.h"

namespace
{
    const char* g_holder = NULL;

    // Taken only when the world was running, so a session opened inside a
    // pause the player asked for does not start it again on the way out.
    bool g_pausedByUs = false;

    bool g_savedControlEnabled = true;
    bool g_savedControlValid = false;

    bool g_restorePending = false;
    int g_restoreKey = 0;

    void RestoreControl()
    {
        if (g_savedControlValid && ::key != NULL)
        {
            ::key->controlEnabled = g_savedControlEnabled;
            g_savedControlValid = false;
        }
    }

    void RestorePause()
    {
        if (g_pausedByUs && ::ou != NULL)
        {
            ::ou->userPause(false);
        }
        g_pausedByUs = false;
    }
}

namespace Modal
{
    bool Enter(const char* owner)
    {
        if (::ou == NULL)
        {
            return false;
        }
        if (g_holder != NULL)
        {
            Log::Write(std::string("Modal: ") + (owner != NULL ? owner : "?") +
                       " asked for the world while " + g_holder +
                       " still holds it. Refused.");
            return false;
        }

        // A pending restore from the previous session is settled here rather
        // than left to race the new one: the key it was waiting on can no
        // longer mean what it meant, and two owners of controlEnabled would
        // put back a value that was already put back.
        RestoreControl();
        g_restorePending = false;
        g_restoreKey = 0;

        if (!::ou->isPaused())
        {
            ::ou->userPause(true);
            g_pausedByUs = true;
        }
        if (::key != NULL)
        {
            g_savedControlEnabled = ::key->controlEnabled;
            g_savedControlValid = true;
            ::key->controlEnabled = false;
        }
        g_holder = owner;
        return true;
    }

    void Leave(int closingKey)
    {
        if (g_holder == NULL)
        {
            return;
        }
        g_holder = NULL;
        RestorePause();
        if (closingKey != 0)
        {
            g_restoreKey = closingKey;
            g_restorePending = true;
        }
        else
        {
            RestoreControl();
        }
    }

    void Abandon()
    {
        g_holder = NULL;
        RestoreControl();
        RestorePause();
        g_restorePending = false;
        g_restoreKey = 0;
    }

    const char* Holder()
    {
        return g_holder;
    }

    void Tick()
    {
        try
        {
            if (!g_restorePending || ::key == NULL || ::key->keyboard == NULL)
            {
                return;
            }
            if (!::key->keyboard->isKeyDown(
                    static_cast<OIS::KeyCode>(g_restoreKey)))
            {
                RestoreControl();
                g_restorePending = false;
                g_restoreKey = 0;
            }
        }
        catch (...)
        {
            Log::Write("Modal: failed while restoring gameplay input.");
        }
    }
}
