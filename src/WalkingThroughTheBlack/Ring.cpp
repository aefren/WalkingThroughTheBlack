// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Ring.h"
#include "L10n.h"
#include "Text.h"

namespace Ring
{
    bool Move(Keys::Action action, std::size_t& index, std::size_t count)
    {
        if (action == Keys::First)
        {
            index = 0;
            return true;
        }
        if (action == Keys::Last)
        {
            index = count;
            return true;
        }
        if (action != Keys::Next && action != Keys::Previous)
        {
            return false;
        }

        // The span counts the guide, so it is one more than the rows. Stepped
        // in signed arithmetic and folded back: going up from the guide has to
        // land on the last row, and unsigned would have wrapped it to a number
        // the size of the machine instead.
        const int span = static_cast<int>(count) + 1;
        int next = static_cast<int>(index) + (action == Keys::Next ? 1 : -1);
        while (next < 0) next += span;
        while (next >= span) next -= span;
        index = static_cast<std::size_t>(next);
        return true;
    }

    std::string Position(std::size_t index, std::size_t count)
    {
        return L10n::Format("ui.position", Text::Number(index + 1),
                            Text::Number(count + 1));
    }
}
