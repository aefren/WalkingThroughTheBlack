// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
//
// The plugin's entry point, and for now its only behaviour: say the mod's name
// and version once, out loud.
//
// That one sentence proved the entire chain in P0-3 -- Ogre loads RE_Kenshi,
// RE_Kenshi finds our DLL under mods\, the DLL runs, Tolk loads in-process and
// the screen reader speaks -- and it stays, because announcing the version is
// how a blind player knows the mod loaded and which build they are reporting a
// fault against.
//
// What P0-4 added underneath it: the announcement no longer talks to Tolk. It
// goes through the two-channel speech layer like everything that comes after
// it will, and its words come from L10n rather than from this file.
//
// What Phase 1 changed: the announcement is no longer this file's job at all.
// It belongs to the moment the title screen appears, and that moment is now
// something we can be told about instead of guessing at -- see Hooks. The timed
// version below survives as the fallback for the one case that would otherwise
// leave a blind player with no way to tell a broken install from a mute one:
// the hook failing to install.
//
// RE_Kenshi's entire contract with a plugin (see its Plugins.cpp) is:
//
//     HMODULE plugin = LoadLibraryW(path);
//     FARPROC start  = GetProcAddress(plugin, "?startPlugin@@YAXXZ");
//     start();
//
// No C++ type crosses that boundary. What does cross one now is everything
// behind Hooks: KenshiLib, MyGUI, Kenshi's own structures. That is what makes
// the v100 toolset mandatory from here on, and why the .vcxproj defaults to it.

#include "Version.h"
#include "Config.h"
#include "Hooks.h"
#include "L10n.h"
#include "Log.h"
#include "Paths.h"
#include "Speech.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <process.h>
#include <string>

namespace
{
    // Announced from a worker thread, not from startPlugin directly.
    //
    // RE_Kenshi calls us from Plugins::Postload, which walks ou->activeMods, so
    // by then the launcher is done with. Measured: load, Tolk init and NVDA
    // detection all inside 100 ms, and the reader is at that moment busy saying
    // the game window's title. The very first test launch spoke into exactly
    // that gap and was not heard, even though Tolk_Output had returned true --
    // and it had been queued rather than interrupting, so the reader dropped it
    // when the window announcement took over. Waiting is what fixed it.
    //
    // This ran unconditionally until Phase 1, and it now runs only when the
    // TitleScreen hook could not be installed. Keeping it is not nostalgia: a
    // player who hears nothing has no way of telling "the mod did not load"
    // from "the mod loaded and the voice is broken", and that distinction is
    // the whole reason the greeting exists. If the deterministic path is gone,
    // the guessed one is better than silence.
    unsigned __stdcall AnnounceWhenReady(void*)
    {
        Sleep(Config::AnnounceDelayMs());

        // Queued, not Interrupt: whatever the reader is saying when the game
        // window comes up belongs to the player, and cutting the player off to
        // introduce ourselves is bad manners in any application.
        Speech::Say(L10n::Format("plugin.loaded", WTTB_NAME, WTTB_VERSION),
                    Speech::Queued, "startup");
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

    // Order matters and it is not arbitrary: the log first so that everything
    // after it can be diagnosed, then the config because L10n and Speech both
    // read values from it, then the language, then the voice.
    Log::Init(folder);
    Log::Write(std::string(WTTB_NAME) + " " + WTTB_VERSION + " loaded.");

    // The log line above goes out FIRST and unconditionally. When nothing is
    // heard it is the only evidence available, and it is what tells apart "the
    // DLL never loaded" from "the DLL loaded but the voice failed".
    Config::Init(folder);
    L10n::Init(folder, Config::Language());

    if (!Speech::Init(folder))
    {
        return;
    }

    // With the hooks in, everything the player hears is driven by the game:
    // the greeting when the title screen is built, the screen when it appears,
    // the ground position whenever the world cursor moves. Nothing is on a
    // timer any more.
    if (Hooks::Install())
    {
        return;
    }

    Log::Write("No hooks; falling back to the timed announcement.");

    // _beginthreadex rather than CreateThread: this thread uses the CRT, so it
    // needs its own CRT state.
    const uintptr_t thread = _beginthreadex(NULL, 0, &AnnounceWhenReady, NULL, 0, NULL);
    if (thread == 0)
    {
        // Announcing right here instead is worse only in theory: it lands in the
        // gap described above and may go unheard, but it costs nothing and the
        // log records which path was taken.
        Log::Write("Could not start the announce thread; announcing immediately instead.");
        Speech::Say(L10n::Format("plugin.loaded", WTTB_NAME, WTTB_VERSION),
                    Speech::Queued, "startup-fallback");
    }
    else
    {
        CloseHandle(reinterpret_cast<HANDLE>(thread));
    }
}
