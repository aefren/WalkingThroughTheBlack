// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Sonar.h"
#include "SonarCategories.h"
#include "Bearings.h"
#include "Config.h"
#include "Descriptions.h"
#include "Dismantle.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Loot.h"
#include "Markers.h"
#include "Modal.h"
#include "Navigation.h"
#include "Ring.h"
#include "Speech.h"
#include "TargetInfo.h"
#include "Text.h"
#include "World.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    // Where the list measures from, and the words it measures in, both live in
    // Bearings now: the world explorer speaks the same sentences and two
    // copies of a clock face would eventually disagree in a way nobody could
    // hear.
    using Bearings::Append;
    using namespace SonarCategories;

    // Everything a row is measured against: where the selected character
    // stands, which way the camera faces and which floor the character is on. The
    // shape of it belongs to Bearings, because the explorer measures from the
    // same place in the same words.
    //
    // The world position travels separately, as a const reference to a local
    // rather than a copy, and that is not a preference: Ogre::Vector3's default
    // constructor and assignment operator are declared dllimport in these
    // headers and are not in the import library, so a Vector3 that is
    // default-built and then assigned does not link. Copy-initialising one from
    // a call that returns it does, which is what Query does.
    typedef Bearings::View Viewpoint;

    struct Entry
    {
        bool staircase;
        float height;
        // Stair parts have no hand. Their copied world centres distinguish
        // equal names across rescans without retaining a game pointer.
        float x, y, z;
        Entry() : staircase(false), height(0.0f), x(0), y(0), z(0),
                  type(ITEM), clock(0), metres(0), distance(0), floors(0), floor(0) {}
        // What Phase 2.3 hands to the game to act on this row.
        //
        // Deliberately not a RootObject*. The world can unload an object while
        // this frozen list is open and nothing out here would tell us -- that
        // is the trap the Phase 1 cursor answers with MyGUI's IUnlinkWidget,
        // and no such callback exists for world objects. A hand is the game's
        // own answer: it carries isValid(), and it is the type the order API
        // takes, so the walk-to and interact steps need no second lookup.
        hand handle;

        std::string name;
        std::string description;
        itemType type;
        unsigned clock;
        unsigned metres;
        float distance;

        // Floors between the character and this object, signed. Zero is the
        // ordinary case and stays silent. The rest is the difference between a
        // hostile three metres away and one three metres away upstairs.
        //
        // Anything with no floor of its own -- a town, a road, a map location
        // -- answers zero, so from an upper storey those read as being below.
        // That is the honest reading of what the game knows: they are outdoor
        // things, and outdoors is ground level.
        int floors;

        // And the floor it is actually ON. Kept beside the difference rather
        // than derived from it when the row is spoken, because the two are
        // measured from different things and only one of them survives the
        // player walking upstairs.
        int floor;
    };

    struct ByDistance
    {
        bool operator()(const Entry& left, const Entry& right) const
        {
            if (left.distance != right.distance)
            {
                return left.distance < right.distance;
            }
            if (left.name != right.name) return left.name < right.name;
            if (left.staircase != right.staircase) return left.staircase;
            if (left.staircase)
            {
                if (left.x != right.x) return left.x < right.x;
                if (left.y != right.y) return left.y < right.y;
                return left.z < right.z;
            }
            return left.handle < right.handle;
        }
    };

    typedef std::vector<Entry> Entries;

    Entries g_entries;
    std::string g_location;
    size_t g_index = 0;
    Filter g_filter = FilterAllies;
    bool g_open = false;

    Filter g_liveFilter = FilterAllies;
    bool g_liveActive = false;
    bool g_liveHasEntry = false;
    // An action menu opened directly from a world cursor, without g_open.
    // The caller keeps its own target/focus while this session owns input.
    bool g_liveActions = false;
    Entry g_liveEntry;
    size_t g_liveIndex = 0;
    hand g_liveObserver;

    // The orders that can be given to one target -- what a sighted player gets
    // from a shifted right click -- while the sonar is reading them out. The
    // list is worked out once, from the game, and then it is ours: no widget
    // is held, which matters because out here there is no IUnlinkWidget to say
    // when one dies. Only the target is held, and it is held as a hand.
    bool g_actionsOpen = false;
    size_t g_actionIndex = 0;
    std::string g_actionTarget;
    hand g_actionHandle;

    itemType CanonicalType(itemType type)
    {
        switch (type)
        {
        case HUMAN_CHARACTER:
        case ANIMAL_CHARACTER:
        case WORLDMAP_CHARACTER:
        case GAMESTATE_CHARACTER:
            return CHARACTER;
        default:
            return type;
        }
    }

    const char* TypeSingularKey(itemType type)
    {
        switch (CanonicalType(type))
        {
        case CHARACTER: return "sonar.type.character";
        case BUILDING:  return "sonar.type.building";
        case ITEM:      return "sonar.type.item";
        case WEAPON:    return "sonar.type.weapon";
        case CROSSBOW:  return "sonar.type.crossbow";
        case ARMOUR:    return "sonar.type.armour";
        case CONTAINER: return "sonar.type.container";
        case TOWN:      return "sonar.type.town";
        case LOCATION:  return "sonar.type.location";
        case ROAD:      return "sonar.type.road";
        case NEST:      return "sonar.type.nest";
        default:        return "sonar.type.object";
        }
    }

    // Where the player is, which is the other half of this list and the half
    // that has to be said first: every clock position in it is relative to the
    // heading, and a player who cannot see has no other way to learn it.
    std::string Where(Character* selected, const Viewpoint& from,
                      const Ogre::Vector3& origin)
    {
        // A heading the mod could not read is said as missing, never guessed.
        // The clock positions still need a frame of reference and fall back to
        // +Z, but claiming to face north when nothing said so would make every
        // direction on the list wrong in a way the player cannot detect.
        std::string text = from.facingKnown
            ? L10n::Format("sonar.facing", L10n::T(Bearings::Compass(from)))
            : L10n::T("sonar.facing_unknown");

        TownBase* town = selected->getCurrentTownLocation();
        if (town != NULL)
        {
            // getKnownName, not getName: the game keeps a place nameless until
            // the player has discovered it, and the mod does not leak what the
            // player has not found.
            const std::string name = town->getKnownName();
            if (!name.empty())
            {
                text = Append(text, L10n::Format("sonar.in_town", name));
            }
        }

        if (::ou->zoneMgr != NULL)
        {
            GameData* biome = ::ou->zoneMgr->getBiome(origin);
            if (biome != NULL && !biome->name.empty())
            {
                text = Append(text, L10n::Format("sonar.region", biome->name));
            }
        }

        // Ground level is floor zero and says nothing: it is where the player
        // is almost always standing, and a word repeated on every reading stops
        // being heard. Anything else is worth a syllable. The rows use the same
        // words through the same function, so the floor a row names and the
        // floor the guide names cannot drift apart.
        return Append(text, Bearings::Floor(from.floor, true));
    }

    void AddObject(RootObject* object, Character* selected,
                   const Viewpoint& from, std::set<RootObject*>& seen,
                   Entries& entries, bool audit, bool describe = true)
    {
        if (object == NULL || object == selected || !object->isValid() ||
            seen.find(object) != seen.end())
        {
            return;
        }
        seen.insert(object);

        Entry entry;
        entry.handle = object->getHandle();
        entry.name = object->getName();
        if (entry.name.empty())
        {
            entry.name = L10n::T("sonar.unnamed");
        }
        entry.type = CanonicalType(object->getDataType());
        if (describe) entry.description = World::DescribeObject(object);
        const Ogre::Vector3 position = object->getPosition();
        entry.distance = Bearings::Distance(from.x, from.z, position.x,
                                            position.z);
        entry.metres = Bearings::Metres(entry.distance);
        entry.clock = Bearings::Clock(from, position.x, position.z);
        entry.floor = object->getFloor();
        entry.floors = entry.floor - from.floor;

        // The raw position, beside the distance the row will speak.
        //
        // This exists because a row that says "one metre" and cannot be found
        // has two possible causes and the spoken line cannot tell them apart.
        // Either the world unit is not what sonar_units_per_metre claims, in
        // which case everything is further away than the mod says by the same
        // factor; or the thing is one metre away HORIZONTALLY and several
        // metres up -- on a wall, on a roof, on a walkway -- because Distance
        // measures x and z only, and getFloor answers zero for anything the
        // game does not consider to be inside a storey. The y written here is
        // the only number that separates the two.
        if (audit) Log::Write("Sonar: " + entry.name + " at " +
                   Text::Signed(static_cast<long long>(position.x)) + "," +
                   Text::Signed(static_cast<long long>(position.y)) + "," +
                   Text::Signed(static_cast<long long>(position.z)) + "; " +
                   Text::Signed(static_cast<long long>(entry.distance)) +
                   " units away flat, " +
                   Text::Signed(static_cast<long long>(position.y - from.y)) +
                   " units of height, floor " +
                   Text::Signed(static_cast<long long>(entry.floor)) + ".");
        entries.push_back(entry);
    }

    void AddSphere(itemType type, const Ogre::Vector3& origin, float radius,
                   int maximum, Character* selected, const Viewpoint& from,
                   std::set<RootObject*>& seen, Entries& entries, bool audit,
                   bool describe)
    {
        lektor<RootObject*> found;
        ::ou->getObjectsWithinSphere(found, origin, radius, type, maximum,
                                     selected);
        for (size_t i = 0; i < found.size(); ++i)
        {
            AddObject(found[static_cast<unsigned int>(i)], selected, from, seen, entries, audit, describe);
        }
    }

    void Query(Character* selected, Filter filter, Entries& entries,
               std::string& location, bool audit = true, bool describe = true,
               unsigned radiusMetres = 0, bool* partial = NULL)
    {
        entries.clear();
        location.clear();
        if (partial != NULL) *partial = false;

        const Ogre::Vector3 origin = selected->getPosition();
        Viewpoint from;
        Navigation::ReadView(selected, from);

        if (describe) location = Where(selected, from, origin);

        // The character's own collision radius, which is the one length in
        // this scan whose real size is known: a person is roughly half a metre
        // across. sonar_units_per_metre is a reverse-engineered convention and
        // has never been checked against anything, so every distance the mod
        // speaks rests on it, and this is the cheapest anchor available.
        if (audit) Log::Write("Sonar: measuring from " +
                   Text::Signed(static_cast<long long>(origin.x)) + "," +
                   Text::Signed(static_cast<long long>(origin.y)) + "," +
                   Text::Signed(static_cast<long long>(origin.z)) +
                   "; the selected character's radius is " +
                   Text::Signed(static_cast<long long>(selected->getRadius())) +
                   " units, and one metre is configured as " +
                   Text::Number(Config::SonarUnitsPerMetre()) + ".");

        const float radius =
            static_cast<float>(radiusMetres != 0 ? radiusMetres : Config::SonarRadiusMetres()) *
            static_cast<float>(Config::SonarUnitsPerMetre());
        const int maximum = static_cast<int>(Config::SonarMaxResults());
        std::set<RootObject*> seen;

        switch (filter)
        {
        case FilterAllies:
        {
            // The squad is asked for by name rather than scanned for, because
            // the game already keeps the list and guessing at it from factions
            // would be a worse answer to a question with an exact one. It is
            // also the one list the radius does not cut: a squadmate three
            // hundred metres away is precisely what you want to be told about,
            // and a handful of your own people can never flood the rows.
            const lektor<Character*>& squad =
                ::ou->player->getAllPlayerCharacters();
            for (size_t i = 0; i < squad.size(); ++i)
            {
                AddObject(squad[static_cast<unsigned int>(i)], selected, from,
                          seen, entries, audit, describe);
            }
            break;
        }

        case FilterBuildings:
        case FilterNavigation:
        case FilterEnvironmental:
        case FilterInteractables:
        case FilterResources:
        case FilterContainers:
        case FilterTrading:
        case FilterStationaryWeapons:
        {
            const CategoryRules rules = ReadCategoryRules();
            std::vector<World::Staircase> stairs;
            bool partialStairs = false;
            if (filter == FilterNavigation)
                World::FindStaircases(origin.x, origin.y, origin.z, radius,
                                     selected, stairs, audit && Config::LogScreens(), partialStairs);
            for (size_t i = 0; i < stairs.size(); ++i)
            {
                Entry entry;
                entry.staircase = true;
                entry.x = stairs[i].x;
                entry.y = stairs[i].y;
                entry.z = stairs[i].z;
                entry.handle.setNull();
                entry.name = entry.description = stairs[i].name;
                entry.type = BUILDING;
                // A centre locates the staircase, never its entrance. Do not
                // turn partFloor into a claim about the floors it connects.
                entry.distance = Bearings::Distance(from.x, from.z, stairs[i].x, stairs[i].z);
                entry.metres = Bearings::Metres(entry.distance);
                entry.clock = Bearings::Clock(from, stairs[i].x, stairs[i].z);
                entry.height = stairs[i].y - from.y;
                entry.floor = from.floor;
                entry.floors = 0;
                entries.push_back(entry);
            }
            // Ask for far more than will be kept. The engine's own cap is
            // applied before we get to judge anything, so asking for two
            // hundred and then dropping the scenery would leave a handful of
            // useful rows and a hundred metres of unexamined town: the door
            // fifty metres away would lose its place to a carpet at three.
            lektor<RootObject*> found;
            ::ou->getObjectsWithinSphere(found, origin, radius, BUILDING,
                                         maximum * 10, selected);

            // Doors belong to their buildings and need not be returned as
            // separate sphere hits. Borrow the game's lists; allocate only
            // our own vector. AddObject deduplicates doors also found directly.
            std::vector<RootObject*> candidates;
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                if (object == NULL || !object->isValid()) continue;
                candidates.push_back(object);
                if (filter != FilterNavigation) continue;
                Building* building = dynamic_cast<Building*>(object);
                if (building == NULL) continue;
                for (size_t d = 0; d < building->doors.size(); ++d)
                {
                    Building* door = building->doors[static_cast<unsigned int>(d)];
                    if (door == NULL || !door->isValid()) continue;
                    const Ogre::Vector3 position = door->getPosition();
                    const float dx = position.x - origin.x;
                    const float dy = position.y - origin.y;
                    const float dz = position.z - origin.z;
                    if (dx * dx + dy * dy + dz * dz <= radius * radius)
                        candidates.push_back(door);
                }
            }

            // Counted by name rather than listed one per line. A town scans
            // five hundred buildings, so a capped list showed the first forty
            // and hid everything the judgement was actually doing; a tally of
            // "9 x Camp Bed (usable)" fits and hides nothing.
            unsigned kept = 0;
            unsigned dropped = 0;
            std::map<std::string, unsigned> keptTally;
            std::map<std::string, unsigned> droppedTally;
            const bool logging = audit && Config::LogScreens();
            std::set<RootObject*> judged;
            for (size_t i = 0; i < candidates.size(); ++i)
            {
                RootObject* object = candidates[i];
                if (!judged.insert(object).second) continue;
                std::string why;
                const Filter category = BuildingCategory(object, rules, why);
                const bool wanted = category == filter;
                if (!wanted && category != FilterCount)
                    why = std::string("belongs to ") + FilterName(category);
                if (logging)
                {
                    // The stringID goes in because it is the one name that does
                    // not change with the player's language: the day this
                    // judgement stops being made on English words, it is what
                    // it will be made on.
                    GameData* data = object->getGameData();
                    ++(wanted ? keptTally : droppedTally)
                        [object->getName() + " [" +
                         (data != NULL ? data->stringID : std::string("?")) +
                         "] (" + why + ")"];
                }
                if (wanted)
                {
                    ++kept;
                    AddObject(object, selected, from, seen, entries, audit, describe);
                }
                else
                {
                    ++dropped;
                }
            }
            if (audit) Log::Write(std::string("Sonar: ") + FilterName(filter) + " scanned " +
                       Text::Number(found.size()) + ", with doors " +
                       Text::Number(judged.size()) + ", kept " +
                       Text::Number(kept) + ", dropped " +
                       Text::Number(dropped) + ".");
            for (std::map<std::string, unsigned>::const_iterator at =
                     keptTally.begin(); at != keptTally.end(); ++at)
            {
                Log::Write("Sonar: kept " + Text::Number(at->second) + " x " +
                           at->first + ".");
            }
            for (std::map<std::string, unsigned>::const_iterator at =
                     droppedTally.begin(); at != droppedTally.end(); ++at)
            {
                Log::Write("Sonar: dropped " + Text::Number(at->second) + " x " +
                           at->first + ".");
            }
            break;
        }

        case FilterItems:
        {
            // Everything you could pick up, wear, wield or open. Five separate
            // questions because that is how the game files them.
            const itemType types[] =
                { ITEM, WEAPON, CROSSBOW, ARMOUR, CONTAINER };
            for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i)
            {
                AddSphere(types[i], origin, radius, maximum, selected, from,
                          seen, entries, audit, describe);
            }
            break;
        }

        case FilterHostiles:
        case FilterNeutrals:
        {
            const Squad squad = ReadSquad();
            lektor<RootObject*> found;
            ::ou->getCharactersWithinSphere(found, origin, radius,
                                            radius / 3.0f, radius / 10.0f,
                                            maximum, maximum, selected);
            if (partial != NULL && found.size() >= static_cast<size_t>(maximum)) *partial = true;
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                if (CharacterCategory(object, squad) == filter)
                    AddObject(object, selected, from, seen, entries, audit, describe);
            }
            break;
        }

        case FilterCount:
        default:
            break;
        }

        std::sort(entries.begin(), entries.end(), ByDistance());
        if (entries.size() > Config::SonarMaxResults())
        {
            if (partial != NULL) *partial = true;
            entries.resize(Config::SonarMaxResults());
        }
    }

    std::string Guide()
    {
        // The count names the list -- "three allies", "no hostiles" -- so there
        // is no separate label to say, and no breakdown by type either: a
        // filtered list is one kind of thing and counting it twice is noise.
        std::string text = L10n::Format(
            FilterCountKey(g_filter, static_cast<unsigned>(g_entries.size())),
            Text::Number(g_entries.size()));
        text = Append(text, g_location);
        return Append(text, Ring::Position(0, g_entries.size()));
    }

    std::string Row(const Entries& entries, Filter filter, size_t entryIndex,
                    bool withGuide = true)
    {
        const Entry& entry = entries[entryIndex];
        std::string text = entry.description;

        // Resolve only the spoken row, never every scanned character. Alt+A
        // and the world sonar share this path and read current faction/state.
        if (!entry.staircase && entry.handle.isValid())
            text = Append(text, SonarCategories::DescribeCharacterDetails(entry.handle.getRootObject()));

        text = Append(text, Bearings::Bearing(entry.clock, entry.metres, entry.floors));
        if (entry.staircase) text = Append(text, Bearings::Height(entry.height));

        // Which floor it is on, said only when it is not the one under the
        // player's feet. "One floor up" is the instruction and stays first;
        // this is the answer to "up to WHERE", which the difference alone
        // cannot give once the player has left the ground.
        if (entry.floors != 0)
        {
            text = Append(text, Bearings::Floor(entry.floor, false));
        }

        // Only the item list mixes kinds, so only it has to say which. Under
        // any other filter the word is the filter's own name repeated once per
        // row, and so is "hostile" or "not hostile": the list you chose already
        // said it.
        if (filter == FilterItems)
        {
            text = Append(text, L10n::T(TypeSingularKey(entry.type)));
        }
        return Append(text, withGuide
            ? Ring::Position(entryIndex + 1, entries.size())
            : L10n::Format("ui.position", Text::Number(entryIndex + 1),
                           Text::Number(entries.size())));
    }

    // Runs the scan again for whatever filter is current. Separate from Open
    // because changing filter must not touch the pause, the input ownership or
    // anything else Open took charge of.
    bool Rescan()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return false;
        }
        Character* selected = ::ou->player->selectedCharacter.getCharacter();
        if (selected == NULL)
        {
            return false;
        }
        Query(selected, g_filter, g_entries, g_location);
        g_index = 0;
        return true;
    }

    void Announce()
    {
        const std::string text = g_index == 0 ? Guide() : Row(g_entries, g_filter, g_index - 1);
        Log::Write("Sonar: " + text);
        Speech::Say(text, Speech::Interrupt, "sonar-cursor");
    }

    // The row the cursor is on, or NULL when it is sitting on the guide.
    const Entry* CurrentEntry()
    {
        if (g_index == 0 || g_index > g_entries.size())
        {
            return NULL;
        }
        return &g_entries[g_index - 1];
    }

    Character* SelectedCharacter()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return NULL;
        }
        return ::ou->player->selectedCharacter.getCharacter();
    }

    // Turns the row under the cursor into something the game can be handed, or
    // NULL. The snapshot is frozen and the world is not: an object can be
    // unloaded between the scan and the key press, and the hand every row
    // carries is exactly the thing that knows.
    RootObject* TargetOf(const Entry& entry)
    {
        if (!entry.handle.isValid())
        {
            return NULL;
        }
        return entry.handle.getRootObject();
    }

    // Sends whoever is selected towards the row the cursor is on.
    //
    // The modal list queues into its temporary pause and closes afterwards.
    // Live navigation gives the same order without changing the player's pause.
    //
    // Where to walk is asked of the target and never worked out here.
    // getPositionForWaypoint is how Kenshi answers "somebody wants to reach
    // you": a door answers with its threshold and a building with its door,
    // neither of which is the point in the middle that getPosition returns.
    bool Order(const Entry* entry)
    {
        if (entry == NULL)
        {
            Speech::Say(L10n::T("sonar.order_needs_row"), Speech::Interrupt,
                        "sonar-order");
            return false;
        }
        if (entry->staircase)
        {
            Speech::Say(L10n::T("world.stairs_no_access"), Speech::Interrupt,
                        "sonar-order");
            return false;
        }
        Character* who = SelectedCharacter();
        if (who == NULL)
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "sonar-no-character");
            return false;
        }
        RootObject* target = TargetOf(*entry);
        if (target == NULL)
        {
            Log::Write("Sonar: the target of the order is gone: " + entry->name + ".");
            Speech::Say(L10n::Format("sonar.order_gone", entry->name),
                        Speech::Interrupt, "sonar-order");
            return false;
        }

        return Navigation::OrderToTarget(who, entry->handle, entry->name);
    }

    // The orders a player can give from this list, and the words for them.
    //
    // Kenshi's own context menu was the first route here and it is a dead end,
    // which is worth writing down so nobody spends the evening again. The menu
    // does come up: showContextMenu builds it, makes it visible and sets the
    // target's name on it. What it does not do is fill ContextMenu::orders --
    // the game fills that on the mouse path, in playerControl, which is
    // private and needs a mouse over the object. The log of 3 Sep says it in
    // one line, six times over: "menuGUI built, root visible, the game lists 0
    // orders".
    //
    // Filling that list ourselves is not on either, and this is the reason:
    // lektor is Kenshi's own vector and has no push_back -- it is a count, a
    // capacity and a raw pointer that Ogre's nedpooling allocator owns. Memory
    // reserved in our DLL and released inside the game's is the heap mistake
    // this project already paid for once, and it does not fail at the call.
    // It fails later, somewhere else, with the campaign unsaved.
    //
    // So the orders come from the API that was made for the question --
    // getPlayerTaskProbability, "is this possible against that, and how
    // likely" -- and the words come from L10n. Reading Kenshi's own wording
    // would be better and is what the convention asks for; it is not on offer
    // here, because Kenshi never renders these words without a mouse. That is
    // the case the convention names as the exception, and this is it.
    // One line of the order list.
    struct ActionOption
    {
        TaskType task;
        std::string label;
        unsigned percent;
        bool percentKnown;
        bool buildingInventory;
        bool nativeUse;

        ActionOption() : task(NULL_TASK), percent(0), percentKnown(false),
                         buildingInventory(false), nativeUse(false) { }
    };

    typedef std::vector<ActionOption> Actions;

    Actions g_actions;

    // The last chance the game reported, kept only so the log line that drops
    // an order can say the number instead of just the verdict.
    long long g_lastChance = 0;

    // What getPlayerTaskProbability actually answers, measured on 3 Sep 2026
    // and NOT what its name suggests.
    //
    // It was read here as "is this order possible against that target", and a
    // sweep of all 291 tasks against an ally, a barman, a mercenary, a book, an
    // iron deposit and a safe returned the same two every time: 228
    // STEALTH_KNOCKOUT and 246 KIDNAP_ORDER. Those are precisely Kenshi's two
    // orders that show the player a percentage.
    //
    // So it answers "does this task have a success chance, and what is it".
    // False means "no number to show", not "impossible" -- which is why
    // filtering on it produced an empty list for everything in the world. The
    // number is already a percentage, and it can come back NEGATIVE, which is
    // the game saying there is no chance at all. That is worth acting on.
    enum Chance
    {
        ChanceNone,     // the game has no percentage for this
        ChanceSome,     // it has one, and it is above zero
        ChanceHopeless  // it has one, and it is zero or less
    };

    Chance AskChance(RootObject* target, TaskType task, unsigned& percent)
    {
        percent = 0;
        if (::ou == NULL || ::ou->player == NULL)
        {
            return ChanceNone;
        }
        float probability = 0.0f;
        if (!::ou->player->getPlayerTaskProbability(task, target, probability))
        {
            return ChanceNone;
        }
        g_lastChance = static_cast<long long>(probability);
        if (probability <= 0.0f)
        {
            return ChanceHopeless;
        }
        // Already a percentage: the ally who could be knocked out came back as
        // 48.33, not as 0.4833.
        float scaled = probability;
        if (scaled > 100.0f) scaled = 100.0f;
        percent = static_cast<unsigned>(scaled + 0.5f);
        return ChanceSome;
    }

    void AddOrder(RootObject* target, TaskType task, const char* key)
    {
        ActionOption option;
        option.task = task;
        option.label = L10n::T(key);
        const Chance chance = AskChance(target, task, option.percent);
        if (chance == ChanceHopeless)
        {
            // The game put a number on this one and the number says no. Better
            // not to offer it at all than to offer it and have nothing happen,
            // which from here is indistinguishable from the mod being broken.
            Log::Write(std::string("Sonar:   dropped ") + key + ": chance " +
                       Text::Signed(g_lastChance) + ".");
            return;
        }
        option.percentKnown = chance == ChanceSome;
        g_actions.push_back(option);
    }

    // Verified against Steam 1.0.65 via RE_Kenshi's RVA table (6 Sep 2026):
    // playerControl calls Character::hasDialogue before offering task 12.
    // It delegates to Dialogue::hasDialogue_Accurate, which assesses event
    // EV_PLAYER_TALK_TO_ME and its conditions, including interruption dialogue.
    // hasDialogueEvent only checks for a list; it does not assess its lines.
    // Use the SDK call, never the version-specific addresses used to inspect it.
    bool OffersTalk(Character* who)
    {
        const bool available = who != NULL && who->dialogue != NULL &&
            !who->isDead() && !who->isDown() && !who->isUnconcious() &&
            who->hasDialogue();
        Log::Write("Sonar: Talk to " +
                   (who != NULL ? who->getName() : std::string("(gone)")) +
                   (available ? " offered" : " omitted") +
                   " by character state and Character::hasDialogue.");
        return available;
    }

    // The handle at Character::carryingObject is reciprocal: on the passenger
    // it names the carrier. Steam 1.0.65 ContextMenu::showContextMenu checks
    // isBeingCarried before offering PUT_DOWN_OBJECT (69).
    TaskType CarryOrder(Character* actor, Character* target)
    {
        if (actor == NULL || target == NULL || actor == target ||
            !actor->isPlayerCharacter()) return NULL_TASK;
        if (target->isBeingCarried())
        {
            if (actor->isBeingCarried() || actor->isDead() || actor->isDown() ||
                actor->isUnconcious() || !actor->isCarryingSomething)
                return NULL_TASK;
            const hand passenger = actor->getCarryingObject();
            const hand carrier = target->getCarryingObject();
            return passenger.isValid() && carrier.isValid() &&
                passenger.getCharacter() == target && carrier.getCharacter() == actor
                ? PUT_DOWN_OBJECT : NULL_TASK;
        }
        return target->isDead() || target->isDown() || target->isUnconcious()
            ? LIFT_PERSON : NULL_TASK;
    }

    // Use the native order entry point for this carrier only. The selection
    // dispatcher would also order other selected carriers to drop passengers.
    // Its false addDontClear translates to true clear in Character::addOrder.
    bool RequestPutDown(Character* actor, Character* target)
    {
        if (CarryOrder(actor, target) != PUT_DOWN_OBJECT) return false;
        const Ogre::Vector3 position = actor->getPosition();
        Building* indoors = Navigation::IndoorsFor(actor, actor, position);
        Log::Write("Sonar: requesting Put down [task 69], carrier " +
                   actor->getHandle().toString() + ", passenger " +
                   target->getHandle().toString() + ".");
        actor->addOrder(indoors, PUT_DOWN_OBJECT, target, false, true, position);
        return true;
    }

    // What can be done to this, worked out from what it IS.
    //
    // The target's own nature is the only thing that answers this reliably, and
    // the accessors are the ones P2-2's building filter already leans on. Kept
    // deliberately small: an order that is offered and does nothing is worse
    // than one that is missing, because from here the two sound the same.
    void BuildActions(RootObject* target, const Entry& entry, Filter filter)
    {
        g_actions.clear();

        // Always, and first: you can walk to anything the list can name.
        AddOrder(target, MOVE_CUS_ORDERED, "order.move");

        if (entry.type == CHARACTER)
        {
            Character* who = entry.handle.getCharacter();
            const bool down = who != NULL &&
                (who->isDead() || who->isDown() || who->isUnconcious());
            if (who != NULL && !down && !who->isBeingCarried())
            {
                if ((filter == FilterAllies || filter == FilterNeutrals) &&
                    !IsHostile(target))
                {
                    AddOrder(target, FOLLOW_PLAYER_ORDER, "order.follow");
                    AddOrder(target, BODYGUARD, "order.bodyguard");
                }
                if (OffersTalk(who))
                {
                    AddOrder(target, PLAYER_TALK_TO, "order.talk");
                }
                AddOrder(target, FOCUSED_MELEE_ATTACK, "order.attack");
                // These two are the pair the game computes a chance for, so
                // they carry their odds and vanish when the odds are nil.
                AddOrder(target, STEALTH_KNOCKOUT, "order.knockout");
                AddOrder(target, KIDNAP_ORDER, "order.kidnap");
            }
            else if (who != NULL)
            {
                AddOrder(target, FIRST_AID_ORDER, "order.first_aid");
                const TaskType carry = CarryOrder(SelectedCharacter(), who);
                if (carry == LIFT_PERSON) AddOrder(target, carry, "order.carry");
                else if (carry == PUT_DOWN_OBJECT) AddOrder(target, carry, "order.put_down");
                AddOrder(target, LOOT_TARGET, "order.loot");
                AddOrder(target, STRIP_TARGETS_WEAPONS, "order.disarm");
            }
            return;
        }

        if (entry.type == ITEM || entry.type == WEAPON ||
            entry.type == ARMOUR || entry.type == CROSSBOW || entry.type == CONTAINER)
        {
            AddOrder(target, PICKUP, "order.pick_up");
            return;
        }

        Building* building = entry.handle.getBuilding();
        if (building == NULL)
        {
            return;
        }

        // One question per capability, and no guessing at what kind of usable
        // thing it is. Kenshi separates a bed from a furnace by C++ class, and
        // there is no RTTI across these DLL boundaries: offering "use" for all
        // of them says less than Kenshi would, and says nothing false.
        if (building->isDoor())
        {
            AddOrder(target, OPEN_DOOR, "order.open_door");
            AddOrder(target, CLOSE_DOOR, "order.close_door");
            if (building->hasDoorLock())
            {
                AddOrder(target, UNLOCK_DOOR_PLAYER_ORDER, "order.unlock_door");
                AddOrder(target, LOCK_DOOR, "order.lock_door");
                AddOrder(target, PICK_LOCK, "order.pick_lock");
            }
            AddOrder(target, BASH_DOOR, "order.bash_door");
        }
        if (building->hasInterior())
        {
            AddOrder(target, ENTER_BUILDING, "order.enter");
        }
        if (building->isAShop())
        {
            AddOrder(target, SHOPPING, "order.shop");
        }
        const int nativeTask = World::DefaultUseTask(building);
        if (nativeTask != NULL_TASK && nativeTask != MOVE_CUS_ORDERED &&
            nativeTask != LOOT_TARGET)
        {
            const size_t before = g_actions.size();
            AddOrder(target, static_cast<TaskType>(nativeTask), "order.use");
            if (g_actions.size() > before) g_actions.back().nativeUse = true;
        }
        GameData* data = building->getGameData();
        Log::Write("Sonar: building actions [" + entry.handle.toString() +
                   "]; FCS " + (data != NULL ? data->stringID : std::string("?")) +
                   "; function " + Text::Signed(static_cast<int>(building->getSpecialFunction())) +
                   "; default task " + Text::Signed(nativeTask) +
                   "; inventory " + (building->getInventory() != NULL ? "yes" : "no") + ".");
        if (Loot::CanOpenBuilding(entry.handle))
        {
            // Opening a window is not an AI order. In particular it must not
            // replace the mining task, or use a made-up TaskType/probability.
            ActionOption option;
            option.buildingInventory = true;
            option.label = L10n::T("order.resource_inventory");
            g_actions.push_back(option);
        }
        if (building->canDismantle())
        {
            AddOrder(target, DISMANTLE, "order.dismantle");
        }
        if (building->isDamaged())
        {
            AddOrder(target, REPAIR, "order.repair");
        }
    }

    // Asks the game about every task it has and writes down what came back.
    //
    // Off by default now, because it has answered the question it was added
    // for. Two sweeps on 3 Sep 2026 settled both oracles this step had:
    //
    //   getPlayerTaskProbability  accepts exactly two of the 291 tasks against
    //                             any target -- 228 STEALTH_KNOCKOUT and 246
    //                             KIDNAP_ORDER -- because it reports a success
    //                             chance and only those two have one.
    //   isOrderValidForSelection  answered yes to 290 of 290. It filters
    //                             nothing and cannot be used to build a list.
    //
    // Which is why the list is built from what the target IS. The setting stays
    // because the next question about Kenshi's tasks will want it, and because
    // a measurement that took one evening should not need reimplementing.
    //
    // The log is opened and closed per line, so if a task number ever brought
    // the game down, the last line written names where it got to.
    void ProbeAllOrders(RootObject* target, const std::string& name)
    {
        if (!Config::SonarProbeAllOrders() || ::ou == NULL || ::ou->player == NULL)
        {
            return;
        }
        std::string chances;
        unsigned withChance = 0;
        for (int task = 1; task < 291; ++task)
        {
            if ((task % 32) == 0)
            {
                Log::Write("Sonar: probe reached task " + Text::Number(task) + ".");
            }
            float probability = 0.0f;
            if (!::ou->player->getPlayerTaskProbability(
                    static_cast<TaskType>(task), target, probability))
            {
                continue;
            }
            ++withChance;
            if (!chances.empty()) chances += ", ";
            chances += Text::Number(task) + "=" +
                       Text::Signed(static_cast<long long>(probability));
        }
        Log::Write("Sonar: probe of " + name + ": " + Text::Number(withChance) +
                   " tasks carry a chance: " + chances);
    }

    std::string ActionRow(size_t index)
    {
        const ActionOption& option = g_actions[index];
        std::string text = option.label;
        if (option.percentKnown)
        {
            text = Append(text, L10n::Format("sonar.chance",
                Text::Number(option.percent)));
        }
        // Its own count, not the sonar's: the list being walked here is the
        // orders, and "two of six" has to be six orders and not six neighbours.
        return Append(text, L10n::Format("ui.position",
            Text::Number(index + 1), Text::Number(g_actions.size())));
    }

    void AnnounceAction()
    {
        if (g_actions.empty())
        {
            return;
        }
        if (g_actionIndex >= g_actions.size())
        {
            g_actionIndex = 0;
        }
        const std::string text = ActionRow(g_actionIndex);
        Log::Write("Sonar: action " + text);
        Speech::Say(text, Speech::Interrupt, "sonar-action");
    }

    void CloseActions()
    {
        g_actionsOpen = false;
        g_actionIndex = 0;
        g_actionTarget.clear();
        g_actions.clear();
        g_actionHandle.setNull();
    }

    // What else can be done to the row under the cursor: the shifted right
    // click, without the mouse and without Kenshi's menu.
    bool OpenActions(const Entry* entry, Filter filter)
    {
        if (entry == NULL)
        {
            Speech::Say(L10n::T("sonar.order_needs_row"), Speech::Interrupt,
                        "sonar-order");
            return false;
        }
        if (entry->staircase)
        {
            Speech::Say(L10n::T("world.stairs_no_access"), Speech::Interrupt,
                        "sonar-order");
            return false;
        }
        RootObject* target = TargetOf(*entry);
        if (target == NULL)
        {
            Log::Write("Sonar: the target of the order list is gone: " + entry->name + ".");
            Speech::Say(L10n::Format("sonar.order_gone", entry->name),
                        Speech::Interrupt, "sonar-order");
            return false;
        }

        g_actionHandle = entry->handle;
        g_actionTarget = entry->name;
        g_actionIndex = 0;
        BuildActions(target, *entry, filter);
        ProbeAllOrders(target, entry->name);

        if (g_actions.empty())
        {
            Log::Write("Sonar: no orders are possible against " + entry->name + ".");
            const std::string name = g_actionTarget;
            CloseActions();
            Speech::Say(L10n::Format("sonar.actions_none", name),
                        Speech::Interrupt, "sonar-action");
            return false;
        }

        g_actionsOpen = true;
        Log::Write("Sonar: " + Text::Number(g_actions.size()) +
                   " orders are possible against " + entry->name + ".");
        for (size_t i = 0; i < g_actions.size(); ++i)
        {
            Log::Write("Sonar:   order " + Text::Number(i + 1) + ": " +
                       ActionRow(i) + " [task " +
                       Text::Number(static_cast<unsigned>(g_actions[i].task)) + "]");
        }
        Speech::Say(L10n::Format("sonar.actions_open", g_actionTarget,
                                 Text::Number(g_actions.size())),
                    Speech::Interrupt, "sonar-action");
        AnnounceAction();
        return true;
    }

    // Gives the order the cursor is on.
    //
    // addOrderSelectedCharacters is the one the roadmap named for this, and it
    // takes the task by number, so nothing here depends on a widget being on
    // screen or on a pointer surviving a frame.
    void ActivateAction()
    {
        if (g_actions.empty() || g_actionIndex >= g_actions.size())
        {
            const std::string gone = L10n::T("sonar.actions_gone");
            CloseActions();
            Speech::Say(gone, Speech::Interrupt, "sonar-action");
            return;
        }
        RootObject* target = g_actionHandle.isValid()
            ? g_actionHandle.getRootObject() : NULL;
        if (target == NULL || ::ou == NULL || ::ou->player == NULL)
        {
            const std::string name = g_actionTarget;
            CloseActions();
            Speech::Say(L10n::Format("sonar.order_gone", name),
                        Speech::Interrupt, "sonar-order");
            return;
        }

        const ActionOption option = g_actions[g_actionIndex];
        if (option.nativeUse && World::DefaultUseTask(target) != option.task)
        {
            Log::Write("Sonar: Use rejected; native task or building capability changed.");
            CloseActions();
            Speech::Say(L10n::T("sonar.actions_gone"), Speech::Interrupt, "sonar-order");
            return;
        }
        if (option.buildingInventory)
        {
            Loot::RequestBuilding(g_actionHandle);
            CloseActions();
            return;
        }
        if ((option.task == FOLLOW_PLAYER_ORDER || option.task == BODYGUARD) &&
            (target->isUnconcious() || IsHostile(target) ||
             g_actionHandle.getCharacter() == NULL ||
             g_actionHandle.getCharacter()->isDead() ||
             g_actionHandle.getCharacter()->isDown()))
        {
            CloseActions();
            Speech::Say(L10n::T("sonar.actions_gone"), Speech::Interrupt, "sonar-order");
            return;
        }
        if (option.task == PLAYER_TALK_TO &&
            !OffersTalk(g_actionHandle.getCharacter()))
        {
            const std::string targetName = g_actionTarget;
            CloseActions();
            Speech::Say(L10n::Format("sonar.talk_unavailable", targetName),
                        Speech::Interrupt, "sonar-order");
            return;
        }
        Character* who = SelectedCharacter();
        if (option.task == LIFT_PERSON &&
            CarryOrder(who, g_actionHandle.getCharacter()) != LIFT_PERSON)
        {
            Log::Write("Sonar: Carry rejected; passenger state changed.");
            CloseActions();
            Speech::Say(L10n::T("order.carry_changed"), Speech::Interrupt, "sonar-order");
            return;
        }
        if (option.task == PUT_DOWN_OBJECT)
        {
            const std::string actorName = who != NULL ? who->getName() : std::string();
            const std::string targetName = g_actionTarget;
            const bool requested = RequestPutDown(who, g_actionHandle.getCharacter());
            if (requested) Navigation::Reset();
            else Log::Write("Sonar: Put down rejected; carrier or passenger state changed.");
            CloseActions();
            Speech::Say(requested
                ? L10n::Format("order.put_down_requested", actorName, targetName)
                : L10n::T("order.carry_changed"), Speech::Interrupt, "sonar-order");
            return;
        }
        if (option.task == LOOT_TARGET)
        {
            Loot::Request(g_actionHandle);
            CloseActions();
            return;
        }
        if (option.task == MOVE_CUS_ORDERED)
        {
            Navigation::OrderToTarget(who, g_actionHandle, g_actionTarget);
            CloseActions();
            return;
        }
        const std::string name = who != NULL ? who->getName() : std::string();
        const std::string targetName = g_actionTarget;

        const Ogre::Vector3 origin = who != NULL ? who->getPosition() : target->getPosition();
        const Ogre::Vector3 waypoint = target->getPositionForWaypoint(origin);
        Building* indoors = Navigation::IndoorsFor(who, target, waypoint);
        if (option.task == DISMANTLE) Dismantle::Requested(g_actionHandle);
        ::ou->player->addOrderSelectedCharacters(
            indoors, option.task, target, false, false, waypoint);
        // A contextual order replaces the earlier walk. Do not keep announcing
        // progress or arrival at that obsolete destination while following.
        Navigation::Reset();

        Log::Write("Sonar: gave the order " + option.label + " against " +
                   targetName + " [task " +
                   Text::Number(static_cast<unsigned>(option.task)) + "].");
        CloseActions();

        const std::string text = name.empty()
            ? L10n::Format("sonar.order_action_anonymous", targetName, option.label)
            : L10n::Format("sonar.order_action", name, targetName, option.label);
        Speech::Say(text, Speech::Interrupt, "sonar-order");
    }

    void MoveAction(int step)
    {
        if (g_actions.empty())
        {
            const std::string gone = L10n::T("sonar.actions_gone");
            CloseActions();
            Speech::Say(gone, Speech::Interrupt, "sonar-action");
            return;
        }
        const int span = static_cast<int>(g_actions.size());
        int next = static_cast<int>(g_actionIndex) + step;
        while (next < 0) next += span;
        while (next >= span) next -= span;
        g_actionIndex = static_cast<size_t>(next);
        AnnounceAction();
    }


    bool QueryLive(Entries& entries, std::string& location, bool describe = true)
    {
        Character* selected = SelectedCharacter();
        if (selected == NULL)
        {
            g_liveHasEntry = false;
            g_liveObserver.setNull();
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "sonar-no-character");
            return false;
        }
        // Like Trade::SameSession, resolve the saved hand during this call.
        // The SDK's overloaded virtual hand equality does not recognise copies
        // of the same object (also measured in Pack::SameOwner).
        if (!g_liveObserver.isValid() || g_liveObserver.getCharacter() != selected)
        {
            g_liveObserver = selected->getHandle();
            g_liveHasEntry = false;
            g_liveIndex = 0;
            Log::Write("Sonar live: observer changed to " + selected->getName() +
                       " [" + g_liveObserver.toString() + "].");
        }
        Query(selected, g_liveFilter, entries, location, false, describe);
        Log::Write(std::string("Sonar live: ") + FilterName(g_liveFilter) +
                   " found " + Text::Number(entries.size()) + " rows. " + location);
        return true;
    }

    std::string LiveCategory(size_t count)
    {
        return L10n::Format(FilterCountKey(g_liveFilter, static_cast<unsigned>(count)),
                            Text::Number(count));
    }

    void SpeakLive(const std::string& text)
    {
        Log::Write("Sonar live: " + text);
        Speech::Say(text, Speech::Interrupt, "sonar-live");
    }

    size_t FindLiveEntry(const Entries& entries)
    {
        if (!g_liveHasEntry) return entries.size();
        // Keep the hand between frames, but compare resolved object identity
        // only inside this scan. Never compare through hand's virtual ==, and
        // never let two failed resolutions match as NULL == NULL.
        RootObject* target = g_liveEntry.staircase ? NULL : TargetOf(g_liveEntry);
        if (!g_liveEntry.staircase && target == NULL) return entries.size();
        for (size_t i = 0; i < entries.size(); ++i)
        {
            const Entry& entry = entries[i];
            if (entry.staircase != g_liveEntry.staircase) continue;
            if (entry.staircase)
            {
                if (entry.x == g_liveEntry.x && entry.y == g_liveEntry.y &&
                    entry.z == g_liveEntry.z && entry.name == g_liveEntry.name) return i;
            }
            else if (TargetOf(entry) == target) return i;
        }
        return entries.size();
    }

    void SelectLiveEntry(const Entries& entries, size_t index)
    {
        g_liveEntry = entries[index];
        g_liveIndex = index;
        g_liveHasEntry = true;
        Log::Write("Sonar live: selected " + g_liveEntry.name + " [" +
                   (g_liveEntry.staircase ? std::string("staircase") :
                    g_liveEntry.handle.toString()) + "] at " +
                   Text::Number(index + 1) + " of " + Text::Number(entries.size()) + ".");
    }

    bool RefreshLiveEntry(const Entries& entries)
    {
        if (!g_liveHasEntry)
        {
            SpeakLive(L10n::T("sonar.live_needs_target"));
            return false;
        }
        const size_t index = FindLiveEntry(entries);
        if (index == entries.size())
        {
            // Never silently substitute the nearest object for an action or
            // repeat: it could be a different person with the same name.
            Log::Write("Sonar live: target missing from refreshed category: " +
                       g_liveEntry.name + " [" + g_liveEntry.handle.toString() +
                       "], handle valid " +
                       Text::Number(g_liveEntry.handle.isValid() ? 1 : 0) + ".");
            SpeakLive(L10n::Format("sonar.live_gone", g_liveEntry.name));
            g_liveHasEntry = false;
            return false;
        }
        SelectLiveEntry(entries, index);
        return true;
    }

    void Close(bool announce, int closingKey)
    {
        if (g_liveActions)
        {
            g_liveActions = false;
            CloseActions();
            Modal::Leave(closingKey);
            return;
        }
        if (!g_open) return;
        g_open = false;
        // The order menu goes first: it is the sonar's own and the world must
        // not start moving with it still up.
        CloseActions();
        Modal::Leave(closingKey);
        g_entries.clear();
        g_location.clear();
        g_index = 0;
        Log::Write("Sonar: closed.");
        if (announce)
        {
            Speech::Say(L10n::T("sonar.closed"), Speech::Interrupt, "sonar-close");
        }
    }
}

namespace Sonar
{
    bool FindCharacters(unsigned radiusMetres, std::vector<hand>& targets, bool& partial)
    {
        targets.clear();
        partial = false;
        Character* selected = SelectedCharacter();
        if (selected == NULL || !selected->isValid() || ::ou == NULL || ::ou->player == NULL)
            return false;
        const float radius = static_cast<float>(radiusMetres) *
            static_cast<float>(Config::SonarUnitsPerMetre());
        const int maximum = static_cast<int>(Config::SonarMaxResults());
        lektor<RootObject*> found;
        ::ou->getCharactersWithinSphere(found, selected->getPosition(), radius,
            radius / 3.0f, radius / 10.0f, maximum, maximum, selected);
        partial = found.size() >= static_cast<size_t>(maximum);
        std::set<RootObject*> seen;
        for (size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            if (object == NULL || object == selected || !object->isValid() ||
                !object->isPhysical() || !seen.insert(object).second) continue;
            Character* character = dynamic_cast<Character*>(object);
            if (character != NULL) targets.push_back(character->getHandle());
        }
        return true;
    }

    bool FindHostiles(unsigned radiusMetres, std::vector<hand>& targets, bool& partial)
    {
        targets.clear();
        partial = false;
        Character* selected = SelectedCharacter();
        if (selected == NULL || !selected->isValid() || ::ou == NULL || ::ou->player == NULL)
            return false;
        Entries entries;
        std::string location;
        Query(selected, FilterHostiles, entries, location, false, false, radiusMetres, &partial);
        for (size_t i = 0; i < entries.size(); ++i) targets.push_back(entries[i].handle);
        return true;
    }

    bool FindNeutrals(unsigned radiusMetres, std::vector<hand>& targets, bool& partial)
    {
        targets.clear();
        partial = false;
        Character* selected = SelectedCharacter();
        if (selected == NULL || !selected->isValid() || ::ou == NULL || ::ou->player == NULL)
            return false;
        Entries entries;
        std::string location;
        Query(selected, FilterNeutrals, entries, location, false, false, radiusMetres, &partial);
        for (size_t i = 0; i < entries.size(); ++i) targets.push_back(entries[i].handle);
        return true;
    }

    void FindAvailableTargets(const std::vector<hand>& targets,
                              std::vector<bool>& available)
    {
        available.assign(targets.size(), false);
        Character* selected = SelectedCharacter();
        if (selected == NULL || targets.empty()) return;
        const Squad squad = ReadSquad();
        const CategoryRules rules = ReadCategoryRules();
        std::vector<Filter> categories(targets.size(), FilterCount);
        bool needed[FilterCount] = {};
        for (size_t i = 0; i < targets.size(); ++i)
        {
            if (!targets[i].isValid() || !targets[i].canCastToRootObject()) continue;
            RootObject* object = targets[i].getRootObject();
            if (object == NULL || object == selected || !object->isValid()) continue;
            Filter category = CharacterCategory(object, squad);
            if (category == FilterCount)
            {
                if (dynamic_cast<Building*>(object) != NULL)
                {
                    std::string why;
                    category = BuildingCategory(object, rules, why);
                }
                else
                {
                    switch (CanonicalType(object->getDataType()))
                    {
                    case ITEM: case WEAPON: case CROSSBOW: case ARMOUR: case CONTAINER:
                        category = FilterItems;
                        break;
                    default: break;
                    }
                }
            }
            categories[i] = category;
            if (category != FilterCount) needed[category] = true;
        }
        for (int category = 0; category < FilterCount; ++category)
        {
            if (!needed[category]) continue;
            Entries entries;
            std::string location;
            Query(selected, static_cast<Filter>(category), entries, location, false, false);
            // Resolve only within this call. Native hand equality is unreliable
            // for copied identifiers; null resolutions must never match.
            std::set<RootObject*> found;
            for (size_t row = 0; row < entries.size(); ++row)
                if (!entries[row].staircase && entries[row].handle.isValid() &&
                    entries[row].handle.canCastToRootObject())
                {
                    RootObject* object = entries[row].handle.getRootObject();
                    if (object != NULL && object->isValid()) found.insert(object);
                }
            for (size_t i = 0; i < targets.size(); ++i)
                if (categories[i] == category && targets[i].isValid() &&
                    targets[i].canCastToRootObject())
                {
                    RootObject* object = targets[i].getRootObject();
                    available[i] = object != NULL && found.find(object) != found.end();
                }
        }
    }

    void ReleaseFocus()
    {
        g_liveActive = false;
    }

    bool OrderTarget(const hand& target, const std::string& name)
    {
        // A world shortcut must never give an order behind another list.
        if (IsOpen() || Modal::Holder() != NULL) return false;
        try
        {
            Entry entry;
            entry.handle = target;
            entry.name = name;
            RootObject* object = TargetOf(entry);
            if (object != NULL) entry.type = CanonicalType(object->getDataType());
            return Order(&entry);
        }
        catch (...)
        {
            Log::Write("Sonar: explicit target order failed: " + name + ".");
            Speech::Say(L10n::T("sonar.unavailable"), Speech::Interrupt,
                        "sonar-order");
            return false;
        }
    }

    bool OpenTargetActions(const hand& target, const std::string& name)
    {
        if (IsOpen() || Modal::Holder() != NULL) return false;
        try
        {
            Entry entry;
            entry.handle = target;
            entry.name = name;
            RootObject* object = TargetOf(entry);
            Filter filter = FilterItems;
            if (object != NULL)
            {
                entry.type = CanonicalType(object->getDataType());
                if (entry.type == CHARACTER)
                    filter = CharacterCategory(object, ReadSquad());
            }

            // g_liveActions supplies the same Backspace/action cleanup as the
            // integrated sonar, without making its live target active. The
            // explicit caller remains the owner when this menu closes.
            if (!Modal::Enter("the explorer target orders")) return false;
            g_liveActions = true;
            if (OpenActions(&entry, filter)) return true;
            Close(false, 0);
        }
        catch (...)
        {
            if (g_liveActions) Close(false, 0);
            Log::Write("Sonar: explicit target action menu failed: " + name + ".");
            Speech::Say(L10n::T("sonar.unavailable"), Speech::Interrupt,
                        "sonar-order");
        }
        return false;
    }

    bool HandleWorldKey(int keyCode, bool shift, bool control, bool alt)
    {
        const Keys::Action action = Keys::WorldOf(keyCode, shift, control, alt);
        const Keys::Action verb = Keys::GameplayOf(keyCode, shift, control, alt);
        const bool category = action == Keys::SonarCategoryPrevious ||
                              action == Keys::SonarCategoryNext;
        const bool item = action == Keys::SonarItemPrevious ||
                          action == Keys::SonarItemNext;
        const bool repeat = action == Keys::Repeat;
        if (!category && !item && (!g_liveActive ||
            (!repeat && verb != Keys::SonarOrder && verb != Keys::SonarActions &&
             verb != Keys::Describe && verb != Keys::MarkerMenu &&
             verb != Keys::TargetStats))) return false;
        if (IsOpen() || Modal::Holder() != NULL) return false;

        const bool entering = !g_liveActive;
        g_liveActive = true;
        try
        {
            Entries entries;
            std::string location;
            if (category)
            {
                const int step = action == Keys::SonarCategoryNext ? 1 : -1;
                g_liveHasEntry = false;
                g_liveIndex = 0;
                // World shortcuts skip empty categories using the current query.
                // One full turn also handles a single populated category or none;
                // the independent Alt+A list still visits every category.
                for (int tried = 0; tried < FilterCount; ++tried)
                {
                    g_liveFilter = static_cast<Filter>(
                        (static_cast<int>(g_liveFilter) + step + FilterCount) % FilterCount);
                    if (!QueryLive(entries, location, false)) return true;
                    if (!entries.empty())
                    {
                        SpeakLive(LiveCategory(entries.size()));
                        return true;
                    }
                }
                SpeakLive(L10n::T("sonar.live_empty"));
                return true;
            }
            if (!QueryLive(entries, location)) return true;
            if (item)
            {
                const bool next = action == Keys::SonarItemNext;
                const size_t count = entries.size();
                if (count == 0)
                {
                    g_liveHasEntry = false;
                    SpeakLive(LiveCategory(0));
                    return true;
                }
                const size_t found = FindLiveEntry(entries);
                size_t index;
                if (!g_liveHasEntry)
                    index = next ? 0 : count - 1;
                else if (found != count)
                    index = next ? (found + 1) % count : (found + count - 1) % count;
                else
                {
                    // The old row disappeared. Continue at its former place
                    // (or before it when going back), bounded by the fresh list.
                    const size_t slot = (std::min)(g_liveIndex, count);
                    index = next ? slot % count : (slot + count - 1) % count;
                }
                SelectLiveEntry(entries, index);
                const std::string row = Row(entries, g_liveFilter, index, false);
                SpeakLive(entering ? Append(LiveCategory(count), row) : row);
                return true;
            }
            if (repeat && !g_liveHasEntry)
            {
                SpeakLive(LiveCategory(entries.size()));
                return true;
            }
            if (verb == Keys::TargetStats)
            {
                // Keep the selected identity even if its current state moved
                // it to another category. QueryLive already checked observer
                // changes; Open validates the retained hand without retargeting.
                if (g_liveHasEntry) TargetInfo::Open(g_liveEntry.handle);
                else SpeakLive(L10n::T("sonar.live_needs_target"));
                return true;
            }
            if (!RefreshLiveEntry(entries)) return true;
            if (verb == Keys::MarkerMenu)
            {
                Markers::OpenTarget(g_liveEntry.handle, g_liveEntry.name);
            }
            else if (repeat)
            {
                SpeakLive(Row(entries, g_liveFilter, g_liveIndex, false));
            }
            else if (verb == Keys::SonarOrder)
            {
                Order(&g_liveEntry);
            }
            else if (verb == Keys::Describe)
            {
                const std::string description = Descriptions::Read(TargetOf(g_liveEntry));
                SpeakLive(description.empty() ? L10n::T("sheet.no_description") : description);
            }
            else if (verb == Keys::SonarActions)
            {
                // Only the explicitly requested order menu borrows pause and
                // input. Browsing and Enter never enter a modal session.
                if (!Modal::Enter("the sonar orders")) return true;
                g_liveActions = true;
                if (!OpenActions(&g_liveEntry, g_filter)) Close(false, 0);
            }
        }
        catch (...)
        {
            if (g_liveActions) Close(false, 0);
            g_liveHasEntry = false;
            Log::Write("Sonar live: query failed; target cleared.");
            SpeakLive(L10n::T("sonar.unavailable"));
        }
        return true;
    }

    bool IsOpen()
    {
        return g_open || g_liveActions;
    }

    void Open()
    {
        try
        {
            if (IsOpen() || ::ou == NULL || ::ou->player == NULL) return;

            Character* selected = ::ou->player->selectedCharacter.getCharacter();
            if (selected == NULL)
            {
                Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                            "sonar-no-character");
                return;
            }

            if (!Modal::Enter("the sonar")) return;
            ReleaseFocus();

            // Every opening starts on the same list, so the first thing heard
            // is always the same kind of thing. A filter remembered across
            // openings would mean Alt+A answered a question asked ten minutes
            // ago.
            g_filter = FilterAllies;
            Query(selected, g_filter, g_entries, g_location);

            g_index = 0;
            g_open = true;
            Log::Write("Sonar: opened at " + g_location + ". Filter " +
                       FilterName(g_filter) + " found " +
                       Text::Number(g_entries.size()) + " rows.");
            Announce();
        }
        catch (...)
        {
            Modal::Abandon();
            g_entries.clear();
            g_location.clear();
            g_open = false;
            Log::Write("Sonar: failed while building the nearby-object list.");
            Speech::Say(L10n::T("sonar.unavailable"), Speech::Interrupt,
                        "sonar-unavailable");
        }
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!IsOpen()) return;

            const Keys::Action verb =
                Keys::GameplayOf(keyCode, shift, control, alt);
            const Keys::Action action = Keys::Of(keyCode, shift);

            // Kenshi's order menu, while it is up, owns the keyboard: it is a
            // list inside a list, and the outer one must not move underneath
            // it. Back closes the menu and leaves the sonar exactly where it
            // was, which is the point of having two levels at all.
            if (g_actionsOpen)
            {
                if (action == Keys::Back)
                {
                    const std::string name = g_actionTarget;
                    if (g_liveActions) Close(false, keyCode);
                    else CloseActions();
                    Speech::Say(L10n::Format("sonar.actions_closed", name),
                                Speech::Interrupt, "sonar-action");
                    return;
                }
                if (verb == Keys::SonarOrder)
                {
                    ActivateAction();
                    // Taking an order is the end of the errand. The list closes
                    // so the world can start moving again and carry it out.
                    Close(false, keyCode);
                    return;
                }
                if (action == Keys::Next)      { MoveAction(1);  return; }
                if (action == Keys::Previous)  { MoveAction(-1); return; }
                return;
            }

            if (action == Keys::Back)
            {
                Close(true, keyCode);
                return;
            }
            if (verb == Keys::TargetStats)
            {
                const Entry* entry = CurrentEntry();
                TargetInfo::Open(entry != NULL ? entry->handle : hand(), true);
                return;
            }
            if (verb == Keys::MarkerMenu)
            {
                const Entry* entry = CurrentEntry();
                if (entry != NULL) Markers::OpenTarget(entry->handle, entry->name, true);
                else Speech::Say(L10n::T("markers.no_target"), Speech::Interrupt, "markers");
                return;
            }
            if (verb == Keys::SonarOrder)
            {
                if (Order(CurrentEntry()))
                {
                    // Same reasoning as above: the order was the errand, and
                    // leaving the list open would leave the world frozen with
                    // an order waiting in it.
                    Close(false, keyCode);
                }
                return;
            }
            if (verb == Keys::SonarActions)
            {
                OpenActions(CurrentEntry(), g_filter);
                return;
            }
            if (verb == Keys::Describe)
            {
                const Entry* entry = CurrentEntry();
                RootObject* target = entry != NULL ? TargetOf(*entry) : NULL;
                const std::string text = Descriptions::Read(target);
                Speech::Say(text.empty() ? L10n::T("sheet.no_description") : text,
                            Speech::Interrupt, "sonar-description");
                return;
            }
            if (action == Keys::Increase || action == Keys::Decrease)
            {
                // Left and right change what the list is a list of, and the
                // cursor returns to the guide, which names the new one by
                // counting it. The scan is re-run rather than filtered in
                // place: each filter asks the game a different question, and
                // the answers are what make the row cap mean something.
                const int step = action == Keys::Increase ? 1 : -1;
                int next = static_cast<int>(g_filter) + step;
                while (next < 0) next += FilterCount;
                while (next >= FilterCount) next -= FilterCount;
                const Filter previous = g_filter;
                g_filter = static_cast<Filter>(next);
                if (!Rescan())
                {
                    g_filter = previous;
                    Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                                "sonar-no-character");
                    return;
                }
                Log::Write(std::string("Sonar: filter ") + FilterName(g_filter) +
                           " found " + Text::Number(g_entries.size()) + " rows.");
                Announce();
                return;
            }
            if (Ring::Move(action, g_index, g_entries.size()))
            {
                Announce();
            }
        }
        catch (...)
        {
            Log::Write("Sonar: failed while moving the cursor; closing it safely.");
            Close(false, 0);
        }
    }

    void Reset()
    {
        CloseActions();
        Close(false, 0);
        g_liveFilter = FilterAllies;
        g_liveActive = false;
        g_liveHasEntry = false;
        g_liveIndex = 0;
        g_liveEntry = Entry();
        g_liveObserver.setNull();
    }
}
