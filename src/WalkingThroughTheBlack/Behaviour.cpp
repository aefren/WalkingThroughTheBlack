// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Behaviour.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

namespace
{
    bool g_open = false;
    size_t g_index = 0;
    enum Mode { Passive, Hold, Ranged, Block, Jobs, Taunt, ModeCount, Sneak };

    Character* Selected()
    {
        return ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->selectedCharacter.getCharacter() : NULL;
    }

    OrdersPanel* Panel(MainBarGUI* mainbar)
    {
        Character* character = Selected();
        if (character == NULL || mainbar == NULL || mainbar->ordersDataPanel == NULL)
            return NULL;
        // Refresh both the subject and the rendered states, including while
        // our modal session has paused the world. The game owns the controls.
        mainbar->ordersDataPanel->update(character);
        return mainbar->ordersDataPanel;
    }

    MyGUI::Button* Button(OrdersPanel* panel, Mode mode)
    {
        if (panel == NULL) return NULL;
        switch (mode)
        {
        case Passive: return panel->passiveCheckBox;
        case Hold:    return panel->holdCheckBox;
        case Ranged:  return panel->rangedCheckBox;
        case Block:   return panel->blocksCheckbox;
        // The SDK calls it chaseCheckBox; Kenshi_MainPanel.layout labels
        // this very control JOBS. Always prefer its rendered caption.
        case Jobs:    return panel->chaseCheckBox;
        case Taunt:   return panel->tauntCheckBox;
        case Sneak:   return panel->stealthCheckBox;
        default:      return NULL;
        }
    }

    const char* LabelKey(Mode mode)
    {
        switch (mode)
        {
        case Passive: return "behaviour.passive";
        case Hold:    return "behaviour.hold";
        case Ranged:  return "behaviour.ranged";
        case Block:   return "behaviour.block";
        case Jobs:    return "behaviour.jobs";
        case Taunt:   return "behaviour.taunt";
        case Sneak:   return "behaviour.sneak";
        default:      return "behaviour.unavailable";
        }
    }

    void Say(const std::string& text)
    {
        Log::Write("Behaviour: " + text);
        Speech::Say(text, Speech::Interrupt, "behaviour");
    }

    bool Usable(MyGUI::Button* button)
    {
        return button != NULL && button->getInheritedVisible() &&
               button->getInheritedEnabled();
    }

    std::string State(MainBarGUI* mainbar, Mode mode)
    {
        MyGUI::Button* button = Button(Panel(mainbar), mode);
        if (button == NULL) return L10n::T("behaviour.unavailable");
        std::string label = Widgets::Caption(button);
        if (label.empty()) label = L10n::T(LabelKey(mode));
        return L10n::Format("behaviour.state", label,
            L10n::T(!Usable(button) ? "behaviour.unavailable" :
                (button->getStateSelected() ? "behaviour.on" : "behaviour.off")));
    }

    void Announce(MainBarGUI* mainbar)
    {
        if (g_index == 0)
        {
            Character* character = Selected();
            Say(L10n::Format("behaviour.guide",
                character != NULL ? character->getName() : L10n::T("hud.no_character"),
                Keys::KeyFor(Keys::Activate), Keys::KeyFor(Keys::Back)));
            return;
        }
        Say(State(mainbar, static_cast<Mode>(g_index - 1)) + ". " +
            Ring::Position(g_index, ModeCount));
    }

    void Toggle(MainBarGUI* mainbar, Mode mode)
    {
        MyGUI::Button* button = Button(Panel(mainbar), mode);
        if (!Usable(button))
        {
            Say(L10n::T("behaviour.unavailable"));
            return;
        }
        Log::Write(std::string("Behaviour: activating ") + LabelKey(mode) +
                   (button->getStateSelected() ? ", was on." : ", was off."));
        button->_riseMouseButtonClick();
        // Reacquire after the callback. Only a fresh state is spoken; never
        // negate the old state and pretend the game accepted the request.
        Say(State(mainbar, mode));
    }

    void Close(int code)
    {
        if (!g_open) return;
        g_open = false;
        g_index = 0;
        Modal::Leave(code);
    }
}

namespace Behaviour
{
    void CycleSpeed(MainBarGUI* mainbar, bool previous)
    {
        OrdersPanel* panel = Panel(mainbar);
        MyGUI::Button* button = panel == NULL ? NULL :
            (previous ? panel->speedPrevButton : panel->speedNextButton);
        if (!Usable(button))
        {
            Say(L10n::T("behaviour.unavailable"));
            return;
        }
        button->_riseMouseButtonClick();
        Character* character = Selected();
        CharMovement* movement = character != NULL ? character->getMovement() : NULL;
        if (movement == NULL)
        {
            Say(L10n::T("behaviour.unavailable"));
            return;
        }
        const MoveSpeed speed = movement->getSpeedOrders();
        const char* key = "behaviour.unavailable";
        switch (speed)
        {
        case WALK:    key = "movement.walk"; break;
        case JOG:     key = "movement.jog"; break;
        case RUN:     key = "movement.run"; break;
        case GROUPED: key = "movement.grouped"; break;
        default: break;
        }
        Log::Write("Behaviour: measured speed order " +
                   Text::Signed(static_cast<long long>(speed)) + ".");
        panel = Panel(mainbar);
        if (panel != NULL)
        {
            const int icon = static_cast<int>(panel->speedImageNamesIdx);
            Log::Write("Behaviour: speed icon index " + Text::Signed(icon) +
                       (icon >= 0 && static_cast<size_t>(icon) < panel->speedImageNames.size()
                        ? ", " + panel->speedImageNames[icon] : std::string()) + ".");
        }
        Say(L10n::T(key));
    }

    void ToggleSneak(MainBarGUI* mainbar) { Toggle(mainbar, Sneak); }
    bool IsOpen() { return g_open; }

    void Open(MainBarGUI* mainbar)
    {
        try
        {
            if (g_open) return;
            if (Panel(mainbar) == NULL)
            {
                Say(L10n::T("behaviour.unavailable"));
                return;
            }
            if (!Modal::Enter("behaviour modes")) return;
            g_open = true;
            g_index = 0;
            Announce(mainbar);
        }
        catch (...)
        {
            Close(0);
            Say(L10n::T("behaviour.unavailable"));
        }
    }

    void HandleKey(MainBarGUI* mainbar, int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            if (verb == Keys::Behaviour)
            {
                Close(code);
                Say(L10n::T("behaviour.closed"));
                return;
            }
            if (control || alt) return;
            const Keys::Action action = Keys::Of(code, shift);
            if (action == Keys::Back)
            {
                Close(code);
                Say(L10n::T("behaviour.closed"));
            }
            else if (action == Keys::Activate && g_index != 0)
                Toggle(mainbar, static_cast<Mode>(g_index - 1));
            else if (action == Keys::Repeat || action == Keys::Activate ||
                     Ring::Move(action, g_index, ModeCount))
                Announce(mainbar);
        }
        catch (...)
        {
            Close(0);
            Say(L10n::T("behaviour.unavailable"));
        }
    }

    void Reset() { Close(0); }
}
