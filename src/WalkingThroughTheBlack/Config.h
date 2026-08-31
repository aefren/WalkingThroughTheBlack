// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Every tunable number in one place, readable from a plain text file next to
// the DLL: WalkingThroughTheBlack.cfg.
//
// The rule this exists to enforce, inherited from three previous mods: a
// constant a player might want to change is a constant that does NOT live in
// the code. Cadences, delays, ranges and volumes are personal -- what is
// comfortable for one screen-reader user is unbearable for another -- and
// nobody is going to rebuild a DLL to try 200 milliseconds instead of 150.
//
// Every value has a compiled-in default, so a missing or half-edited file is
// never a failure. Out-of-range numbers are clamped, not rejected.
namespace Config
{
    // Reads the file if it is there. Safe to call once; later calls are ignored.
    void Init(const std::wstring& folder);

    // Language for what the mod SAYS. English by default; see L10n.
    const std::string& Language();

    // How long after the plugin loads the startup announcement is spoken.
    // Kenshi's window is still being announced by the reader when we load, and
    // a line spoken into that gap is lost even though Tolk reports success.
    unsigned AnnounceDelayMs();

    // De-duplication window in the speech layer: identical text within it is
    // spoken once. Two independent hooks describing the same event in the same
    // frame is the normal case, not the exception.
    unsigned DedupeMs();

    // Safety valve on the queued channel. Not a design limit -- the FIFO drops
    // nothing under any sane load -- but an unbounded queue in a game that can
    // fire hundreds of events in a second is a mod that talks for two minutes
    // about what already happened.
    unsigned QueueMax();
}
