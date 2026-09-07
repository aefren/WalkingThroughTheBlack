// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "World.h"
#include "Config.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Text.h"

#include <cctype>
#include <string>

namespace World
{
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

    bool IsResource(const std::string& name)
    {
        return MatchesList(name, Config::SonarResourceNames());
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
}
