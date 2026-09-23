// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <float.h>

namespace StealthRules
{
    // The sun frame uses clamp(light, 0, 1). Thirds are our spoken summary,
    // not thresholds for detection, which remains entirely native.
    inline const char* LightKey(float value)
    {
        if (!_finite(value)) return "stealth.light_unknown";
        if (value < 1.0f / 3.0f) return "stealth.dark";
        if (value < 2.0f / 3.0f) return "stealth.dim";
        return "stealth.light";
    }
}
