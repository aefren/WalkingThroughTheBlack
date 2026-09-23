// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class MainBarGUI;

// Keyboard access to Kenshi's own selection-wide OrdersPanel controls.
// No borrowed widget or character pointers survive a call.
namespace Behaviour
{
    void CycleSpeed(MainBarGUI* mainbar, bool previous);
    void ToggleSneak(MainBarGUI* mainbar);
    void ReportSneakStatus();
    void ReportSneakLight();
    void Tick(bool canSpeak);
    void Open(MainBarGUI* mainbar);
    bool IsOpen();
    void HandleKey(MainBarGUI* mainbar, int code, bool shift, bool control, bool alt);
    void Reset();
}
