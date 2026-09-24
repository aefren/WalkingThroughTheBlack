// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "CombatFeedback.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"

#include <kenshi/Damages.h>
#include <algorithm>
#include <deque>

namespace
{
    bool g_enabled = true;
    Character* g_pendingRangedVictim = NULL;
    DWORD g_lastTick = 0;

    struct PendingShot
    {
        Character* shooter;
        float remainingMs;
    };

    std::deque<PendingShot> g_shots;

    Character* Selected()
    {
        return ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->selectedCharacter.getCharacter() : NULL;
    }

    std::string Damage(const Damages& damage)
    {
        const double total = std::max(0.0, static_cast<double>(damage.total()));
        return Text::Decimal(total, 0);
    }

    void Say(const char* key, const Damages& damage, const char* tag)
    {
        Speech::Say(L10n::Format(key, Damage(damage)), Speech::Queued, tag);
    }

    float FlightMs(GunClass* gun, const Ogre::Vector3& aimPosition)
    {
        if (gun == NULL || gun->shotSpeed <= 0.0f) return 5000.0f;
        const float distance = (aimPosition - gun->getBarrelPos()).length();
        if (!_finite(distance)) return 5000.0f;
        return std::max(1000.0f, std::min(10000.0f,
            distance * 1000.0f / gun->shotSpeed + 1000.0f));
    }

    bool CompleteShot(RootObject* attacker)
    {
        for (std::deque<PendingShot>::iterator it = g_shots.begin();
             it != g_shots.end(); ++it)
        {
            if (static_cast<RootObject*>(it->shooter) == attacker)
            {
                g_shots.erase(it);
                return true;
            }
        }
        return false;
    }
}

namespace CombatFeedback
{
    void Toggle()
    {
        g_enabled = !g_enabled;
        Speech::Say(L10n::T(g_enabled ? "combat_feedback.on" : "combat_feedback.off"),
                    Speech::Interrupt, "combat_feedback.toggle");
        Log::Write(std::string("Combat feedback: ") + (g_enabled ? "on" : "off"));
        if (!g_enabled) g_shots.clear();
    }

    void Reset()
    {
        g_shots.clear();
        g_pendingRangedVictim = NULL;
        g_lastTick = 0;
    }

    void Tick()
    {
        const DWORD now = GetTickCount();
        if (g_lastTick == 0) { g_lastTick = now; return; }
        const DWORD elapsed = now - g_lastTick;
        g_lastTick = now;
        if (::ou == NULL || ::ou->isPaused()) return;

        const float speed = std::max(0.0f, ::ou->getFrameSpeedMultiplier());
        Character* selected = Selected();
        for (std::deque<PendingShot>::iterator it = g_shots.begin();
             it != g_shots.end();)
        {
            if (it->shooter != selected)
            {
                it = g_shots.erase(it);
                continue;
            }
            it->remainingMs -= static_cast<float>(elapsed) * speed;
            if (it->remainingMs > 0.0f) { ++it; continue; }

            Log::Write("Combat feedback: ranged miss");
            if (g_enabled)
                Speech::Say(L10n::T("combat_feedback.ranged_miss"),
                            Speech::Queued, "combat_feedback");
            it = g_shots.erase(it);
        }
    }

    void RangedShot(GunClass* gun, Character* shooter, RootObject*,
                    const Ogre::Vector3& aimPosition)
    {
        if (!g_enabled || gun == NULL || shooter == NULL || shooter != Selected()) return;
        PendingShot shot = { shooter, FlightMs(gun, aimPosition) };
        g_shots.push_back(shot);
        Log::Write("Combat feedback: ranged shot");
        Speech::Say(L10n::T("combat_feedback.ranged_shot"),
                    Speech::Queued, "combat_feedback");
    }

    void Melee(CharStats* stats, int state, Character* target,
               const Damages& damage)
    {
        const bool rangedTaken = stats != NULL && stats->me != NULL &&
            state == CharStats::WAS_HIT && stats->me == g_pendingRangedVictim;
        if (rangedTaken)
        {
            g_pendingRangedVictim = NULL;
        }

        if (!g_enabled || stats == NULL || stats->me == NULL ||
            stats->me != Selected())
        {
            return;
        }

        if (rangedTaken)
        {
            return;
        }

        const std::string amount = Damage(damage);
        Log::Write("Combat feedback: state " + Text::Signed(state) +
                   ", damage " + amount + (target != NULL ? ", target" : ", no target"));

        switch (state)
        {
        case CharStats::ATTACK_HIT:         Say("combat_feedback.dealt", damage, "combat_feedback"); break;
        case CharStats::WAS_HIT:            Say("combat_feedback.taken", damage, "combat_feedback"); break;
        case CharStats::ATTACK_MISSED:
        case CharStats::ATTACK_INTERRUPTED: Speech::Say(L10n::T("combat_feedback.miss"), Speech::Queued, "combat_feedback"); break;
        case CharStats::ATTACK_WAS_BLOCKED: Speech::Say(L10n::T("combat_feedback.blocked"), Speech::Queued, "combat_feedback"); break;
        case CharStats::BLOCKED_IT:         Speech::Say(L10n::T("combat_feedback.block"), Speech::Queued, "combat_feedback"); break;
        default: break;
        }
    }

    void Ranged(Character* victim, RootObject* attacker, Harpoon* projectile,
                bool wound, const Damages& damage)
    {
        if (projectile == NULL || !wound || victim == NULL)
        {
            return;
        }

        g_pendingRangedVictim = victim;
        CompleteShot(attacker);
        if (!g_enabled)
        {
            return;
        }

        Character* selected = Selected();
        if (selected != NULL && attacker == static_cast<RootObject*>(selected))
        {
            Log::Write("Combat feedback: ranged hit " + Damage(damage));
            Say("combat_feedback.ranged_dealt", damage, "combat_feedback");
        }
        if (victim == selected)
        {
            Log::Write("Combat feedback: ranged taken " + Damage(damage));
            Say("combat_feedback.ranged_taken", damage, "combat_feedback");
        }
    }
}
