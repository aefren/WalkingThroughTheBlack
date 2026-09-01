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
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    const float kPi = 3.14159265358979323846f;

    struct Entry
    {
        std::string name;
        itemType type;
        unsigned clock;
        unsigned metres;
        float distance;
        bool hostile;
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
    typedef std::map<itemType, unsigned> Counts;

    Entries g_entries;
    Counts g_counts;
    size_t g_index = 0;
    unsigned g_hostiles = 0;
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

    const char* TypePluralKey(itemType type)
    {
        switch (CanonicalType(type))
        {
        case CHARACTER: return "sonar.types.characters";
        case BUILDING:  return "sonar.types.buildings";
        case ITEM:      return "sonar.types.items";
        case WEAPON:    return "sonar.types.weapons";
        case CROSSBOW:  return "sonar.types.crossbows";
        case ARMOUR:    return "sonar.types.armour";
        case CONTAINER: return "sonar.types.containers";
        case TOWN:      return "sonar.types.towns";
        case LOCATION:  return "sonar.types.locations";
        case ROAD:      return "sonar.types.roads";
        case NEST:      return "sonar.types.nests";
        default:        return "sonar.types.objects";
        }
    }

    std::string Append(const std::string& first, const std::string& second)
    {
        if (first.empty()) return second;
        if (second.empty()) return first;
        return L10n::Format("sonar.append", first, second);
    }

    unsigned ClockPosition(const Ogre::Vector3& origin,
                           float facingX, float facingZ,
                           const Ogre::Vector3& target)
    {
        float fx = facingX;
        float fz = facingZ;
        float dx = target.x - origin.x;
        float dz = target.z - origin.z;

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

    void AddObject(RootObject* object, Character* selected,
                   const Ogre::Vector3& origin, float facingX, float facingZ,
                   std::set<RootObject*>& seen)
    {
        if (object == NULL || object == selected || !object->isValid() ||
            seen.find(object) != seen.end())
        {
            return;
        }
        seen.insert(object);

        Entry entry;
        entry.name = object->getName();
        if (entry.name.empty())
        {
            entry.name = L10n::T("sonar.unnamed");
        }
        entry.type = CanonicalType(object->getDataType());
        const Ogre::Vector3 position = object->getPosition();
        entry.distance = HorizontalDistance(origin, position);
        const float unitsPerMetre =
            static_cast<float>(Config::SonarUnitsPerMetre());
        entry.metres = static_cast<unsigned>(
            std::floor(entry.distance / unitsPerMetre + 0.5f));
        entry.clock = ClockPosition(origin, facingX, facingZ, position);
        entry.hostile = false;

        if (entry.type == CHARACTER && ::ou != NULL && ::ou->player != NULL)
        {
            Character* character = dynamic_cast<Character*>(object);
            entry.hostile = character != NULL && ::ou->player->isEnemy(character);
        }

        if (entry.hostile) ++g_hostiles;
        ++g_counts[entry.type];
        g_entries.push_back(entry);
    }

    void Query(Character* selected)
    {
        g_entries.clear();
        g_counts.clear();
        g_hostiles = 0;

        const Ogre::Vector3 origin = selected->getPosition();
        float facingX = 0.0f;
        float facingZ = 1.0f;
        CharMovement* movement = selected->getMovement();
        if (movement != NULL)
        {
            const Ogre::Vector3& facing = movement->getFacingDirection();
            facingX = facing.x;
            facingZ = facing.z;
        }

        const float radius =
            static_cast<float>(Config::SonarRadiusMetres()) *
            static_cast<float>(Config::SonarUnitsPerMetre());
        const int maximum = static_cast<int>(Config::SonarMaxResults());
        std::set<RootObject*> seen;
        lektor<RootObject*> found;

        ::ou->getCharactersWithinSphere(found, origin, radius, radius / 3.0f,
                                        radius / 10.0f, maximum, maximum, selected);
        for (size_t i = 0; i < found.size(); ++i)
        {
            AddObject(found[static_cast<unsigned int>(i)], selected,
                      origin, facingX, facingZ, seen);
        }

        const itemType types[] =
        {
            BUILDING, ITEM, WEAPON, CROSSBOW, ARMOUR, CONTAINER,
            TOWN, LOCATION, ROAD, NEST
        };
        for (size_t typeIndex = 0;
             typeIndex < sizeof(types) / sizeof(types[0]); ++typeIndex)
        {
            found.clear();
            ::ou->getObjectsWithinSphere(found, origin, radius, types[typeIndex],
                                         maximum, selected);
            for (size_t i = 0; i < found.size(); ++i)
            {
                AddObject(found[static_cast<unsigned int>(i)], selected,
                          origin, facingX, facingZ, seen);
            }
        }

        std::sort(g_entries.begin(), g_entries.end(), ByDistance());
        if (g_entries.size() > Config::SonarMaxResults())
        {
            g_entries.resize(Config::SonarMaxResults());
            g_counts.clear();
            g_hostiles = 0;
            for (size_t i = 0; i < g_entries.size(); ++i)
            {
                ++g_counts[g_entries[i].type];
                if (g_entries[i].hostile) ++g_hostiles;
            }
        }
    }

    std::string Position(size_t index)
    {
        return L10n::Format("ui.position", Text::Number(index + 1),
                            Text::Number(g_entries.size() + 1));
    }

    std::string Guide()
    {
        std::string text = L10n::T("sonar.guide");
        text = Append(text, L10n::Format("sonar.total",
                                         Text::Number(g_entries.size())));
        text = Append(text, L10n::Format("sonar.hostile_count",
                                         Text::Number(g_hostiles)));
        for (Counts::const_iterator at = g_counts.begin(); at != g_counts.end(); ++at)
        {
            const char* key = at->second == 1
                ? TypeSingularKey(at->first) : TypePluralKey(at->first);
            text = Append(text, L10n::Format("sonar.type_count",
                                             Text::Number(at->second), L10n::T(key)));
        }
        return Append(text, Position(0));
    }

    std::string Row(size_t entryIndex)
    {
        const Entry& entry = g_entries[entryIndex];
        std::string text = entry.name;
        text = Append(text, L10n::Format("sonar.clock", Text::Number(entry.clock)));
        text = Append(text, L10n::Format(entry.metres == 1
                                         ? "sonar.distance_one"
                                         : "sonar.distance_many",
                                         Text::Number(entry.metres)));
        text = Append(text, L10n::T(TypeSingularKey(entry.type)));
        text = Append(text, L10n::T(entry.hostile
                                    ? "sonar.hostile" : "sonar.not_hostile"));
        return Append(text, Position(entryIndex + 1));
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
        g_counts.clear();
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
            Query(selected);

            if (::key != NULL)
            {
                g_savedControlEnabled = ::key->controlEnabled;
                g_savedControlValid = true;
                ::key->controlEnabled = false;
            }
            g_index = 0;
            g_open = true;
            Log::Write("Sonar: opened with " + Text::Number(g_entries.size()) +
                       " nearby objects, " + Text::Number(g_hostiles) + " hostile.");
            Announce();
        }
        catch (...)
        {
            RestoreAll();
            g_entries.clear();
            g_counts.clear();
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
