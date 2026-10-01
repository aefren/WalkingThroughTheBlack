// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Hud.h"
#include "Bearings.h"
#include "TaskText.h"
#include "Environment.h"
#include "Behaviour.h"
#include "JobsAccess.h"
#include "Cursor.h"
#include "Camera.h"
#include "Listener.h"
#include "Config.h"
#include "Descriptions.h"
#include "Explorer.h"
#include "RegionMap.h"
#include "RegionMenu.h"
#include "StealthAccess.h"
#include "Game.h"
#include "Journal.h"
#include "Notices.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Loot.h"
#include "Markers.h"
#include "HostileWatcher.h"
#include "CombatWatcher.h"
#include "CombatFeedback.h"
#include "NeutralWatcher.h"
#include "AnimalWatcher.h"
#include "AllyWatcher.h"
#include "Modal.h"
#include "Navigation.h"
#include "Pack.h"
#include "Panels.h"
#include "ResearchAccess.h"
#include "SquadAccess.h"
#include "MapAccess.h"
#include "BuildAccess.h"
#include "Trade.h"
#include "Sheet.h"
#include "TargetInfo.h"
#include "Speech.h"
#include "Sonar.h"
#include "SonarSettings.h"
#include "SettingsMenu.h"
#include "Watcher.h"
#include "Text.h"
#include "Widgets.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstring>
#include <float.h>
#include <string>
#include <vector>

namespace
{
    bool g_down[256] = { false };
    bool g_updateLogged = false;
    // What the world looked like when the pause key went down, and how long
    // the mod has been waiting to see it become something else.
    bool g_pauseWatching = false;
    bool g_pauseBefore = false;
    DWORD g_pauseSince = 0;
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

    std::string StatusPair(const Widgets::Item& item)
    {
        if (item.label.empty()) return item.value;
        if (item.value.empty()) return item.label;
        return item.label[item.label.size() - 1] == ':'
            ? item.label + " " + item.value
            : item.label + ", " + item.value;
    }

    // Enrich only an explicit movement goal with its current destination.
    std::string MoveGoal(Character* character)
    {
        if (character == NULL) return std::string();
        OrdersReceiver* orders = character->getOrdersReciever();
        if (orders == NULL) return std::string();
        const TaskMatch& goal = orders->getCurrentGoal();
        if (goal.getTaskData() == NULL || goal.key() != MOVE_CUS_ORDERED)
            return std::string();
        // The first player order owns the final point, including after loading
        // or while paused. Never report a path waypoint or a cached mod order.
        Ogre::Vector3 destination;
        if (!TaskText::MoveLocation(orders->getFirstOrder(),
                                   goal.subject.toString(), destination))
            return std::string();
        const Ogre::Vector3 origin = character->getPosition();
        if (goal.subject.toString() != hand().toString())
        {
            RootObject* target = goal.subject.isValid() ? goal.subject.getRootObject() : NULL;
            if (target == NULL) return std::string();
            destination = target->getPositionForWaypoint(origin);
        }
        if (!_finite(origin.x) || !_finite(origin.z) ||
            !_finite(destination.x) || !_finite(destination.z))
            return std::string();
        const float distance = Bearings::Distance(origin.x, origin.z,
                                                   destination.x, destination.z);
        if (!_finite(distance) || distance > Bearings::Units(10000000))
            return std::string();
        const unsigned metres = Bearings::Metres(distance);
        Bearings::View direction;
        direction.facingX = destination.x - origin.x;
        direction.facingZ = destination.z - origin.z;
        const std::string text = metres == 0 ? L10n::T("hud.move_here") :
            L10n::Format(metres == 1 ? "hud.move_one" : "hud.move_many",
                         Text::Number(metres), L10n::T(Bearings::Compass(direction)));
        Log::Write("HUD: move destination x=" + Text::Decimal(destination.x, 2) +
            ", z=" + Text::Decimal(destination.z, 2) + "; " + text);
        return text;
    }

    // StateText contains State, Goal, Encumbrance and Athletics. Preserve the
    // rendered goal row, replacing only a successfully resolved move value.
    std::string ReadGoal(MainBarGUI* mainbar, Character* character)
    {
        MyGUI::Widget* statePanel =
            FindBySuffix(mainbar->mMainWidget, "StateText");
        Widgets::List items;
        Widgets::Sections sections;
        Widgets::Scan(statePanel, items, sections);
        if (items.size() < 2)
        {
            Log::Write("HUD: the visible state panel did not contain a goal row.");
            return std::string();
        }
        Widgets::Item item = items[1];
        try
        {
            const std::string move = MoveGoal(character);
            if (!move.empty()) item.value = move;
        }
        catch (...) { Log::Write("HUD: move destination unavailable; keeping native goal."); }
        return StatusPair(item);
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

    bool CanExplore(MainBarGUI* mainbar)
    {
        return CanQuery(mainbar) && !Cursor::OwnsGameplay() &&
               Modal::Holder() == NULL && ::key != NULL &&
               ::key->controlEnabled && ::key->gameMode == InputHandler::GLOBAL;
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
        if (!TargetInfo::SelectPlayer())
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt, "hud-status");
            return;
        }
        std::string name;
        Character* character = NULL;
        if (::ou != NULL && ::ou->player != NULL)
        {
            character = ::ou->player->selectedCharacter.getCharacter();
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
        const std::string goal = ReadGoal(mainbar, character);
        std::string details = Join(state, goal);
        Panels::Line bounty;
        if (Panels::ReadBounty(character, bounty))
            details = Join(details, bounty.label + " " + bounty.value);
        const std::string text = details.empty()
            ? L10n::Format("hud.character_name", name)
            : L10n::Format("hud.character_status", name, details);
        Log::Write("HUD: status: " + text);
        Speech::Say(text, Speech::Interrupt, "hud-status");
    }

    void SpeakHealth(MainBarGUI* mainbar)
    {
        if (!TargetInfo::SelectPlayer())
        {
            Speech::Say(L10n::T("hud.health_unavailable"), Speech::Interrupt, "hud-health");
            return;
        }
        MyGUI::Widget* medical = FindBySuffix(mainbar->mMainWidget, "MedicalPanel");
        std::string summary;
        bool partial = false;
        Panels::Lines rows;
        Panels::ReadHealthBars(medical, rows, partial);
        for (size_t i = 0; i < rows.size(); ++i)
            summary = Join(summary, L10n::Format("sheet.row", rows[i].label, rows[i].value));
        if (partial && !summary.empty())
            summary = Join(summary, L10n::T("hud.health_partial"));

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
        text = Join(text, Environment::WeatherText());
        Log::Write("HUD: time and money: " + text);
        Speech::Say(text, Speech::Interrupt, "hud-time-money");
    }

    void SpeakPauseState(bool paused, bool changed, DWORD waitedMs)
    {
        const std::string text = L10n::T(paused ? "game.paused" : "game.unpaused");
        Log::Write("HUD: pause state: " + text + "; was " +
                   L10n::T(g_pauseBefore ? "game.paused" : "game.unpaused") +
                   (changed ? "; changed after " : "; unchanged after ") +
                   Text::Number(waitedMs) + " ms.");
        Speech::Say(text, Speech::Interrupt, "hud-pause");
    }

    // The pause key is Kenshi's. The mod only hears the press, and what it
    // then says has to be a measurement of the world and not a restatement of
    // the request -- the same rule the camera learned the hard way, where
    // reading a value in the frame that asked for it returned the value from
    // before the ask. Looking once, one frame later, did exactly that here:
    // the log of 6 Sep has eleven presses answered U,U,U,U,P,P,P,U,U,U,U,
    // which cannot be a toggle read correctly OR read one behind. So look
    // repeatedly until the state moves, and if it never does within the
    // budget, say what is actually true and write the wait to the log --
    // because "the press did nothing" is real news about the world, and only
    // the log can tell the two cases apart afterwards.
    void WatchPause()
    {
        if (!g_pauseWatching)
        {
            return;
        }
        if (::ou == NULL)
        {
            g_pauseWatching = false;
            return;
        }
        const bool now = ::ou->isPaused();
        const DWORD waited = GetTickCount() - g_pauseSince;
        if (now != g_pauseBefore)
        {
            g_pauseWatching = false;
            SpeakPauseState(now, true, waited);
            return;
        }
        if (waited >= Config::PauseSettleMs())
        {
            g_pauseWatching = false;
            SpeakPauseState(now, false, waited);
        }
    }

    void BeginPauseWatch()
    {
        if (::ou == NULL)
        {
            return;
        }
        g_pauseBefore = ::ou->isPaused();
        g_pauseSince = GetTickCount();
        g_pauseWatching = true;
    }

    void OpenProspecting(MainBarGUI* mainbar)
    {
        if (!CanExplore(mainbar)) return;
        MyGUI::Widget* button = mainbar != NULL ?
            Widgets::Find(mainbar->mMainWidget, "OrdersProspectButton") : NULL;
        if (button == NULL || button->getTypeName() != "Button" ||
            !button->getVisible() || !button->getInheritedVisible() ||
            !button->getEnabled() || !button->getInheritedEnabled())
        {
            Log::Write("Prospecting: native orders button unavailable.");
            Speech::Say(L10n::T("ui.unavailable"), Speech::Interrupt, "prospecting");
            return;
        }
        // Let Kenshi choose the actor, skill, delay and result. Do not call
        // showT with fabricated inputs or pause while its survey is pending.
        Log::Write("Prospecting: requesting native OrdersProspectButton click.");
        button->_riseMouseButtonClick();
        // The callback may rebuild the UI. No borrowed widget is read here.
        Speech::Say(L10n::T("prospect.requested"), Speech::Interrupt, "prospecting");
    }

    void Handle(Keys::Action action, MainBarGUI* mainbar)
    {
        switch (action)
        {
        case Keys::CharacterStatus: SpeakStatus(mainbar); break;
        case Keys::Health:          SpeakHealth(mainbar); break;
        case Keys::TimeMoney:       SpeakTimeMoney(mainbar); break;
        case Keys::PauseToggle:     BeginPauseWatch(); break;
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
        case Keys::StopMovement:   Navigation::StopSelected(); break;
        case Keys::WalkSpeedNext: Behaviour::CycleSpeed(mainbar, false); break;
        case Keys::WalkSpeedPrevious: Behaviour::CycleSpeed(mainbar, true); break;
        case Keys::SneakToggle: Behaviour::ToggleSneak(mainbar); break;
        case Keys::SneakStatus: Behaviour::ReportSneakStatus(); break;
        case Keys::SneakLight: Behaviour::ReportSneakLight(); break;
        case Keys::Behaviour: Behaviour::Open(mainbar); break;
        case Keys::Jobs: JobsAccess::Open(mainbar); break;
        case Keys::JobsToggle: JobsAccess::Toggle(mainbar); break;
        case Keys::Sonar:
            Markers::ReleaseFocus();
            Explorer::ReleaseItemFocus();
            Sonar::Open();
            break;
        case Keys::SonarSettings:   SonarSettings::Open(); break;
        case Keys::ModSettings:     SettingsMenu::Open(); break;
        case Keys::Journal:         Journal::Open(); break;
        case Keys::Notices:         Notices::Open(); break;
        case Keys::Sheet:           Sheet::Open(); break;
        case Keys::Derived:         Sheet::OpenDerived(); break;
        case Keys::Pack:            Pack::Open(); break;
        case Keys::Research:        MapAccess::OpenResearch(); break;
        case Keys::Squad:           MapAccess::OpenSquads(); break;
        case Keys::Map:             MapAccess::Open(); break;
        case Keys::Prospect:        OpenProspecting(mainbar); break;
        case Keys::Build:           BuildAccess::Open(mainbar); break;
        default: break;
        }
    }

    // The whole main bar, written to the log once a session.
    //
    // Because of what the stats window turned out NOT to hold. Its
    // StatisticsPanel is empty in this build -- Kenshi declares it in the
    // layout and never fills it -- so the derived statistics are not hiding
    // there and a sighted player is not reading them there either. Where they
    // ARE is this bar: the block at the lower left carries ATTACK and DEFENSE
    // with their equipment bonuses, and the encumbrance. Those are on screen,
    // they are unreadable, and this says what they are called.
    void LogMainBar(MainBarGUI* mainbar)
    {
        if (mainbar == NULL || mainbar->mMainWidget == NULL) return;
        Log::Write("HUD: --- what the main bar is made of ---");
        Widgets::List items;
        Widgets::Sections sections;
        Widgets::Scan(mainbar->mMainWidget, items, sections);
        for (size_t i = 0; i < items.size(); ++i)
        {
            const std::string name = items[i].widget != NULL
                ? items[i].widget->getName() : std::string("(none)");
            Log::Write("HUD:   " + Text::Number(i + 1) + ". [" +
                       Text::Number(items[i].section) + "] " + items[i].role +
                       " " + name + " '" + items[i].label + "'" +
                       (items[i].value.empty() ? "" : " = '" + items[i].value + "'"));
        }
        Log::Write("HUD: --- end of the main bar ---");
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
        // World keys are reserved even when the player has an older explicit
        // blocked_gameplay_keys setting. Only the live GLOBAL map is changed;
        // OIS still supplies the presses to menus and the world cursor.
        for (int code = 0; code < 256; ++code)
        {
            if (Keys::IsWorldKey(code) || Keys::IsJobsKey(code) || Keys::IsMapOpenKey(code) || Keys::IsProspectOpenKey(code) || Keys::IsSquadOpenKey(code) || Keys::IsResearchOpenKey(code) || Keys::IsBuildOpenKey(code))
            {
                ::key->unbind(code, InputHandler::GLOBAL);
                ++blocked;
            }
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
            g_pauseWatching = false;
            g_characterStatusPending = 0;
            TargetInfo::Reset();
            Sonar::Reset();
            Markers::HudRebuilt();
            HostileWatcher::Reset();
            CombatWatcher::Reset();
            NeutralWatcher::Reset();
            AnimalWatcher::Reset();
            AllyWatcher::Reset();
            Environment::Suspend();
            SonarSettings::Reset();
            SettingsMenu::Reset();
            Sheet::Reset();
            Pack::Reset();
            MapAccess::Reset();
            SquadAccess::Reset();
            ResearchAccess::Reset();
            BuildAccess::HudRebuilt();
            Trade::Reset();
            Loot::Reset();
            Behaviour::Reset();
            JobsAccess::Reset();
            Explorer::Reset();
            RegionMenu::Reset();
            StealthAccess::Reset();
            RegionMap::Reset();
            Navigation::Reset();
            Watcher::Reset();
            Descriptions::Reset();
            // Last, and on purpose. Each list above hands back what is its
            // own -- such as the sonar's order menu -- and this
            // settles the world and the keyboard whatever state they were left
            // in, including a restore waiting for a key to come up. Kenshi
            // also rebuilds this HUD within the SAME world; persistent
            // favourites are reset by world/title/load hooks, not this UI.
            Modal::Abandon();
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
                Listener::Tick(false);
                RegionMenu::Tick(false);
                JobsAccess::Tick(mainbar, false);
                Sonar::Tick(false);
                SquadAccess::WorldTick(false);
                Markers::Tick(false);
                Behaviour::Tick(false);
                HostileWatcher::Suspend();
                CombatWatcher::Suspend();
                NeutralWatcher::Suspend();
                AnimalWatcher::Suspend();
                AllyWatcher::Suspend();
                Environment::Suspend();
                return;
            }

            Modal::Tick();
            SettingsMenu::Tick();
            BuildAccess::Tick();
            const bool canQuery = CanQuery(mainbar);
            JobsAccess::Tick(mainbar, canQuery && !BuildAccess::IsOpen());
            RegionMenu::Tick(canQuery && !Cursor::OwnsGameplay() && !BuildAccess::IsOpen());
            Sonar::Tick(canQuery);
            TargetInfo::Tick(canQuery);
            Trade::Tick(canQuery);
            Loot::Tick(canQuery);
            Pack::Tick(canQuery);
            Sheet::Tick(canQuery);
            ResearchAccess::Tick(canQuery);
            SquadAccess::Tick(canQuery);
            MapAccess::Tick(canQuery);
            const bool canExplore = CanExplore(mainbar);
            SquadAccess::WorldTick(canExplore);
            Camera::Tick(canExplore);
            Explorer::Tick(canExplore);
            Markers::Tick(canExplore);
            HostileWatcher::Tick(canExplore);
            CombatWatcher::Tick(canExplore);
            NeutralWatcher::Tick(canExplore);
            AnimalWatcher::Tick(canExplore);
            AllyWatcher::Tick(canExplore);
            Navigation::Tick();
            Watcher::Tick();
            CombatFeedback::Tick();
            Environment::Tick(mainbar, canExplore);
            Behaviour::Tick(canExplore);
            Descriptions::Tick(canQuery);

            WatchPause();

            if (g_characterStatusPending > 0)
            {
                --g_characterStatusPending;
                if (g_characterStatusPending == 0 && !TargetInfo::IsOpen())
                {
                    // Kenshi owns number-key selection and its second-press
                    // camera focus. Waiting for its next HUD update means the
                    // name and visible state both belong to the new character.
                    SpeakStatus(mainbar);
                }
            }

            // Queue tracking feedback after the selected character's status.
            Listener::Tick(canExplore);

            // Not on the first visible frame, which is what this used to do and
            // why the dump came back with "Money c.0" and "Day: 1, 00:00" and
            // no character block at all: at that moment there is no selected
            // character, so the half of the bar that describes one is hidden,
            // and a scan skips what is hidden. Waiting for a character means
            // waiting for the panel that carries ATTACK and DEFENSE to exist.
            if (!g_updateLogged && mainbar != NULL && mainbar->mMainWidget != NULL &&
                mainbar->mMainWidget->getInheritedVisible() &&
                ::ou != NULL && ::ou->player != NULL &&
                ::ou->player->selectedCharacter.getCharacter() != NULL)
            {
                g_updateLogged = true;
                LogMainBar(mainbar);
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
            if (!CanExplore(mainbar))
            {
                Sonar::CancelCategoryTap();
                Explorer::CancelLocationTap();
            }
            for (int code = 0; code < 256; ++code)
            {
                const bool down = ::key->keyboard->isKeyDown(
                    static_cast<OIS::KeyCode>(code));
                if (down && !g_down[code])
                {
                    Sonar::ObserveWorldPress(code, shift, control, alt, CanExplore(mainbar));
                    Explorer::ObserveWorldPress(code, shift, control, alt, CanExplore(mainbar));
                    if (BuildAccess::IsOpen())
                    {
                        g_down[code] = down;
                        continue;
                    }
                    if (Descriptions::IsOpen())
                    {
                        if (canQuery)
                            Descriptions::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (Cursor::OwnsGameplay())
                    {
                        g_down[code] = down;
                        continue;
                    }
                    if (Loot::IsOpen())
                    {
                        if (canQuery) Loot::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (RegionMenu::IsOpen())
                    {
                        if (canQuery) RegionMenu::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (Trade::IsOpen())
                    {
                        if (canQuery) Trade::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    // Modified camera keys precede ordinary world arrows.
                    // Windows own their keys and suspend pending camera work.
                    if (CanExplore(mainbar))
                    {
                        std::string spoken;
                        if (Camera::HandleKey(code, shift, control, alt, spoken))
                        {
                            Explorer::Suspend();
                            // Empty means the camera is still moving and
                            // Camera::Tick owes the answer. Only the heading
                            // lands inside its own press.
                            if (!spoken.empty())
                            {
                                Speech::Say(spoken, Speech::Interrupt, "camera");
                            }
                            g_down[code] = down;
                            continue;
                        }
                    }

                    // A target sheet opened inside Alt+L borrows its pause;
                    // it owns keys until closing back into that same list.
                    if (TargetInfo::IsOpen())
                    {
                        if (canQuery) TargetInfo::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (MapAccess::IsOpen())
                    {
                        if (canQuery)
                        {
                            if (Keys::GameplayOf(code, shift, control, alt) == Keys::TimeMoney && !MapAccess::IsEditing())
                                Handle(Keys::TimeMoney, mainbar);
                            else MapAccess::HandleKey(code, shift, control, alt);
                        }
                        g_down[code] = down;
                        continue;
                    }
                    if (SquadAccess::IsOpen())
                    {
                        if (canQuery) SquadAccess::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (JobsAccess::IsOpen())
                    {
                        if (canQuery) JobsAccess::HandleKey(mainbar, code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (ResearchAccess::IsOpen())
                    {
                        if (canQuery)
                        {
                            if (Keys::GameplayOf(code, shift, control, alt) == Keys::TimeMoney)
                                Handle(Keys::TimeMoney, mainbar);
                            else ResearchAccess::HandleKey(code, shift, control, alt);
                        }
                        g_down[code] = down;
                        continue;
                    }

                    if (SettingsMenu::IsOpen())
                    {
                        if (canQuery) SettingsMenu::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    if (SonarSettings::IsOpen())
                    {
                        if (canQuery) SonarSettings::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    if (Markers::IsOpen())
                    {
                        if (canQuery) Markers::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    if (Sonar::IsOpen())
                    {
                        if (canQuery) Sonar::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    if (Behaviour::IsOpen())
                    {
                        if (canQuery)
                            Behaviour::HandleKey(mainbar, code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    // The message log owns the keyboard the same way, and for
                    // the same reason: while it is up the arrows walk it and
                    // nothing else may answer them.
                    if (Notices::IsOpen())
                    {
                        if (canQuery) Notices::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }
                    if (Journal::IsOpen())
                    {
                        if (canQuery) Journal::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    // And the character sheet, which is the sonar's shape
                    // over a different set of rows and owns the arrows for
                    // exactly the same reason.
                    if (Sheet::IsOpen())
                    {
                        if (canQuery) Sheet::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    // And the inventory, which is the same list over a
                    // different set of rows again.
                    if (Pack::IsOpen())
                    {
                        if (canQuery) Pack::HandleKey(code, shift, control, alt);
                        g_down[code] = down;
                        continue;
                    }

                    if (CanExplore(mainbar) && SquadAccess::ObserveWorldKey(code, shift, control, alt))
                    {
                        Explorer::Suspend();
                        g_characterStatusPending = 0;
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
                            Explorer::Suspend();
                            g_characterStatusPending = 1;
                        }
                        g_down[code] = down;
                        continue;
                    }

                    // Modifier combinations only match explicit bindings.
                    // Thus Alt+L opens the sonar while Alt+F4 never leaks into
                    // the unmodified F4 speed announcement.
                    const Keys::Action action =
                        Keys::GameplayOf(code, shift, control, alt);
                    const bool worldVerb = action == Keys::SonarOrder || action == Keys::SonarSteal ||
                        action == Keys::SonarGoTo ||
                        action == Keys::SonarCategoryNeutrals ||
                        action == Keys::SonarCategoryHostiles ||
                        action == Keys::SonarCategoryResources ||
                        action == Keys::SonarCategoryInteractables ||
                        action == Keys::SonarCategoryContainers ||
                        action == Keys::SonarCategoryItems ||
                        action == Keys::SonarCategoryBuildings ||
                        action == Keys::SonarCategoryNavigation ||
                        action == Keys::TargetStats ||
                        action == Keys::MarkerMenu ||
                        action == Keys::SonarActions ||
                        action == Keys::LocationReport || action == Keys::AdjacentRegions || action == Keys::Describe;
                    if ((action == Keys::None || worldVerb) && CanExplore(mainbar) &&
                        Markers::HandleWorldKey(code, shift, control, alt))
                    {
                        g_down[code] = down;
                        continue;
                    }
                    if ((action == Keys::None || worldVerb) && CanExplore(mainbar) &&
                        Explorer::HandleItemKey(code, shift, control, alt))
                    {
                        Markers::ReleaseFocus();
                        g_down[code] = down;
                        continue;
                    }
                    // Both world cursors run below every window and the same
                    // gameplay gate. Sonar navigation updates its own focus;
                    // it does not borrow pause or move the explorer/camera.
                    if ((action == Keys::None || worldVerb) && CanExplore(mainbar) &&
                        Sonar::HandleWorldKey(code, shift, control, alt))
                    {
                        Markers::ReleaseFocus();
                        Explorer::ReleaseItemFocus();
                        Explorer::Suspend();
                        g_down[code] = down;
                        continue;
                    }
                    if (action == Keys::NeutralWatchToggle || action == Keys::NeutralWatchScan)
                    {
                        if (CanExplore(mainbar))
                        {
                            if (action == Keys::NeutralWatchToggle) NeutralWatcher::Toggle();
                            else NeutralWatcher::Scan();
                        }
                    }
                    else if (action == Keys::AnimalWatchToggle || action == Keys::AnimalWatchScan)
                    {
                        if (CanExplore(mainbar))
                        {
                            if (action == Keys::AnimalWatchToggle) AnimalWatcher::Toggle();
                            else AnimalWatcher::Scan();
                        }
                    }
                    else if (action == Keys::AllyWatchToggle || action == Keys::AllyWatchScan)
                    {
                        if (CanExplore(mainbar))
                        {
                            if (action == Keys::AllyWatchToggle) AllyWatcher::Toggle();
                            else AllyWatcher::Scan();
                        }
                    }
                    else if (action == Keys::CombatWatchToggle || action == Keys::CombatWatchScan ||
                             action == Keys::CombatFightingScan || action == Keys::CombatFightingToggle)
                    {
                        if (CanExplore(mainbar))
                        {
                            if (action == Keys::CombatWatchToggle) CombatWatcher::Toggle();
                            else if (action == Keys::CombatWatchScan) CombatWatcher::Scan();
                            else if (action == Keys::CombatFightingToggle) CombatWatcher::ToggleFighting();
                            else CombatWatcher::ScanFighting();
                        }
                    }
                    else if (action == Keys::CombatFeedbackToggle)
                    {
                        if (CanExplore(mainbar)) CombatFeedback::Toggle();
                    }
                    else if (action == Keys::HostileWatchToggle || action == Keys::HostileWatchScan)
                    {
                        if (CanExplore(mainbar))
                        {
                            if (action == Keys::HostileWatchToggle) HostileWatcher::Toggle();
                            else HostileWatcher::Scan();
                        }
                    }
                    else if (action == Keys::MarkerMenu)
                    {
                        if (CanExplore(mainbar))
                            Speech::Say(L10n::T("markers.no_target"), Speech::Interrupt, "markers");
                    }
                    else if (action == Keys::TargetStats)
                    {
                        if (CanExplore(mainbar))
                            Speech::Say(L10n::T("target.no_character"), Speech::Interrupt, "target");
                    }
                    else if (action == Keys::SneakLight || action == Keys::SneakStatus)
                    {
                        if (CanExplore(mainbar))
                        {
                            Explorer::Suspend();
                            if (action == Keys::SneakLight) Behaviour::ReportSneakLight();
                            else Behaviour::ReportSneakStatus();
                        }
                    }
                    else if (action == Keys::Jobs || action == Keys::JobsToggle)
                    {
                        if (CanExplore(mainbar)) { Explorer::Suspend(); Handle(action, mainbar); }
                    }
                    else if (action != Keys::None && !worldVerb)
                    {
                        Log::Write(std::string("HUD: key for ") + Keys::Name(action) +
                                   (canQuery ? " accepted." : " ignored by the UI-state filter."));
                        if (canQuery)
                        {
                            Explorer::Suspend();
                            Handle(action, mainbar);
                        }
                    }
                    else if (Keys::WorldOf(code, shift, control, alt) != Keys::None ||
                             action == Keys::SonarOrder || action == Keys::SonarSteal ||
                             action == Keys::SonarGoTo ||
                             action == Keys::LocationReport || action == Keys::AdjacentRegions)
                    {
                        if (CanExplore(mainbar))
                        {
                            if (Keys::WorldOf(code, shift, control, alt) != Keys::None)
                            {
                                Markers::ReleaseFocus();
                                Sonar::ReleaseFocus();
                            }
                            Explorer::HandleKey(code, shift, control, alt);
                        }
                        else
                        {
                            Log::Write("HUD: world key ignored; query " +
                                Text::Number(canQuery ? 1 : 0) + ", control " +
                                Text::Number(::key->controlEnabled ? 1 : 0) +
                                ", screen " + Text::Number(Cursor::OwnsGameplay() ? 1 : 0) +
                                ", mode " + Text::Signed(static_cast<int>(::key->gameMode)) +
                                ", modal " + (Modal::Holder() != NULL
                                    ? std::string(Modal::Holder()) : std::string("none")) + ".");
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
