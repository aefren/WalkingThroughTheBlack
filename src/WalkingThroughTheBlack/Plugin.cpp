// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
//
// P0-3, step A: say the mod's name and version out loud, and nothing else.
//
// One sentence is the whole deliverable, and it proves the entire chain in one
// go: Ogre loads RE_Kenshi, RE_Kenshi finds our DLL under mods\, the DLL runs,
// Tolk loads in-process, and the screen reader speaks. If it is heard, the mod
// needs no companion app and therefore no play.bat.
//
// This translation unit deliberately links NOTHING from KenshiLib. RE_Kenshi's
// entire contract with a plugin (see its Plugins.cpp) is:
//
//     HMODULE plugin = LoadLibraryW(path);
//     FARPROC start  = GetProcAddress(plugin, "?startPlugin@@YAXXZ");
//     start();
//
// No C++ type crosses that boundary, so the v100 toolset -- mandatory for
// linking KenshiLib.lib and the vc100 Boost libraries -- is not needed yet. It
// becomes mandatory the moment we touch hooks, MyGUI or game structures.

#include "Version.h"
#include "Log.h"
#include "Paths.h"
#include "Speech.h"

#include <string>

// Must NOT be extern "C": RE_Kenshi looks up the MSVC-mangled name
// "?startPlugin@@YAXXZ". That mangling for a global void(void) is identical
// across every MSVC version, which is why a v145 build satisfies a loader
// written for v100.
__declspec(dllexport) void startPlugin()
{
    const std::wstring folder = Paths::ModuleFolder();

    Log::Init(folder);
    Log::Write(std::string(WTTB_NAME) + " " + WTTB_VERSION + " loaded.");

    // The log line above goes out FIRST and unconditionally. When nothing is
    // heard it is the only evidence available, and it is what tells apart "the
    // DLL never loaded" from "the DLL loaded but the voice failed".
    if (!Speech::Init(folder))
    {
        return;
    }

    // TODO(P0-4): the only spoken string allowed to live in code. It moves to
    // L10n, English by default, as soon as L10n exists. No others follow it.
    Speech::Say(std::string(WTTB_NAME) + ", version " + WTTB_VERSION);
}
