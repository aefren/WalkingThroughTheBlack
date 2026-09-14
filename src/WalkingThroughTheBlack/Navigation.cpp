// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Navigation.h"
#include "Config.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"

#pragma warning(push)
#pragma warning(disable: 4099)
#include <kenshi/util/UtilityT.h>
#pragma warning(pop)

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cmath>
#include <float.h>

namespace
{
    bool g_tracking = false;
    hand g_character;
    std::string g_name;
    float g_destinationX = 0.0f;
    float g_destinationZ = 0.0f;
    float g_bestDistance = 0.0f;
    float g_initialDistance = 0.0f;
    unsigned g_nextRemainingPercent = 75;
    DWORD g_startedAt = 0;
    DWORD g_lastProgressAt = 0;
    DWORD g_lastWarningAt = 0;
    DWORD g_activeTime = 0;
    DWORD g_lastTick = 0;
    bool g_wasPaused = true;

    std::string PointText(const Ogre::Vector3& point)
    {
        return Text::Signed(static_cast<long long>(point.x)) + "," +
               Text::Signed(static_cast<long long>(point.y)) + "," +
               Text::Signed(static_cast<long long>(point.z));
    }

    float DistanceTo(const Ogre::Vector3& point)
    {
        return Bearings::Distance(point.x, point.z, g_destinationX,
                                  g_destinationZ);
    }

    void Forget()
    {
        g_tracking = false;
        g_character.setNull();
        g_name.clear();
        g_destinationX = 0.0f;
        g_destinationZ = 0.0f;
        g_bestDistance = 0.0f;
        g_initialDistance = 0.0f;
        g_nextRemainingPercent = 75;
        g_startedAt = 0;
        g_lastProgressAt = 0;
        g_lastWarningAt = 0;
        g_activeTime = 0;
        g_lastTick = 0;
        g_wasPaused = true;
    }

    void Remember(Character* character, const Ogre::Vector3& destination,
                  const std::string& name)
    {
        g_character = character->getHandle();
        g_name = name;
        g_destinationX = destination.x;
        g_destinationZ = destination.z;
        g_bestDistance = DistanceTo(character->getPosition());
        g_initialDistance = g_bestDistance;
        g_nextRemainingPercent = 75;
        g_activeTime = 0;
        g_lastTick = GetTickCount();
        g_wasPaused = ::ou == NULL || ::ou->isPaused();
        g_lastWarningAt = 0;
        g_startedAt = 0;
        g_lastProgressAt = g_startedAt;
        g_tracking = true;
    }

    // Kenshi's own opinion on whether the destination can be walked to,
    // written down every time and acted on only if the player asks for it.
    //
    // It was a refusal until the 5 September log showed it cannot bear that
    // weight. One session: the first order returned path=yes, the character
    // walked and arrived -- and every single order after that returned path=no,
    // including one to a point THREE METRES away, and another to six. The
    // character was standing on open dirt with nothing between it and any of
    // them. A check that is right once per session and then refuses everything
    // is not a check, it is a door that locks behind you.
    //
    // Why it goes wrong is not established. The suspicion is the pause: the
    // explorer freezes the world to be read, Kenshi's navmesh runs on its own
    // thread, and NavMesh::pathExists returns an int where Character::pathExists
    // returns a bool -- which is the shape of a tri-state answer being flattened
    // into yes/no, with "could not tell yet" landing on "no". That is a
    // suspicion and it is written here as one.
    //
    // What replaces it is not nothing. Navigation::Tick already watches the
    // character actually move and reports movement.blocked from pathFailed or
    // from a stalled distance, which is a measurement of what happened rather
    // than a prediction of what would. A false "no reachable route" is the worse
    // failure of the two: it refuses an order the game would have carried out,
    // and it does so in a voice that sounds certain.
    bool Validate(Character* character, const Ogre::Vector3& destination,
                  Building* indoors, const std::string& name)
    {
        const bool path = character->pathExists(destination);
        const bool enforced = Config::MovementCheckPath();
        Log::Write("Navigation: " + name + " requested " +
                   PointText(destination) + ", indoors=" +
                   (indoors != NULL ? indoors->getName() : std::string("none")) +
                   ", path=" + (path ? std::string("yes") : std::string("no")) +
                   (enforced ? " (enforced)" : " (advisory)") + ".");
        return path || !enforced;
    }

    void Unreachable(const std::string& name)
    {
        const std::string text = L10n::Format("movement.unreachable", name);
        Log::Write("Navigation: " + text + ".");
        Speech::Say(text, Speech::Interrupt, "movement-unreachable");
    }

    bool Issue(Character* character, const hand& subject,
               Building* indoors, const Ogre::Vector3& destination,
               const std::string& name, const std::string& spoken)
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return false;
        }
        // Configurable shortcuts can include Shift. Movement is a one-shot
        // order, even when a physical modifier is still held during dispatch.
        struct Modifiers
        {
            InputHandler* input;
            bool shift, ctrl, alt;
            Modifiers() : input(::key), shift(input != NULL && input->shift),
                ctrl(input != NULL && input->ctrl), alt(input != NULL && input->alt)
            { if (input != NULL) input->shift = input->ctrl = input->alt = false; }
            ~Modifiers()
            {
                if (input != NULL && input == ::key)
                { input->shift = shift; input->ctrl = ctrl; input->alt = alt; }
            }
        };
        {
            Modifiers modifiers;
            ::ou->player->newPlayerTaskSelectedCharacters(
                MOVE_CUS_ORDERED, subject, indoors, destination, false);
        }
        Remember(character, destination, name);
        Log::Write("Navigation: ordered " + character->getName() + " to " +
                   name + " at " + PointText(destination) + ".");
        Speech::Say(spoken, Speech::Interrupt, "movement-order");
        return true;
    }
}

namespace Navigation
{
    void TrackNativeMove(Character* character, const Ogre::Vector3& point,
                         const std::string& name)
    {
        if (character != NULL && _finite(point.x) && _finite(point.y) && _finite(point.z))
            Remember(character, point, name);
    }

    bool ReadView(Character* character, Bearings::View& view)
    {
        if (character == NULL)
        {
            return false;
        }
        const Ogre::Vector3 origin = character->getPosition();
        view.x = origin.x;
        view.z = origin.z;
        view.y = origin.y;
        view.floor = character->getFloor();

        CameraClass* camera = ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->getCamera() : NULL;
        if (camera == NULL)
        {
            return true;
        }
        const Ogre::Vector3 facing = camera->getFacingDirection();
        const float length = std::sqrt(facing.x * facing.x + facing.z * facing.z);
        if (length >= 0.001f)
        {
            view.facingX = facing.x / length;
            view.facingZ = facing.z / length;
            view.facingKnown = true;
        }
        return true;
    }

    bool PutOnFloor(Ogre::Vector3& point, int floor)
    {
        const float height = UtilityT::getFloorHeight(point, floor, true, false);
        if (_finite(height) == 0)
        {
            Log::Write("Navigation: Kenshi returned a non-finite floor height.");
            return false;
        }
        point.y = height;
        return true;
    }

    bool OrderToTarget(Character* character, const hand& targetHandle,
                       const std::string& name)
    {
        RootObject* target = targetHandle.isValid()
            ? targetHandle.getRootObject() : NULL;
        if (character == NULL || target == NULL)
        {
            Unreachable(name);
            return false;
        }

        const Ogre::Vector3 origin = character->getPosition();
        Ogre::Vector3 destination = target->getPositionForWaypoint(origin);
        const hand indoorHandle = character->destinationIndoors(target);
        Building* indoors = indoorHandle.isValid()
            ? indoorHandle.getBuilding() : NULL;
        if (indoors == NULL)
        {
            indoors = UtilityT::isIndoors_forWaypoint(destination);
        }
        if (!Validate(character, destination, indoors, name))
        {
            Unreachable(name);
            return false;
        }

        // A loose item's physical position can be on a table or inside its
        // collision shape. MOVE only needs the reachable approach point; a
        // subject would make the task chase the item's raw position again.
        hand subject = targetHandle;
        if (target->typeIsAnItem())
        {
            subject.setNull();
        }
        return Issue(character, subject, indoors, destination, name,
                     L10n::Format("sonar.order_move", character->getName(), name));
    }

    bool OrderToPoint(Character* character, const Ogre::Vector3& rawPoint,
                      int floor, const std::string& where)
    {
        if (character == NULL)
        {
            return false;
        }
        Ogre::Vector3 destination = rawPoint;
        if (!PutOnFloor(destination, floor))
        {
            Unreachable(where);
            return false;
        }
        Building* indoors = UtilityT::isIndoors_forWaypoint(destination);
        if (!Validate(character, destination, indoors, where))
        {
            Unreachable(where);
            return false;
        }
        hand nowhere;
        return Issue(character, nowhere, indoors, destination, where,
                     L10n::Format("explorer.order_point",
                                  character->getName(), where));
    }

    Building* IndoorsFor(Character* character, RootObject* target,
                         const Ogre::Vector3& point)
    {
        if (character != NULL && target != NULL)
        {
            const hand indoorHandle = character->destinationIndoors(target);
            if (indoorHandle.isValid())
            {
                return indoorHandle.getBuilding();
            }
        }
        return UtilityT::isIndoors_forWaypoint(point);
    }

    void StopSelected()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return;
        }
        ::ou->player->stopCharactersMovement();
        Forget();
        const std::string text = L10n::T("movement.cancelled");
        Log::Write("Navigation: movement cancelled by the player.");
        Speech::Say(text, Speech::Interrupt, "movement-cancelled");
    }

    void Tick()
    {
        if (!g_tracking || ::ou == NULL)
        {
            return;
        }
        const DWORD tick = GetTickCount();
        const bool paused = ::ou->isPaused();
        if (!paused && !g_wasPaused)
            g_activeTime += tick - g_lastTick;
        g_lastTick = tick;
        g_wasPaused = paused;
        if (paused) return;
        Character* character = g_character.isValid()
            ? g_character.getCharacter() : NULL;
        if (character == NULL)
        {
            Forget();
            return;
        }

        const Ogre::Vector3 position = character->getPosition();
        const float distance = DistanceTo(position);
        const DWORD now = g_activeTime;
        const float progress = Bearings::Units(1);
        if (distance + progress < g_bestDistance)
        {
            g_bestDistance = distance;
            g_lastProgressAt = now;
        }

        if (distance <= Bearings::Units(Config::MovementArrivalMetres()))
        {
            const std::string text = L10n::Format(
                "movement.arrived", character->getName(), g_name);
            Log::Write("Navigation: " + text + ".");
            Forget();
            Speech::Say(text, Speech::Queued, "movement-arrived");
            return;
        }

        CharMovement* movement = character->getMovement();
        if (movement == NULL)
        {
            return;
        }
        OrdersReceiver* orders = character->getOrdersReciever();
        bool currentMoveOrder = false;
        if (orders != NULL)
        {
            const TaskMatch& goal = orders->getCurrentGoal();
            currentMoveOrder = goal && goal.key() == MOVE_CUS_ORDERED;
        }
        if (!currentMoveOrder)
        {
            // Combat, healing and other urgent goals may temporarily interrupt
            // a player order. They are not a blocked route and their time must
            // not count against the no-progress window.
            g_lastProgressAt = now;
            g_lastWarningAt = now;
            return;
        }
        const DWORD grace = Config::MovementFailureSeconds() * 1000u;
        const bool oldEnough = now - g_startedAt >= grace;
        const bool noProgress = now - g_lastProgressAt >= grace;
        if (oldEnough && now - g_lastWarningAt >= grace &&
            (movement->pathFailed() || noProgress))
        {
            const std::string text = L10n::Format(
                "movement.blocked", character->getName(), g_name);
            Log::Write("Navigation: " + text + "; pathFailed=" +
                       (movement->pathFailed() ? std::string("yes")
                                               : std::string("no")) +
                       ", probablyStuck=" +
                       (movement->isProbablyStuck() ? std::string("yes")
                                                    : std::string("no")) + ".");
            // Advisory only. The player owns cancellation; keep watching and
            // allow at most one reminder per interval, without catch-up bursts.
            g_lastWarningAt = now;
            Speech::Say(text, Speech::Queued, "movement-blocked");
            return;
        }

        // Measure against the original horizontal distance, not the best
        // distance so far: detours must never re-arm an announced milestone.
        // A fast frame can cross several quarters; say the current distance
        // once, instead of queuing several identical or outdated reports.
        bool crossed = false;
        unsigned remainingPercent = 0;
        while (g_nextRemainingPercent > 0 &&
               distance <= g_initialDistance *
                   static_cast<float>(g_nextRemainingPercent) / 100.0f)
        {
            remainingPercent = g_nextRemainingPercent;
            g_nextRemainingPercent -= 25;
            crossed = true;
        }
        if (crossed)
        {
            const unsigned metres = Bearings::Metres(distance);
            const std::string text = L10n::Format(
                metres == 1 ? "movement.remaining_one" : "movement.remaining_many",
                Text::Number(metres));
            Log::Write("Navigation: " + character->getName() + " to " + g_name +
                       ", crossed " + Text::Number(remainingPercent) +
                       "% remaining; " + text + ".");
            Speech::Say(text, Speech::Queued, "movement-progress");
        }
    }

    void Reset()
    {
        Forget();
    }
}
