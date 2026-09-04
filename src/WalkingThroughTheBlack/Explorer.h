// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Phase 2.3c: a cursor pushed across the world, with the camera on it.
//
// The sonar is a list ordered by distance, which is not a place to look. This
// is the "aim" link of the chain -- perceive, move, aim, interact -- and it
// answers a question the list cannot: what is over THERE, at a spot of the
// player's choosing, whether or not anything is standing on it.
//
// Three things it does that the list does not:
//
//   * It sends somebody to an exact piece of terrain. Nearby objects never
//     replace that destination: proximity is not focus, and the list already
//     supplies the safe path to named things.
//   * It says what the camera can see, which is what a sighted player is
//     looking at and the one thing the mod could never speak before.
//   * It says what is standing at that spot, by projecting the 3D point onto
//     the screen, putting Kenshi's own mouse pointer there, and firing the
//     game's own physics ray. The ray is what the game itself resolves a
//     click with, so height, collision and occlusion decide the answer -- and
//     the answer is only spoken when the ray lands ON the point it was aimed
//     at. Proximity is never used.
//
// That pointer move is not a side channel: measurement showed the ray does
// not follow the coordinate it is handed, only Kenshi's own live pointer, so
// moving that pointer is what naming an object actually rests on
// (explorer_mouse_pointer). It also buys one thing worth watching for later:
// the game fills its context menu and its order names only on the mouse path,
// so that is the road by which the two things the mod currently invents --
// which orders exist and what they are called -- would one day come from the
// game instead.
//
// The limit that cannot be programmed around, and it is why this complements
// the list rather than replacing it: a ray stops at the first solid thing, so
// anything behind a wall cannot be pointed at even when the sonar hears it
// perfectly.
namespace Explorer
{
    bool IsOpen();
    void Open();

    // Reads the cursor again and says it, behind `prefix`.
    //
    // This exists for the camera keys, and it is not a convenience. Turning
    // the camera changes what the ray can reach: what was hidden behind a wall
    // comes into the open, and what was named a moment ago disappears behind
    // one. Saying the heading and leaving the old reading standing would leave
    // the player holding an answer the camera has just invalidated. The camera
    // line arrives as the prefix rather than as its own utterance because two
    // utterances mean the second interrupts the first.
    void Refresh(const std::string& prefix);

    // One key press with the modifiers that were down when it arrived. Shift
    // is a long step rather than a different verb, so it is read here rather
    // than folded into the action.
    void HandleKey(int keyCode, bool shift, bool control, bool alt);

    // Keeps the pointer on the cursor while the explorer is open, reports the
    // native focus to the log and speech, and returns gameplay input once the
    // key that closed the explorer is up again.
    void Tick();

    // Drops the cursor and any camera, pause or input ownership without
    // speaking. Called when Kenshi replaces the in-game HUD.
    void Reset();
}
