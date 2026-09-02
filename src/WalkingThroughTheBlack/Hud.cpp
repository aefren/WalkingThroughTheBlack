// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Hud.h"
#include "Config.h"
#include "Game.h"
#include "Journal.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Sonar.h"
#include "Text.h"
#include "Widgets.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstring>
#include <string>

namespace
{
    bool g_down[256] = { false };
    bool g_updateLogged = false;
    unsigned g_pausePending = 0;
    unsigned g_characterStatusPending = 0;

    std::string Trim(const std::string& text)
    {
        size_t first = 0;
        while (first < text.size() && (text[first] == ' ' || text[first] == '\t'))
        {
            ++first;
        }
        size_t last = text.size();
        while (last > first && (text[last - 1] == ' ' || text[last - 1] == '\t'))
        {
            --last;
        }
        return text.substr(first, last - first);
    }

    bool EndsWith(const std::string& text, const char* suffix)
    {
        const size_t count = suffix != NULL ? std::strlen(suffix) : 0;
        return count != 0 && text.size() >= count &&
               text.compare(text.size() - count, count, suffix) == 0;
    }

    MyGUI::Widget* FindBySuffix(MyGUI::Widget* root, const char* suffix)
    {
        if (root == NULL)
        {
            return NULL;
        }
        if (EndsWith(root->getName(), suffix))
        {
            return root;
        }
        const size_t count = root->getChildCount();
        for (size_t i = 0; i < count; ++i)
        {
            MyGUI::Widget* found = FindBySuffix(root->getChildAt(i), suffix);
            if (found != NULL)
            {
                return found;
            }
        }
        return NULL;
    }

    std::string Join(const std::string& first, const std::string& second)
    {
        if (first.empty()) return second;
        if (second.empty()) return first;
        return first + ". " + second;
    }

    std::string Pair(const Widgets::Item& item)
    {
        if (item.label.empty()) return item.value;
        if (item.value.empty()) return item.label;
        return item.label + ", " + item.value;
    }

    bool IsForeground()
    {
        DWORD process = 0;
        const HWND foreground = GetForegroundWindow();
        if (foreground != NULL)
        {
            GetWindowThreadProcessId(foreground, &process);
        }
        return process == GetCurrentProcessId();
    }

    bool CanQuery(MainBarGUI* mainbar)
    {
        if (mainbar == NULL || mainbar->mMainWidget == NULL ||
            !mainbar->mMainWidget->getInheritedVisible() || !IsForeground())
        {
            return false;
        }

        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input == NULL)
        {
            return true;
        }
        if (input->isModalAny())
        {
            return false;
        }

        // A non-null MyGUI focus is normal during play. What must suppress a
        // single-letter shortcut is typing, not focus itself: otherwise the
        // widget Kenshi keeps focused behind the HUD silences every query.
        MyGUI::Widget* focus = input->getKeyFocusWidget();
        for (MyGUI::Widget* at = focus; at != NULL; at = at->getParent())
        {
            const std::string& type = at->getTypeName();
            if (type == "EditBox" || type == "Edit")
            {
                return false;
            }
        }
        return true;
    }

    int CharacterSlot(int code)
    {
        switch (static_cast<OIS::KeyCode>(code))
        {
        case OIS::KC_1: return 1;
        case OIS::KC_2: return 2;
        case OIS::KC_3: return 3;
        case OIS::KC_4: return 4;
        case OIS::KC_5: return 5;
        case OIS::KC_6: return 6;
        case OIS::KC_7: return 7;
        case OIS::KC_8: return 8;
        case OIS::KC_9: return 9;
        case OIS::KC_0: return 10;
        default: return 0;
        }
    }

    void SpeakStatus(MainBarGUI* mainbar)
    {
        std::string name;
        if (::ou != NULL && ::ou->player != NULL)
        {
            Character* character = ::ou->player->selectedCharacter.getCharacter();
            if (character != NULL)
            {
                name = character->getName();
            }
        }

        if (name.empty())
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt, "hud-status");
            return;
        }

        const std::string state =
            Widgets::CaptionBySuffix(mainbar->mMainWidget, "HealthText");
        const std::string text = state.empty()
            ? L10n::Format("hud.character_name", name)
            : L10n::Format("hud.character_status", name, state);
        Log::Write("HUD: status: " + text);
        Speech::Say(text, Speech::Interrupt, "hud-status");
    }

    void SpeakHealth(MainBarGUI* mainbar)
    {
        MyGUI::Widget* medical = FindBySuffix(mainbar->mMainWidget, "MedicalPanel");
        Widgets::List items;
        Widgets::Sections sections;
        Widgets::Scan(medical, items, sections);

        std::string summary;
        for (size_t i = 0; i < items.size(); ++i)
        {
            // The visible state belongs to S. Everything else in this panel is
            // hunger, blood or a body-part value, including runtime datapanel
            // labels created beneath the nine LifeBar anchors.
            if (items[i].widget != NULL &&
                EndsWith(items[i].widget->getName(), "HealthText"))
            {
                continue;
            }
            Log::Write("HUD: health item " + Text::Number(i + 1) + " " +
                       (items[i].widget != NULL ? items[i].widget->getName()
                                                : std::string("(no widget)")) +
                       " label='" + items[i].label + "' value='" +
                       items[i].value + "'.");
            summary = Join(summary, Pair(items[i]));
        }

        const std::string text = summary.empty()
            ? L10n::T("hud.health_unavailable")
            : L10n::Format("hud.health", summary);
        Log::Write("HUD: health: " + text);
        Speech::Say(text, Speech::Interrupt, "hud-health");
    }

    void SpeakTimeMoney(MainBarGUI* mainbar)
    {
        const std::string day = Widgets::Caption(mainbar->dayText);
        const std::string time = Widgets::Caption(mainbar->timeText);
        const std::string moneyLabel = Widgets::Caption(mainbar->moneyLabel);
        const std::string money = Widgets::Caption(mainbar->moneyText);

        std::string text = Join(day, time);
        text = Join(text, moneyLabel.empty() ? money : moneyLabel + " " + money);
        if (text.empty())
        {
            text = L10n::T("hud.time_unavailable");
        }
        Log::Write("HUD: time and money: " + text);
        Speech::Say(text, Speech::Interrupt, "hud-time-money");
    }

    void SpeakPauseState()
    {
        if (::ou == NULL)
        {
            return;
        }
        const bool paused = ::ou->isPaused();
        const std::string text = L10n::T(paused ? "game.paused" : "game.unpaused");
        Log::Write("HUD: pause state: " + text);
        Speech::Say(text, Speech::Interrupt, "hud-pause");
    }

    void Handle(Keys::Action action, MainBarGUI* mainbar)
    {
        switch (action)
        {
        case Keys::CharacterStatus: SpeakStatus(mainbar); break;
        case Keys::Health:          SpeakHealth(mainbar); break;
        case Keys::TimeMoney:       SpeakTimeMoney(mainbar); break;
        case Keys::PauseToggle:     g_pausePending = 1; break;
        case Keys::SpeedNormal:
            Log::Write("HUD: speed: " + L10n::T("game.speed_normal"));
            Speech::Say(L10n::T("game.speed_normal"), Speech::Interrupt, "hud-speed");
            break;
        case Keys::SpeedFast:
            Log::Write("HUD: speed: " + L10n::T("game.speed_fast"));
            Speech::Say(L10n::T("game.speed_fast"), Speech::Interrupt, "hud-speed");
            break;
        case Keys::SpeedFastest:
            Log::Write("HUD: speed: " + L10n::T("game.speed_fastest"));
            Speech::Say(L10n::T("game.speed_fastest"), Speech::Interrupt, "hud-speed");
            break;
        case Keys::Sonar:           Sonar::Open(); break;
        case Keys::Journal:         Journal::Open(); break;
        default: break;
        }
    }

    void BlockGameplayKeys()
    {
        if (::key == NULL)
        {
            Log::Write("HUD: InputHandler is not ready; gameplay keys were not blocked.");
            return;
        }

        const std::string& list = Config::BlockedGameplayKeys();
        size_t at = 0;
        unsigned blocked = 0;
        for (;;)
        {
            const size_t comma = list.find(',', at);
            const size_t count = comma == std::string::npos
                ? std::string::npos : comma - at;
            const std::string name = Trim(list.substr(at, count));
            if (!name.empty())
            {
                int code = 0;
                if (Keys::Code(name, code))
                {
                    ::key->unbind(code, InputHandler::GLOBAL);
                    ++blocked;
                }
                else
                {
                    Log::Write("HUD: blocked_gameplay_keys lists an unknown key: " +
                               name + ". Ignoring it.");
                }
            }
            if (comma == std::string::npos) break;
            at = comma + 1;
        }
        Log::Write("HUD: blocked " + Text::Number(blocked) + " gameplay keys.");
    }
}

namespace Hud
{
    void Register(MainBarGUI* mainbar)
    {
        try
        {
            if (mainbar == NULL)
            {
                return;
            }
            Keys::Init();
            BlockGameplayKeys();
            std::memset(g_down, 0, sizeof(g_down));
            g_updateLogged = false;
            g_pausePending = 0;
            g_characterStatusPending = 0;
            Sonar::Reset();
            Journal::Reset();
            Log::Write("HUD: main bar registered.");
        }
        catch (...)
        {
            Log::Write("HUD: failed while registering the main bar.");
        }
    }

    void Update(MainBarGUI* mainbar)
    {
        try
        {
            if (::key == NULL || ::key->keyboard == NULL)
            {
                return;
            }

            Sonar::Tick();
            Journal::Tick();

            if (g_pausePending > 0)
            {
                --g_pausePending;
                if (g_pausePending == 0)
                {
                    SpeakPauseState();
                }
            }

            if (g_characterStatusPending > 0)
            {
                --g_characterStatusPending;
                if (g_characterStatusPending == 0)
                {
                    // Kenshi owns number-key selection and its second-press
                    // camera focus. Waiting for its next HUD update means the
                    // name and visible state both belong to the new character.
                    SpeakStatus(mainbar);
                }
            }

            if (!g_updateLogged && mainbar != NULL && mainbar->mMainWidget != NULL &&
                mainbar->mMainWidget->getInheritedVisible())
            {
                g_updateLogged = true;
                MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
                MyGUI::Widget* focus = input != NULL ? input->getKeyFocusWidget() : NULL;
                Log::Write("HUD: update is active; key focus is " +
                           (focus != NULL ? focus->getTypeName() + " " + focus->getName()
                                          : std::string("none")) + ".");
            }

            const bool shift = ::key->keyboard->isKeyDown(OIS::KC_LSHIFT) ||
                               ::key->keyboard->isKeyDown(OIS::KC_RSHIFT);
            const bool control =
                ::key->keyboard->isKeyDown(OIS::KC_LCONTROL) ||
                ::key->keyboard->isKeyDown(OIS::KC_RCONTROL);
            const bool alt =
                ::key->keyboard->isKeyDown(OIS::KC_LMENU) ||
                ::key->keyboard->isKeyDown(OIS::KC_RMENU);
            const bool canQuery = CanQuery(mainbar);
            for (int code = 0; code < 256; ++code)
            {
                const bool down = ::key->keyboard->isKeyDown(
                    static_cast<OIS::KeyCode>(code));
                if (down && !g_down[code])
                {
                    if (Sonar::IsOpen())
                    {
                        Sonar::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    // The message log owns the keyboard the same way, and for
                    // the same reason: while it is up the arrows walk it and
                    // nothing else may answer them.
                    if (Journal::IsOpen())
                    {
                        Journal::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    const int characterSlot = CharacterSlot(code);
                    if (characterSlot != 0 && !shift && !control && !alt)
                    {
                        Log::Write("HUD: character slot " +
                                   Text::Number(characterSlot) +
                                   (canQuery
                                        ? " selected; status queued."
                                        : " ignored by the UI-state filter."));
                        if (canQuery)
                        {
                            g_characterStatusPending = 1;
                        }
                        g_down[code] = down;
                        continue;
                    }

                    // Modifier combinations only match explicit bindings.
                    // Thus Alt+A opens the sonar while Alt+F4 never leaks into
                    // the unmodified F4 speed announcement.
                    const Keys::Action action =
                        Keys::GameplayOf(code, shift, control, alt);
                    // The sonar's own two verbs are bound here so that Enter
                    // stays free for the pre-game cursor, but they mean
                    // nothing with no list open and should not say so on every
                    // press of Enter for the rest of the campaign.
                    if (action == Keys::SonarOrder || action == Keys::SonarActions)
                    {
                        g_down[code] = down;
                        continue;
                    }
                    if (action != Keys::None)
                    {
                        Log::Write(std::string("HUD: key for ") + Keys::Name(action) +
                                   (canQuery ? " accepted." : " ignored by the UI-state filter."));
                        if (canQuery)
                        {
                            Handle(action, mainbar);
                        }
                    }
                }
                g_down[code] = down;
            }
        }
        catch (...)
        {
            Log::Write("HUD: failed while reading input; this frame was ignored.");
        }
    }
}
