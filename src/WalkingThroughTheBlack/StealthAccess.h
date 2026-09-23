// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>
class Character;

namespace StealthAccess
{
    void Capture(Character* subject);
    void Invalidate(Character* subject);
    bool Detection(Character* subject, int& state);
    std::string Directions(Character* subject);
    std::string Light(Character* subject);
    bool Loading();
    void Reset();
    void BeginLoad();
    void EndLoad();
}
