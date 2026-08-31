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

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <process.h>
#include <string>

namespace
{
    std::string Announcement()
    {
        return std::string(WTTB_NAME) + ", version " + WTTB_VERSION;
    }

    // Announced from a worker thread, not from startPlugin directly.
    //
    // RE_Kenshi calls us from Plugins::Postload, which walks ou->activeMods, so
    // by then the launcher is done with. Measured: load, Tolk init and NVDA
    // detection all inside 100 ms, and the reader is at that moment busy saying
    // the game window's title. The very first test launch spoke into exactly
    // that gap and was not heard, even though Tolk_Output had returned true.
    //
    // So: wait for the window announcement to finish, then say it once. Retries
    // exist only for the case where Tolk reports failure -- a working
    // announcement is never repeated, because being told the same thing three
    // times is its own accessibility problem.
    //
    // A thread rather than a hook on the title screen, because a hook means
    // KenshiLib and KenshiLib means the v100 toolset. Tolk is not MyGUI, so the
    // UI-thread rule does not apply to it.
    //
    // TODO(P0-3b): once v100 is available, hook the TitleScreen constructor the
    // way the Kill Button example does, and announce exactly when the main menu
    // appears. That is deterministic; this is an educated guess at a delay.
    unsigned __stdcall AnnounceWhenReady(void*)
    {
        static const DWORD delaysMs[] = { 3000, 5000, 10000 };
        static const char* const tags[] = { "t+3s", "retry+8s", "retry+18s" };

        for (int i = 0; i < 3; ++i)
        {
            Sleep(delaysMs[i]);
            if (Speech::Say(Announcement(), false, tags[i]))
            {
                return 0;
            }
        }
        Log::Write("Could not announce: Tolk refused every attempt.");
        return 0;
    }
}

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

    // _beginthreadex rather than CreateThread: the CRT is linked statically and
    // this thread writes to the log, so it needs its own CRT state.
    const uintptr_t thread = _beginthreadex(NULL, 0, &AnnounceWhenReady, NULL, 0, NULL);
    if (thread == 0)
    {
        // Falling back to announcing right here is worse than not announcing at
        // all only in theory: it lands in the gap described above and may go
        // unheard, but it costs nothing and the log records which path was used.
        Log::Write("Could not start the announce thread; announcing immediately instead.");
        // TODO(P0-4): the only spoken string allowed to live in code. It moves to
        // L10n, English by default, as soon as L10n exists. No others follow it.
        Speech::Say(Announcement(), false, "fallback");
    }
    else
    {
        CloseHandle(reinterpret_cast<HANDLE>(thread));
    }
}
