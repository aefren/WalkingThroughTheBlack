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
    }

    void Close(bool announce, bool deferControl)
    {
        if (!g_open) return;
        g_open = false;
        RestorePause();
        if (deferControl)
        {
            // Kenshi reads Escape separately from the mod. Keep gameplay input
            // disabled until the key comes back up, or the same press that
            // closes this list can open Kenshi's own pause menu behind it.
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
            if (!::key->keyboard->isKeyDown(OIS::KC_ESCAPE))
            {
                RestoreControl();
                g_controlRestorePending = false;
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

    void HandleKey(int keyCode)
    {
        try
        {
            if (!g_open) return;
            if (keyCode == MyGUI::KeyCode::Escape)
            {
                Close(true, true);
                return;
            }
            const Keys::Action action = Keys::Of(keyCode, false);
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
            Close(false, false);
        }
    }

    void Reset()
    {
        if (g_open)
        {
            Close(false, false);
        }
        else
        {
            RestoreAll();
        }
    }
}
