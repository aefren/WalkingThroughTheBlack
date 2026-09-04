// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Bearings.h"
#include "Config.h"
#include "L10n.h"
#include "Text.h"

#include <cmath>

namespace
{
    const float kPi = 3.14159265358979323846f;
}

namespace Bearings
{
    View::View()
        : x(0.0f), z(0.0f), y(0.0f), facingX(0.0f), facingZ(1.0f),
          facingKnown(false), floor(0)
    {
    }

    unsigned Clock(const View& from, float targetX, float targetZ)
    {
        float fx = from.facingX;
        float fz = from.facingZ;
        float dx = targetX - from.x;
        float dz = targetZ - from.z;

        const float facingLength = std::sqrt(fx * fx + fz * fz);
        const float targetLength = std::sqrt(dx * dx + dz * dz);
        if (targetLength < 0.001f)
        {
            return 12;
        }
        if (facingLength < 0.001f)
        {
            fx = 0.0f;
            fz = 1.0f;
        }
        else
        {
            fx /= facingLength;
            fz /= facingLength;
        }
        dx /= targetLength;
        dz /= targetLength;

        const float angle = std::atan2(dx * fz - dz * fx, dx * fx + dz * fz);
        int step = static_cast<int>(std::floor(angle * 6.0f / kPi + 0.5f));
        while (step < 0) step += 12;
        while (step >= 12) step -= 12;
        return step == 0 ? 12u : static_cast<unsigned>(step);
    }

    const char* Compass(const View& from)
    {
        static const char* const kPoints[8] =
        {
            "compass.north",     "compass.northeast",
            "compass.east",      "compass.southeast",
            "compass.south",     "compass.southwest",
            "compass.west",      "compass.northwest"
        };

        float degrees = std::atan2(from.facingX, from.facingZ) * 180.0f / kPi +
                        static_cast<float>(Config::SonarNorthOffsetDegrees());
        while (degrees < 0.0f) degrees += 360.0f;
        while (degrees >= 360.0f) degrees -= 360.0f;

        int step = static_cast<int>(std::floor(degrees / 45.0f + 0.5f));
        while (step >= 8) step -= 8;
        return kPoints[step];
    }

    float Distance(float fromX, float fromZ, float toX, float toZ)
    {
        const float x = toX - fromX;
        const float z = toZ - fromZ;
        return std::sqrt(x * x + z * z);
    }

    unsigned Metres(float distance)
    {
        const float unitsPerMetre =
            static_cast<float>(Config::SonarUnitsPerMetre());
        return static_cast<unsigned>(
            std::floor(distance / unitsPerMetre + 0.5f));
    }

    float Units(unsigned metres)
    {
        return static_cast<float>(metres) *
               static_cast<float>(Config::SonarUnitsPerMetre());
    }

    std::string Floor(int floor, bool silentAtGround)
    {
        if (floor == 0)
        {
            return silentAtGround ? std::string()
                                  : L10n::T("sonar.floor_ground");
        }
        return floor > 0
            ? L10n::Format("sonar.floor",
                  Text::Number(static_cast<unsigned long long>(floor)))
            : L10n::Format("sonar.floor_below_ground",
                  Text::Number(static_cast<unsigned long long>(-floor)));
    }

    std::string Height(float units)
    {
        const float magnitude = units < 0.0f ? -units : units;
        const unsigned metres = Metres(magnitude);
        if (metres == 0)
        {
            return std::string();
        }
        const char* key = units > 0.0f
            ? (metres == 1 ? "sonar.height_above_one" : "sonar.height_above_many")
            : (metres == 1 ? "sonar.height_below_one" : "sonar.height_below_many");
        return L10n::Format(key,
            Text::Number(static_cast<unsigned long long>(metres)));
    }

    std::string Append(const std::string& first, const std::string& second)
    {
        if (first.empty()) return second;
        if (second.empty()) return first;
        return L10n::Format("sonar.append", first, second);
    }

    std::string Bearing(unsigned clock, unsigned metres, int floors)
    {
        std::string text =
            L10n::Format("sonar.clock", Text::Number(clock));

        // Under half a metre the rounding says "0 metres", which sounds like a
        // fault and is not one: it is somebody standing against you. Said in
        // words instead, because a distance of zero is not a distance.
        if (metres == 0)
        {
            text = Append(text, L10n::T("sonar.distance_none"));
        }
        else
        {
            text = Append(text, L10n::Format(metres == 1
                                             ? "sonar.distance_one"
                                             : "sonar.distance_many",
                                             Text::Number(metres)));
        }

        if (floors != 0)
        {
            // Said next to the distance because it qualifies it: without this,
            // the shortest row on a list can be the one that cannot be reached
            // by walking towards it.
            const int count = floors > 0 ? floors : -floors;
            const char* key = floors > 0
                ? (count == 1 ? "sonar.floors_up_one" : "sonar.floors_up_many")
                : (count == 1 ? "sonar.floors_down_one"
                              : "sonar.floors_down_many");
            text = Append(text, L10n::Format(key,
                Text::Number(static_cast<unsigned long long>(count))));
        }
        return text;
    }
}
