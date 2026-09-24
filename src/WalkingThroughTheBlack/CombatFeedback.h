// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

class CharStats;
class Character;
class Damages;
class GunClass;
class Harpoon;
class RootObject;
namespace Ogre { class Vector3; }

namespace CombatFeedback
{
    void Toggle();
    void Tick();
    void Reset();
    void RangedShot(GunClass* gun, Character* shooter, RootObject* target,
                    const Ogre::Vector3& aimPosition);
    void Melee(CharStats* stats, int state, Character* target,
               const Damages& damage);
    void Ranged(Character* victim, RootObject* attacker, Harpoon* projectile,
                bool wound, const Damages& damage);
}
