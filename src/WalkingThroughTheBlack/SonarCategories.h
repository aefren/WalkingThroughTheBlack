// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#pragma once

#include <map>
#include <set>
#include <string>

class RootObject;

// The sonar and the screen summary share category order, eligibility and words.
// These helpers classify a query's objects; they never retain game pointers.
namespace SonarCategories
{
    enum Filter
    {
        FilterAllies = 0,
        FilterNeutrals,
        FilterHostiles,
        FilterBuildings,
        FilterNavigation,
        FilterEnvironmental,
        FilterInteractables,
        FilterResources,
        FilterContainers,
        FilterTrading,
        FilterStationaryWeapons,
        FilterItems,
        FilterMisc,
        FilterCount
    };

    typedef std::map<std::string, Filter> CategoryRules;
    typedef std::set<RootObject*> Squad;

    const char* FilterName(Filter filter);
    // Localized checkbox labels; keys also identify persisted detail preferences.
    const char* FilterLabelKey(Filter filter);
    const char* FilterCountKey(Filter filter, unsigned count);
    unsigned ResultLimit(Filter filter);
    unsigned BuildingScanLimit();
    CategoryRules ReadCategoryRules();
    Filter BuildingCategory(RootObject* object, const CategoryRules& rules,
                            std::string& why);

    // Use the player's actual roster, including animals, rather than factions.
    // The snapshot is valid only during the synchronous query that created it.
    Squad ReadSquad();
    bool IsHostile(RootObject* object);
    Filter CharacterCategory(RootObject* object, const Squad& squad);
    // Uses Character::hasDialogue(), the native accurate conversation check.
    bool HasAvailableDialogue(RootObject* object);
    // Valid, alive, conscious and outside native melee/ranged combat.
    bool IsConsciousNonCombatUnit(RootObject* object);
    // Exactly dead or unconscious; faction and species do not restrict this.
    bool IsFallenUnit(RootObject* object);
    // Native melee or ranged combat, excluding dead and unconscious units.
    bool IsFightingUnit(RootObject* object);

    // Short, current identity for an individual character or animal: name,
    // relationship and at most one state (dead, unconscious, then down).
    // Empty means this is not a valid character; callers describe other objects.
    std::string DescribeCharacter(RootObject* object, const Squad& squad,
                                  bool withState = true);

    // Extra details only for an explicitly selected individual: faction and
    // one priority state/current body action. Missing details stay empty.
    std::string DescribeCharacterDetails(RootObject* object);

    // One current state, with critical medical states before combat/activity.
    // Empty means the game supplied no state/action; never invent idle.
    std::string CharacterState(RootObject* object);
    std::string CharacterFaction(RootObject* object);
}
