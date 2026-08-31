// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// The one place that talks to a screen reader.
//
// Hard rule, paid for in three previous mods: this layer NEVER throws and never
// takes the process down. We run inside kenshi_x64.exe, so a fault of ours is a
// game crash with the player's campaign unsaved. Every failure degrades to
// silence plus a line in the log.
namespace Speech
{
    // Loads Tolk from `folder` and connects to whatever reader is running.
    // Returns false if there will be no voice; the caller carries on regardless.
    bool Init(const std::wstring& folder);

    // Speaks one line. `interrupt` cuts off whatever is being said.
    //
    // Returns what Tolk reported, and logs it. That return value is the only
    // thing separating "Tolk refused to speak" from "Tolk spoke and something
    // swallowed it", and the first attempt at this went in without it -- which
    // cost a whole test launch.
    //
    // Note for later: this is NOT yet the two-channel model the other mods use
    // (interrupt for focus, FIFO queue for game events). One announcement does
    // not need it. It arrives in P0-4, before the first hook -- never after.
    bool Say(const std::string& text, bool interrupt = false, const char* tag = "");

    // Name of the detected screen reader, or empty if none.
    std::wstring ScreenReader();

    void Shutdown();
}
