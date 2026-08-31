// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

namespace Paths
{
    // Absolute path of the folder this DLL was loaded from, with no trailing
    // separator; empty on failure.
    //
    // Everything this plugin opens -- its log, Tolk.dll, the NVDA client -- is
    // resolved from here and never from the working directory. The working
    // directory belongs to Kenshi, we do not control it, and RE_Kenshi loads us
    // by full path from inside the player's mods folder, wherever that is.
    std::wstring ModuleFolder();
}
