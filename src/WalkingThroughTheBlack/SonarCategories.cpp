// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "SonarCategories.h"
#include "BuildingTraits.h"
#include "Config.h"
#define WTTB_GAME_CHARACTER_ACTION
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Text.h"
#include "World.h"

#include <cctype>
#include <algorithm>

namespace SonarCategories
{
    // For the log only, and so in English like every other line of it: what a
    // player can count is what they HEAR, and the one thing nobody can count is
    // which question the scan actually asked.
    const char* FilterName(Filter filter)
    {
        switch (filter)
        {
        case FilterAllies:    return "allies";
        case FilterBuildings: return "buildings";
        case FilterNavigation: return "navigation structures";
        case FilterEnvironmental: return "environmental objects";
        case FilterInteractables: return "interactable objects";
        case FilterResources: return "resources";
        case FilterContainers: return "containers";
        case FilterTrading: return "trading";
        case FilterStationaryWeapons: return "stationary weapons";
        case FilterItems:     return "items";
        case FilterMisc:      return "misc";
        case FilterHostiles:  return "hostiles";
        case FilterNeutrals:  return "neutrals";
        case FilterCount:
        default:              return "unknown";
        }
    }

    // How the guide names its own list. Singular and plural are separate keys
    // for the same reason the distances are: a translator cannot be asked to
    // make one string cover both.
    const char* FilterCountKey(Filter filter, unsigned count)
    {
        switch (filter)
        {
        case FilterAllies:
            return count == 1 ? "sonar.count.ally" : "sonar.count.allies";
        case FilterBuildings:
            return count == 1 ? "sonar.count.building" : "sonar.count.buildings";
        case FilterNavigation:
            return count == 1 ? "sonar.count.navigation" : "sonar.count.navigations";
        case FilterEnvironmental:
            return count == 1 ? "sonar.count.environmental" : "sonar.count.environmentals";
        case FilterInteractables:
            return count == 1 ? "sonar.count.interactable" : "sonar.count.interactables";
        case FilterResources:
            return count == 1 ? "sonar.count.resource" : "sonar.count.resources";
        case FilterContainers:
            return count == 1 ? "sonar.count.container" : "sonar.count.containers";
        case FilterTrading:
            return count == 1 ? "sonar.count.trading" : "sonar.count.tradings";
        case FilterStationaryWeapons:
            return count == 1 ? "sonar.count.stationary_weapon" : "sonar.count.stationary_weapons";
        case FilterItems:
            return count == 1 ? "sonar.count.item" : "sonar.count.items";
        case FilterMisc:
            return count == 1 ? "sonar.count.misc_one" : "sonar.count.misc_many";
        case FilterHostiles:
            return count == 1 ? "sonar.count.hostile" : "sonar.count.hostiles";
        case FilterNeutrals:
        case FilterCount:
        default:
            return count == 1 ? "sonar.count.neutral" : "sonar.count.neutrals";
        }
    }

    const char* FilterLabelKey(Filter filter)
    {
        switch (filter)
        {
        case FilterAllies: return "sonar.category.allies";
        case FilterNeutrals: return "sonar.category.neutrals";
        case FilterHostiles: return "sonar.category.hostiles";
        case FilterBuildings: return "sonar.category.buildings";
        case FilterNavigation: return "sonar.category.navigation";
        case FilterEnvironmental: return "sonar.category.environmental";
        case FilterInteractables: return "sonar.category.interactables";
        case FilterResources: return "sonar.category.resources";
        case FilterContainers: return "sonar.category.containers";
        case FilterTrading: return "sonar.category.trading";
        case FilterStationaryWeapons: return "sonar.category.stationary_weapons";
        case FilterItems: return "sonar.category.items";
        case FilterMisc: return "sonar.category.misc";
        default: return "sonar.unnamed";
        }
    }

    unsigned ResultLimit(Filter filter)
    {
        return filter == FilterMisc ? Config::SonarMiscMaxResults() : Config::SonarMaxResults();
    }

    unsigned BuildingScanLimit()
    {
        // The engine caps candidates before classification. All building
        // categories need the same candidate pool, including Misc's larger list.
        return (std::max)(Config::SonarMaxResults(), Config::SonarMiscMaxResults()) * 10;
    }

    bool IsHostile(RootObject* object)
    {
        if (object == NULL || ::ou == NULL || ::ou->player == NULL)
        {
            return false;
        }
        Character* character = dynamic_cast<Character*>(object);
        return character != NULL && ::ou->player->isEnemy(character);
    }

    Squad ReadSquad()
    {
        Squad squad;
        if (::ou == NULL || ::ou->player == NULL) return squad;
        const lektor<Character*>& mine = ::ou->player->getAllPlayerCharacters();
        for (size_t i = 0; i < mine.size(); ++i)
            squad.insert(mine[static_cast<unsigned int>(i)]);
        return squad;
    }

    Filter CharacterCategory(RootObject* object, const Squad& squad)
    {
        if (object == NULL || !object->isValid() ||
            dynamic_cast<Character*>(object) == NULL) return FilterCount;
        if (squad.find(object) != squad.end()) return FilterAllies;
        return IsHostile(object) ? FilterHostiles : FilterNeutrals;
    }

    bool HasAvailableDialogue(RootObject* object)
    {
        Character* character = dynamic_cast<Character*>(object);
        return IsConsciousNonCombatUnit(object) && character->dialogue != NULL &&
            character->hasDialogue();
    }

    bool IsConsciousNonCombatUnit(RootObject* object)
    {
        Character* character = dynamic_cast<Character*>(object);
        return character != NULL && character->isValid() &&
            !character->isDead() && !character->isUnconcious() &&
            !character->isInCombatMode(true, true);
    }

    bool IsFallenUnit(RootObject* object)
    {
        Character* character = dynamic_cast<Character*>(object);
        return character != NULL && character->isValid() &&
            (character->isDead() || character->isUnconcious());
    }

    bool IsFightingUnit(RootObject* object)
    {
        Character* character = dynamic_cast<Character*>(object);
        return character != NULL && character->isValid() &&
            !character->isDead() && !character->isUnconcious() &&
            character->isInCombatMode(true, true);
    }

    std::string DescribeCharacter(RootObject* object, const Squad& squad, bool withState)
    {
        const Filter category = CharacterCategory(object, squad);
        if (category == FilterCount) return std::string();

        // CharacterCategory validates the type and uses exactly the same
        // roster/enmity judgement as the sonar, including player-owned animals.
        Character* character = static_cast<Character*>(object);
        const char* relation = category == FilterAllies ? "character.ally" :
            category == FilterHostiles ? "character.hostile" : "character.neutral";
        std::string name = character->getName();
        if (name.empty()) name = L10n::T("sonar.unnamed");

        // These states overlap in Kenshi. Only the most relevant one belongs
        // in a cursor description; healthy/normal adds no decision to make.
        const char* state = NULL;
        if (character->isDead()) state = "character.dead";
        else if (character->isUnconcious()) state = "character.unconscious";
        else if (character->isDown()) state = "character.down";

        if (withState && state != NULL)
            return L10n::Format("character.description_state", name,
                L10n::T(relation), L10n::T(state));
        return L10n::Format("character.description", name, L10n::T(relation));
    }

    std::string CharacterFaction(RootObject* object)
    {
        if (object == NULL || !object->isValid()) return std::string();
        Character* character = dynamic_cast<Character*>(object);
        if (character == NULL) return std::string();

        Faction* faction = character->getFaction();
        if (faction != NULL && !faction->isNotARealFaction())
            return Text::Clean(faction->getName());
        return std::string();
    }

    std::string CharacterState(RootObject* object)
    {
        if (object == NULL || !object->isValid()) return std::string();
        Character* character = dynamic_cast<Character*>(object);
        if (character == NULL) return std::string();
        if (character->isDead()) return L10n::T("character.dead");
        MedicalSystem* medical = character->getMedical();
        if (medical != NULL && medical->isProbablyDying())
            return L10n::T("character.dying");
        if (character->isUnconcious()) return L10n::T("character.unconscious");
        if (character->isDown()) return L10n::T("character.down");
        if (character->isInCombatMode(true, true)) return L10n::T("character.fighting");

        // A body action describes what is happening, unlike a queued AI goal.
        CharBody* body = character->getBody();
        Tasker* action = body != NULL ? body->getCurrentAction() : NULL;
        return action != NULL && action->getTaskData() != NULL
            ? Text::Clean(action->getDescription()) : std::string();
    }

    std::string DescribeCharacterDetails(RootObject* object)
    {
        if (object == NULL || !object->isValid() ||
            dynamic_cast<Character*>(object) == NULL) return std::string();
        const std::string faction = CharacterFaction(object);
        const std::string state = CharacterState(object);
        Log::Write("Character details: " + object->getName() + ", faction=\"" +
                   faction + "\", state=\"" + state + "\".");
        if (faction.empty()) return state;
        if (state.empty()) return L10n::Format("character.faction", faction);
        return L10n::Format("character.details", faction, state);
    }

    // Exact identities, never substrings: "bed" must not match an invisible
    // bed marker, or "table" an unrelated longer name. Ignore whitespace so
    // Mounted Crossbow mkII and Mounted Crossbow mk II have the same identity.
    std::string CategoryIdentity(const std::string& value)
    {
        std::string identity;
        for (size_t i = 0; i < value.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(value[i]);
            if (!std::isspace(c)) identity += static_cast<char>(std::tolower(c));
        }
        return identity;
    }

    void AddCategoryRules(CategoryRules& rules, const std::string& list, Filter filter)
    {
        size_t start = 0;
        for (;;)
        {
            const size_t comma = list.find(',', start);
            const std::string identity = CategoryIdentity(list.substr(start,
                comma == std::string::npos ? comma : comma - start));
            // First rule wins if the settings repeat an identity. One object
            // still belongs to exactly one category, whatever is being queried.
            if (!identity.empty()) rules.insert(std::make_pair(identity, filter));
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }

    CategoryRules ReadCategoryRules()
    {
        CategoryRules rules;
        AddCategoryRules(rules, Config::SonarNavigationStructures(), FilterNavigation);
        AddCategoryRules(rules, Config::SonarEnvironmentalObjects(), FilterEnvironmental);
        AddCategoryRules(rules, Config::SonarInteractableObjects(), FilterInteractables);
        AddCategoryRules(rules, Config::SonarContainers(), FilterContainers);
        AddCategoryRules(rules, Config::SonarTrading(), FilterTrading);
        AddCategoryRules(rules, Config::SonarStationaryWeapons(), FilterStationaryWeapons);
        AddCategoryRules(rules, Config::SonarBuildings(), FilterBuildings);
        AddCategoryRules(rules, Config::SonarMisc(), FilterMisc);
        return rules;
    }

    Filter BuildingCategory(RootObject* object, const CategoryRules& rules,
                            std::string& why)
    {
        Building* building = dynamic_cast<Building*>(object);
        if (building == NULL || !building->isValid())
        {
            why = "not a valid building";
            return FilterCount;
        }
        GameData* data = object->getGameData();
        const std::string name = object->getName();
        const std::string& excluded = Config::SonarExcludedBuildings();
        if (World::MatchesList(name, excluded) ||
            (data != NULL && World::MatchesList(data->stringID, excluded)))
        {
            why = "explicitly excluded marker";
            return FilterCount;
        }
        // Classify doors by capability before names: a leaf can carry its
        // owner's house name, and an open leaf need not have collision.
        if (BuildingTraits::IsNavigationStructure(building))
        {
            why = "navigation structure";
            return FilterNavigation;
        }
        // Stable FCS ids take precedence over the live name and record name.
        const std::string identities[] = {
            data != NULL ? data->stringID : std::string(), name,
            data != NULL ? data->name : std::string()
        };
        for (size_t i = 0; i < sizeof(identities) / sizeof(identities[0]); ++i)
        {
            CategoryRules::const_iterator match = rules.find(CategoryIdentity(identities[i]));
            if (match != rules.end())
            {
                why = std::string("assigned to ") + FilterName(match->second);
                return match->second;
            }
        }
        // Keep existing explicit assignments authoritative, even when an
        // object's current collision/physical flag is off. Only the automatic
        // fallback requires a physical object.
        if (!building->isPhysical())
        {
            why = "not physically there";
            return FilterCount;
        }
        if (building->isSign())
        {
            why = "physical sign pending classification";
            return FilterMisc;
        }
        if (World::IsResource(building))
        {
            why = "native mining function";
            return building->isPhysical() ? FilterResources : FilterCount;
        }
        // Native capabilities cover translated and mod-added buildings. Exact
        // FCS/user assignments above still distinguish decorative exceptions.
        if (building->isPhysical())
        {
            const BuildingFunction function = building->getSpecialFunction();
            why = "native function " + Text::Signed(static_cast<int>(function));
            switch (function)
            {
            case BF_RESOURCE_STORAGE:
            case BF_GENERAL_STORAGE: return FilterContainers;
            case BF_SHOP: return FilterTrading;
            case BF_TURRET: return FilterStationaryWeapons;
            case BF_BED:
            case BF_SKELETON_BED:
            case BF_CHAIR:
            case BF_THRONE:
            case BF_CAGE:
            case BF_TRAINING: return FilterInteractables;
            case BF_LIGHT:
            case BF_TABLE: return FilterEnvironmental;
            default: break;
            }
        }
        // A physical object without a known use is still a useful landmark.
        // Keep it reviewable in Misc, independently of the old filtering flag.
        const bool interactable = World::IsInteractableBuilding(object, why);
        if (interactable) return FilterBuildings;
        why = "physical object pending classification; " + why;
        return FilterMisc;
    }

}
