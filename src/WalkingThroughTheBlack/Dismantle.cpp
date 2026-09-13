// Walking Through the Black - GPL-3.0-or-later
#include "Dismantle.h"
#define WTTB_GAME_CHARACTER_ACTION
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <map>
#include <string>

namespace
{
    // Copy the entire handle identity, never a borrowed Tasker/Building pointer.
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
            if (containerSerial != other.containerSerial) return containerSerial < other.containerSerial;
            if (index != other.index) return index < other.index;
            return serial < other.serial;
        }
    };

    struct Request
    {
        unsigned long long number;
        std::string targetName;
        Request() : number(0) {}
    };

    typedef std::map<Identity, Request> Requests;
    Requests g_requests;
    CRITICAL_SECTION g_lock;
    bool g_initialized = false;
    bool g_ready = false;
    unsigned g_loading = 0;
    unsigned long long g_epoch = 0;
    unsigned long long g_nextRequest = 0;
    void (*g_completed)(CharBody*) = NULL;

    struct Lock
    {
        Lock() { EnterCriticalSection(&g_lock); }
        ~Lock() { LeaveCriticalSection(&g_lock); }
    private:
        Lock(const Lock&);
        Lock& operator=(const Lock&);
    };

    struct Receipt
    {
        hand target;
        unsigned long long epoch, request;
        std::string actorName, targetName;
        Receipt() : epoch(0), request(0) {}
    };

    bool Capture(CharBody* body, Receipt& receipt)
    {
        {
            Lock lock;
            if (!g_ready || g_loading != 0 || g_requests.empty()) return false;
            receipt.epoch = g_epoch;
        }
        if (body == NULL) return false;
        // Steam 1.0.65, inspected through the installed RVA table:
        // Task_Dismantle::runAction (0x351860) calls this notification after
        // addDismantleProgress returns true. The task is still live here;
        // AITaskSytem::bodyTaskComplete ends/deletes it later.
        Tasker* task = body->getCurrentAction();
        Character* actor = body->getCharacter();
        if (task == NULL || task->key() != DISMANTLE || actor == NULL ||
            !actor->isPlayerCharacter()) return false;
        receipt.target = task->subject;
        Building* target = receipt.target.isValid() ? receipt.target.getBuilding() : NULL;
        if (target == NULL) return false;
        Building::ConstructionState* state = target->getBuildState();
        // The return value alone is insufficient: addDismantleProgress also
        // returns true for a non-positive amount or an already dismantled
        // object. Require the game's dismantled state and an earlier request
        // against this same identity while it was not dismantled.
        if (state == NULL || !state->isDismantled) return false;
        receipt.actorName = actor->getName();
        if (receipt.actorName.empty()) return false;
        Lock lock;
        if (!g_ready || g_loading != 0 || receipt.epoch != g_epoch) return false;
        Requests::const_iterator found = g_requests.find(Identity(receipt.target));
        if (found == g_requests.end()) return false;
        receipt.request = found->second.number;
        receipt.targetName = found->second.targetName;
        return true;
    }

    void Announce(const Receipt& receipt)
    {
        Lock lock;
        if (!g_ready || g_loading != 0 || receipt.epoch != g_epoch) return;
        Requests::iterator found = g_requests.find(Identity(receipt.target));
        if (found == g_requests.end() || found->second.number != receipt.request) return;
        // Consume before speaking: duplicate callbacks, including a second
        // selected worker, must not announce this request again.
        g_requests.erase(found);
        const std::string text = L10n::Format("order.dismantled",
            receipt.actorName, receipt.targetName);
        Log::Write("Dismantle: native character completion for " +
            receipt.target.toString() + ": " + text);
        // Explicit player preference: interrupt, and no Journal/Alt+D entry.
        Speech::Say(text, Speech::Interrupt, "dismantle-complete");
    }

    void CompletedHook(CharBody* body)
    {
        Receipt receipt;
        bool captured = false;
        try { captured = Capture(body, receipt); }
        catch (...) { Log::Write("Dismantle: could not capture native completion."); }
        // Never swallow native exceptions or inspect the borrowed task after
        // this call; another plugin may change it while forwarding the event.
        g_completed(body);
        if (captured)
        {
            try { Announce(receipt); }
            catch (...) { Log::Write("Dismantle: could not announce completion."); }
        }
    }
}

namespace Dismantle
{
    void Install()
    {
        if (g_initialized) return;
        InitializeCriticalSection(&g_lock);
        g_initialized = true;
        const KenshiLib::HookStatus status = KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&CharBody::notifyBodyTaskComplete),
            CompletedHook, &g_completed);
        Lock lock;
        g_ready = status == KenshiLib::SUCCESS;
        Log::Write(g_ready ? "Dismantle: character completion hooked." :
            "Dismantle: character completion hook unavailable; orders unchanged.");
    }

    void Requested(const hand& handle)
    {
        if (!g_initialized) return;
        try
        {
            unsigned long long epoch;
            {
                Lock lock;
                if (!g_ready || g_loading != 0) return;
                epoch = g_epoch;
            }
            Building* target = handle.isValid() ? handle.getBuilding() : NULL;
            if (target == NULL) return;
            Building::ConstructionState* state = target->getBuildState();
            if (state == NULL || state->isDismantled) return;
            Request request;
            request.targetName = target->getName();
            if (request.targetName.empty()) return;
            Lock lock;
            if (!g_ready || g_loading != 0 || epoch != g_epoch) return;
            request.number = ++g_nextRequest;
            g_requests[Identity(handle)] = request;
            Log::Write("Dismantle: awaiting character completion for " +
                handle.toString() + ": " + request.targetName);
        }
        catch (...) { Log::Write("Dismantle: could not track character order."); }
    }

    void Reset()
    {
        if (!g_initialized) return;
        Lock lock;
        ++g_epoch;
        g_requests.clear();
    }

    void BeginLoad()
    {
        if (!g_initialized) return;
        Lock lock;
        ++g_loading;
        ++g_epoch;
        g_requests.clear();
    }

    void EndLoad()
    {
        if (!g_initialized) return;
        Lock lock;
        if (g_loading != 0) --g_loading;
    }
}
