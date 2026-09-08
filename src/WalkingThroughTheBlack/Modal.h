// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// A temporary pause and input session for sonar, journal, inventory, character
// sheets and other lists. One owner at a time; closing restores the pause the
// player had before opening. The persistent world cursor never holds a session.
// Window-specific resources are released by their owner before Leave().
namespace Modal
{
    // Stops the world and takes gameplay input away from Kenshi, remembering
    // the pause and sharing GameplayInput's original input snapshot with the
    // dialog cursor, so overlapping windows cannot save each other's block.
    // Both are restored when their owners finish. `owner` is a
    // short name for the log and must outlive the session -- a literal.
    //
    // False means the session was not taken and nothing was changed: either
    // somebody else is holding it, or the world is not there to be paused. A
    // caller that gets false must not open.
    bool Enter(const char* owner);

    // Hands the world and the keyboard back.
    //
    // `closingKey` is the OIS scan code of the key that ended the session, or
    // 0 when nothing in particular did. A non-zero code holds gameplay input
    // off until that key comes back up, because Kenshi reads the keyboard on
    // its own account as well: otherwise the same press that closed the list
    // goes on to do whatever Kenshi does with it, behind a list that is no
    // longer there to explain it.
    void Leave(int closingKey);

    // Hands everything back at once, deferring nothing. For the catch blocks
    // and for Reset, where the question is not what the player pressed but
    // whether the world is as it was found.
    void Abandon();

    // The name Enter was given, or NULL when nobody holds the session.
    const char* Holder();

    // The deferred half of Leave: returns gameplay input once the key that
    // closed the list is up again. Called once per frame by the HUD, for
    // everyone, which is why the callers no longer need a Tick of their own.
    void Tick();
}
