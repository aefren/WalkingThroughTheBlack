// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// The frozen world, held while the mod is reading something out.
//
// The sonar, the message log and the world explorer each open by stopping the
// game and taking the keyboard off it, and each closes by handing both back.
// That was written out three times, character for character, and the fourth
// and fifth copies were about to be the character sheet and the inventory.
// This is that code, once.
//
// It is one session, not one per caller, and that is the point rather than an
// economy. Those lists were already mutually exclusive -- the HUD hands a key
// press to the first one that is open and to nobody else, so a second could
// never be reached to be opened -- but nothing said so, and two owners of a
// pause is a bug that only shows up as a world that will not start again. Now
// the exclusion is a fact of the code: Enter refuses while somebody else
// holds the session, and the log says who.
//
// What lives here is exactly what every caller does identically. What does
// not is anything a particular list restores on its own -- the explorer's
// camera, the sonar's order menu -- because those are handed back BEFORE the
// world starts moving again, and only their owner knows they exist.
namespace Modal
{
    // Stops the world and takes gameplay input away from Kenshi, remembering
    // what both were so they can be put back exactly as found. `owner` is a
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
