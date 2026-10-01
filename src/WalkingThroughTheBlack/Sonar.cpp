// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Sonar.h"
#include "RegionMap.h"
#include "SonarCategories.h"
#include "Bearings.h"
#include "Config.h"
#include "Descriptions.h"
#include "ContextAccess.h"
#include "DefaultAction.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Loot.h"
#include "Markers.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "Modal.h"
#include "Navigation.h"
#include "Listener.h"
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

    // Everything a row is measured against: the camera centre, heading and floor. The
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

    struct NearbyBuildingDistance
    {
        bool operator()(const Sonar::NearbyBuilding& a,
                        const Sonar::NearbyBuilding& b) const
        {
            return a.distance != b.distance ? a.distance < b.distance :
                a.name < b.name;
        }
    };

    typedef std::vector<Entry> Entries;

    Entries g_entries;
    bool g_partial = false;
    bool g_livePartial = false;
    std::string g_location;
    size_t g_index = 0;
    Filter g_filter = FilterAllies;
    bool g_open = false;

    Filter g_liveFilter = FilterAllies;
    bool g_liveActive = false;
    bool g_liveDialogueOnly = false;
    bool g_liveFallenOnly = false;
    bool g_liveFightingOnly = false;
    bool g_categoryTapArmed = false;
    bool g_categoryDoubleTap = false;
    DWORD g_categoryTapAt = 0;
    Keys::Action g_categoryTapAction = Keys::None;
    bool g_liveHasEntry = false;
    // An action menu opened directly from a world cursor, without g_open.
    // The caller keeps its own target/focus while this session owns input.
    bool g_liveActions = false;
    Entry g_liveEntry;
    size_t g_liveIndex = 0;
    std::string g_liveObserver;

    // Spoken cursor over the held-right native menu. ContextAccess owns its
    // lifetime and revalidates the visible rows; Sonar retains only snapshots.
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

    // Where the camera is, which is the other half of this list and the half
    // that has to be said first: every clock position in it is relative to the
    // heading, and a player who cannot see has no other way to learn it.
    std::string Where(const Viewpoint& from,
                      const Ogre::Vector3& origin)
    {
        // A heading the mod could not read is said as missing, never guessed.
        // The clock positions still need a frame of reference and fall back to
        // +Z, but claiming to face north when nothing said so would make every
        // direction on the list wrong in a way the player cannot detect.
        std::string text = from.facingKnown
            ? L10n::Format("sonar.facing", L10n::T(Bearings::Compass(from)))
            : L10n::T("sonar.facing_unknown");

        TownBase* town = ::shou != NULL && ::shou->townList != NULL
            ? ::shou->townList->getNearestWithinItsRadius(origin, false) : NULL;
        if (town != NULL && town != ::shou->townList->getNullTown() &&
            town->withinBordersRange(origin,
                static_cast<float>(Config::ExplorerTownBordersPercent()) / 100.0f))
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

        const RegionMap::Place place = RegionMap::Read(origin.x, origin.y, origin.z);
        if (!place.biome.empty()) text = Append(text, L10n::Format("sonar.biome", place.biome));
        if (!place.region.empty()) text = Append(text, L10n::Format("sonar.region", place.region));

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
                   bool describe, bool* partial)
    {
        lektor<RootObject*> found;
        ::ou->getObjectsWithinSphere(found, origin, radius, type, maximum,
                                     selected);
        if (partial != NULL && found.size() >= static_cast<size_t>(maximum)) *partial = true;
        for (size_t i = 0; i < found.size(); ++i)
        {
            AddObject(found[static_cast<unsigned int>(i)], selected, from, seen, entries, audit, describe);
        }
    }

    void Query(Character* selected, Filter filter, Entries& entries,
               std::string& location, bool audit = true, bool describe = true,
               unsigned radiusMetres = 0, bool* partial = NULL,
               bool classificationAudit = false, bool dialogueOnly = false,
               bool fallenOnly = false, bool fightingOnly = false)
    {
        entries.clear();
        location.clear();
        if (partial != NULL) *partial = false;

        Viewpoint from;
        if (!Listener::Read(from)) throw 0;
        const Ogre::Vector3 origin(from.x, from.y, from.z);
        Character* excluded = Listener::Follows(selected) ? selected : NULL;

        if (describe) location = Where(from, origin);

        if (audit) Log::Write("Sonar: measuring from camera " +
                   Text::Signed(static_cast<long long>(origin.x)) + "," +
                   Text::Signed(static_cast<long long>(origin.y)) + "," +
                   Text::Signed(static_cast<long long>(origin.z)) +
                   "; floor " + Text::Signed(from.floor) +
                   "; excluded " + (excluded != NULL ? excluded->getName() : std::string("none")) +
                   "; units per metre " +
                   Text::Number(Config::SonarUnitsPerMetre()) + ".");

        const float radius =
            static_cast<float>(radiusMetres != 0 ? radiusMetres : Config::SonarRadiusMetres()) *
            static_cast<float>(Config::SonarUnitsPerMetre());
        const int maximum = static_cast<int>(Config::SonarMaxResults());
        std::set<RootObject*> seen;

        if (fightingOnly)
        {
            // Fighting can belong to any faction or species. The followed
            // character remains eligible because this is a state query rather
            // than the ordinary nearby-neutral/resource category.
            lektor<RootObject*> found;
            ::ou->getCharactersWithinSphere(found, origin, radius,
                                            radius / 3.0f, radius / 10.0f,
                                            maximum, maximum, NULL);
            if (partial != NULL && found.size() >= static_cast<size_t>(maximum)) *partial = true;
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                if (IsFightingUnit(object))
                    AddObject(object, NULL, from, seen, entries, audit, describe);
            }
        }
        else switch (filter)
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
                AddObject(squad[static_cast<unsigned int>(i)], excluded, from,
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
        case FilterMisc:
        {
            const CategoryRules rules = ReadCategoryRules();
            std::vector<World::Staircase> stairs;
            bool partialStairs = false;
            if (filter == FilterNavigation)
                World::FindStaircases(origin.x, origin.y, origin.z, radius,
                                     excluded, stairs, audit && Config::LogScreens(), partialStairs);
            if (partial != NULL && partialStairs) *partial = true;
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
            const int buildingLimit = static_cast<int>(BuildingScanLimit());
            ::ou->getObjectsWithinSphere(found, origin, radius, BUILDING,
                                         buildingLimit, excluded);
            if (partial != NULL && found.size() >= static_cast<size_t>(buildingLimit)) *partial = true;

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
            const bool logging = (audit || classificationAudit) && Config::LogScreens();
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
                    AddObject(object, excluded, from, seen, entries, audit, describe);
                }
                else
                {
                    ++dropped;
                }
            }
            std::string diagnostic;
            if (logging) diagnostic = std::string("Sonar: ") + FilterName(filter) + " scanned " +
                       Text::Number(found.size()) + ", with doors " +
                       Text::Number(judged.size()) + ", kept " +
                       Text::Number(kept) + ", dropped " +
                       Text::Number(dropped) + "; candidate limit " + Text::Signed(buildingLimit) + ".";
            for (std::map<std::string, unsigned>::const_iterator at =
                     keptTally.begin(); at != keptTally.end(); ++at)
            {
                diagnostic += "\nSonar: kept " + Text::Number(at->second) + " x " +
                           at->first + ".";
            }
            for (std::map<std::string, unsigned>::const_iterator at =
                     droppedTally.begin(); at != droppedTally.end(); ++at)
            {
                diagnostic += "\nSonar: dropped " + Text::Number(at->second) + " x " +
                           at->first + ".";
            }
            if (!diagnostic.empty()) Log::Write(diagnostic);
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
                AddSphere(types[i], origin, radius, maximum, excluded, from,
                          seen, entries, audit, describe, partial);
            }
            break;
        }

        case FilterHostiles:
        case FilterNeutrals:
        {
            const Squad squad = ReadSquad();
            // Fallen units can belong to any faction, including the camera's
            // followed player character. Keep the same spatial query limits.
            Character* characterExcluded = fallenOnly ? NULL : excluded;
            lektor<RootObject*> found;
            ::ou->getCharactersWithinSphere(found, origin, radius,
                                            radius / 3.0f, radius / 10.0f,
                                            maximum, maximum, characterExcluded);
            if (partial != NULL && found.size() >= static_cast<size_t>(maximum)) *partial = true;
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                if (fallenOnly ? IsFallenUnit(object) :
                    (CharacterCategory(object, squad) == filter &&
                     (filter != FilterNeutrals || IsConsciousNonCombatUnit(object)) &&
                     (!dialogueOnly || HasAvailableDialogue(object))))
                    AddObject(object, characterExcluded, from, seen, entries, audit, describe);
            }
            break;
        }

        case FilterCount:
        default:
            break;
        }

        std::sort(entries.begin(), entries.end(), ByDistance());
        const unsigned resultLimit = ResultLimit(filter);
        if (entries.size() > resultLimit)
        {
            if (partial != NULL) *partial = true;
            entries.resize(resultLimit);
        }
        if ((audit || classificationAudit) && Config::LogScreens())
            Log::Write(std::string("Sonar results: ") + FilterName(filter) + "; rows " +
                Text::Number(entries.size()) + "; limit " + Text::Number(resultLimit) +
                (partial != NULL && *partial ? "; partial." : "; no reported truncation."));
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
        if (g_partial) text = Append(text, L10n::T("sonar.partial"));
        return Append(text, Ring::Position(0, g_entries.size()));
    }

    std::string Row(const Entries& entries, Filter filter, size_t entryIndex,
                    bool withGuide = true)
    {
        const Entry& entry = entries[entryIndex];
        std::string text = entry.description;

        // Resolve only the spoken row, never every scanned character. Alt+L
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
        Query(selected, g_filter, g_entries, g_location, true, true, 0, &g_partial);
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

    const char* ProbeFlag(bool value)
    {
        return value ? "yes" : "no";
    }

    const char* BuildingDesignationName(BuildingDesignation designation)
    {
        switch (designation)
        {
        case BD_NONE:              return "none";
        case BD_SHOP:              return "shop";
        case BD_BARRACKS:          return "barracks";
        case BD_BAR:               return "bar";
        case BD_HOSPITAL:          return "hospital";
        case BD_ARMOURY:           return "armoury";
        case BD_TREASURE:          return "treasure";
        case BD_PRISON:            return "prison";
        case BD_HQ:                return "hq";
        case BD_RESIDENTIAL:       return "residential";
        case BD_SLAVE_STORAGE:     return "slave storage";
        case BD_RESIDENTIAL_SMALL: return "residential small";
        default:                   return "unknown";
        }
    }

    const char* DoorStateName(DoorState state)
    {
        switch (state)
        {
        case DOORSTATE_CLOSED:  return "closed";
        case DOORSTATE_OPEN:    return "open";
        case DOORSTATE_OPENING: return "opening";
        case DOORSTATE_CLOSING: return "closing";
        default:                return "unknown";
        }
    }

    // Resolves native location for one explicit key press. Page Up/Page Down
    // also asks for access and doors; double Z only needs physical location.
    // No Character, Building or DoorStuff pointer survives the call.
    std::string CharacterLocationAnnouncement(Character* character,
                                              const hand& characterHandle,
                                              const std::string& characterName,
                                              bool includeAccess)
    {
        try
        {
            if (character == NULL || !character->isValid())
            {
                Log::Write("Sonar indoors: target=\"" + characterName +
                           "\"; target_handle=" + characterHandle.toString() +
                           "; character=no; probe=not applicable.");
                return std::string();
            }

            const hand indoors = character->isIndoors();
            const hand standing = character->isStandingOnBuilding();
            Building* building = !indoors.isNull() && indoors.isValid()
                ? indoors.getBuilding() : NULL;
            Building* standingBuilding = !standing.isNull() && standing.isValid()
                ? standing.getBuilding() : NULL;
            const bool onRoof = character->isOnARoof();
            const bool onWall = character->isOnAWall();
            Building* locationBuilding = building != NULL ? building : standingBuilding;
            Building* accessBuilding = onWall ? NULL : locationBuilding;

            std::string spoken;
            const std::string locationName = locationBuilding != NULL
                ? Text::Clean(locationBuilding->getName()) : std::string();
            if (onRoof)
                spoken = locationName.empty() ? L10n::T("sonar.location.roof_unknown")
                    : L10n::Format("sonar.location.roof", locationName);
            else if (onWall)
                spoken = locationName.empty() ? L10n::T("sonar.location.wall_unknown")
                    : L10n::Format("sonar.location.wall", locationName);
            else if (building != NULL)
                spoken = locationName.empty() ? L10n::T("sonar.location.inside_unknown")
                    : L10n::Format("sonar.location.inside", locationName);
            else if (indoors.isNull())
                spoken = L10n::T("sonar.location.outside");
            else
                spoken = L10n::T("sonar.location.inside_unknown");

            std::string text = "Sonar indoors: character=\"" +
                Text::Clean(character->getName()) + "\"; character_handle=" +
                characterHandle.toString() + "; indoor_handle=" + indoors.toString() +
                "; indoor_null=" + ProbeFlag(indoors.isNull()) +
                "; indoor_valid=" + ProbeFlag(indoors.isValid()) +
                "; indoor_resolved=" + ProbeFlag(building != NULL) +
                "; on_roof=" + ProbeFlag(onRoof) +
                "; on_wall=" + ProbeFlag(onWall) +
                "; indoors_ragdoll=" + ProbeFlag(character->isIndoorsRagdoll()) +
                "; standing_handle=" + standing.toString() +
                "; standing_valid=" + ProbeFlag(standing.isValid()) +
                "; standing_building=\"" +
                (standingBuilding != NULL
                    ? Text::Clean(standingBuilding->getName())
                    : std::string()) + "\"";

            if (::ou != NULL)
            {
                const TimeOfDay gameTime = ::ou->getTimeStamp_inGameHours();
                double hour = std::fmod(gameTime.getTotalHours(), 24.0);
                if (hour < 0.0) hour += 24.0;
                text += "; game_hours=" + Text::Decimal(gameTime.getTotalHours(), 3) +
                        "; hour_of_day=" + Text::Decimal(hour, 3);
            }

            if (building == NULL)
            {
                Log::Write(text + "; building=unavailable.");
                return spoken;
            }

            const BuildingDesignation designation = building->getBuildingDesignation();
            TownBase* town = building->getTown();
            Faction* owner = building->getFaction();
            text += "; building_handle=" + building->getHandle().toString() +
                    "; building=\"" + Text::Clean(building->getName()) + "\"" +
                    "; town=\"" + (town != NULL && town->isValid()
                        ? Text::Clean(town->getKnownName()) : std::string()) + "\"" +
                    "; owner=\"" + (owner != NULL
                        ? Text::Clean(owner->getName()) : std::string()) + "\"" +
                    "; designation=" + BuildingDesignationName(designation) +
                    "(" + Text::Signed(static_cast<long long>(designation)) + ")" +
                    "; public_now=" + ProbeFlag(building->isPublic()) +
                    "; public_daytime=" + ProbeFlag(building->publicDaytime) +
                    "; is_shop_now=" + ProbeFlag(building->isAShop()) +
                    "; has_interior=" + ProbeFlag(building->hasInterior()) +
                    "; has_open_door=" + ProbeFlag(building->hasAnOpenDoor()) +
                    "; has_door_lock=" + ProbeFlag(building->hasDoorLock()) +
                    "; broken=" + ProbeFlag(building->isBroken()) +
                    "; destroyed=" + ProbeFlag(building->isDestroyed()) +
                    "; door_count=" + Text::Number(building->doors.size()) + ".";
            Log::Write(text);

            if (!includeAccess) return spoken;

            size_t resolvedDoors = 0;
            size_t openDoors = 0;
            size_t openingDoors = 0;
            size_t closingDoors = 0;
            size_t closedDoors = 0;
            size_t lockedClosedDoors = 0;
            for (size_t i = 0; i < building->doors.size(); ++i)
            {
                Building* doorBuilding = building->doors[static_cast<unsigned int>(i)];
                DoorStuff* door = doorBuilding != NULL && doorBuilding->isValid()
                    ? doorBuilding->doorStuff() : NULL;
                if (door == NULL || !door->isValid())
                {
                    Log::Write("Sonar indoors door: character_handle=" +
                        characterHandle.toString() + "; building_handle=" +
                        building->getHandle().toString() + "; index=" +
                        Text::Number(i) + "; resolved=no.");
                    continue;
                }
                ++resolvedDoors;
                const bool hasLock = door->hasDoorLock();
                const DoorState state = door->getDoorState();
                const bool locked = hasLock && door->isLocked();
                if (state == DOORSTATE_OPEN) ++openDoors;
                else if (state == DOORSTATE_OPENING) ++openingDoors;
                else if (state == DOORSTATE_CLOSING) ++closingDoors;
                else if (state == DOORSTATE_CLOSED)
                {
                    ++closedDoors;
                    if (locked) ++lockedClosedDoors;
                }
                Log::Write("Sonar indoors door: character_handle=" +
                    characterHandle.toString() + "; building_handle=" +
                    building->getHandle().toString() + "; index=" +
                    Text::Number(i) + "; door_handle=" +
                    door->getHandle().toString() + "; name=\"" +
                    Text::Clean(door->getName()) + "\"; state=" +
                    DoorStateName(state) + "(" +
                    Text::Signed(static_cast<long long>(state)) +
                    "); open_amount=" + Text::Decimal(door->getDoorOpenAmount(), 3) +
                    "; has_lock=" + ProbeFlag(hasLock) +
                    "; locked=" + ProbeFlag(locked) +
                    "; broken=" + ProbeFlag(door->isBroken()) + ".");
            }

            if (accessBuilding != NULL)
            {
                spoken = Append(spoken, L10n::T(accessBuilding->isPublic()
                    ? "sonar.access.public" : "sonar.access.private"));
                const bool allResolved = resolvedDoors != 0 &&
                    resolvedDoors == building->doors.size();
                if (allResolved)
                {
                    if (openDoors != 0 || openingDoors != 0)
                        spoken = Append(spoken, L10n::T(resolvedDoors == 1
                            ? "sonar.door.open" : "sonar.doors.open"));
                    else if (closedDoors == resolvedDoors && lockedClosedDoors == resolvedDoors)
                        spoken = Append(spoken, L10n::T(resolvedDoors == 1
                            ? "sonar.door.locked" : "sonar.doors.locked"));
                    else if (closedDoors == resolvedDoors)
                        spoken = Append(spoken, L10n::T(resolvedDoors == 1
                            ? "sonar.door.closed" : "sonar.doors.closed"));
                    else if (closingDoors != 0)
                        spoken = Append(spoken, L10n::T(resolvedDoors == 1
                            ? "sonar.door.closing" : "sonar.doors.closing"));
                }
            }
            return spoken;
        }
        catch (...)
        {
            Log::Write("Sonar indoors: probe failed for target=\"" + characterName +
                       "\"; target_handle=" + characterHandle.toString() + ".");
            return std::string();
        }
    }

    std::string IndoorsAnnouncement(const Entry& entry)
    {
        RootObject* object = TargetOf(entry);
        Character* character = object != NULL && object->isValid()
            ? dynamic_cast<Character*>(object) : NULL;
        return CharacterLocationAnnouncement(character, entry.handle, entry.name, true);
    }

    // One immediate cue per world-list key press, independent of repeating
    // favourites/radars. No game pointer or pending playback survives this call.
    void PlaySelection(const Entry& entry, bool marker = false, bool dialogue = false)
    {
        try
        {
            Character* selected = SelectedCharacter();
            if (selected == NULL || !selected->isValid()) return;
            Viewpoint view;
            if (!Listener::Read(view)) return;
            if (!view.facingKnown || !_finite(view.facingX) || !_finite(view.facingZ)) return;
            float x = entry.x, z = entry.z;
            unsigned cutoff = 0;
            if (!entry.staircase)
            {
                RootObject* target = TargetOf(entry);
                if (target == NULL || !target->isValid() || !target->isPhysical()) return;
                const Ogre::Vector3 at = target->getPosition();
                x = at.x;
                z = at.z;
                if (marker && target->getFloor() != view.floor)
                    cutoff = Config::MarkerSelectionOtherFloorLowPassHz();
            }
            const float units = static_cast<float>(Config::SonarUnitsPerMetre());
            x = (x - view.x) / units;
            z = (z - view.z) / units;
            const float distance = std::sqrt(x * x + z * z);
            if (!_finite(x) || !_finite(z) || !_finite(distance)) return;
            float rightX = 0, rightZ = 0;
            Bearings::CameraRight(view.facingX, view.facingZ, rightX, rightZ);
            const MarkerMath::Mix mix = MarkerMath::Calculate(distance, x * rightX + z * rightZ,
                x * view.facingX + z * view.facingZ, Config::MarkerPanningStrength(), Config::MarkerPitchScale(),
                Config::MarkerPitchDistanceMetres(), Config::MarkerFadeMetres(), Config::MarkerNearMetres(),
                Config::MarkerNearMs(), Config::MarkerFarMs());
            const unsigned sound = dialogue ? MarkerAudio::Ping1 : MarkerAudio::Item1;
            if (!MarkerAudio::Prepare(1, sound, MarkerAudio::SonarSelection) ||
                !(dialogue ? MarkerAudio::Update(1, mix.pan, mix.pitch, mix.volume,
                                                true, MarkerAudio::SonarSelection) :
                  MarkerAudio::PlaySelection(1, mix.pan, mix.pitch, mix.volume, cutoff)))
            {
                MarkerAudio::Remove(1, MarkerAudio::SonarSelection);
                Log::Write("Sonar selection: audio unavailable.");
                return;
            }
            Log::Write(std::string("Sonar selection: ") + (dialogue ? "ping1; " : "item1; ") + entry.name + "; metres " + Text::Decimal(distance, 3) +
                "; pan " + Text::Decimal(mix.pan, 3) + "; pitch " + Text::Decimal(mix.pitch, 3) +
                "; volume " + Text::Decimal(mix.volume, 3) + "; cutoff_hz " + Text::Number(cutoff));
        }
        catch (...) { Log::Write("Sonar selection: audio failed."); }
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
    bool Order(const Entry* entry, bool goTo = false, bool shifted = false,
               bool stealing = false)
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

        return goTo ? Navigation::OrderToTarget(who, entry->handle, entry->name) :
            DefaultAction::Request(entry->handle, entry->name, shifted, stealing);
    }

    typedef std::vector<ContextGui::Row> Actions;
    Actions g_actions;
    int g_hoveredAction = -1;

    std::string ActionRow(size_t index)
    {
        const ContextGui::Row& option = g_actions[index];
        std::string text = option.label;
        if (option.panel != 0) text = Append(option.owner, text);
        if (!option.enabled) text = Append(text, L10n::T("context.disabled"));
        return Append(text, L10n::Format("ui.position",
            Text::Number(index + 1), Text::Number(g_actions.size())));
    }

    void CloseActions()
    {
        g_actionsOpen = false;
        g_actionIndex = 0;
        g_hoveredAction = -1;
        g_actionTarget.clear();
        g_actions.clear();
        g_actionHandle.setNull();
        ContextAccess::Close();
    }

    void AnnounceAction()
    {
        if (g_actions.empty() || g_actionIndex >= g_actions.size()) return;
        if (!ContextAccess::Focus(g_actions[g_actionIndex]))
        {
            CloseActions();
            Speech::Say(L10n::T("sonar.actions_gone"), Speech::Interrupt, "sonar-action");
            return;
        }
        const std::string text = ActionRow(g_actionIndex);
        Log::Write("Sonar: native action " + text);
        Speech::Say(text, Speech::Interrupt, "sonar-action");
    }

    bool OpenActions(const Entry* entry)
    {
        if (entry == NULL || entry->staircase)
        {
            Speech::Say(L10n::T(entry != NULL ? "world.stairs_no_access" :
                "sonar.order_needs_row"), Speech::Interrupt, "sonar-order");
            return false;
        }
        // Copy before native callbacks, which may reset the source cursor.
        const hand target = entry->handle;
        const std::string name = entry->name;
        CloseActions();
        Actions rows;
        if (!ContextAccess::Open(target, rows))
        {
            Speech::Say(L10n::Format("context.unavailable", name),
                        Speech::Interrupt, "sonar-action");
            return false;
        }
        g_actions.swap(rows);
        g_actionHandle = target;
        g_actionTarget = name;
        g_actionsOpen = true;
        g_actionIndex = 0;
        ContextAccess::Focus(g_actions[0]);
        g_hoveredAction = ContextAccess::Hovered(g_actions);
        Speech::Say(Append(L10n::Format("sonar.actions_open", name,
            Text::Number(g_actions.size())), ActionRow(0)), Speech::Interrupt, "sonar-action");
        return true;
    }

    void ActivateAction(bool shifted = false)
    {
        if (g_actionIndex >= g_actions.size()) return;
        const ContextGui::Row row = g_actions[g_actionIndex];
        const bool requested = ContextAccess::Activate(row, shifted);
        CloseActions();
        Speech::Say(requested ? L10n::Format("context.requested", row.label, row.owner)
            : L10n::T("sonar.actions_gone"), Speech::Interrupt, "sonar-order");
        // Retain the accessible inventory reader after the native command.
        // Its deferred opening waits for this menu to relinquish Modal.
        if (requested && (row.task == LOOT_TARGET || row.task == LOOT_CONTAINER))
        {
            hand target;
            target.fromString(row.target);
            if (Loot::CanOpenBuilding(target)) Loot::RequestBuilding(target);
            else if (target.isValid() && target.getCharacter() != NULL) Loot::Request(target);
        }
    }

    void MoveAction(int step)
    {
        if (g_actions.empty()) return;
        const int span = static_cast<int>(g_actions.size());
        g_actionIndex = static_cast<size_t>((static_cast<int>(g_actionIndex) + step + span) % span);
        AnnounceAction();
    }

    bool QueryLive(Entries& entries, std::string& location, bool describe = true,
                   bool classificationAudit = false)
    {
        Character* selected = SelectedCharacter();
        if (selected == NULL)
        {
            g_liveHasEntry = false;
            g_liveObserver.clear();
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "sonar-no-character");
            return false;
        }
        const std::string observer = Listener::Identity();
        if (g_liveObserver != observer)
        {
            g_liveObserver = observer;
            g_liveHasEntry = false;
            g_liveIndex = 0;
            Log::Write("Sonar live: camera listener changed to " + observer + ".");
        }
        Query(selected, g_liveFilter, entries, location, false, describe, 0,
              &g_livePartial, classificationAudit, g_liveDialogueOnly,
              g_liveFallenOnly, g_liveFightingOnly);
        Log::Write(std::string("Sonar live: ") + FilterName(g_liveFilter) +
                   (g_liveDialogueOnly ? " (dialogue available)" : "") +
                   (g_liveFallenOnly ? " (fallen units, all factions)" : "") +
                   (g_liveFightingOnly ? " (fighting units, all factions)" : "") +
                   " found " + Text::Number(entries.size()) + " rows. " + location +
                   (g_livePartial ? "; partial query." : ""));
        return true;
    }

    std::string LiveCategory(size_t count)
    {
        const char* key = g_liveFightingOnly ? "sonar.count.fighting" :
            g_liveFallenOnly ? "sonar.count.fallen" :
            g_liveDialogueOnly ? "sonar.count.dialogue" :
            FilterCountKey(g_liveFilter, static_cast<unsigned>(count));
        const std::string text = L10n::Format(key,
                            Text::Number(count));
        return g_livePartial ? Append(text, L10n::T("sonar.partial")) : text;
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
        if (g_liveFilter == FilterMisc)
        {
            RootObject* object = TargetOf(g_liveEntry);
            GameData* data = object != NULL ? object->getGameData() : NULL;
            Log::Write("Sonar misc identity: " + g_liveEntry.name + "; FCS " +
                       (data != NULL ? data->stringID : std::string("unavailable")) + ".");
        }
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
    std::string DescribeCharacterLocation(Character* character, bool includeAccess)
    {
        if (character == NULL) return std::string();
        return CharacterLocationAnnouncement(character, character->getHandle(),
                                             Text::Clean(character->getName()),
                                             includeAccess);
    }

    bool FindNearbyBuildings(float x, float y, float z, const Bearings::View& from,
                             unsigned radiusMetres, unsigned maximum,
                             std::vector<NearbyBuilding>& buildings, bool& partial)
    {
        buildings.clear();
        partial = false;
        Character* selected = SelectedCharacter();
        if (selected == NULL || !selected->isValid() || ::ou == NULL ||
            ::ou->player == NULL || radiusMetres == 0 || maximum == 0) return false;

        Ogre::Vector3 origin = selected->getPosition();
        origin.x = x; origin.y = y; origin.z = z;
        const float radius = Bearings::Units(radiusMetres);
        const int nativeMaximum = static_cast<int>(BuildingScanLimit());
        lektor<RootObject*> found;
        ::ou->getObjectsWithinSphere(found, origin, radius, BUILDING,
                                     nativeMaximum, selected);
        partial = found.size() >= static_cast<size_t>(nativeMaximum);
        const CategoryRules rules = ReadCategoryRules();
        std::set<RootObject*> seen;
        for (size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            if (object == NULL || !object->isValid() || !seen.insert(object).second)
                continue;
            PreviewBuilding* preview = dynamic_cast<PreviewBuilding*>(object);
            if (preview != NULL && preview->isCurrent()) continue;
            std::string why;
            if (BuildingCategory(object, rules, why) == FilterCount) continue;
            const Ogre::Vector3 position = object->getPosition();
            NearbyBuilding row;
            row.name = object->getName();
            if (row.name.empty()) row.name = L10n::T("sonar.unnamed");
            row.distance = Bearings::Distance(x, z, position.x, position.z);
            row.metres = Bearings::Metres(row.distance);
            row.clock = Bearings::Clock(from, position.x, position.z);
            row.floors = object->getFloor() - from.floor;
            buildings.push_back(row);
        }
        std::sort(buildings.begin(), buildings.end(), NearbyBuildingDistance());
        if (buildings.size() > maximum)
        {
            partial = true;
            buildings.resize(maximum);
        }
        Log::Write("Construction nearby: scanned " + Text::Number(found.size()) +
            ", kept " + Text::Number(buildings.size()) +
            (partial ? ", partial." : "."));
        return true;
    }

    bool FindCharacters(unsigned radiusMetres, std::vector<hand>& targets, bool& partial)
    {
        targets.clear();
        partial = false;
        Character* selected = SelectedCharacter();
        if (selected == NULL || !selected->isValid() || ::ou == NULL || ::ou->player == NULL)
            return false;
        Bearings::View view;
        if (!Listener::Read(view)) return false;
        const Ogre::Vector3 origin(view.x, view.y, view.z);
        Character* excluded = Listener::Follows(selected) ? selected : NULL;
        const float radius = static_cast<float>(radiusMetres) *
            static_cast<float>(Config::SonarUnitsPerMetre());
        const int maximum = static_cast<int>(Config::SonarMaxResults());
        lektor<RootObject*> found;
        ::ou->getCharactersWithinSphere(found, origin, radius,
            radius / 3.0f, radius / 10.0f, maximum, maximum, excluded);
        partial = found.size() >= static_cast<size_t>(maximum);
        std::set<RootObject*> seen;
        for (size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            if (object == NULL || object == excluded || !object->isValid() ||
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
        Character* excluded = Listener::Follows(selected) ? selected : NULL;
        const Squad squad = ReadSquad();
        const CategoryRules rules = ReadCategoryRules();
        std::vector<Filter> categories(targets.size(), FilterCount);
        bool needed[FilterCount] = {};
        for (size_t i = 0; i < targets.size(); ++i)
        {
            if (!targets[i].isValid() || !targets[i].canCastToRootObject()) continue;
            RootObject* object = targets[i].getRootObject();
            if (object == NULL || object == excluded || !object->isValid()) continue;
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
        CancelCategoryTap();
    }

    void PlayTargetSelection(const hand& target, const std::string& name)
    {
        if (IsOpen() || Modal::Holder() != NULL) return;
        try
        {
            if (!target.isValid() || !target.canCastToRootObject()) return;
            Entry entry;
            entry.handle = target;
            entry.name = name;
            PlaySelection(entry, true);
        }
        catch (...) { Log::Write("Sonar selection: explicit target audio failed."); }
    }

    bool OrderTarget(const hand& target, const std::string& name, bool goTo,
                     bool shifted, bool stealing)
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
            return Order(&entry, goTo, shifted, stealing);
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

            // g_liveActions supplies the same Backspace/action cleanup as the
            // integrated sonar, without making its live target active. The
            // explicit caller remains the owner when this menu closes.
            if (!Modal::Enter("the explorer target orders")) return false;
            g_liveActions = true;
            if (OpenActions(&entry)) return true;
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

    void CancelCategoryTap()
    {
        g_categoryTapArmed = false;
        g_categoryDoubleTap = false;
        g_categoryTapAction = Keys::None;
    }

    void ObserveWorldPress(int keyCode, bool shift, bool control, bool alt,
                           bool worldAvailable)
    {
        if (!worldAvailable || IsOpen() || Modal::Holder() != NULL)
        {
            CancelCategoryTap();
            return;
        }
        // Releasing/repressing Alt between taps is allowed. Modifier presses
        // are not category presses, and holding a number never calls us twice.
        if (keyCode == OIS::KC_LMENU || keyCode == OIS::KC_RMENU ||
            keyCode == OIS::KC_LSHIFT || keyCode == OIS::KC_RSHIFT ||
            keyCode == OIS::KC_LCONTROL || keyCode == OIS::KC_RCONTROL) return;
        const Keys::Action action = Keys::GameplayOf(keyCode, shift, control, alt);
        if (action != Keys::SonarCategoryNeutrals &&
            action != Keys::SonarCategoryHostiles &&
            action != Keys::SonarCategoryResources)
        {
            CancelCategoryTap();
            return;
        }
        const DWORD now = GetTickCount();
        g_categoryDoubleTap = g_categoryTapArmed && g_categoryTapAction == action &&
            now - g_categoryTapAt <= Config::SonarDoubleTapMs();
        g_categoryTapArmed = !g_categoryDoubleTap;
        g_categoryTapAt = now;
        g_categoryTapAction = action;
    }

    bool HandleWorldKey(int keyCode, bool shift, bool control, bool alt)
    {
        const Keys::Action action = Keys::WorldOf(keyCode, shift, control, alt);
        const Keys::Action verb = Keys::GameplayOf(keyCode, shift, control, alt);
        const bool category = action == Keys::SonarCategoryPrevious ||
                              action == Keys::SonarCategoryNext;
        Filter directFilter = FilterCount;
        switch (verb)
        {
        case Keys::SonarCategoryNeutrals: directFilter = FilterNeutrals; break;
        case Keys::SonarCategoryHostiles: directFilter = FilterHostiles; break;
        case Keys::SonarCategoryResources: directFilter = FilterResources; break;
        case Keys::SonarCategoryInteractables: directFilter = FilterInteractables; break;
        case Keys::SonarCategoryContainers: directFilter = FilterContainers; break;
        case Keys::SonarCategoryItems: directFilter = FilterItems; break;
        case Keys::SonarCategoryBuildings: directFilter = FilterBuildings; break;
        case Keys::SonarCategoryNavigation: directFilter = FilterNavigation; break;
        default: break;
        }
        const bool directCategory = directFilter != FilterCount;
        const bool item = action == Keys::SonarItemPrevious ||
                          action == Keys::SonarItemNext;
        const bool ally = action == Keys::SonarAllyPrevious ||
                          action == Keys::SonarAllyNext;
        const bool repeat = action == Keys::Repeat;
        if (!category && !directCategory && !item && !ally && (!g_liveActive ||
            (!repeat && verb != Keys::SonarOrder && verb != Keys::SonarSteal &&
             verb != Keys::SonarGoTo && verb != Keys::SonarActions &&
             verb != Keys::Describe && verb != Keys::MarkerMenu &&
             verb != Keys::TargetStats))) return false;
        if (IsOpen() || Modal::Holder() != NULL) return false;

        if (category || directCategory || item || ally)
            MarkerAudio::StopAll(MarkerAudio::SonarSelection);
        const bool entering = !g_liveActive || (ally && g_liveFilter != FilterAllies);
        g_liveActive = true;
        try
        {
            Entries entries;
            std::string location;
            if (directCategory)
            {
                g_liveDialogueOnly = directFilter == FilterNeutrals && g_categoryDoubleTap;
                g_liveFallenOnly = directFilter == FilterHostiles && g_categoryDoubleTap;
                g_liveFightingOnly = directFilter == FilterResources && g_categoryDoubleTap;
                g_categoryDoubleTap = false;
                Log::Write(std::string("Sonar shortcut: ") + FilterName(directFilter) +
                    (g_liveDialogueOnly ? "; double tap; dialogue available." :
                     g_liveFallenOnly ? "; double tap; fallen units, all factions." :
                     g_liveFightingOnly ? "; double tap; fighting units, all factions." :
                     "; base category."));
                g_liveFilter = directFilter;
                g_liveHasEntry = false;
                g_liveIndex = 0;
                if (!QueryLive(entries, location, false, true)) return true;
                SpeakLive(LiveCategory(entries.size()));
                return true;
            }
            if (category)
            {
                g_liveDialogueOnly = false;
                g_liveFallenOnly = false;
                g_liveFightingOnly = false;
                const int step = action == Keys::SonarCategoryNext ? 1 : -1;
                g_liveHasEntry = false;
                g_liveIndex = 0;
                // World shortcuts skip Allies as well as empty categories.
                // Squadmates have their own { and } route; the independent
                // Alt+L list still visits every category, including Allies.
                for (int tried = 0; tried < FilterCount; ++tried)
                {
                    g_liveFilter = static_cast<Filter>(
                        (static_cast<int>(g_liveFilter) + step + FilterCount) % FilterCount);
                    if (g_liveFilter == FilterAllies) continue;
                    if (!QueryLive(entries, location, false, true)) return true;
                    if (!entries.empty() || g_livePartial)
                    {
                        SpeakLive(LiveCategory(entries.size()));
                        return true;
                    }
                }
                SpeakLive(L10n::T("sonar.live_no_other_categories"));
                return true;
            }
            // Curly braces are a direct door into the Allies category. Query()
            // obtains it from getAllPlayerCharacters(), so it crosses squad
            // boundaries and is intentionally not cut by sonar range.
            if (ally && g_liveFilter != FilterAllies)
            {
                g_liveDialogueOnly = false;
                g_liveFallenOnly = false;
                g_liveFightingOnly = false;
                g_liveFilter = FilterAllies;
                g_liveHasEntry = false;
                g_liveIndex = 0;
            }
            if (!QueryLive(entries, location)) return true;
            if (item || ally)
            {
                const bool next = action == Keys::SonarItemNext ||
                                  action == Keys::SonarAllyNext;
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
                const std::string location = item
                    ? IndoorsAnnouncement(entries[index]) : std::string();
                PlaySelection(entries[index], false, g_liveDialogueOnly);
                std::string row = Row(entries, g_liveFilter, index, false);
                if (!location.empty())
                    row = Config::SonarLocationBefore()
                        ? Append(location, row) : Append(row, location);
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
            else if (verb == Keys::SonarOrder || verb == Keys::SonarSteal ||
                     verb == Keys::SonarGoTo)
            {
                Order(&g_liveEntry, verb == Keys::SonarGoTo,
                      shift && verb == Keys::SonarOrder,
                      verb == Keys::SonarSteal);
            }
            else if (verb == Keys::Describe)
            {
                if (!Descriptions::Open(TargetOf(g_liveEntry)))
                    SpeakLive(L10n::T("sheet.no_description"));
            }
            else if (verb == Keys::SonarActions)
            {
                // Only the explicitly requested order menu borrows pause and
                // input. Browsing and Enter never enter a modal session.
                if (!Modal::Enter("the sonar orders")) return true;
                g_liveActions = true;
                if (!OpenActions(&g_liveEntry)) Close(false, 0);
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
            // openings would mean Alt+L answered a question asked ten minutes
            // ago.
            g_filter = FilterAllies;
            Query(selected, g_filter, g_entries, g_location, true, true, 0, &g_partial);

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
                    ActivateAction(shift);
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
            if (verb == Keys::SonarOrder || verb == Keys::SonarSteal ||
                verb == Keys::SonarGoTo)
            {
                if (Order(CurrentEntry(), verb == Keys::SonarGoTo,
                          shift && verb == Keys::SonarOrder,
                          verb == Keys::SonarSteal))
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
                OpenActions(CurrentEntry());
                return;
            }
            if (verb == Keys::Describe)
            {
                const Entry* entry = CurrentEntry();
                RootObject* target = entry != NULL ? TargetOf(*entry) : NULL;
                if (!Descriptions::Open(target))
                    Speech::Say(L10n::T("sheet.no_description"),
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

    void Tick(bool canQuery)
    {
        if (!canQuery || Modal::Holder() != NULL)
        {
            CancelCategoryTap();
            MarkerAudio::StopAll(MarkerAudio::SonarSelection);
        }
        if (!g_actionsOpen)
        {
            if (g_liveActions) Close(false, 0);
            return;
        }
        try
        {
            if (!canQuery || !ContextAccess::Valid())
            {
                Log::Write("Sonar: native context closed or its owner changed.");
                Close(false, 0);
                return;
            }
            const int hovered = ContextAccess::Hovered(g_actions);
            if (hovered >= 0 && hovered != g_hoveredAction)
            {
                g_actionIndex = static_cast<size_t>(hovered);
                AnnounceAction();
            }
            g_hoveredAction = hovered;
        }
        catch (...) { Log::Write("Sonar: context update failed."); Close(false, 0); }
    }

    void Reset()
    {
        CancelCategoryTap();
        g_liveDialogueOnly = false;
        g_liveFallenOnly = false;
        g_liveFightingOnly = false;
        MarkerAudio::Reset(MarkerAudio::SonarSelection);
        CloseActions();
        Close(false, 0);
        g_liveFilter = FilterAllies;
        g_liveActive = false;
        g_liveHasEntry = false;
        g_liveIndex = 0;
        g_liveEntry = Entry();
        g_liveObserver.clear();
    }
}
