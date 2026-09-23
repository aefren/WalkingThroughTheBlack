// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Behaviour.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "StealthAccess.h"
#include "Text.h"
#include "Widgets.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace
{
    bool g_open = false;
    size_t g_index = 0;
    enum Mode { Passive, Hold, Ranged, Block, Jobs, Taunt, ModeCount, Sneak };
    enum Detection { DetectionUnknown = -1, Hidden, AlmostSeen, Seen };
    std::string g_detectionOwner;
    Detection g_detection = DetectionUnknown;
    Detection g_candidate = DetectionUnknown;
    DWORD g_candidateSince = 0;
    bool g_wasSneaking = false;

    Character* Selected()
    {
        return !StealthAccess::Loading() && ::ou != NULL && ::ou->player != NULL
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

    Detection DetectionOf(Character* character)
    {
        if (character == NULL || !character->stealthMode) return DetectionUnknown;
        int native = 0;
        if (!StealthAccess::Detection(character, native)) return DetectionUnknown;
        switch (native)
        {
        case YesNoMaybe::YES:   return Hidden;
        case YesNoMaybe::MAYBE: return AlmostSeen;
        case YesNoMaybe::NO:    return Seen;
        default:                return DetectionUnknown;
        }
    }

    const char* DetectionKey(Detection detection)
    {
        switch (detection)
        {
        case Hidden:     return "stealth.hidden";
        case AlmostSeen: return "stealth.almost_seen";
        case Seen:       return "stealth.seen";
        default:         return "stealth.unavailable";
        }
    }

    std::string DetectionText(Character* character, Detection detection)
    {
        return character == NULL ? L10n::T("stealth.unavailable") :
            L10n::Format(DetectionKey(detection), character->getName());
    }

    void ClearDetection()
    {
        g_detectionOwner.clear();
        g_detection = DetectionUnknown;
        g_candidate = DetectionUnknown;
        g_candidateSince = 0;
        g_wasSneaking = false;
    }

    void Observe(Character* character, Detection detection)
    {
        g_detectionOwner = character != NULL ? character->getHandle().toString() : std::string();
        g_wasSneaking = detection != DetectionUnknown;
        g_detection = detection;
        g_candidate = DetectionUnknown;
        g_candidateSince = 0;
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
    void ReportSneakStatus()
    {
        try
        {
            Character* character = Selected();
            if (character == NULL)
            {
                Log::Write("Stealth: manual status unavailable; no selected character.");
                Speech::Say(L10n::T("stealth.unavailable"), Speech::Interrupt,
                            "stealth-status");
                return;
            }
            const Detection detection = DetectionOf(character);
            std::string text = !character->stealthMode
                ? L10n::Format("stealth.off", character->getName())
                : DetectionText(character, detection);
            if (character->stealthMode)
                text += StealthAccess::Directions(character);
            Observe(character, detection);
            Log::Write("Stealth: manual status for " + character->getHandle().toString() +
                       ": " + text + ".");
            Speech::Say(text, Speech::Interrupt, "stealth-status");
        }
        catch (...)
        {
            Log::Write("Stealth: manual status failed.");
            Speech::Say(L10n::T("stealth.unavailable"), Speech::Interrupt,
                        "stealth-status");
        }
    }

    void ReportSneakLight()
    {
        try
        {
            Character* character = Selected();
            const std::string text = character == NULL
                ? L10n::T("stealth.light_unknown")
                : character->getName() + ": " + StealthAccess::Light(character);
            Log::Write("Stealth: manual light: " + text + ".");
            Speech::Say(text, Speech::Interrupt, "stealth-light");
        }
        catch (...)
        {
            Speech::Say(L10n::T("stealth.light_unknown"), Speech::Interrupt,
                        "stealth-light");
        }
    }

    void Tick(bool canSpeak)
    {
        // Do not resolve a selected handle during loading or another UI owner.
        if (!canSpeak || StealthAccess::Loading()) { ClearDetection(); return; }
        try
        {
            Character* character = Selected();
            if (character == NULL)
            {
                ClearDetection();
                return;
            }
            const std::string owner = character->getHandle().toString();
            const Detection measured = DetectionOf(character);
            if (owner != g_detectionOwner)
            {
                // A selection change is not a detection transition. Establish
                // the new owner's native state without competing with the
                // selected-character announcement.
                Observe(character, measured);
                return;
            }
            if (measured == DetectionUnknown)
            {
                g_wasSneaking = false;
                g_detection = DetectionUnknown;
                g_candidate = DetectionUnknown;
                return;
            }
            if (!g_wasSneaking)
            {
                g_wasSneaking = true;
                g_detection = DetectionUnknown;
            }
            if (measured == g_detection)
            {
                g_candidate = DetectionUnknown;
                return;
            }
            const DWORD now = GetTickCount();
            if (measured != g_candidate)
            {
                g_candidate = measured;
                g_candidateSince = now;
                return;
            }
            if (now - g_candidateSince < Config::SneakStatusSettleMs()) return;
            g_detection = measured;
            g_candidate = DetectionUnknown;
            const std::string text = DetectionText(character, measured);
            Log::Write("Stealth: transition for " + owner + ": " + text + ".");
            Speech::Say(text, Speech::Queued, "stealth-transition");
        }
        catch (...)
        {
            Log::Write("Stealth: automatic status update failed.");
            ClearDetection();
        }
    }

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

    void ToggleSneak(MainBarGUI* mainbar)
    {
        Character* before = Selected();
        const bool wasSneaking = before != NULL && before->stealthMode;
        const std::string owner = before != NULL ? before->getHandle().toString() : std::string();
        Toggle(mainbar, Sneak);
        Character* after = Selected();
        if (after != NULL && after->getHandle().toString() == owner &&
            after->stealthMode != wasSneaking)
            StealthAccess::Invalidate(after);
    }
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

    void Reset() { Close(0); ClearDetection(); }
}
