// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "NavigationGuard.h"
#define WTTB_GAME_CHARACTER_ACTION
#include "Game.h"
#include "Log.h"
#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <map>

namespace
{
    struct Identity
    {
        unsigned type, container, containerSerial, index, serial;
        explicit Identity(const hand& h) : type(static_cast<unsigned>(h.type)),
            container(h.container), containerSerial(h.containerSerial),
            index(h.index), serial(h.serial) {}
        bool operator<(const Identity& other) const
        {
            if (type != other.type) return type < other.type;
            if (container != other.container) return container < other.container;
            if (containerSerial != other.containerSerial)
                return containerSerial < other.containerSerial;
            if (index != other.index) return index < other.index;
            return serial < other.serial;
        }
    };

    struct Protection
    {
        std::string handle;
        std::string destination;
        unsigned long long number;
        Protection() : number(0) {}
    };

    typedef std::map<Identity, Protection> Protections;
    Protections g_protections;
    std::vector<NavigationGuard::Blocked> g_blocked;
    CRITICAL_SECTION g_lock;
    bool g_initialized = false;
    bool g_ready = false;
    unsigned long long g_nextProtection = 0;

    bool (*g_setCurrentAction)(CharBody*, Tasker*) = NULL;
    void (*g_addOrder)(Character*, Building*, TaskType, RootObject*, bool, bool,
                       const Ogre::Vector3&) = NULL;

    struct Lock
    {
        Lock() { EnterCriticalSection(&g_lock); }
        ~Lock() { LeaveCriticalSection(&g_lock); }
    private:
        Lock(const Lock&);
        Lock& operator=(const Lock&);
    };

    bool ForcedDoorTask(TaskType task)
    {
        return task == PICK_LOCK || task == PICK_LOCK_CURSOR ||
            task == BASH_DOOR || task == BASH_DOOR_PLAYER_ORDER ||
            task == BASH_DOOR_HERE || task == CUT_LOCK;
    }

    DoorStuff* DoorOf(const hand& handle)
    {
        RootObject* object = handle.isValid() ? handle.getRootObject() : NULL;
        if (object == NULL || object->getDataType() != BUILDING) return NULL;
        Building* building = static_cast<Building*>(object);
        return building->isValid() ? building->doorStuff() : NULL;
    }

    DoorStuff* DoorOf(Tasker* task)
    {
        if (task == NULL) return NULL;
        DoorStuff* door = DoorOf(task->subject);
        return door != NULL ? door : DoorOf(task->currentSubTarget);
    }

    bool Reject(CharBody* body, Tasker* task)
    {
        if (body == NULL || task == NULL || !ForcedDoorTask(task->key())) return false;
        Character* actor = body->getCharacter();
        if (actor == NULL || !actor->isPlayerCharacter()) return false;
        DoorStuff* door = DoorOf(task);
        if (door == NULL) return false;

        Lock lock;
        if (!g_ready) return false;
        Protections::iterator found = g_protections.find(Identity(actor->getHandle()));
        if (found == g_protections.end()) return false;

        NavigationGuard::Blocked blocked;
        blocked.actorHandle = found->second.handle;
        blocked.actorName = actor->getName();
        blocked.destination = found->second.destination;
        blocked.doorName = door->getName();
        blocked.task = static_cast<int>(task->key());
        g_blocked.push_back(blocked);
        g_protections.erase(found);
        return true;
    }

    bool SetCurrentActionHook(CharBody* body, Tasker* task)
    {
        try
        {
            if (Reject(body, task)) return false;
        }
        catch (...)
        {
            Log::Write("Navigation guard: action inspection failed; native action preserved.");
        }
        return g_setCurrentAction(body, task);
    }

    void AddOrderHook(Character* actor, Building* indoors, TaskType task,
                      RootObject* subject, bool shift, bool clear,
                      const Ogre::Vector3& point)
    {
        // An explicit new order owns the character. Remove our old movement
        // protection before forwarding it, including deliberate lockpicking or
        // bashing selected through Kenshi's context menu.
        if (actor != NULL && task != MOVE_CUS_ORDERED)
        {
            try
            {
                Lock lock;
                if (g_ready) g_protections.erase(Identity(actor->getHandle()));
            }
            catch (...) { Log::Write("Navigation guard: could not retire replaced order."); }
        }
        g_addOrder(actor, indoors, task, subject, shift, clear, point);
    }
}

namespace NavigationGuard
{
    void Install()
    {
        if (g_initialized) return;
        InitializeCriticalSection(&g_lock);
        g_initialized = true;

        typedef bool (CharBody::*SetAction)(Tasker*);
        // GetRealAddress cannot decode a virtual member pointer. The SDK's
        // non-virtual alias resolves to the same implementation used by the
        // vtable in Steam 1.0.65.
        const SetAction setAction = static_cast<SetAction>(&CharBody::_NV_setCurrentAction);
        const KenshiLib::HookStatus actionStatus = KenshiLib::AddHook(
            KenshiLib::GetRealAddress(setAction), SetCurrentActionHook,
            &g_setCurrentAction);
        const KenshiLib::HookStatus orderStatus = KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&Character::addOrder), AddOrderHook,
            &g_addOrder);
        {
            Lock lock;
            g_ready = actionStatus == KenshiLib::SUCCESS &&
                orderStatus == KenshiLib::SUCCESS;
        }
        Log::Write(g_ready ? "Navigation guard: forced-door actions hooked." :
            "Navigation guard: hooks unavailable; movement orders unchanged.");
    }

    void Protect(const hand& actor, const std::string& destination)
    {
        if (!g_initialized || !actor.isValid()) return;
        {
            Lock lock;
            if (!g_ready) return;
            Protection protection;
            protection.handle = actor.toString();
            protection.destination = destination;
            protection.number = ++g_nextProtection;
            g_protections[Identity(actor)] = protection;
        }
        Log::Write("Navigation guard: protected actor=" + actor.toString() +
            "; destination=\"" + Text::Clean(destination) + "\".");
    }

    void RetireInactive(MoveActive stillMoving)
    {
        if (!g_initialized || stillMoving == NULL) return;
        std::vector<Protection> snapshot;
        {
            Lock lock;
            if (!g_ready) return;
            for (Protections::const_iterator it = g_protections.begin();
                 it != g_protections.end(); ++it)
                snapshot.push_back(it->second);
        }
        for (size_t i = 0; i < snapshot.size(); ++i)
        {
            hand handle;
            handle.fromString(snapshot[i].handle);
            Character* actor = handle.isValid() ? handle.getCharacter() : NULL;
            if (actor != NULL && stillMoving(actor)) continue;
            Lock lock;
            Protections::iterator found = g_protections.find(Identity(handle));
            if (found != g_protections.end() &&
                found->second.number == snapshot[i].number)
                g_protections.erase(found);
        }
    }

    void Drain(std::vector<Blocked>& blocked)
    {
        blocked.clear();
        if (!g_initialized) return;
        Lock lock;
        blocked.swap(g_blocked);
    }

    void EndAction(Character* actor)
    {
        if (actor == NULL) return;
        CharBody* body = actor->getBody();
        if (body != NULL) body->endAction();
    }

    void Reset()
    {
        if (!g_initialized) return;
        Lock lock;
        g_protections.clear();
        g_blocked.clear();
    }
}
