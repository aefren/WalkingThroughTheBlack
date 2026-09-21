// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "World.h"
#include "Bearings.h"
#include "BuildingTraits.h"
#include "Config.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Navigation.h"
#include "SonarCategories.h"
#include "Text.h"

#include <cctype>
#include <algorithm>
#include <cmath>
#include <float.h>
#include <set>
#include <string>

namespace World
{
    namespace
    {
        std::string Identity(std::string value, bool filename)
        {
            const size_t first = value.find_first_not_of(" \t");
            if (first == std::string::npos) return std::string();
            value = value.substr(first, value.find_last_not_of(" \t") - first + 1);
            if (filename)
            {
                const size_t slash = value.find_last_of("/\\");
                if (slash != std::string::npos) value.erase(0, slash + 1);
            }
            for (size_t i = 0; i < value.size(); ++i)
                value[i] = static_cast<char>(std::tolower(
                    static_cast<unsigned char>(value[i])));
            return value;
        }

        float Clamp(float value, float centre, float half)
        {
            return (std::max)(centre - half, (std::min)(value, centre + half));
        }

        std::string Point(float x, float y, float z)
        {
            return Text::Decimal(x, 3) + "," + Text::Decimal(y, 3) + "," +
                   Text::Decimal(z, 3);
        }
    }

    void NearestStairPoint(const Staircase& stairs, float x, float y, float z,
                          float& nearX, float& nearY, float& nearZ)
    {
        nearX = Clamp(x, stairs.x, stairs.halfX);
        nearY = Clamp(y, stairs.y, stairs.halfY);
        nearZ = Clamp(z, stairs.z, stairs.halfZ);
    }

    void FindStaircases(float x, float y, float z, float radius,
                        Character* selected, std::vector<Staircase>& out,
                        bool audit, bool& partial)
    {
        out.clear();
        if (Config::StairModels().empty()) return;
        if (::ou == NULL || selected == NULL || ::au == NULL || ::au->render == NULL)
        {
            partial = true;
            return;
        }
        // Parse once per query, not once per file of every loaded building.
        std::set<std::string> identities;
        const std::string& list = Config::StairModels();
        size_t start = 0;
        for (;;)
        {
            const size_t comma = list.find(',', start);
            const std::string id = Identity(list.substr(start,
                comma == std::string::npos ? comma : comma - start), true);
            if (!id.empty()) identities.insert(id);
            if (comma == std::string::npos) break;
            start = comma + 1;
        }

        Ogre::Vector3 at = selected->getPosition();
        at.x = x; at.y = y; at.z = z;
        const Ogre::Vector3 origin = ::au->render->getSceneRelativeOrigin();
        const float ownerRadius = radius + Bearings::Units(Config::StairOwnerRadiusMetres());
        const int cap = static_cast<int>(SonarCategories::BuildingScanLimit());
        lektor<RootObject*> found;
        ::ou->getObjectsWithinSphere(found, at, ownerRadius, BUILDING, cap, selected);
        if (found.size() >= static_cast<size_t>(cap)) partial = true;
        std::set<Building*> owners;
        for (size_t i = 0; i < found.size(); ++i)
        {
            Building* building = dynamic_cast<Building*>(found[static_cast<unsigned int>(i)]);
            if (building != NULL) owners.insert(building);
        }
        // Ask the containing building too: its pivot can lie far outside the
        // small Nearby query, especially when standing on an upper storey.
        Building* inside = selected->isInsideBuilding.isValid()
            ? selected->isInsideBuilding.getBuilding() : NULL;
        Building* selectedInside = inside;
        if (inside != NULL) owners.insert(inside);
        inside = Navigation::IndoorsFor(selected, NULL, at);
        if (inside != NULL) owners.insert(inside);

        std::string log;
        if (audit) log = "World stairs: query " + Point(x, y, z) +
            "; owner radius " + Text::Decimal(ownerRadius, 3) +
            "; scene origin " + Point(origin.x, origin.y, origin.z) + "\n";
        // Borrowed pointers live only during this UI call. Do not keep parts,
        // Ogre entities or owners in an explorer/sonar snapshot.
        std::set<PhysicalEntity*> seen;
        std::set<Ogre::MovableObject*> entities;
        for (std::set<Building*>::const_iterator b = owners.begin(); b != owners.end(); ++b)
        {
            Building* building = *b;
            if (!building->isValid()) continue;
            PhysicsCollection* physical = building->physical;
            // Full identity inventory only for the interiors being examined;
            // matched pieces elsewhere still log geometry. One batched write,
            // not one synchronous disk flush per part in the surrounding town.
            const bool inventory = audit && (building == inside || building == selectedInside);
            if (inventory) log += building->getName() +
                (physical == NULL ? "; physical not loaded\n" : "; loaded parts\n");
            if (physical == NULL)
            {
                // A shell with unavailable interior parts cannot establish
                // that its surroundings contain no staircases.
                if (building->hasInterior()) partial = true;
                continue; // No forced loading or visibility changes.
            }
            std::set<std::string> placements;
            for (size_t i = 0; i < physical->staticEnts.size(); ++i)
            {
                PhysicalEntity* part = physical->staticEnts[static_cast<unsigned int>(i)];
                if (part == NULL || !seen.insert(part).second || part->partData == NULL) continue;
                GameData* data = part->partData;
                bool match = identities.count(Identity(data->stringID, false)) != 0;
                std::string files;
                for (auto f = data->filesdata.begin(); f != data->filesdata.end(); ++f)
                {
                    if (identities.count(Identity(f->second, true)) != 0) match = true;
                    if (audit) files += " [" + f->first + "=" + f->second + "]";
                }
                if (inventory || (audit && match)) log += building->getName() + " part " + data->stringID +
                    " " + data->name + files + "; floor " +
                    Text::Signed(static_cast<int>(part->floorNumber)) +
                    (part->instanced ? "; instanced" : "; entity") +
                    (match ? "; matched" : "; ignored") + "\n";
                if (!match || part->ent == NULL || !entities.insert(part->ent).second) continue;
                if (!part->ent->isAttached())
                {
                    if (audit) log += "stair entity not attached to scene\n";
                    continue;
                }
                const Ogre::Aabb bounds = part->ent->getWorldAabbUpdated();
                if (audit)
                {
                    const Ogre::Aabb local = part->ent->getLocalAabb();
                    log += "Ogre type " + part->ent->getMovableType() +
                        "; local centre " + Point(local.mCenter.x, local.mCenter.y, local.mCenter.z) +
                        "; local half size " + Point(local.mHalfSize.x, local.mHalfSize.y, local.mHalfSize.z) +
                        "; render centre " + Point(bounds.mCenter.x, bounds.mCenter.y, bounds.mCenter.z) + "\n";
                }
                Staircase stairs;
                stairs.x = bounds.mCenter.x + origin.x;
                stairs.y = bounds.mCenter.y + origin.y;
                stairs.z = bounds.mCenter.z + origin.z;
                stairs.halfX = bounds.mHalfSize.x;
                stairs.halfY = bounds.mHalfSize.y;
                stairs.halfZ = bounds.mHalfSize.z;
                if (_finite(stairs.x) == 0 || _finite(stairs.y) == 0 ||
                    _finite(stairs.z) == 0 || _finite(stairs.halfX) == 0 ||
                    _finite(stairs.halfY) == 0 || _finite(stairs.halfZ) == 0 ||
                    stairs.halfX <= 0 || stairs.halfY <= 0 || stairs.halfZ <= 0)
                {
                    partial = true;
                    if (audit) log += "invalid stair bounds\n";
                    continue;
                }
                stairs.name = L10n::Format("world.stairs", building->getName());
                stairs.partFloor = static_cast<int>(part->floorNumber);
                stairs.visible = part->ent->isVisible();
                // Instanced submeshes can describe the same physical part.
                // Distinct placements of a reused model must remain distinct.
                const std::string placement = data->stringID + " " +
                    Point(stairs.x, stairs.y, stairs.z) + " " +
                    Point(stairs.halfX, stairs.halfY, stairs.halfZ);
                if (!placements.insert(placement).second) continue;
                float nearX, nearY, nearZ;
                NearestStairPoint(stairs, x, y, z, nearX, nearY, nearZ);
                const float dx = nearX - x, dy = nearY - y, dz = nearZ - z;
                const bool within = dx * dx + dy * dy + dz * dz <= radius * radius;
                if (audit) log += "world bounds centre " + Point(stairs.x, stairs.y, stairs.z) +
                    "; half size " + Point(stairs.halfX, stairs.halfY, stairs.halfZ) +
                    "; nearest " + Point(nearX, nearY, nearZ) +
                    (stairs.visible ? "; visible" : "; hidden") +
                    (within ? "; accepted\n" : "; outside radius\n");
                if (within) out.push_back(stairs);
            }
        }
        if (audit) Log::Write(log + "World stairs: " + Text::Number(out.size()) +
                             " staircases" + (partial ? "; partial." : "."));
    }

    std::string DescribeObject(RootObject* object)
    {
        if (object == NULL || !object->isValid()) return std::string();
        std::string name = object->getName();
        if (name.empty()) name = L10n::T("sonar.unnamed");
        Building* building = dynamic_cast<Building*>(object);
        if (building == NULL) return name;
        DoorStuff* door = building->doorStuff();
        if (door == NULL && !building->isDoor()) return name;

        const char* stateKey = "world.door_unknown";
        if (door != NULL && door->isValid())
        {
            const DoorState state = door->getDoorState();
            switch (state)
            {
            case DOORSTATE_OPEN:    stateKey = "world.door_open"; break;
            case DOORSTATE_CLOSED:  stateKey = "world.door_closed"; break;
            case DOORSTATE_OPENING: stateKey = "world.door_opening"; break;
            case DOORSTATE_CLOSING: stateKey = "world.door_closing"; break;
            default: break;
            }
            if (door->isBroken()) stateKey = "world.door_broken";
            Log::Write("World: door " + name + "; state " +
                       Text::Signed(static_cast<int>(state)) + "; open amount " +
                       Text::Decimal(door->getDoorOpenAmount(), 3) + "; " + stateKey + ".");
        }
        return L10n::Format(stateKey, name);
    }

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

            size_t first = fragment.find_first_not_of(" \t");
            size_t last = fragment.find_last_not_of(" \t");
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

    bool IsResource(RootObject* object)
    {
        Building* building = dynamic_cast<Building*>(object);
        if (building == NULL || !building->isValid()) return false;
        const BuildingFunction function = building->getSpecialFunction();
        return function == BF_MINE || function == BF_MINE_NATURAL;
    }

    int DefaultUseTask(RootObject* object)
    {
        Building* building = dynamic_cast<Building*>(object);
        if (building == NULL || !building->isValid() ||
            building->getUseableStuff() == NULL) return NULL_TASK;
        return static_cast<int>(building->getDefaultTask());
    }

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
        // An open door can have its collision disabled. Its identity, not its
        // current physics, decides whether it belongs in the buildings list.
        if (building->doorStuff() != NULL || building->isDoor())
        {
            why = "door";
            return true;
        }
        // A gateway is the wall passage, not its movable door leaf. It can
        // remain in a ruined town without DoorStuff or any usable furniture.
        // The ray still hits it, but the generic "nothing to do" test below
        // otherwise removes that same passage from the sonar and view lists.
        if (building->isGate() != NULL)
        {
            why = "gate";
            if (Config::LogScreens())
            {
                Log::Write("World: accepted gateway " + object->getName() +
                           " [" + object->getHandle().toString() + "]; doors " +
                           Text::Number(building->doors.size()) + "; physical " +
                           Text::Number(building->isPhysical() ? 1 : 0) + ".");
            }
            return true;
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

        // Wall sections have no furniture/use action, but they are physical
        // navigation boundaries and valid targets for sonar and exploration.
        // Use the native type instead of names so upgrades, translations and
        // mod-added walls follow the same rule. Explicit exclusions above win.
        if (BuildingTraits::IsWall(building))
        {
            why = "wall";
            return true;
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
}
