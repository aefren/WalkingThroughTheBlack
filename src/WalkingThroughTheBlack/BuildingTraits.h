// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#pragma once

// These capability checks are templates so the boundary can be verified with
// harmless stand-ins. Production passes Kenshi's Building class.
namespace BuildingTraits
{
    template <typename BuildingType>
    bool IsWall(BuildingType* building)
    {
        return building != NULL && building->isAWall() != NULL;
    }

    template <typename BuildingType>
    bool IsNavigationStructure(BuildingType* building)
    {
        return building != NULL &&
            (building->doorStuff() != NULL || building->isDoor() ||
             building->isGate() != NULL || IsWall(building) ||
             building->isAWallRamp());
    }
}
