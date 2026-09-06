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
}
