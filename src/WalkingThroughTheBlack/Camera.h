// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// The camera as an instrument, and not as scenery.
//
// This is not a convenience layer over a view a blind player does not use. The
// camera is already a parameter of everything the mod says, and until now it
// was one nobody could read or set:
//
//   * Every clock position the mod speaks is measured from the camera's
//     heading -- Navigation::ReadView takes it from getFacingDirection, and
//     both the sonar and the explorer answer with it. "Three o'clock" meant
//     whatever the camera happened to be pointing at, which was whatever the
//     last thing to move it left behind.
//   * The explorer names what is at its cursor by firing the game's own
//     picking ray from the camera THROUGH the cursor. So the camera decides
//     the occlusion (the ray stops at the first solid thing), the accuracy
//     (a grazing ray turns one pixel of aim into many metres of error) and
//     whether the point is on screen at all.
//
// So the camera is not a view here. It is the coordinate system, and it had no
// keys.
//
// Two decisions worth keeping in mind while reading the code:
//
// Heading snaps to the eight compass points, one wind per press. Not because
// coarse is easier, but because the mod reads the keyboard on key-down edges
// with no auto-repeat, so a fine step would cost twenty presses for a half
// turn -- and, more importantly, because a heading that always sits ON a wind
// is a heading Bearings can name exactly. The clock stops being measured from
// an arbitrary inherited angle. A sighted player would call that a regression;
// here it is the whole point. Shift gives a fine step for the rare case.
//
// Nothing is ever announced from what was asked for; only from what was
// measured afterwards. Kenshi clamps its own pitch and may refuse a zoom, and
// an elevation spoken from the request rather than the result would be the
// Camp-Bed-over-empty-ground lie in a new place.
namespace Camera
{
    // One key press, with the modifiers that were down when it arrived.
    // Returns false for keys this module does not own, so everything else
    // still falls through to whatever owns them.
    //
    // What should be SAID goes out through `spoken` instead of being spoken
    // here, because the caller knows something this module does not: with the
    // world explorer open, the camera line has to become the prefix of the
    // explorer's own re-reading of the cursor. Two separate utterances would
    // mean the second interrupts the first, and the one that survives would
    // be the one the player did not press a key for.
    // `spoken` comes back EMPTY when the answer is not knowable yet, which is
    // the normal case for two of the three axes: the elevation runs across
    // frames and the zoom is eased by Kenshi, so both are still moving when
    // the press returns. Tick says those once they have settled. An empty
    // line is never a fault to announce.
    bool HandleKey(int keyCode, bool shift, bool control, bool alt,
                   std::string& spoken);

    // Drives the elevation towards where it was sent, one push per frame, and
    // speaks whatever the last press is still owed. Must be called every HUD
    // frame, beside the other modules' ticks.
    void Tick();

    // Heading, elevation and zoom in one sentence, every part of it measured.
    std::string Report();
}
