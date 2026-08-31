// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Our own log file, next to the DLL.
//
// The example plugins use KenshiLib's DebugLog, which would drag in
// KenshiLib.lib and with it the v100 toolset. This first plugin deliberately
// links nothing, so it keeps its own log -- and that log is not a lesser
// substitute: when the mod is silent it is the ONLY signal available, and it is
// what separates "the DLL never loaded" from "the DLL loaded but Tolk is mute".
// It is plain text, so it reads fine with a screen reader.
namespace Log
{
    // Safe to call more than once; later calls are ignored. Never throws.
    void Init(const std::wstring& folder);

    // Appends one timestamped line. Silently does nothing if Init failed.
    void Write(const std::string& line);
}
