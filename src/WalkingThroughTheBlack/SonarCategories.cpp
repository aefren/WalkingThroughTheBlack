// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "SonarCategories.h"
#include "Config.h"
#include "Game.h"
#include "World.h"

#include <cctype>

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
        case FilterContainers: return "containers";
        case FilterTrading: return "trading";
        case FilterStationaryWeapons: return "stationary weapons";
        case FilterItems:     return "items";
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
        case FilterContainers:
            return count == 1 ? "sonar.count.container" : "sonar.count.containers";
        case FilterTrading:
            return count == 1 ? "sonar.count.trading" : "sonar.count.tradings";
        case FilterStationaryWeapons:
            return count == 1 ? "sonar.count.stationary_weapon" : "sonar.count.stationary_weapons";
        case FilterItems:
            return count == 1 ? "sonar.count.item" : "sonar.count.items";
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
        case FilterContainers: return "sonar.category.containers";
        case FilterTrading: return "sonar.category.trading";
        case FilterStationaryWeapons: return "sonar.category.stationary_weapons";
        case FilterItems: return "sonar.category.items";
        default: return "sonar.unnamed";
        }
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
        if (building->isSign() || World::MatchesList(name, excluded) ||
            (data != NULL && World::MatchesList(data->stringID, excluded)))
        {
            why = "sign or excluded marker";
            return FilterCount;
        }
        // Classify doors by capability before names: a leaf can carry its
        // owner's house name, and an open leaf need not have collision.
        if (building->doorStuff() != NULL || building->isDoor() ||
            building->isGate() != NULL || building->isAWallRamp())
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
        if (World::IsResource(name))
        {
            why = "resource merged into interactable objects";
            return building->isPhysical() ? FilterInteractables : FilterCount;
        }
        // Unlisted buildings retain their previous eligibility. Switching off
        // that filter never moves explicitly assigned objects back here.
        const bool interactable = World::IsInteractableBuilding(object, why);
        if (interactable) return FilterBuildings;
        if (!Config::SonarBuildingsInteractableOnly())
        {
            why = "unfiltered unassigned building";
            return FilterBuildings;
        }
        return FilterCount;
    }

}
