// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include "Keys.h"

#include <cstddef>
#include <string>

// The cursor the mod's frozen lists are walked with.
//
// Every one of them has the same shape, and it is not the obvious one: slot
// zero is the GUIDE -- the line that counts the list and says what it is a
// list of -- and the rows come after it. So a list of three has four slots,
// the ends meet, and "one of four" is the guide rather than the first row.
// That off-by-one is the whole reason this is worth a file: it is written the
// same way in the sonar and in the message log, and each new list is another
// chance to get it wrong by one in a way that only sounds like a bug halfway
// down a list somebody is relying on.
namespace Ring
{
    // Applies one navigation key to `index`. True when the cursor moved and
    // the caller should say where it now is; false when the key meant nothing
    // to a list, which is the caller's cue to keep looking at it.
    //
    // Next and Previous wrap, because a list read by ear has no scrollbar to
    // show that its end has been reached and the player should not have to
    // count their way back. First goes to the guide, Last to the final row.
    bool Move(Keys::Action action, std::size_t& index, std::size_t count);

    // "two of four", counting the guide as one of them -- which it is, since
    // it is one of the things the arrows stop on.
    std::string Position(std::size_t index, std::size_t count);
}
