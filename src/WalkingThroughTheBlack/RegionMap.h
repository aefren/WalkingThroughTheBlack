// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

namespace RegionMap
{
    struct Place
    {
        std::string biome, biomeId, region, regionId;
    };
    struct Neighbour
    {
        std::string name, id, direction;
        float x, z, distance;
        Neighbour() : x(0), z(0), distance(0) {}
    };
    // UI thread only. Owned text snapshots; no game pointers escape a query.
    Place Read(float x, float y, float z);
    bool Neighbours(float x, float z, Place& place,
                    std::vector<Neighbour>& rows, bool& partial);
    unsigned Generation();
    void BeginLoad();
    void EndLoad();
    void Reset();
}
