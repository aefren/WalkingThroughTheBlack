// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <algorithm>
#include <map>
#include <vector>

// A copied regional grid. Values identify regions, not terrain biomes.
// Negative values are unavailable or unassigned. Only shared EDGES count:
// touching at a single corner does not establish a regional frontier.
namespace RegionTopology
{
    struct Border
    {
        double x, z, distanceSquared;
        Border() : x(0), z(0), distanceSquared(0) {}
    };

    inline std::map<int, Border> Adjacent(const std::vector<int>& cells,
        int width, int current, double origin, double step, double x, double z)
    {
        std::map<int, Border> result;
        if (width <= 0 || current < 0 || step <= 0 ||
            cells.size() != static_cast<size_t>(width) * width) return result;
        const int dx[] = { -1, 1, 0, 0 };
        const int dz[] = { 0, 0, -1, 1 };
        for (int ix = 0; ix < width; ++ix)
        for (int iz = 0; iz < width; ++iz)
        {
            if (cells[ix * width + iz] != current) continue;
            for (int side = 0; side < 4; ++side)
            {
                const int nx = ix + dx[side], nz = iz + dz[side];
                if (nx < 0 || nz < 0 || nx >= width || nz >= width) continue;
                const int other = cells[nx * width + nz];
                if (other < 0 || other == current) continue;
                const double left = origin + ix * step;
                const double bottom = origin + iz * step;
                Border border;
                // Nearest point on the shared segment, not the region's centre.
                border.x = dx[side] ? left + (dx[side] > 0 ? step : 0)
                    : (std::max)(left, (std::min)(left + step, x));
                border.z = dz[side] ? bottom + (dz[side] > 0 ? step : 0)
                    : (std::max)(bottom, (std::min)(bottom + step, z));
                const double bx = border.x - x, bz = border.z - z;
                border.distanceSquared = bx * bx + bz * bz;
                // Standing exactly on the boundary: point across it so that
                // the direction remains meaningful, while distance stays zero.
                if (border.distanceSquared == 0)
                {
                    border.x += dx[side];
                    border.z += dz[side];
                }
                std::map<int, Border>::iterator found = result.find(other);
                if (found == result.end() ||
                    border.distanceSquared < found->second.distanceSquared)
                    result[other] = border;
            }
        }
        return result;
    }
}
