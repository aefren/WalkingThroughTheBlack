// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Kenshi's own message log -- the DIALOGUE tab of the window M opens -- said
// out loud as it happens, and kept so it can be gone over afterwards.
//
// The whole tab has one funnel, ManagementScreen::addMessage, and everything
// that ever reaches that log passes through it with the speaker in the first
// parameter. Hooked there, the mod never has to open the window: a blind
// player hears a conversation, an arrival or a warning at the moment the game
// records it, which is the moment a sighted player would see it scroll past.
//
// Two things about that funnel decide the shape of this file.
//
//   * There is a shared_mutex next to the text box, which means the game
//     writes to that log from threads that are not the UI thread. So nothing
//     here touches MyGUI, and the only thing Record does with a line is clean
//     it, remember it and hand it to Speech, which queues and returns.
//   * The rendered history is a single EditBox, so re-reading it from the
//     screen is the long-text problem Phase 1 left open. This keeps its own
//     copy of what went past instead, which costs a few kilobytes and is
//     answerable from any thread.
namespace Journal
{
    // Prepares the lock. Called once, from the UI thread, before the hook that
    // feeds Record can possibly fire.
    void Init();

    // One line of Kenshi's log, from whatever thread the game wrote it on.
    // `color` is a MessageLogColor; the enum stays in the game's headers and
    // crosses this boundary as a number so nothing that only wants to say a
    // sentence has to include them.
    void Record(const std::string& owner, const std::string& message, int color);

    // The review list over what Record has remembered, newest first.
    bool IsOpen();
    void Open();
    void HandleKey(int keyCode, bool shift, bool control, bool alt);

    // Returns gameplay input once the key that closed the list is up again.
    void Tick();

    // Drops the history and any input ownership without speaking. Called when
    // Kenshi replaces the in-game HUD: a loaded game is a different campaign
    // and must not inherit the last one's conversations.
    void Reset();
}
