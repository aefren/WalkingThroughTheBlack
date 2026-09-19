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

namespace
{
    bool g_enabled = true;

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
}

namespace CombatFeedback
{
    void Toggle()
    {
        g_enabled = !g_enabled;
        Speech::Say(L10n::T(g_enabled ? "combat_feedback.on" : "combat_feedback.off"),
                    Speech::Interrupt, "combat_feedback.toggle");
        Log::Write(std::string("Combat feedback: ") + (g_enabled ? "on" : "off"));
    }

    void Melee(CharStats* stats, int state, Character* target,
               const Damages& damage)
    {
        if (!g_enabled || stats == NULL || stats->me == NULL ||
            stats->me != Selected())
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
}
