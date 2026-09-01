// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// Where the mod attaches itself to Kenshi.
//
// One rule, and it comes from the people who wrote the SDK: hooks go through
// KenshiLib::AddHook and nothing else. Not MinHook, not Detours, not a hand
// written trampoline. KenshiLib's hook system is built so that several plugins
// can hook the same function without overwriting each other's prologue, and a
// player running RE_Kenshi is running other plugins.
//
// The other rule is ours, and it is what keeps this file short: hook the funnel,
// not the screen. Kenshi has 52 screens; it has one place where a screen is
// built. Every screen the mod learns to read should cost a few lines here and
// the rest in Cursor and Widgets.
namespace Hooks
{
    // Installs everything. Returns false only when the title-screen hook failed,
    // which the caller needs to know: without that hook the mod cannot announce
    // itself at the right moment and has to fall back to a timer. Later-screen
    // hook failures are logged separately; running the timer again would only
    // duplicate a greeting whose deterministic path is already alive.
    //
    // Never throws. A failed hook is logged and the game runs unmodified.
    bool Install();
}
