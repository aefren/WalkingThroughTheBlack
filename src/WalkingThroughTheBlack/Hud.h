// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class MainBarGUI;

// Phase 2's non-navigable HUD reader.
//
// The HUD is queried, never focused. Register removes the explicitly reserved
// keys from Kenshi's in-memory command map; Update watches raw OIS state and
// reads the captions that MainBarGUI has just refreshed on the UI thread.
namespace Hud
{
    void Register(MainBarGUI* mainbar);
    void Update(MainBarGUI* mainbar);
}
