// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Sonar.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    const float kPi = 3.14159265358979323846f;

    // What the list is a list OF.
    //
    // Not a convenience. Kenshi files every lamp, carpet, barrel and shelf as a
    // BUILDING, so an unfiltered scan of a town fills its two hundred rows with
    // furniture inside three metres and the twelve characters further out never
    // make the cut -- the list then says "no hostiles" about a bubble the size
    // of a room while claiming the radius of a hundred metres. The filter is
    // what makes each scan ask the game a question narrow enough to answer
    // truthfully, because getObjectsWithinSphere takes the type it is looking
    // for and the cap then applies inside one category instead of across all.
    //
    // Allies first, because that is who you command and the only list whose
    // every row is somebody you can give an order to. Neutrals last, which puts
    // it next to hostiles going one way and next to allies going the other:
    // the three lists of people end up adjacent around the cycle and the two
    // lists of things stay together in the middle.
    enum Filter
    {
        FilterAllies = 0,
        FilterBuildings,
        FilterItems,
        FilterResources,
        FilterHostiles,
        FilterNeutrals,
        FilterCount
    };

    // Everything a row is measured against: where the selected character
    // stands, which way it is facing and which floor it is standing on.
    //
    // The position is a pointer to a local, not a copy, and that is not a
    // preference: Ogre::Vector3's default constructor and assignment operator
    // are declared dllimport in these headers and are not in the import
    // library, so a Vector3 that is default-built and then assigned does not
    // link. Copy-initialising one from a call that returns it does, which is
    // what Query does before it fills this in.
    struct Viewpoint
    {
        const Ogre::Vector3* position;
        float facingX;
        float facingZ;
        bool facingKnown;
        int floor;
    };

    struct Entry
    {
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
    };

    struct ByDistance
    {
        bool operator()(const Entry& left, const Entry& right) const
        {
            if (left.distance != right.distance)
            {
                return left.distance < right.distance;
            }
            return left.name < right.name;
        }
    };

    typedef std::vector<Entry> Entries;

    Entries g_entries;
    std::string g_location;
    size_t g_index = 0;
    Filter g_filter = FilterAllies;
    bool g_open = false;
    bool g_pausedByUs = false;
    bool g_savedControlEnabled = true;
    bool g_savedControlValid = false;
    bool g_controlRestorePending = false;

    // The key that closed the list, so gameplay input can stay off until it
    // comes back up. Kenshi reads the keyboard on its own account as well as
    // through us, and a key still held when control returns is a key Kenshi
    // then acts on: the press that closed this list would go on to open
    // Kenshi's own menu behind it.
    int g_controlRestoreKey = 0;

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

    // For the log only, and so in English like every other line of it: what a
    // player can count is what they HEAR, and the one thing nobody can count is
    // which question the scan actually asked.
    const char* FilterName(Filter filter)
    {
        switch (filter)
        {
        case FilterAllies:    return "allies";
        case FilterBuildings: return "buildings";
        case FilterItems:     return "items";
        case FilterResources: return "resources";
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
        case FilterItems:
            return count == 1 ? "sonar.count.item" : "sonar.count.items";
        case FilterResources:
            return count == 1 ? "sonar.count.resource" : "sonar.count.resources";
        case FilterHostiles:
            return count == 1 ? "sonar.count.hostile" : "sonar.count.hostiles";
        case FilterNeutrals:
        case FilterCount:
        default:
            return count == 1 ? "sonar.count.neutral" : "sonar.count.neutrals";
        }
    }

    std::string Append(const std::string& first, const std::string& second)
    {
        if (first.empty()) return second;
        if (second.empty()) return first;
        return L10n::Format("sonar.append", first, second);
    }

    unsigned ClockPosition(const Viewpoint& from, const Ogre::Vector3& target)
    {
        float fx = from.facingX;
        float fz = from.facingZ;
        float dx = target.x - from.position->x;
        float dz = target.z - from.position->z;

        const float facingLength = std::sqrt(fx * fx + fz * fz);
        const float targetLength = std::sqrt(dx * dx + dz * dz);
        if (targetLength < 0.001f)
        {
            return 12;
        }
        if (facingLength < 0.001f)
        {
            fx = 0.0f;
            fz = 1.0f;
        }
        else
        {
            fx /= facingLength;
            fz /= facingLength;
        }
        dx /= targetLength;
        dz /= targetLength;

        const float angle = std::atan2(dx * fz - dz * fx, dx * fx + dz * fz);
        int step = static_cast<int>(std::floor(angle * 6.0f / kPi + 0.5f));
        while (step < 0) step += 12;
        while (step >= 12) step -= 12;
        return step == 0 ? 12u : static_cast<unsigned>(step);
    }

    float HorizontalDistance(const Ogre::Vector3& first, const Ogre::Vector3& second)
    {
        const float x = second.x - first.x;
        const float z = second.z - first.z;
        return std::sqrt(x * x + z * z);
    }

    // Which of the eight compass points the character is looking towards.
    //
    // Kenshi's recovered API names no world axis, so north is taken to be +Z
    // and east +X: the same handedness the clock positions already use, which
    // was verified by ear. That makes the heading internally consistent
    // whatever the true alignment turns out to be -- turning right raises the
    // bearing, and whatever sits at 3 o'clock is ninety degrees to the right of
    // the heading -- and sonar_north_offset_degrees rotates the eight labels
    // onto true north once somebody can confirm it, without a new DLL.
    const char* CompassPoint(const Viewpoint& from)
    {
        static const char* const kPoints[8] =
        {
            "compass.north",     "compass.northeast",
            "compass.east",      "compass.southeast",
            "compass.south",     "compass.southwest",
            "compass.west",      "compass.northwest"
        };

        float degrees = std::atan2(from.facingX, from.facingZ) * 180.0f / kPi +
                        static_cast<float>(Config::SonarNorthOffsetDegrees());
        while (degrees < 0.0f) degrees += 360.0f;
        while (degrees >= 360.0f) degrees -= 360.0f;

        int step = static_cast<int>(std::floor(degrees / 45.0f + 0.5f));
        while (step >= 8) step -= 8;
        return kPoints[step];
    }

    // Where the player is, which is the other half of this list and the half
    // that has to be said first: every clock position in it is relative to the
    // heading, and a player who cannot see has no other way to learn it.
    std::string Where(Character* selected, const Viewpoint& from)
    {
        // A heading the mod could not read is said as missing, never guessed.
        // The clock positions still need a frame of reference and fall back to
        // +Z, but claiming to face north when nothing said so would make every
        // direction on the list wrong in a way the player cannot detect.
        std::string text = from.facingKnown
            ? L10n::Format("sonar.facing", L10n::T(CompassPoint(from)))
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
            GameData* biome = ::ou->zoneMgr->getBiome(*from.position);
            if (biome != NULL && !biome->name.empty())
            {
                text = Append(text, L10n::Format("sonar.region", biome->name));
            }
        }

        // Ground level is floor zero and says nothing: it is where the player
        // is almost always standing, and a word repeated on every reading stops
        // being heard. Anything else is worth a syllable.
        if (from.floor > 0)
        {
            text = Append(text, L10n::Format("sonar.floor",
                Text::Number(static_cast<unsigned long long>(from.floor))));
        }
        else if (from.floor < 0)
        {
            text = Append(text, L10n::Format("sonar.floor_below_ground",
                Text::Number(static_cast<unsigned long long>(-from.floor))));
        }
        return text;
    }

    void AddObject(RootObject* object, Character* selected,
                   const Viewpoint& from, std::set<RootObject*>& seen)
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
        const Ogre::Vector3 position = object->getPosition();
        entry.distance = HorizontalDistance(*from.position, position);
        const float unitsPerMetre =
            static_cast<float>(Config::SonarUnitsPerMetre());
        entry.metres = static_cast<unsigned>(
            std::floor(entry.distance / unitsPerMetre + 0.5f));
        entry.clock = ClockPosition(from, position);
        entry.floors = object->getFloor() - from.floor;
        g_entries.push_back(entry);
    }

    // Whether this building is an ore deposit rather than something built.
    //
    // Kenshi files a copper node exactly as it files a workbench, and there is
    // no flag that separates them: a deposit answers yes to getUseableStuff for
    // the same reason a bench does, because a character goes and works at it.
    // What it does have is a name, so that is what gets asked -- and because a
    // name is language-shaped, the fragments to look for live in the settings
    // file instead of in here. A Spanish or German player fixes their own list
    // without waiting for a build.
    //
    // The reason this is worth a category of its own rather than a rule that
    // hides them: in a mining region the deposits ARE the point, and everywhere
    // else they are ninety of the hundred and ninety-six rows.
    // Does `text` contain any fragment of a comma-separated list, ignoring
    // case and surrounding blanks? The lists it serves are in the settings
    // file, so a player can add a word without waiting for a build.
    bool MatchesList(const std::string& text, const std::string& list)
    {
        std::string lowered;
        lowered.reserve(text.size());
        for (size_t i = 0; i < text.size(); ++i)
        {
            lowered.push_back(static_cast<char>(
                std::tolower(static_cast<unsigned char>(text[i]))));
        }

        size_t at = 0;
        for (;;)
        {
            const size_t comma = list.find(',', at);
            std::string fragment = list.substr(
                at, comma == std::string::npos ? std::string::npos : comma - at);

            size_t first = fragment.find_first_not_of(" 	");
            size_t last = fragment.find_last_not_of(" 	");
            if (first != std::string::npos)
            {
                fragment = fragment.substr(first, last - first + 1);
                for (size_t i = 0; i < fragment.size(); ++i)
                {
                    fragment[i] = static_cast<char>(
                        std::tolower(static_cast<unsigned char>(fragment[i])));
                }
                if (lowered.find(fragment) != std::string::npos)
                {
                    return true;
                }
            }
            if (comma == std::string::npos) break;
            at = comma + 1;
        }
        return false;
    }

    bool IsResource(const std::string& name)
    {
        return MatchesList(name, Config::SonarResourceNames());
    }

    // Whether the player has any business with this building.
    //
    // Kenshi files a carpet, a ceiling lamp, a wall shelf and a hanging sign as
    // BUILDING objects, exactly as it files a door, a bed, a shop counter and a
    // furnace. Nothing in the type says which is which, so the list has to ask
    // the building itself, and the game does know:
    //
    //   getUseableStuff()  the thing can be operated -- beds, storage, benches,
    //                      turrets, machines. This is the big one.
    //   isDoor()           a door or a town gate: what you walk through.
    //   hasInterior()      a building you can go inside.
    //   isAShop()          a counter to trade at.
    //
    // Signs are thrown out even when something else says yes, because a sign is
    // the one building whose entire purpose is to be read by somebody who can
    // see it.
    //
    // `why` collects the reasons for the log. This judgement is ours, not the
    // game's, and it is the kind that can only be checked by ear: the log is
    // how what it decided becomes something anybody can read afterwards.
    bool IsInteractableBuilding(RootObject* object, std::string& why)
    {
        Building* building = dynamic_cast<Building*>(object);
        if (building == NULL)
        {
            why = "not a building";
            return false;
        }
        if (building->isSign())
        {
            why = "sign";
            return false;
        }
        // Kenshi plants invisible markers so its characters know where to sit,
        // stand and work -- "Sitting spot (invisible)" and its family. They
        // answer yes to getUseableStuff, because a character really does use
        // them, and they are the one kind of building a player must never be
        // walked to: there is nothing there. The name is not what gets asked,
        // because that would only work in English.
        //
        // isPhysical was tried as the test for those markers and is not one:
        // "Sitting spot (invisible)" answers that it is physically there, and
        // that it is visible, and it is neither. It stays because it costs
        // nothing and may yet catch something else, but it is not what does the
        // work.
        //
        // getVisible is deliberately NOT a test: Kenshi hides the inside of a
        // building until you are in it, so refusing what is currently invisible
        // would quietly drop every bed and crate indoors. It is recorded in the
        // log and nothing more.
        if (!building->isPhysical())
        {
            why = "not physically there";
            return false;
        }

        // What does the work is a list, in the settings file, matched against
        // both the name and the FCS id. Two ways of naming the same thing
        // because they fail differently: a name is readable and translated, an
        // id is unreadable and permanent. "Sitting spot (invisible)" is caught
        // by either; a player who hears something that should not be there can
        // add whichever of the two the log shows them.
        const std::string& excluded = Config::SonarExcludedBuildings();
        if (!excluded.empty())
        {
            GameData* data = object->getGameData();
            if (MatchesList(object->getName(), excluded) ||
                (data != NULL && MatchesList(data->stringID, excluded)))
            {
                why = "excluded";
                return false;
            }
        }

        why.clear();
        if (building->getUseableStuff() != NULL) why += "usable ";
        if (building->isDoor())                  why += "door ";
        if (building->hasInterior())             why += "interior ";
        if (building->isAShop())                 why += "shop ";
        if (why.empty())
        {
            why = "nothing to do with it";
            return false;
        }
        if (!building->getVisible()) why += "hidden ";
        return true;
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

    void AddSphere(itemType type, const Ogre::Vector3& origin, float radius,
                   int maximum, Character* selected, const Viewpoint& from,
                   std::set<RootObject*>& seen)
    {
        lektor<RootObject*> found;
        ::ou->getObjectsWithinSphere(found, origin, radius, type, maximum,
                                     selected);
        for (size_t i = 0; i < found.size(); ++i)
        {
            AddObject(found[static_cast<unsigned int>(i)], selected, from, seen);
        }
    }

    void Query(Character* selected)
    {
        g_entries.clear();
        g_location.clear();

        const Ogre::Vector3 origin = selected->getPosition();
        Viewpoint from;
        from.position = &origin;
        from.floor = selected->getFloor();
        from.facingX = 0.0f;
        from.facingZ = 1.0f;
        from.facingKnown = false;
        CharMovement* movement = selected->getMovement();
        if (movement != NULL)
        {
            // A character can be facing nowhere in particular. The clock
            // positions then read against +Z, and so does the spoken heading:
            // one frame of reference for the whole list, whichever one it is.
            const Ogre::Vector3& facing = movement->getFacingDirection();
            if (std::sqrt(facing.x * facing.x + facing.z * facing.z) >= 0.001f)
            {
                from.facingX = facing.x;
                from.facingZ = facing.z;
                from.facingKnown = true;
            }
        }

        g_location = Where(selected, from);

        const float radius =
            static_cast<float>(Config::SonarRadiusMetres()) *
            static_cast<float>(Config::SonarUnitsPerMetre());
        const int maximum = static_cast<int>(Config::SonarMaxResults());
        std::set<RootObject*> seen;

        switch (g_filter)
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
                          seen);
            }
            break;
        }

        case FilterResources:
        {
            lektor<RootObject*> found;
            ::ou->getObjectsWithinSphere(found, origin, radius, BUILDING,
                                         maximum * 10, selected);
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                Building* building = dynamic_cast<Building*>(object);
                if (building != NULL && building->isPhysical() &&
                    IsResource(object->getName()))
                {
                    AddObject(object, selected, from, seen);
                }
            }
            break;
        }

        case FilterBuildings:
        {
            if (!Config::SonarBuildingsInteractableOnly())
            {
                AddSphere(BUILDING, origin, radius, maximum, selected, from,
                          seen);
                break;
            }

            // Ask for far more than will be kept. The engine's own cap is
            // applied before we get to judge anything, so asking for two
            // hundred and then dropping the scenery would leave a handful of
            // useful rows and a hundred metres of unexamined town: the door
            // fifty metres away would lose its place to a carpet at three.
            lektor<RootObject*> found;
            ::ou->getObjectsWithinSphere(found, origin, radius, BUILDING,
                                         maximum * 10, selected);

            // Counted by name rather than listed one per line. A town scans
            // five hundred buildings, so a capped list showed the first forty
            // and hid everything the judgement was actually doing; a tally of
            // "9 x Camp Bed (usable)" fits and hides nothing.
            unsigned kept = 0;
            unsigned dropped = 0;
            std::map<std::string, unsigned> keptTally;
            std::map<std::string, unsigned> droppedTally;
            const bool logging = Config::LogScreens();
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                std::string why;
                bool wanted = IsInteractableBuilding(object, why);
                if (wanted && IsResource(object->getName()))
                {
                    // Real, useful, and not here: ore deposits have their own
                    // list. Ninety of them buried the doors and the workbenches
                    // this one exists to find.
                    wanted = false;
                    why = "resource";
                }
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
                    AddObject(object, selected, from, seen);
                }
                else
                {
                    ++dropped;
                }
            }
            Log::Write("Sonar: buildings scanned " +
                       Text::Number(found.size()) + ", kept " +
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
                          seen);
            }
            break;
        }

        case FilterHostiles:
        {
            lektor<RootObject*> found;
            ::ou->getCharactersWithinSphere(found, origin, radius,
                                            radius / 3.0f, radius / 10.0f,
                                            maximum, maximum, selected);
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                if (IsHostile(object))
                {
                    AddObject(object, selected, from, seen);
                }
            }
            break;
        }

        case FilterNeutrals:
        {
            // Everybody else: not yours, not trying to kill you. The shopkeeper
            // you want to trade with and the townsfolk you want to talk to live
            // here, and without this list they live nowhere -- which is why it
            // exists, because talking to somebody is where Phase 2.5 goes.
            //
            // "Not yours" is asked of the same list the allies filter uses
            // rather than guessed from factions, so the two lists cannot
            // disagree about who is in the squad.
            std::set<RootObject*> squad;
            const lektor<Character*>& mine =
                ::ou->player->getAllPlayerCharacters();
            for (size_t i = 0; i < mine.size(); ++i)
            {
                squad.insert(mine[static_cast<unsigned int>(i)]);
            }

            lektor<RootObject*> found;
            ::ou->getCharactersWithinSphere(found, origin, radius,
                                            radius / 3.0f, radius / 10.0f,
                                            maximum, maximum, selected);
            for (size_t i = 0; i < found.size(); ++i)
            {
                RootObject* object = found[static_cast<unsigned int>(i)];
                if (!IsHostile(object) && squad.find(object) == squad.end())
                {
                    AddObject(object, selected, from, seen);
                }
            }
            break;
        }

        case FilterCount:
        default:
            break;
        }

        std::sort(g_entries.begin(), g_entries.end(), ByDistance());
        if (g_entries.size() > Config::SonarMaxResults())
        {
            g_entries.resize(Config::SonarMaxResults());
        }
    }

    std::string Position(size_t index)
    {
        return L10n::Format("ui.position", Text::Number(index + 1),
                            Text::Number(g_entries.size() + 1));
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
        return Append(text, Position(0));
    }

    std::string Row(size_t entryIndex)
    {
        const Entry& entry = g_entries[entryIndex];
        std::string text = entry.name;
        text = Append(text, L10n::Format("sonar.clock", Text::Number(entry.clock)));
        // Under half a metre the rounding says "0 metres", which sounds like a
        // fault and is not one: it is somebody standing against you. Said in
        // words instead, because a distance of zero is not a distance.
        if (entry.metres == 0)
        {
            text = Append(text, L10n::T("sonar.distance_none"));
        }
        else
        {
            text = Append(text, L10n::Format(entry.metres == 1
                                             ? "sonar.distance_one"
                                             : "sonar.distance_many",
                                             Text::Number(entry.metres)));
        }
        if (entry.floors != 0)
        {
            // Said next to the distance because it qualifies it: without this,
            // the shortest row on the list can be the one that cannot be
            // reached by walking towards it.
            const int floors = entry.floors > 0 ? entry.floors : -entry.floors;
            const char* key = entry.floors > 0
                ? (floors == 1 ? "sonar.floors_up_one" : "sonar.floors_up_many")
                : (floors == 1 ? "sonar.floors_down_one" : "sonar.floors_down_many");
            text = Append(text, L10n::Format(key,
                Text::Number(static_cast<unsigned long long>(floors))));
        }

        // Only the item list mixes kinds, so only it has to say which. Under
        // any other filter the word is the filter's own name repeated once per
        // row, and so is "hostile" or "not hostile": the list you chose already
        // said it.
        if (g_filter == FilterItems)
        {
            text = Append(text, L10n::T(TypeSingularKey(entry.type)));
        }
        return Append(text, Position(entryIndex + 1));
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
        Query(selected);
        g_index = 0;
        return true;
    }

    void Announce()
    {
        const std::string text = g_index == 0 ? Guide() : Row(g_index - 1);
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
    // The order is given into a frozen world, and that is the design rather
    // than a limitation: the list pauses Kenshi so it can be read, the order
    // joins the queue while everything is still, and it starts being carried
    // out the moment the world runs again -- as the list closes, or later when
    // the player lifts a pause that was already theirs.
    //
    // Where to walk is asked of the target and never worked out here.
    // getPositionForWaypoint is how Kenshi answers "somebody wants to reach
    // you": a door answers with its threshold and a building with its door,
    // neither of which is the point in the middle that getPosition returns.
    bool Order()
    {
        const Entry* entry = CurrentEntry();
        if (entry == NULL)
        {
            Speech::Say(L10n::T("sonar.order_needs_row"), Speech::Interrupt,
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

        const Ogre::Vector3 origin = who->getPosition();
        const Ogre::Vector3 waypoint = target->getPositionForWaypoint(origin);
        ::ou->player->newPlayerTaskSelectedCharacters(
            MOVE_CUS_ORDERED, entry->handle, NULL, waypoint, false);

        const std::string text =
            L10n::Format("sonar.order_move", who->getName(), entry->name);
        Log::Write("Sonar: ordered a move to " + entry->name + " [" +
                   entry->handle.toString() + "].");
        Speech::Say(text, Speech::Interrupt, "sonar-order");
        return true;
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

        ActionOption() : task(NULL_TASK), percent(0), percentKnown(false) { }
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

    // What can be done to this, worked out from what it IS.
    //
    // The target's own nature is the only thing that answers this reliably, and
    // the accessors are the ones P2-2's building filter already leans on. Kept
    // deliberately small: an order that is offered and does nothing is worse
    // than one that is missing, because from here the two sound the same.
    void BuildActions(RootObject* target, const Entry& entry)
    {
        g_actions.clear();

        // Always, and first: you can walk to anything the list can name.
        AddOrder(target, MOVE_CUS_ORDERED, "order.move");

        if (entry.type == CHARACTER)
        {
            Character* who = entry.handle.getCharacter();
            const bool down = who != NULL &&
                (who->isDead() || who->isDown() || who->isUnconcious());
            if (who != NULL && !down)
            {
                AddOrder(target, PLAYER_TALK_TO, "order.talk");
                AddOrder(target, FOCUSED_MELEE_ATTACK, "order.attack");
                // These two are the pair the game computes a chance for, so
                // they carry their odds and vanish when the odds are nil.
                AddOrder(target, STEALTH_KNOCKOUT, "order.knockout");
                AddOrder(target, KIDNAP_ORDER, "order.kidnap");
            }
            else if (who != NULL)
            {
                AddOrder(target, FIRST_AID_ORDER, "order.first_aid");
                AddOrder(target, LIFT_PERSON, "order.carry");
                AddOrder(target, LOOT_TARGET, "order.loot");
                AddOrder(target, STRIP_TARGETS_WEAPONS, "order.disarm");
            }
            return;
        }

        if (entry.type == ITEM || entry.type == WEAPON ||
            entry.type == ARMOUR || entry.type == CROSSBOW)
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
        if (building->getUseableStuff() != NULL)
        {
            AddOrder(target, OPERATE_MACHINERY, "order.use");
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
    bool OpenActions()
    {
        const Entry* entry = CurrentEntry();
        if (entry == NULL)
        {
            Speech::Say(L10n::T("sonar.order_needs_row"), Speech::Interrupt,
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
        BuildActions(target, *entry);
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
        Character* who = SelectedCharacter();
        const std::string name = who != NULL ? who->getName() : std::string();
        const std::string targetName = g_actionTarget;

        const Ogre::Vector3 origin = who != NULL ? who->getPosition() : target->getPosition();
        const Ogre::Vector3 waypoint = target->getPositionForWaypoint(origin);
        ::ou->player->addOrderSelectedCharacters(
            NULL, option.task, target, false, false, waypoint);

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


    void RestoreControl()
    {
        if (g_savedControlValid && ::key != NULL)
        {
            ::key->controlEnabled = g_savedControlEnabled;
            g_savedControlValid = false;
        }
    }

    void RestorePause()
    {
        if (g_pausedByUs && ::ou != NULL)
        {
            ::ou->userPause(false);
        }
        g_pausedByUs = false;
    }

    void RestoreAll()
    {
        RestoreControl();
        RestorePause();
        g_controlRestorePending = false;
        g_controlRestoreKey = 0;
    }

    void Close(bool announce, int closingKey)
    {
        if (!g_open) return;
        g_open = false;
        CloseActions();
        RestorePause();
        if (closingKey != 0)
        {
            // Kenshi reads the keyboard on its own account as well as through
            // the mod. Gameplay input stays off until the key that closed this
            // list comes back up, or the very same press goes on to do
            // whatever Kenshi does with it, behind a list that is no longer
            // there to explain it.
            g_controlRestoreKey = closingKey;
            g_controlRestorePending = true;
        }
        else
        {
            RestoreControl();
        }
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
    bool IsOpen()
    {
        return g_open;
    }

    void Tick()
    {
        try
        {
            if (!g_controlRestorePending || ::key == NULL ||
                ::key->keyboard == NULL)
            {
                return;
            }
            if (!::key->keyboard->isKeyDown(
                    static_cast<OIS::KeyCode>(g_controlRestoreKey)))
            {
                RestoreControl();
                g_controlRestorePending = false;
                g_controlRestoreKey = 0;
            }
        }
        catch (...)
        {
            Log::Write("Sonar: failed while restoring gameplay input.");
        }
    }

    void Open()
    {
        try
        {
            if (g_open || ::ou == NULL || ::ou->player == NULL) return;

            Character* selected = ::ou->player->selectedCharacter.getCharacter();
            if (selected == NULL)
            {
                Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                            "sonar-no-character");
                return;
            }

            if (!::ou->isPaused())
            {
                ::ou->userPause(true);
                g_pausedByUs = true;
            }
            // Every opening starts on the same list, so the first thing heard
            // is always the same kind of thing. A filter remembered across
            // openings would mean Alt+A answered a question asked ten minutes
            // ago.
            g_filter = FilterAllies;
            Query(selected);

            if (::key != NULL)
            {
                g_savedControlEnabled = ::key->controlEnabled;
                g_savedControlValid = true;
                ::key->controlEnabled = false;
            }
            g_index = 0;
            g_open = true;
            Log::Write("Sonar: opened at " + g_location + ". Filter " +
                       FilterName(g_filter) + " found " +
                       Text::Number(g_entries.size()) + " rows.");
            Announce();
        }
        catch (...)
        {
            RestoreAll();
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
            if (!g_open) return;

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
                    CloseActions();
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
            if (verb == Keys::SonarOrder)
            {
                if (Order())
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
                OpenActions();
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
            if (action == Keys::First)
            {
                g_index = 0;
                Announce();
                return;
            }
            if (action == Keys::Last)
            {
                g_index = g_entries.size();
                Announce();
                return;
            }
            if (action != Keys::Next && action != Keys::Previous)
            {
                return;
            }

            const int span = static_cast<int>(g_entries.size() + 1);
            int next = static_cast<int>(g_index) +
                       (action == Keys::Next ? 1 : -1);
            while (next < 0) next += span;
            while (next >= span) next -= span;
            g_index = static_cast<size_t>(next);
            Announce();
        }
        catch (...)
        {
            Log::Write("Sonar: failed while moving the cursor; closing it safely.");
            Close(false, 0);
        }
    }

    void Reset()
    {
        if (g_open)
        {
            Close(false, 0);
        }
        else
        {
            CloseActions();
            RestoreAll();
        }
    }
}
