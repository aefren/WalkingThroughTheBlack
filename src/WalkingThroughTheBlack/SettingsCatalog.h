// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <cstddef>

namespace SettingsCatalog
{
    enum Kind { Boolean, Integer, Decimal, Text };
    enum Unit { Plain, Milliseconds, Seconds, Metres, Degrees, Percent, Hertz, Multiplier, Entries };

    struct Spec
    {
        const char* key;
        const char* category;
        Kind kind;
        Unit unit;
        double minimum;
        double maximum;
        double step;
        bool live;
    };

    const Spec* All(size_t& count);
}
