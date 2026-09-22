// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <vector>
#include <cstddef>

// Greedy set cover over fixed discs centred on input points. Input order
// breaks ties (the caller sorts by distance and then stable identity).
// Centres remain candidates even after being covered by an earlier disc;
// only uncovered MEMBERS count towards a candidate's score.
namespace HostileGroups
{
    struct Point
    {
        double x, z;
        int floor;
        // Existing callers without a floor retain the horizontal-only cover.
        Point(double px, double pz, int pfloor = 0) : x(px), z(pz), floor(pfloor) {}
    };
    struct Group
    {
        size_t centre;
        std::vector<size_t> members;
        explicit Group(size_t index) : centre(index) {}
    };
    inline std::vector<Group> Cover(const std::vector<Point>& points, double radius)
    {
        const size_t count = points.size();
        std::vector<std::vector<size_t> > neighbours(count);
        std::vector<size_t> remaining(count, 0);
        std::vector<bool> assigned(count, false);
        for (size_t i = 0; i < count; ++i)
            for (size_t j = i; j < count; ++j)
            {
                const double dx = points[i].x - points[j].x;
                const double dz = points[i].z - points[j].z;
                if (points[i].floor == points[j].floor && dx * dx + dz * dz <= radius * radius)
                {
                    neighbours[i].push_back(j);
                    ++remaining[i];
                    if (i != j) { neighbours[j].push_back(i); ++remaining[j]; }
                }
            }
        std::vector<Group> result;
        for (;;)
        {
            size_t best = count;
            for (size_t i = 0; i < count; ++i)
                if (remaining[i] != 0 && (best == count || remaining[i] > remaining[best]))
                    best = i;
            if (best == count) break;
            Group group(best);
            for (size_t j = 0; j < neighbours[best].size(); ++j)
            {
                const size_t member = neighbours[best][j];
                if (assigned[member]) continue;
                assigned[member] = true;
                group.members.push_back(member);
                for (size_t k = 0; k < neighbours[member].size(); ++k)
                    --remaining[neighbours[member][k]];
            }
            result.push_back(group);
        }
        return result;
    }
}
