// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

namespace MapAccess
{
    void Open();
    void OpenResearch();
    void OpenSquads();
    bool IsOpen();
    bool IsEditing();
    void Tick(bool eligible);
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
    void BeginLoad();
    void EndLoad();
}
