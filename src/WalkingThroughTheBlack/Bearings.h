// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// The words the mod uses to say WHERE something is.
//
// This was the sonar's private vocabulary until the world explorer needed the
// same one, and two copies of it would have been the worse outcome by far: a
// player learns "three o'clock, twelve metres, one floor up" once, and the two
// halves of Phase 2 -- the list of what is near you and the cursor you push
// across the world -- have to mean exactly the same thing by it. A clock that
// counted the other way round in one of them would not read as a difference of
// wording. It would read as the mod lying about one of them.
//
// Plain floats and not Ogre::Vector3 on purpose. Nothing that only wants to
// name a direction should have to include the game's headers, and the callers
// that do have them already hold a Vector3 they can take x and z from.
namespace Bearings
{
    // A place to measure from: where somebody stands, which way the camera is
    // facing and which floor the character is standing on.
    struct View
    {
        float x;
        float z;

        // Height. Nothing spoken uses it, and that is the point of writing it
        // down: distance here is measured flat, on x and z, so a row that says
        // "one metre" says the same for somebody standing beside you and for
        // somebody on the wall above your head. getFloor catches that only when
        // Kenshi considers the spot to be a storey of a building, which a wall
        // top, a walkway or a rooftop need not be. Keeping y on the viewpoint
        // is what lets the log say which of the two a puzzling row was.
        float y;
        float facingX;
        float facingZ;

        // A camera can lack a usable horizontal direction. Clock positions then
        // fall back to +Z, and whoever speaks the heading has to say it is
        // unavailable rather than claim north: every direction spoken from a
        // guessed heading is wrong in a way the player cannot detect.
        bool facingKnown;
        int floor;

        View();
    };

    // Which hour of the clock the target sits at, measured from the heading.
    // Twelve is straight ahead and three is a quarter turn to the right.
    unsigned Clock(const View& from, float targetX, float targetZ);

    // Ogre uses a right-handed world with +Y up. Screen right is forward
    // cross up: (-forwardZ, forwardX), NOT (forwardZ, -forwardX).
    // Shared by spoken bearings and cursor movement; preserves input length.
    void CameraRight(float forwardX, float forwardZ, float& rightX, float& rightZ);

    // Clockwise degrees from +Z, without the configurable north offset.
    // The camera controller and spoken compass must measure the same angle.
    float HeadingDegrees(float facingX, float facingZ);

    // Eight directions in the camera frame, as translation keys. No horizontal
    // direction for a target within half a metre; never guess an unknown heading.
    const char* RelativeDirection(const View& from, float targetX, float targetZ);

    // Which of the eight compass points the view is looking towards, as an
    // L10n key.
    //
    // +Z is the default north reference, so -X is east in Ogre's right-handed
    // world. The old +X-east convention mirrored the screen and was NOT
    // validated by agreement between arrows and clocks: both were reversed.
    // sonar_north_offset_degrees rotates the labels onto true north when that
    // reference can be confirmed; it cannot repair a reflected compass.
    const char* Compass(const View& from);

    float Distance(float fromX, float fromZ, float toX, float toZ);

    // World units to spoken metres and back. The ratio is a setting because it
    // is a reverse-engineered convention, not a fact.
    unsigned Metres(float distance);
    float Units(unsigned metres);

    // The floor something is ON, as opposed to the floors between you and it.
    //
    // Two different questions, and the list needs both. "One floor up" is the
    // instruction -- which way to walk -- and it is the only one of the two
    // that is any use when you do not know where you are standing. But it is
    // arithmetic the moment the player is not on the ground: from a second
    // storey, "one floor down" leaves them to work out that the thing is on
    // the first, once per row, out loud, while a list is being read to them.
    //
    // `silentAtGround` is what separates the two callers. Saying where the
    // PLAYER is stays quiet at ground level, because that is where they almost
    // always are and a word repeated on every reading stops being heard. A row
    // that has already said "two floors down" is in the opposite position: it
    // has committed to naming a destination, and going quiet on the one floor
    // that has a name of its own would leave the only unanswerable row in the
    // list.
    std::string Floor(int floor, bool silentAtGround);

    // How far above or below something sits, in spoken metres, or empty when
    // it is close enough to level to be worth no syllables.
    //
    // Distance is measured flat, on x and z, and that is the right measure for
    // walking. It is the wrong one for finding: somebody on a beam two metres
    // over your head is "one metre away" and reaching for them finds air. The
    // floor difference catches this only inside a building Kenshi considers to
    // have storeys, which a beam, a walkway, a wall top and a raised deck are
    // not -- a 4 September scan had three people seven metres up, all of them
    // filed as floor zero.
    std::string Height(float units);

    // "{0}. {1}", through L10n so a translator owns the joint.
    std::string Append(const std::string& first, const std::string& second);

    // The tail of a spoken row: clock position, distance, and the floors
    // between -- which is silent at zero, and is the difference between a
    // hostile three metres away and one three metres away upstairs.
    std::string Bearing(unsigned clock, unsigned metres, int floors);
}
