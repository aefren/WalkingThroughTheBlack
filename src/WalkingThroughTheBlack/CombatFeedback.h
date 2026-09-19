// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class CharStats;
class Character;
class Damages;

namespace CombatFeedback
{
    void Toggle();
    void Melee(CharStats* stats, int state, Character* target,
               const Damages& damage);
}
