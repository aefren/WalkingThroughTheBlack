// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "TargetInfo.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Panels.h"
#include "Ring.h"
#include "SonarCategories.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#include <float.h>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace
{
    // Text only after Open returns. The paused snapshot cannot outlive a
    // borrowed character/widget pointer, including during load or reset.
    std::vector<std::string> g_rows;
    std::string g_name;
    size_t g_index = 0;
    bool g_open = false;
    bool g_borrowed = false;
    bool g_building = false;
    unsigned g_loading = 0;
    unsigned g_generation = 0;
    hand g_target;
    std::vector<std::string> g_descriptions;

    bool Same(const hand& a, const hand& b)
    {
        // VC100 dispatches hand equality incorrectly in this SDK. Compare all
        // five identity fields, including container and generation.
        return a.type == b.type && a.container == b.container &&
            a.containerSerial == b.containerSerial && a.index == b.index &&
            a.serial == b.serial;
    }

    bool Ready()
    {
        return g_loading == 0 && ::ou != NULL && ::ou->player != NULL &&
            ::gui != NULL && ::gui->mainbar != NULL &&
            ::gui->mainbar->mMainWidget != NULL &&
            ::gui->mainbar->mMainWidget->getInheritedVisible() &&
            !::gui->isLoading() && !::ou->player->isLevelEditMode() &&
            !::ou->player->isObjectPlacementMode();
    }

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
        g_descriptions.push_back(std::string());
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

    struct BuildingRow
    {
        std::string text, description;
        int top, left;
    };

    bool Above(const BuildingRow& a, const BuildingRow& b)
    {
        return a.top != b.top ? a.top < b.top : a.left < b.left;
    }

    void ReadBuildingPanel(Building* building, DatapanelGUI* panel)
    {
        if (panel == NULL || !Same(panel->getObject(), g_target))
            throw std::runtime_error("building panel owner mismatch");
        const int category = panel->getCurrentCategory();
        // The real owner fills its own panel, including the folded extension.
        building->getGUIData(panel, category);
        Panels::Lines descriptions;
        Panels::ReadCurrent(panel, descriptions);
        std::vector<BuildingRow> rows;
        const int count = panel->getNumLines(category);
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL) continue;
            BuildingRow row;
            MyGUI::Widget* anchor = line->w1 != NULL ? line->w1 : line->w2;
            std::vector<std::string> pieces;
            for (int w = -2; w < line->getNumWidgets(); ++w)
            {
                MyGUI::Widget* widget = w == -2 ? line->w1 :
                    (w == -1 ? line->w2 : line->getWidget(w));
                if (widget == NULL) continue;
                if (anchor == NULL) anchor = widget;
                const std::string text = Text::Clean(Widgets::Caption(widget));
                if (!text.empty() && std::find(pieces.begin(), pieces.end(), text) == pieces.end())
                    pieces.push_back(text);
                if (row.description.empty()) row.description = Panels::Description(widget);
            }
            if (anchor == NULL || pieces.empty()) continue;
            const std::string label = Text::Clean(Widgets::Caption(line->w1));
            const std::string value = Text::Clean(Widgets::Caption(line->w2));
            for (size_t d = 0; d < descriptions.size(); ++d)
                if (descriptions[d].label == label && descriptions[d].value == value &&
                    !descriptions[d].description.empty())
                    row.description = descriptions[d].description;
            row.top = anchor->getAbsoluteTop();
            row.left = anchor->getAbsoluteLeft();
            for (size_t p = 0; p < pieces.size(); ++p)
                row.text = row.text.empty() ? pieces[p] :
                    L10n::Format("sheet.append", row.text, pieces[p]);
            rows.push_back(row);
        }
        std::stable_sort(rows.begin(), rows.end(), Above);
        for (size_t i = 0; i < rows.size(); ++i)
        {
            g_rows.push_back(rows[i].text);
            g_descriptions.push_back(rows[i].description);
            Log::Write("TargetInfo: building row " + rows[i].text);
        }
    }

    void BuildBuilding(Building* building)
    {
        g_name = Text::Clean(building->getName());
        if (g_name.empty()) g_name = L10n::T("sonar.unnamed");
        ReadBuildingPanel(building, ::gui->mainbar->getDatapanel("StatsText"));
        // MedicalDatapanel derives from DatapanelGUI at offset zero (native
        // constructor/vtable verified in Steam 1.0.65); the SDK only forwards it.
        ReadBuildingPanel(building,
            reinterpret_cast<DatapanelGUI*>(::gui->mainbar->getMedicalPanel()));
        ReadBuildingPanel(building, ::gui->mainbar->getDatapanel("StateText"));
        ReadBuildingPanel(building, ::gui->mainbar->getDatapanel("ExtendedStatsText"));
        if (g_rows.empty()) Add(L10n::T("target.status"), L10n::T("target.unknown"));
    }

    void Announce()
    {
        // No row counts or repeated instructions on each press.
        Say(g_index == 0 ? L10n::Format(g_building ? "target.building_title" : "target.title", g_name) : g_rows[g_index - 1]);
    }

    void Close(int code)
    {
        if (!g_open) return;
        g_open = false;
        if (!g_borrowed) Modal::Leave(code);
        g_borrowed = false;
        g_rows.clear();
        g_descriptions.clear();
        g_target.setNull();
        g_name.clear();
        g_index = 0;
    }
}

namespace TargetInfo
{
    bool IsOpen() { return g_open; }

    bool SelectPlayer()
    {
        if (!Ready() || g_open) return false;
        Character* who = ::ou->player->selectedCharacter.getCharacter();
        if (who == NULL || !who->isValid()) return false;
        const hand own = who->getHandle();
        if (!Same(::gui->getSelectedObject(), own))
        {
            // selectObject(false) would clear the group; true would toggle it.
            // objectSelected(true) retains membership and restores HUD focus.
            ::ou->player->objectSelected(who, true);
            ::gui->selectedObjectsChanged();
        }
        return Same(::gui->getSelectedObject(), own);
    }

    void Tick(bool canQuery)
    {
        if (!g_open) return;
        try
        {
            if (!canQuery || !Ready() || !g_target.isValid() ||
                g_target.getRootObject() == NULL ||
                !Same(::gui->getSelectedObject(), g_target))
            {
                Close(0);
                Say(L10n::T("target.unavailable"));
            }
        }
        catch (...) { Close(0); Say(L10n::T("target.unavailable")); }
    }

    void Open(const hand& target, bool borrowed)
    {
        if (g_open) return;
        bool acquired = false;
        const unsigned generation = g_generation;
        const char* stage = "resolve";
        try
        {
            if (!Ready()) { Say(L10n::T("target.unavailable")); return; }
            RootObject* object = target.isValid() ? target.getRootObject() : NULL;
            Building* building = target.isValid() ? target.getBuilding() : NULL;
            Character* character = building == NULL && target.isValid() ? target.getCharacter() : NULL;
            if (object == NULL || !object->isValid() || (building == NULL && character == NULL))
            {
                Say(L10n::T("target.no_object"));
                return;
            }
            hand expected = target;
            if (building != NULL && building->getDoor() != NULL)
                expected = building->getDoor()->getHandle();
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
            g_descriptions.clear();
            stage = "selectObject";
            ::ou->player->selectObject(object, false);
            if (generation != g_generation || !Ready())
                throw std::runtime_error("world changed during selection");
            // The normal GameWorld::processThreadMessages calls this same
            // fan-out. We are already in the UI thread: complete it before
            // reading, rather than pairing new identity with old captions.
            ::gui->selectedObjectsChanged();
            if (generation != g_generation || !Ready() || !expected.isValid() ||
                !Same(::gui->getSelectedObject(), expected))
                throw std::runtime_error("native selection was not applied");
            Log::Write("TargetInfo: native selection requested [" + target.toString() +
                "], applied [" + expected.toString() + "].");
            stage = "read native panels";
            g_target = expected;
            building = expected.getBuilding();
            g_building = building != NULL;
            if (g_building) BuildBuilding(building);
            else
            {
                character = expected.getCharacter();
                if (character == NULL || !character->isValid())
                    throw std::runtime_error("character disappeared after selection");
                Build(character);
            }
            if (generation != g_generation || !Ready() ||
                !Same(::gui->getSelectedObject(), expected))
                throw std::runtime_error("world changed during snapshot");
            g_index = 0;
            g_borrowed = borrowed;
            g_open = true;
            Log::Write("TargetInfo: opened [" + target.toString() +
                "], borrowed=" + (borrowed ? "yes" : "no") + ".");
            Announce();
        }
        catch (...)
        {
            Log::Write(std::string("TargetInfo: failed at ") + stage + ".");
            if (acquired && Modal::Holder() != NULL &&
                std::string(Modal::Holder()) == "target statistics") Modal::Abandon();
            g_open = false;
            g_borrowed = false;
            g_rows.clear();
            g_descriptions.clear();
            g_target.setNull();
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
            if (verb == Keys::Describe)
            {
                Say(g_index > 0 && !g_descriptions[g_index - 1].empty()
                    ? g_descriptions[g_index - 1] : L10n::T("sheet.no_description"));
                return;
            }
            if (action == Keys::Repeat || Ring::Move(action, g_index, g_rows.size()))
                Announce();
        }
        catch (...)
        {
            Close(code);
            Say(L10n::T("target.unavailable"));
        }
    }

    void Reset() { ++g_generation; Close(0); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
