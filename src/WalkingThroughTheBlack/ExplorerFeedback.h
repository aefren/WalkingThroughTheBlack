// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <cstddef>

// The result of a point query, independent of the game and speech backend.
// Uncertainty is described on every request: submitting speech does not prove
// that the player heard it before their next key interrupted it.
namespace ExplorerFeedback
{
    enum FocusResult
    {
        FocusUnknown,
        FocusGround,
        FocusObject,
        FocusObscured,
        FocusOutsideView,
        FocusUnavailable,
        FocusSurfaceUnconfirmed,
        FocusFloorUnconfirmed,
        FocusDisabled
    };

    inline bool RetryFocus(FocusResult result)
    {
        return result != FocusGround && result != FocusObject &&
               result != FocusObscured && result != FocusDisabled;
    }

    inline const char* FocusName(FocusResult result)
    {
        switch (result)
        {
        case FocusGround: return "ground";
        case FocusObject: return "object";
        case FocusObscured: return "obscured";
        case FocusOutsideView: return "outside view";
        case FocusUnavailable: return "unavailable";
        case FocusSurfaceUnconfirmed: return "surface unconfirmed";
        case FocusFloorUnconfirmed: return "floor unconfirmed";
        case FocusDisabled: return "disabled";
        default: return "unknown";
        }
    }

    inline const char* FocusStatusKey(FocusResult result)
    {
        switch (result)
        {
        case FocusGround:
        case FocusObject: return NULL;
        case FocusObscured: return "explorer.obscured";
        case FocusOutsideView: return "explorer.outside_view";
        case FocusUnavailable: return "explorer.reading_unavailable";
        case FocusSurfaceUnconfirmed: return "explorer.surface_unconfirmed";
        case FocusFloorUnconfirmed: return "explorer.floor_unconfirmed";
        case FocusDisabled: return "explorer.reading_disabled";
        default: return "explorer.unknown";
        }
    }

    inline const char* FocusHelpKey(FocusResult result)
    {
        switch (result)
        {
        case FocusGround:
        case FocusObject: return NULL;
        case FocusObscured:
        case FocusOutsideView: return "explorer.help_camera";
        case FocusFloorUnconfirmed: return "explorer.help_floor";
        case FocusSurfaceUnconfirmed: return "explorer.help_surface";
        case FocusDisabled: return "explorer.help_disabled";
        default: return "explorer.help_repeat";
        }
    }
}
