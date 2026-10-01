// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>

namespace Notices
{
    // Producers may run on game worker threads. Copy text only; audio and
    // navigation are delivered by Tick on the UI thread.
    void Record(const std::string& message, bool interrupt, const char* source);
    void Tick();
    bool IsOpen();
    void Open();
    void HandleKey(int keyCode, bool shift, bool control, bool alt);
    void Reset(const char* reason);
}
