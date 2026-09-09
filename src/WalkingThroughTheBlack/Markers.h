// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>
class hand;

namespace Markers
{
    bool IsOpen();
    // borrowed = the modal sonar keeps its existing pause/input session.
    void OpenTarget(const hand& target, const std::string& name, bool borrowed = false);
    void HandleKey(int code, bool shift, bool control, bool alt);
    bool HandleWorldKey(int code, bool shift, bool control, bool alt);
    void ReleaseFocus();
    void Tick(bool available);
    // A rebuilt HUD invalidates its menu, not the loaded world's favourites.
    void HudRebuilt();
    void Reset(const char* reason = "world state");

    // Called around the native save/load funnel, never writing game save files.
    void Load(const std::string& location, const std::string& name);
    void Saved(const std::string& location, const std::string& name);
}
