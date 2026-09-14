// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "SelfActions.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Navigation.h"
#include "Text.h"

namespace
{
    bool OwnSelected(Character* actor)
    {
        if (actor == NULL || ::ou == NULL || ::ou->player == NULL ||
            ::ou->player->selectedCharacter.getCharacter() != actor ||
            !actor->isPlayerCharacter()) return false;
        const lektor<Character*>& roster = ::ou->player->getAllPlayerCharacters();
        for (unsigned i = 0; i < roster.size(); ++i)
            if (roster[i] == actor) return true;
        return false;
    }

    const char* Key(int task)
    {
        switch (task)
        {
        case FIRST_AID_ORDER:         return "self.first_aid";
        case FIRST_AID_ROBOT:         return "self.repairs";
        case SPLINT_ORDER:            return "self.splint";
        case PICK_LOCK_ON_SHACKLES:   return "self.pick_shackles";
        case CUT_SHACKLES:            return "self.cut_shackles";
        case BRUTE_FORCE_SHACKLES:    return "self.break_shackles";
        case PUT_DOWN_OBJECT:         return "self.put_down";
        case STAND_UP:                return "self.stand_up";
        case GET_OUT_OF_CAGE_ESCAPE:  return "self.escape";
        default:                     return NULL;
        }
    }

    bool ShacklesTask(int task)
    {
        return task == PICK_LOCK_ON_SHACKLES || task == CUT_SHACKLES ||
            task == BRUTE_FORCE_SHACKLES;
    }

    Character* Passenger(Character* actor)
    {
        if (!actor->isCarryingSomething || actor->isBeingCarried()) return NULL;
        const hand passenger = actor->getCarryingObject();
        Character* target = passenger.isValid() ? passenger.getCharacter() : NULL;
        if (target == NULL || target == actor || !target->isBeingCarried()) return NULL;
        const hand carrier = target->getCarryingObject();
        return carrier.isValid() && carrier.getCharacter() == actor ? target : NULL;
    }

    bool Capture(Character* actor, int task, SelfActions::Option& option)
    {
        const char* key = Key(task);
        if (key == NULL) return false;
        option.task = task;
        option.label = L10n::T(key);
        option.description = L10n::T((std::string(key) + ".description").c_str());
        option.actor = actor->getHandle().toString();
        option.target = option.actor;
        option.dependency.clear();
        if (task == PUT_DOWN_OBJECT)
        {
            Character* passenger = Passenger(actor);
            if (passenger == NULL) return false;
            option.target = passenger->getHandle().toString();
            option.label = L10n::Format("self.put_down_person", passenger->getName());
        }
        else if (ShacklesTask(task))
        {
            LockedArmour* shackles = actor->getChainedModeShackles();
            if (shackles == NULL) return false;
            option.dependency = shackles->getHandle().toString();
        }
        else if (task == GET_OUT_OF_CAGE_ESCAPE)
        {
            if (actor->inSomething != IN_PRISON || !actor->inWhat.isValid() ||
                actor->inWhat.getBuilding() == NULL) return false;
            option.dependency = actor->inWhat.toString();
        }
        else if (task == STAND_UP)
        {
            if (actor->inSomething != IN_NOTHING ||
                actor->getProneState() != PS_STAYING_LOW) return false;
        }
        else if (actor->isAnimal() != NULL)
            return false; // An animal cannot administer its own medical kit.
        return true;
    }
}

namespace SelfActions
{
    bool Build(Character* actor, std::vector<Option>& options)
    {
        options.clear();
        if (!OwnSelected(actor) || ::gui == NULL || ::key == NULL) return false;
        if (actor->isDead() || actor->isUnconcious() || actor->isBeingCarried())
            return true;

        // Steam 1.0.65 showContextMenu DOES construct its orders. The old
        // sonar experiment's empty result is not a general contract.
        // A separate, native-constructed instance leaves the live context menu
        // and selection alone. It is destroyed in this same UI call, before
        // rendering/input can visit its temporary widgets. Kenshi owns every
        // allocation in its lektor and both GUI panels; never populate it here.
        std::vector<int> offered;
        const hand identity = actor->getHandle();
        {
            ContextMenu menu;
            menu.showContextMenu(true, actor);
            if (menu.orders.size() > menu.orders.capacity() ||
                (menu.orders.size() != 0 && !menu.orders.valid())) return false;
            for (unsigned i = 0; i < menu.orders.size(); ++i)
                offered.push_back(menu.orders[i]);
        }
        if (!identity.isValid() || identity.getCharacter() != actor ||
            !OwnSelected(actor)) return false;

        // Stable order for V, while membership comes from the native menu.
        // In prison the native secondary menu targets the prisoner; Escape
        // remains an order on actor, with inWhat revalidated as a dependency.
        const int tasks[] = { FIRST_AID_ORDER, FIRST_AID_ROBOT, SPLINT_ORDER,
            PICK_LOCK_ON_SHACKLES, CUT_SHACKLES, BRUTE_FORCE_SHACKLES,
            PUT_DOWN_OBJECT, STAND_UP, GET_OUT_OF_CAGE_ESCAPE };
        for (size_t i = 0; i < sizeof(tasks) / sizeof(tasks[0]); ++i)
        {
            bool found = false;
            for (size_t j = 0; j < offered.size(); ++j)
                if (offered[j] == tasks[i]) found = true;
            Option option;
            if (found && Capture(actor, tasks[i], option))
            {
                options.push_back(option);
                Log::Write("Self actions: " + option.label + " [task " +
                    Text::Signed(option.task) + "]; actor " +
                    actor->getHandle().toString() + "; target " + option.target +
                    "; dependency " + option.dependency + ".");
            }
        }
        Log::Write("Self actions: native menu offered " + Text::Number(offered.size()) +
            ", retained " + Text::Number(options.size()) + ".");
        return true;
    }

    bool Request(Character* actor, const Option& option, std::string& result)
    {
        result = L10n::T("self.changed");
        std::vector<Option> current;
        if (!Build(actor, current)) return false;
        bool found = false;
        for (size_t i = 0; i < current.size(); ++i)
            if (current[i].task == option.task && current[i].actor == option.actor &&
                current[i].target == option.target &&
                current[i].dependency == option.dependency) found = true;
        if (!found) return false;

        RootObject* target = option.task == PUT_DOWN_OBJECT ? Passenger(actor) : actor;
        if (target == NULL || target->getHandle().toString() != option.target) return false;
        const Ogre::Vector3 position = actor->getPosition();
        Building* indoors = Navigation::IndoorsFor(actor, target, position);
        // addOrder preserves checkPlayerOrderForProblems and native AI
        // prerequisites, including supplies, skill and imprisonment. False
        // shift and true clear request a single action, never a permanent job.
        result = L10n::Format("self.requested", actor->getName(), option.label);
        Log::Write("Self actions: requesting task " + Text::Signed(option.task) +
            " for " + actor->getHandle().toString() + ", target " + option.target + ".");
        actor->addOrder(indoors, static_cast<TaskType>(option.task), target,
                        false, true, position);
        Navigation::Reset();
        return true;
    }
}
