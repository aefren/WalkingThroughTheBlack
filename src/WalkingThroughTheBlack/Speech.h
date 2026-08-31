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
//
// Two more rules, and they are what P0-4 exists to install:
//
//   * Two channels, never one. Treating every utterance the same way was the
//     worst bug in Fear & Hunger 1: either the cursor stuttered through stale
//     announcements, or a death was cut off mid-word by a cursor move.
//   * De-duplication lives HERE, not in the hooks. Two independent hooks
//     describing the same event in the same frame is the normal case, and no
//     hook can know what the other one just said.
//
// Nothing here blocks the caller. Say() cleans, de-duplicates and queues, then
// returns; a private thread does the talking. Hooks run on Kenshi's own threads
// and must never wait on a screen reader.
namespace Speech
{
    enum Channel
    {
        // The last one wins. For focus, cursor movement and anything that
        // describes where the player IS: by the time the third widget has been
        // reached, what the first one said is not just stale, it is in the way.
        // An interrupt empties our queue AND the reader's.
        Interrupt,

        // Nothing is dropped. For things that HAPPENED: damage taken, a limb
        // lost, an item picked up. The player may be moving the cursor while
        // their character bleeds out, and the bleeding is not less important
        // than the cursor -- it just waits its turn.
        Queued
    };

    // Starts the speech thread; that thread loads Tolk and detects the reader.
    // Returns false only if the thread could not be started, which is the one
    // case where speech is impossible. Whether a voice was actually found goes
    // to the log a moment later -- callers do not wait for it, they just talk.
    bool Init(const std::wstring& folder);

    // Queues one line. Returns whether it was accepted: false means empty after
    // cleanup, a duplicate inside the de-duplication window, or no voice at all.
    //
    // `tag` names the call site in the log. It is not decoration: the log is
    // the only evidence available when a blind player reports silence, and the
    // standing rule of this project is that every trip into the voice layer
    // records what came back.
    bool Say(const std::string& text, Channel channel, const char* tag);

    // Name of the detected screen reader, or empty when none was found or the
    // speech thread has not got that far yet.
    std::wstring ScreenReader();

    // Stops the thread, discards anything still queued and unloads Tolk. Must
    // NOT be called from DllMain: it waits on a thread, and waiting on a thread
    // under the loader lock is a deadlock.
    void Shutdown();
}
