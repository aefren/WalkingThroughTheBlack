// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include "Bearings.h"

#include <string>

class Character;
class RootObject;
class Building;
class hand;

namespace Ogre
{
    class Vector3;
}

// The one route from a spoken destination to Kenshi's movement order.
// Sonar and Explorer must not disagree about camera directions, interiors,
// reachable points or what counts as arriving.
namespace Navigation
{
    // Reads the selected character's position and the CAMERA'S horizontal
    // facing. Explicit character-relative movement/placement reports use this;
    // sonar and radar perception use Listener::Read instead.
    bool ReadView(Character* character, Bearings::View& view);

    // Replaces point.y with the floor/terrain height Kenshi reports at x,z.
    bool PutOnFloor(Ogre::Vector3& point, int floor);

    // Send the current selection towards a named object or a bare point. Both
    // calls reject a destination with no path, provide Kenshi with the indoor
    // building, issue the order, speak it and start arrival/failure monitoring.
    bool OrderToTarget(Character* character, const hand& target,
                       const std::string& name);
    bool OrderToPoint(Character* character, const Ogre::Vector3& point,
                      int floor, const std::string& where);

    // Gives non-movement contextual orders the same indoor destination used by
    // movement.  Keeping UtilityT here avoids exposing its noisy SDK header.
    Building* IndoorsFor(Character* character, RootObject* target,
                         const Ogre::Vector3& point);

    // The accessible counterpart of Kenshi's stop-movement command.
    void StopSelected();

    // Called once per HUD frame, including while the explorer is closed.
    void Tick();
    void Reset();
    // Monitor a movement already dispatched by the native right-click path.
    // Never send a second order or treat approaching a workstation as arrival.
    void TrackNativeMove(Character* character, const Ogre::Vector3& point,
                         const std::string& name);
}
