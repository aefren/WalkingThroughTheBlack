// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "TargetInfo.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "SonarCategories.h"
#include "Speech.h"
#include "Text.h"

#include <float.h>
#include <string>
#include <vector>

namespace
{
    // Text only after Open returns. The paused snapshot cannot outlive a
    // borrowed character/widget pointer, including during load or reset.
    std::vector<std::string> g_rows;
    std::string g_name;
    size_t g_index = 0;
    bool g_open = false;
    bool g_borrowed = false;

    void Say(const std::string& text)
    {
        Log::Write("TargetInfo: " + text);
        Speech::Say(text, Speech::Interrupt, "target-info");
    }

    std::string Number(float value)
    {
        return _finite(value) ? Text::Decimal(value, 0) : L10n::T("target.unknown");
    }

    std::string Health(float current, float maximum)
    {
        if (!_finite(current) || !_finite(maximum) || maximum <= 0.0f)
            return L10n::T("target.unknown");
        // Wounds may be negative. Do not turn them into unsigned values or
        // hide them behind zero; they determine whether somebody can wake up.
        return L10n::Format("target.health_value", Number(current), Number(maximum));
    }

    void Add(const std::string& label, const std::string& value)
    {
        g_rows.push_back(L10n::Format("sheet.row", label,
            value.empty() ? L10n::T("target.unknown") : value));
        Log::Write("TargetInfo: row " + Text::Number(g_rows.size()) + ": " + g_rows.back());
    }

    void Build(Character* character)
    {
        g_name = Text::Clean(character->getName());
        if (g_name.empty()) g_name = L10n::T("sonar.unnamed");
        CharStats* stats = character->getStats();
        const std::string unknown = L10n::T("target.unknown");
        const std::string faction = SonarCategories::CharacterFaction(character);
        g_name = L10n::Format("character.details",
            faction.empty() ? unknown : faction, g_name);
        // Additive combat modifiers, with the environment included. The
        // unarmed bonus is a different native calculation from weapon attack.
        Add(L10n::T("target.attack"), stats != NULL
            ? L10n::Format("target.combat_value", Number(stats->getMeleeAttack()),
                Text::Signed(stats->hasWeapon() ? stats->skillBonusAttack_melee(true)
                                               : stats->skillBonusAttack_unarmed(true))) : unknown);
        // The Defense field is melee blocking, as in the native HUD, not the
        // separate Dodge skill. Include the character's defensive mode.
        Add(L10n::T("target.defense"), stats != NULL
            ? L10n::Format("target.combat_value", Number(stats->getMeleeDefence_melee(true)),
                Text::Signed(stats->skillBonusDefence(true))) : unknown);
        Add(L10n::T("target.status"), SonarCategories::CharacterState(character));

        MedicalSystem* medical = character->getMedical();
        const float rating = medical != NULL ? medical->getOverallHealthRating() : -1.0f;
        Add(L10n::T("target.health"), medical != NULL && _finite(rating)
            ? L10n::Format("target.percent", Number(rating * 100.0f)) : unknown);
        if (medical != NULL)
        {
            Add(L10n::T("target.blood"), Health(medical->blood, medical->getMaxBlood()));
            // The native anatomy order, not a fixed human-only set of seven
            // parts. Animals, different races and replacement limbs retain
            // their own names and maximum health.
            const int count = medical->getPartCount();
            for (int i = 0; i < count; ++i)
            {
                MedicalSystem::HealthPartStatus* part =
                    medical->getPart(static_cast<unsigned __int64>(i));
                if (part == NULL)
                {
                    Add(L10n::Format("target.part", Text::Signed(i + 1)), unknown);
                    continue;
                }
                GameData* data = part->getData();
                const std::string name = data != NULL && !data->name.empty()
                    ? data->name : L10n::Format("target.part", Text::Signed(i + 1));
                const bool limb = part->whatAmI == MedicalSystem::HealthPartStatus::PART_ARM ||
                                  part->whatAmI == MedicalSystem::HealthPartStatus::PART_LEG;
                const LimbState state = limb ? part->getRobotLimbState() : LIMB_ORIGINAL;
                std::string value;
                if (state == LIMB_STUMP) value = L10n::T("target.missing");
                else if (state == LIMB_CRUSHED) value = L10n::T("target.crushed");
                else
                {
                    // getMedicalGUIData uses flesh - fleshStun for displayed
                    // HP. maxHealth() includes the native race/limb capacity.
                    value = Health(part->flesh - part->fleshStun, part->maxHealth());
                    if (state == LIMB_REPLACED)
                        value = L10n::Format("target.prosthetic", value);
                }
                Add(name, value);
                Log::Write("TargetInfo: anatomy " + Text::Signed(i) +
                    ", flesh=" + Text::Decimal(part->flesh, 3) +
                    ", stun=" + Text::Decimal(part->fleshStun, 3) +
                    ", max=" + Text::Decimal(part->maxHealth(), 3) + ".");
            }
        }
        Add(L10n::T("target.faction"), faction);
    }

    void Announce()
    {
        // No row counts or repeated instructions on each press.
        Say(g_index == 0 ? L10n::Format("target.title", g_name) : g_rows[g_index - 1]);
    }

    void Close(int code)
    {
        if (!g_open) return;
        g_open = false;
        if (!g_borrowed) Modal::Leave(code);
        g_borrowed = false;
        g_rows.clear();
        g_name.clear();
        g_index = 0;
    }
}

namespace TargetInfo
{
    bool IsOpen() { return g_open; }

    void Open(const hand& target, bool borrowed)
    {
        if (g_open) return;
        bool acquired = false;
        try
        {
            Character* character = target.isValid() ? target.getCharacter() : NULL;
            if (character == NULL || !character->isValid())
            {
                Say(L10n::T("target.no_character"));
                return;
            }
            if (borrowed)
            {
                if (Modal::Holder() == NULL) return;
            }
            else
            {
                if (!Modal::Enter("target statistics")) return;
                acquired = true;
            }
            g_rows.clear();
            Build(character);
            g_index = 0;
            g_borrowed = borrowed;
            g_open = true;
            Log::Write("TargetInfo: opened [" + target.toString() +
                "], borrowed=" + (borrowed ? "yes" : "no") + ".");
            Announce();
        }
        catch (...)
        {
            if (acquired) Modal::Abandon();
            g_open = false;
            g_borrowed = false;
            g_rows.clear();
            g_name.clear();
            Say(L10n::T("target.unavailable"));
        }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        if (!g_open) return;
        try
        {
            const Keys::Action action = Keys::Of(code, shift);
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            if (verb == Keys::TargetStats || (!control && !alt && action == Keys::Back))
            {
                Close(code);
                Say(L10n::T("target.closed"));
                return;
            }
            if (control || alt) return;
            if (action == Keys::Repeat || Ring::Move(action, g_index, g_rows.size()))
                Announce();
        }
        catch (...)
        {
            Close(code);
            Say(L10n::T("target.unavailable"));
        }
    }

    void Reset() { Close(0); }
}
