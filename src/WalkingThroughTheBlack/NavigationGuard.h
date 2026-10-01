// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

class Character;
class hand;

namespace NavigationGuard
{
    struct Blocked
    {
        std::string actorHandle;
        std::string actorName;
        std::string destination;
        std::string doorName;
        int task;
        Blocked() : task(0) {}
    };

    // Hooks the native action boundary. Protection is inert if either hook
    // cannot be installed, so a partial installation never changes orders.
    void Install();

    // Protect a recipient of an accessible MOVE_CUS_ORDERED request. A later
    // direct order for that character removes the protection in the native
    // Character::addOrder funnel before its action can start.
    void Protect(const hand& actor, const std::string& destination);

    // Main-thread maintenance and delivery of actions rejected by the hook.
    // `stillMoving` is implemented in Navigation.cpp, whose SDK view includes
    // AITaskSystem; this file's action hook deliberately uses Tasker instead.
    typedef bool (*MoveActive)(Character* actor);
    void RetireInactive(MoveActive stillMoving);
    void Drain(std::vector<Blocked>& blocked);
    void EndAction(Character* actor);

    void Reset();
}
