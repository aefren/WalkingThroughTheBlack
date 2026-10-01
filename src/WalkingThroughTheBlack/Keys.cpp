// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Keys.h"
#include "Config.h"
#include "Game.h"
#include "Log.h"
#include "Text.h"

#include <map>
#include <string>

namespace
{
    struct Named
    {
        const char* name;
        int code;
    };

    // MyGUI's key names, lowercased, plus the aliases a player is likely to
    // write. Deliberately complete rather than "the keys we happen to bind
    // today": the file is meant to be edited, and a name that is missing looks
    // exactly like a name that is broken.
    const Named kNames[] =
    {
        { "escape",       MyGUI::KeyCode::Escape },
        { "esc",          MyGUI::KeyCode::Escape },
        { "1",            MyGUI::KeyCode::One },
        { "2",            MyGUI::KeyCode::Two },
        { "3",            MyGUI::KeyCode::Three },
        { "4",            MyGUI::KeyCode::Four },
        { "5",            MyGUI::KeyCode::Five },
        { "6",            MyGUI::KeyCode::Six },
        { "7",            MyGUI::KeyCode::Seven },
        { "8",            MyGUI::KeyCode::Eight },
        { "9",            MyGUI::KeyCode::Nine },
        { "0",            MyGUI::KeyCode::Zero },
        { "minus",        MyGUI::KeyCode::Minus },
        { "equals",       MyGUI::KeyCode::Equals },
        { "backspace",    MyGUI::KeyCode::Backspace },
        { "tab",          MyGUI::KeyCode::Tab },
        { "a",            MyGUI::KeyCode::A },
        { "b",            MyGUI::KeyCode::B },
        { "c",            MyGUI::KeyCode::C },
        { "d",            MyGUI::KeyCode::D },
        { "e",            MyGUI::KeyCode::E },
        { "f",            MyGUI::KeyCode::F },
        { "g",            MyGUI::KeyCode::G },
        { "h",            MyGUI::KeyCode::H },
        { "i",            MyGUI::KeyCode::I },
        { "j",            MyGUI::KeyCode::J },
        { "k",            MyGUI::KeyCode::K },
        { "l",            MyGUI::KeyCode::L },
        { "m",            MyGUI::KeyCode::M },
        { "n",            MyGUI::KeyCode::N },
        { "o",            MyGUI::KeyCode::O },
        { "p",            MyGUI::KeyCode::P },
        { "q",            MyGUI::KeyCode::Q },
        { "r",            MyGUI::KeyCode::R },
        { "s",            MyGUI::KeyCode::S },
        { "t",            MyGUI::KeyCode::T },
        { "u",            MyGUI::KeyCode::U },
        { "v",            MyGUI::KeyCode::V },
        { "w",            MyGUI::KeyCode::W },
        { "x",            MyGUI::KeyCode::X },
        { "y",            MyGUI::KeyCode::Y },
        { "z",            MyGUI::KeyCode::Z },
        { "leftbracket",  MyGUI::KeyCode::LeftBracket },
        { "rightbracket", MyGUI::KeyCode::RightBracket },
        { "return",       MyGUI::KeyCode::Return },
        { "enter",        MyGUI::KeyCode::Return },
        { "semicolon",    MyGUI::KeyCode::Semicolon },
        { "apostrophe",   MyGUI::KeyCode::Apostrophe },
        { "grave",        MyGUI::KeyCode::Grave },
        { "backslash",    MyGUI::KeyCode::Backslash },
        { "comma",        MyGUI::KeyCode::Comma },
        { "period",       MyGUI::KeyCode::Period },
        { "slash",        MyGUI::KeyCode::Slash },
        { "space",        MyGUI::KeyCode::Space },
        { "f1",           MyGUI::KeyCode::F1 },
        { "f2",           MyGUI::KeyCode::F2 },
        { "f3",           MyGUI::KeyCode::F3 },
        { "f4",           MyGUI::KeyCode::F4 },
        { "f5",           MyGUI::KeyCode::F5 },
        { "f6",           MyGUI::KeyCode::F6 },
        { "f7",           MyGUI::KeyCode::F7 },
        { "f8",           MyGUI::KeyCode::F8 },
        { "f9",           MyGUI::KeyCode::F9 },
        { "f10",          MyGUI::KeyCode::F10 },
        { "f11",          MyGUI::KeyCode::F11 },
        { "f12",          MyGUI::KeyCode::F12 },
        { "numpad0",      MyGUI::KeyCode::Numpad0 },
        { "numpad1",      MyGUI::KeyCode::Numpad1 },
        { "numpad2",      MyGUI::KeyCode::Numpad2 },
        { "numpad3",      MyGUI::KeyCode::Numpad3 },
        { "numpad4",      MyGUI::KeyCode::Numpad4 },
        { "numpad5",      MyGUI::KeyCode::Numpad5 },
        { "numpad6",      MyGUI::KeyCode::Numpad6 },
        { "numpad7",      MyGUI::KeyCode::Numpad7 },
        { "numpad8",      MyGUI::KeyCode::Numpad8 },
        { "numpad9",      MyGUI::KeyCode::Numpad9 },
        { "numpadenter",  MyGUI::KeyCode::NumpadEnter },
        { "add",          MyGUI::KeyCode::Add },
        { "subtract",     MyGUI::KeyCode::Subtract },
        { "multiply",     MyGUI::KeyCode::Multiply },
        { "divide",       MyGUI::KeyCode::Divide },
        { "decimal",      MyGUI::KeyCode::Decimal },
        { "home",         MyGUI::KeyCode::Home },
        { "end",          MyGUI::KeyCode::End },
        { "pageup",       MyGUI::KeyCode::PageUp },
        { "pgup",         MyGUI::KeyCode::PageUp },
        { "pagedown",     MyGUI::KeyCode::PageDown },
        { "pgdn",         MyGUI::KeyCode::PageDown },
        { "insert",       MyGUI::KeyCode::Insert },
        { "delete",       MyGUI::KeyCode::Delete },
        { "arrowup",      MyGUI::KeyCode::ArrowUp },
        { "up",           MyGUI::KeyCode::ArrowUp },
        { "arrowdown",    MyGUI::KeyCode::ArrowDown },
        { "down",         MyGUI::KeyCode::ArrowDown },
        { "arrowleft",    MyGUI::KeyCode::ArrowLeft },
        { "left",         MyGUI::KeyCode::ArrowLeft },
        { "arrowright",   MyGUI::KeyCode::ArrowRight },
        { "right",        MyGUI::KeyCode::ArrowRight }
    };

    typedef std::map<int, Keys::Action> Bindings;
    typedef std::map<int, std::string> FirstNames;

    Bindings g_bindings;
    Bindings g_gameplayBindings;
    Bindings g_worldBindings;
    Bindings g_researchBindings;
    Bindings g_jobsBindings;
    Bindings g_buildBindings;
    FirstNames g_firstName;
    bool g_ready = false;

    // Kept outside MyGUI's 8-bit scan-code range. It is an internal binding
    // discriminator only; the value is never handed to Kenshi or MyGUI.
    const int kShiftBinding = 0x10000;
    const int kControlBinding = 0x20000;
    const int kAltBinding = 0x40000;

    std::string Lower(const std::string& text)
    {
        std::string out = text;
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (out[i] >= 'A' && out[i] <= 'Z')
            {
                out[i] = static_cast<char>(out[i] - 'A' + 'a');
            }
        }
        return out;
    }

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

    bool Lookup(const std::string& name, int& code)
    {
        for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); ++i)
        {
            if (name == kNames[i].name)
            {
                code = kNames[i].code;
                return true;
            }
        }
        return false;
    }

    // Later bindings win over earlier ones for the same key, so a player who
    // moves "space" from activate to repeat gets what they asked for rather
    // than one key that tries to do two things.
    void Bind(Bindings& bindings, const std::string& list,
              Keys::Action action, const char* setting, bool rememberName)
    {
        size_t at = 0;
        for (;;)
        {
            const size_t comma = list.find(',', at);
            const size_t count = (comma == std::string::npos) ? std::string::npos : comma - at;
            const std::string piece = Lower(Trim(list.substr(at, count)));

            if (!piece.empty())
            {
                bool shift = false;
                bool control = false;
                bool alt = false;
                std::string keyName = piece;
                for (;;)
                {
                    const std::string shiftPrefix = "shift+";
                    const std::string controlPrefix = "ctrl+";
                    const std::string controlLongPrefix = "control+";
                    const std::string altPrefix = "alt+";
                    if (keyName.compare(0, shiftPrefix.size(), shiftPrefix) == 0)
                    {
                        shift = true;
                        keyName = Trim(keyName.substr(shiftPrefix.size()));
                    }
                    else if (keyName.compare(0, controlPrefix.size(), controlPrefix) == 0)
                    {
                        control = true;
                        keyName = Trim(keyName.substr(controlPrefix.size()));
                    }
                    else if (keyName.compare(0, controlLongPrefix.size(), controlLongPrefix) == 0)
                    {
                        control = true;
                        keyName = Trim(keyName.substr(controlLongPrefix.size()));
                    }
                    else if (keyName.compare(0, altPrefix.size(), altPrefix) == 0)
                    {
                        alt = true;
                        keyName = Trim(keyName.substr(altPrefix.size()));
                    }
                    else
                    {
                        break;
                    }
                }

                int code = 0;
                if (Lookup(keyName, code))
                {
                    bindings[code |
                             (shift ? kShiftBinding : 0) |
                             (control ? kControlBinding : 0) |
                             (alt ? kAltBinding : 0)] = action;
                    // The first name in the list, kept as the player wrote it,
                    // because it is the one the mod will say out loud when a
                    // screen has to explain how to leave it.
                    if (rememberName && g_firstName.find(action) == g_firstName.end())
                    {
                        g_firstName[action] = piece;
                    }
                }
                else
                {
                    Log::Write(std::string("Keys: ") + setting + " lists an unknown key: " +
                               piece + ". Ignoring it.");
                }
            }

            if (comma == std::string::npos)
            {
                break;
            }
            at = comma + 1;
        }
    }
}

namespace Keys
{
    void Init()
    {
        if (g_ready)
        {
            return;
        }
        g_ready = true;

        try
        {
            g_bindings.clear();
            g_gameplayBindings.clear();
            g_worldBindings.clear();
            g_researchBindings.clear();
            g_firstName.clear();
            Bind(g_bindings, Config::KeyNext(),     Next,     "key_next", true);
            Bind(g_bindings, Config::KeyPrevious(), Previous, "key_previous", true);
            Bind(g_bindings, Config::KeyFirst(),    First,    "key_first", true);
            Bind(g_bindings, Config::KeyLast(),     Last,     "key_last", true);
            Bind(g_bindings, Config::KeySectionNext(), SectionNext,
                 "key_section_next", true);
            Bind(g_bindings, Config::KeySectionPrevious(), SectionPrevious,
                 "key_section_previous", true);
            Bind(g_bindings, Config::KeyDecrease(), Decrease, "key_decrease", true);
            Bind(g_bindings, Config::KeyIncrease(), Increase, "key_increase", true);
            Bind(g_bindings, Config::KeyBack(),     Back,     "key_back", true);
            Bind(g_bindings, Config::KeyActivate(), Activate, "key_activate", true);
            Bind(g_bindings, Config::KeyRepeat(),   Repeat,   "key_repeat", true);

            Bind(g_gameplayBindings, Config::KeyCharacterStatus(), CharacterStatus,
                 "key_character_status", false);
            Bind(g_gameplayBindings, Config::KeyHealth(), Health,
                 "key_health", false);
            Bind(g_gameplayBindings, Config::KeyTimeMoney(), TimeMoney,
                 "key_time_money", false);
            Bind(g_gameplayBindings, Config::KeyPause(), PauseToggle,
                 "key_pause", false);
            Bind(g_gameplayBindings, Config::KeySpeedNormal(), SpeedNormal,
                 "key_speed_normal", false);
            Bind(g_gameplayBindings, Config::KeySpeedFast(), SpeedFast,
                 "key_speed_fast", false);
            Bind(g_gameplayBindings, Config::KeySpeedFastest(), SpeedFastest,
                 "key_speed_fastest", false);
            Bind(g_gameplayBindings, Config::KeyStopMovement(), StopMovement,
                 "key_stop_movement", false);
            Bind(g_gameplayBindings, Config::KeyWalkSpeedNext(), WalkSpeedNext,
                 "key_walk_speed_next", false);
            Bind(g_gameplayBindings, Config::KeyWalkSpeedPrevious(), WalkSpeedPrevious,
                 "key_walk_speed_previous", false);
            Bind(g_gameplayBindings, Config::KeySneak(), SneakToggle,
                 "key_sneak", false);
            Bind(g_gameplayBindings, Config::KeySneakStatus(), SneakStatus,
                 "key_sneak_status", false);
            Bind(g_gameplayBindings, Config::KeySneakLight(), SneakLight,
                 "key_sneak_light", false);
            Bind(g_gameplayBindings, Config::KeyBehaviour(), Behaviour,
                 "key_behaviour", false);
            Bind(g_gameplayBindings, Config::KeySonarSettings(), SonarSettings,
                 "key_sonar_settings", false);
            // Deliberately fixed for the first settings-menu implementation.
            // Editing bindings is outside this menu until conflicts with
            // Kenshi's native commands can be handled and recovered safely.
            Bind(g_gameplayBindings, "ctrl+comma", ModSettings,
                 "mod_settings", false);
            Bind(g_gameplayBindings, Config::KeySonar(), Sonar,
                 "key_sonar", false);
            // Exact modified chords belong here rather than in the world map.
            // Keeping number keys out of IsWorldKey preserves Kenshi's native
            // unmodified 1-8 character selection.
            Bind(g_gameplayBindings, Config::KeySonarCategoryNeutrals(), SonarCategoryNeutrals,
                 "key_sonar_category_neutrals", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryHostiles(), SonarCategoryHostiles,
                 "key_sonar_category_hostiles", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryResources(), SonarCategoryResources,
                 "key_sonar_category_resources", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryInteractables(), SonarCategoryInteractables,
                 "key_sonar_category_interactables", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryContainers(), SonarCategoryContainers,
                 "key_sonar_category_containers", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryItems(), SonarCategoryItems,
                 "key_sonar_category_items", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryBuildings(), SonarCategoryBuildings,
                 "key_sonar_category_buildings", false);
            Bind(g_gameplayBindings, Config::KeySonarCategoryNavigation(), SonarCategoryNavigation,
                 "key_sonar_category_navigation", false);
            // The sonar's own two verbs go in the gameplay map rather than the
            // menu one, and that placement is the whole point: Return is
            // already "activate" for the pre-game cursor, and the later
            // binding of a key wins, so putting these beside it would take
            // Enter away from every screen before the game starts.
            Bind(g_gameplayBindings, Config::KeySonarOrder(), SonarOrder,
                 "key_sonar_order", false);
            Bind(g_gameplayBindings, Config::KeySonarGoTo(), SonarGoTo,
                 "key_sonar_go_to", false);
            Bind(g_gameplayBindings, Config::KeySonarSteal(), SonarSteal,
                 "key_sonar_steal", false);
            Bind(g_gameplayBindings, Config::KeySonarActions(), SonarActions,
                 "key_sonar_actions", false);
            Bind(g_gameplayBindings, Config::KeyJournal(), Journal,
                 "key_journal", false);
            Bind(g_gameplayBindings, Config::KeyNotices(), Notices,
                 "key_notices", false);
            // Kenshi's own key for the same thing, taken off it in
            // blocked_gameplay_keys: the window it opens is a grid of panels
            // laid out for the eye, and having both would leave one of them
            // in front of a player who cannot see it.
            Bind(g_gameplayBindings, Config::KeySheet(), Sheet,
                 "key_sheet", false);
            Bind(g_gameplayBindings, Config::KeyDerived(), Derived,
                 "key_derived", false);
            Bind(g_gameplayBindings, Config::KeyTargetStats(), TargetStats,
                 "key_target_stats", false);
            Bind(g_gameplayBindings, Config::KeyDescribe(), Describe,
                 "key_describe", false);
            Bind(g_gameplayBindings, Config::KeyPack(), Pack,
                 "key_pack", false);
            Bind(g_gameplayBindings, Config::KeyResearch(), Research, "key_research", false);
            Bind(g_gameplayBindings, Config::KeySquad(), Squad, "key_squad", false);
            Bind(g_gameplayBindings, Config::KeyMap(), Map, "key_map", false);
            Bind(g_gameplayBindings, Config::KeyProspect(), Prospect, "key_prospect", false);
            g_buildBindings.clear();
            Bind(g_gameplayBindings, Config::KeyBuild(), Build, "key_build", false);
            Bind(g_buildBindings, Config::KeyBuild(), Build, "key_build", false);
            Bind(g_buildBindings, Config::KeyBuildSectionNext(), SectionNext, "key_build_section_next", false);
            Bind(g_buildBindings, Config::KeyBuildSectionPrevious(), SectionPrevious, "key_build_section_previous", false);
            Bind(g_buildBindings, Config::KeyBuildNext(), Next, "key_build_next", false);
            Bind(g_buildBindings, Config::KeyBuildPrevious(), Previous, "key_build_previous", false);
            Bind(g_buildBindings, Config::KeyBuildLeft(), Decrease, "key_build_left", false);
            Bind(g_buildBindings, Config::KeyBuildRight(), Increase, "key_build_right", false);
            Bind(g_buildBindings, Config::KeyBuildActivate(), Activate, "key_build_activate", false);
            Bind(g_buildBindings, Config::KeyBuildDescribe(), Describe, "key_build_describe", false);
            Bind(g_buildBindings, Config::KeyBuildNearby(), BuildNearby, "key_build_nearby", false);
            Bind(g_buildBindings, Config::KeyBuildRepeat(), Repeat, "key_build_repeat", false);
            Bind(g_buildBindings, Config::KeyBuildClose(), Back, "key_build_close", false);
            Bind(g_buildBindings, Config::KeyBuildUndo(), BuildUndo, "key_build_undo", false);
            Bind(g_buildBindings, Config::KeyBuildFinish(), BuildFinish, "key_build_finish", false);
            Bind(g_buildBindings, Config::KeyBuildFloorUp(), BuildFloorUp, "key_build_floor_up", false);
            Bind(g_buildBindings, Config::KeyBuildFloorDown(), BuildFloorDown, "key_build_floor_down", false);
            Bind(g_buildBindings, Config::KeyBuildRotateLeft(), BuildRotateLeft, "key_build_rotate_left", false);
            Bind(g_buildBindings, Config::KeyBuildRotateRight(), BuildRotateRight, "key_build_rotate_right", false);
            Bind(g_buildBindings, Config::KeyBuildHeightUp(), BuildHeightUp, "key_build_height_up", false);
            Bind(g_buildBindings, Config::KeyBuildHeightDown(), BuildHeightDown, "key_build_height_down", false);
            Bind(g_buildBindings, Config::KeyBuildTiltUp(), BuildTiltUp, "key_build_tilt_up", false);
            Bind(g_buildBindings, Config::KeyBuildTiltDown(), BuildTiltDown, "key_build_tilt_down", false);
            Bind(g_buildBindings, Config::KeyBuildHome(), First, "key_build_home", false);
            Bind(g_researchBindings, Config::KeyResearch(), Research, "key_research", false);
            g_jobsBindings.clear();
            Bind(g_jobsBindings, Config::KeyJobs(), Jobs, "key_jobs", false);
            Bind(g_jobsBindings, Config::KeyJobsToggle(), JobsToggle, "key_jobs_toggle", false);
            Bind(g_jobsBindings, Config::KeyJobsRemove(), JobsRemove, "key_jobs_remove", false);
            Bind(g_jobsBindings, Config::KeyJobsUp(), JobsUp, "key_jobs_up", false);
            Bind(g_jobsBindings, Config::KeyJobsDown(), JobsDown, "key_jobs_down", false);
            Bind(g_gameplayBindings, Config::KeyJobs(), Jobs, "key_jobs", false);
            Bind(g_gameplayBindings, Config::KeyJobsToggle(), JobsToggle, "key_jobs_toggle", false);
            Bind(g_researchBindings, Config::KeyResearchRemove(), ResearchRemove, "key_research_remove", false);
            Bind(g_researchBindings, Config::KeyResearchUp(), ResearchUp, "key_research_up", false);
            Bind(g_researchBindings, Config::KeyResearchDown(), ResearchDown, "key_research_down", false);
            // The world cursor is always available below windows and global
            // shortcuts. Menu aliases (especially Tab) never enter this map.
            Bind(g_worldBindings, Config::KeyExplorerForward(), Previous,
                 "key_explorer_forward", false);
            Bind(g_worldBindings, Config::KeyExplorerBackward(), Next,
                 "key_explorer_backward", false);
            Bind(g_worldBindings, Config::KeyExplorerLeft(), Decrease,
                 "key_explorer_left", false);
            Bind(g_worldBindings, Config::KeyExplorerRight(), Increase,
                 "key_explorer_right", false);
            Bind(g_worldBindings, Config::KeyExplorerHome(), First,
                 "key_explorer_home", false);
            Bind(g_worldBindings, Config::KeyExplorerView(), Last,
                 "key_explorer_view", false);
            Bind(g_worldBindings, Config::KeyExplorerFloorUp(), SectionPrevious,
                 "key_explorer_floor_up", false);
            Bind(g_worldBindings, Config::KeyExplorerFloorDown(), SectionNext,
                 "key_explorer_floor_down", false);
            Bind(g_worldBindings, Config::KeyExplorerRepeat(), Repeat,
                 "key_explorer_repeat", false);
            Bind(g_worldBindings, Config::KeyExplorerItemPrevious(), ExplorerItemPrevious,
                 "key_explorer_item_previous", false);
            Bind(g_worldBindings, Config::KeyExplorerItemNext(), ExplorerItemNext,
                 "key_explorer_item_next", false);
            Bind(g_worldBindings, Config::KeyMarkerMenu(), MarkerMenu, "key_marker_menu", false);
            Bind(g_gameplayBindings, Config::KeyMarkerMenu(), MarkerMenu, "key_marker_menu", false);
            Bind(g_worldBindings, Config::KeyHostileWatchToggle(), HostileWatchToggle, "key_hostile_watch_toggle", false);
            Bind(g_gameplayBindings, Config::KeyHostileWatchToggle(), HostileWatchToggle, "key_hostile_watch_toggle", false);
            Bind(g_worldBindings, Config::KeyHostileWatchScan(), HostileWatchScan, "key_hostile_watch_scan", false);
            Bind(g_gameplayBindings, Config::KeyHostileWatchScan(), HostileWatchScan, "key_hostile_watch_scan", false);
            Bind(g_worldBindings, Config::KeyCombatWatchToggle(), CombatWatchToggle, "key_combat_watch_toggle", false);
            Bind(g_gameplayBindings, Config::KeyCombatWatchToggle(), CombatWatchToggle, "key_combat_watch_toggle", false);
            Bind(g_worldBindings, Config::KeyCombatWatchScan(), CombatWatchScan, "key_combat_watch_scan", false);
            Bind(g_gameplayBindings, Config::KeyCombatWatchScan(), CombatWatchScan, "key_combat_watch_scan", false);
            Bind(g_worldBindings, Config::KeyCombatFightingScan(), CombatFightingScan, "key_combat_fighting_scan", false);
            Bind(g_gameplayBindings, Config::KeyCombatFightingScan(), CombatFightingScan, "key_combat_fighting_scan", false);
            Bind(g_worldBindings, Config::KeyCombatFightingToggle(), CombatFightingToggle, "key_combat_fighting_toggle", false);
            Bind(g_gameplayBindings, Config::KeyCombatFightingToggle(), CombatFightingToggle, "key_combat_fighting_toggle", false);
            Bind(g_worldBindings, Config::KeyCombatFeedbackToggle(), CombatFeedbackToggle, "key_combat_feedback_toggle", false);
            Bind(g_gameplayBindings, Config::KeyCombatFeedbackToggle(), CombatFeedbackToggle, "key_combat_feedback_toggle", false);
            Bind(g_worldBindings, Config::KeyNeutralWatchToggle(), NeutralWatchToggle, "key_neutral_watch_toggle", false);
            Bind(g_gameplayBindings, Config::KeyNeutralWatchToggle(), NeutralWatchToggle, "key_neutral_watch_toggle", false);
            Bind(g_worldBindings, Config::KeyNeutralWatchScan(), NeutralWatchScan, "key_neutral_watch_scan", false);
            Bind(g_gameplayBindings, Config::KeyNeutralWatchScan(), NeutralWatchScan, "key_neutral_watch_scan", false);
            Bind(g_worldBindings, Config::KeyAnimalWatchToggle(), AnimalWatchToggle, "key_animal_watch_toggle", false);
            Bind(g_gameplayBindings, Config::KeyAnimalWatchToggle(), AnimalWatchToggle, "key_animal_watch_toggle", false);
            Bind(g_worldBindings, Config::KeyAnimalWatchScan(), AnimalWatchScan, "key_animal_watch_scan", false);
            Bind(g_gameplayBindings, Config::KeyAnimalWatchScan(), AnimalWatchScan, "key_animal_watch_scan", false);
            Bind(g_worldBindings, Config::KeyAllyWatchToggle(), AllyWatchToggle, "key_ally_watch_toggle", false);
            Bind(g_gameplayBindings, Config::KeyAllyWatchToggle(), AllyWatchToggle, "key_ally_watch_toggle", false);
            Bind(g_worldBindings, Config::KeyAllyWatchScan(), AllyWatchScan, "key_ally_watch_scan", false);
            Bind(g_gameplayBindings, Config::KeyAllyWatchScan(), AllyWatchScan, "key_ally_watch_scan", false);
            Bind(g_worldBindings, Config::KeyMarkerPrevious(), MarkerPrevious, "key_marker_previous", false);
            Bind(g_worldBindings, Config::KeyMarkerNext(), MarkerNext, "key_marker_next", false);
            Bind(g_worldBindings, Config::KeySonarCategoryPrevious(), SonarCategoryPrevious,
                 "key_sonar_category_previous", false);
            Bind(g_worldBindings, Config::KeySonarCategoryNext(), SonarCategoryNext,
                 "key_sonar_category_next", false);
            Bind(g_worldBindings, Config::KeySonarItemPrevious(), SonarItemPrevious,
                 "key_sonar_item_previous", false);
            Bind(g_worldBindings, Config::KeySonarItemNext(), SonarItemNext,
                 "key_sonar_item_next", false);
            // Curly braces are Shift+[ and Shift+]. They are exact shifted
            // bindings, so plain brackets remain available for favourites.
            Bind(g_worldBindings, Config::KeySonarAllyPrevious(), SonarAllyPrevious,
                 "key_sonar_ally_previous", false);
            Bind(g_worldBindings, Config::KeySonarAllyNext(), SonarAllyNext,
                 "key_sonar_ally_next", false);
            // Plain Z beside the camera's Alt+Z, and the pairing is worth
            // having: Alt+Z says where the CAMERA is, Z says where in the
            // WORLD the cursor is. Bound in the gameplay map with the other
            // world verbs. The HUD gives windows and global shortcuts priority.
            Bind(g_gameplayBindings, Config::KeyLocationReport(), LocationReport,
                 "key_location_report", false);
            Bind(g_gameplayBindings, Config::KeyAdjacentRegions(), AdjacentRegions,
                 "key_adjacent_regions", false);

            // The camera keys. Bound here and nowhere else, and read before
            // any of the world lists get their turn, because the camera is
            // not a thing you open: it is the frame the other things are
            // spoken in.
            Bind(g_gameplayBindings, Config::KeyCameraTurnLeft(), CameraTurnLeft,
                 "key_camera_turn_left", false);
            Bind(g_gameplayBindings, Config::KeyCameraTurnRight(), CameraTurnRight,
                 "key_camera_turn_right", false);
            Bind(g_gameplayBindings, Config::KeyCameraAngleUp(), CameraAngleUp,
                 "key_camera_angle_up", false);
            Bind(g_gameplayBindings, Config::KeyCameraAngleDown(), CameraAngleDown,
                 "key_camera_angle_down", false);
            Bind(g_gameplayBindings, Config::KeyCameraZoomIn(), CameraZoomIn,
                 "key_camera_zoom_in", false);
            Bind(g_gameplayBindings, Config::KeyCameraZoomOut(), CameraZoomOut,
                 "key_camera_zoom_out", false);
            Bind(g_gameplayBindings, Config::KeyCameraReport(), CameraReport,
                 "key_camera_report", false);
            Bind(g_gameplayBindings, Config::KeyCameraPreset1(), CameraPreset1,
                 "key_camera_preset_1", false);
            Bind(g_gameplayBindings, Config::KeyCameraPreset2(), CameraPreset2,
                 "key_camera_preset_2", false);
            Bind(g_gameplayBindings, Config::KeyCameraPreset3(), CameraPreset3,
                 "key_camera_preset_3", false);

            Log::Write("Keys: " + Text::Number(g_bindings.size()) +
                       " menu keys and " + Text::Number(g_gameplayBindings.size()) +
                       " gameplay keys bound.");
        }
        catch (...)
        {
            // Losing the bindings costs navigation, not the game. Everything
            // else the mod says keeps working.
            Log::Write("Keys: could not read the bindings; the cursor will not respond.");
            g_jobsBindings.clear();
            g_bindings.clear();
            g_gameplayBindings.clear();
            g_worldBindings.clear();
            g_researchBindings.clear();
            g_firstName.clear();
        }
    }

    std::string KeyFor(Action action)
    {
        const FirstNames::const_iterator found = g_firstName.find(action);
        return found != g_firstName.end() ? found->second : std::string();
    }

    Action Of(int keyCode, bool shift)
    {
        Bindings::const_iterator found = g_bindings.end();
        if (shift)
        {
            found = g_bindings.find(keyCode | kShiftBinding);
        }
        if (found == g_bindings.end())
        {
            found = g_bindings.find(keyCode);
        }
        if (found == g_bindings.end())
        {
            return None;
        }

        if (shift && found->second == Next)
        {
            return Previous;
        }
        return found->second;
    }

    Action WorldOf(int keyCode, bool shift, bool control, bool alt)
    {
        const int modifiers = (shift ? kShiftBinding : 0) |
                              (control ? kControlBinding : 0) |
                              (alt ? kAltBinding : 0);
        Bindings::const_iterator found = g_worldBindings.find(keyCode | modifiers);
        if (found == g_worldBindings.end() && shift)
            found = g_worldBindings.find(keyCode | (modifiers & ~kShiftBinding));
        return found != g_worldBindings.end() ? found->second : None;
    }

    bool IsWorldKey(int keyCode)
    {
        for (Bindings::const_iterator it = g_worldBindings.begin();
             it != g_worldBindings.end(); ++it)
        {
            if ((it->first & 0xff) == keyCode) return true;
        }
        // Location shortcuts live in the gameplay map to keep their exact
        // modifiers, but must reserve their native key like the world arrows.
        for (Bindings::const_iterator it = g_gameplayBindings.begin();
             it != g_gameplayBindings.end(); ++it)
        {
            if ((it->first & 0xff) == keyCode &&
                (it->second == LocationReport || it->second == AdjacentRegions)) return true;
        }
        // Go to moved from modified Enter to plain G. Reserve only an
        // unmodified Go-to binding: a custom Alt/Control chord must not remove
        // the underlying native key from Kenshi's command map.
        const Bindings::const_iterator goTo = g_gameplayBindings.find(keyCode);
        if (goTo != g_gameplayBindings.end() && goTo->second == SonarGoTo) return true;
        return false;
    }

    Action ResearchOf(int code, bool shift, bool control, bool alt)
    {
        const int modifiers = (shift ? kShiftBinding : 0) |
            (control ? kControlBinding : 0) | (alt ? kAltBinding : 0);
        const Bindings::const_iterator found = g_researchBindings.find(code | modifiers);
        return found == g_researchBindings.end() ? None : found->second;
    }

    Action JobsOf(int code, bool shift, bool control, bool alt)
    {
        const int modifiers = (shift ? kShiftBinding : 0) |
            (control ? kControlBinding : 0) | (alt ? kAltBinding : 0);
        const Bindings::const_iterator found = g_jobsBindings.find(code | modifiers);
        return found == g_jobsBindings.end() ? None : found->second;
    }

    bool IsJobsKey(int code)
    {
        for (Bindings::const_iterator it = g_gameplayBindings.begin(); it != g_gameplayBindings.end(); ++it)
            if ((it->first & 0xff) == code && (it->second == Jobs || it->second == JobsToggle)) return true;
        return false;
    }

    bool IsBuildOpenKey(int code)
    {
        for (Bindings::const_iterator it = g_buildBindings.begin(); it != g_buildBindings.end(); ++it)
            if ((it->first & 0xff) == code && it->second == Build) return true;
        return false;
    }

    Action BuildOf(int code, bool shift, bool control, bool alt)
    {
        const int modifiers = (shift ? kShiftBinding : 0) |
            (control ? kControlBinding : 0) | (alt ? kAltBinding : 0);
        const Bindings::const_iterator found = g_buildBindings.find(code | modifiers);
        return found == g_buildBindings.end() ? None : found->second;
    }

    bool IsSquadOpenKey(int code)
    {
        for (Bindings::const_iterator it = g_gameplayBindings.begin(); it != g_gameplayBindings.end(); ++it)
            if ((it->first & 0xff) == code && it->second == Squad) return true;
        return false;
    }

    bool IsMapOpenKey(int code)
    {
        for (Bindings::const_iterator it = g_gameplayBindings.begin(); it != g_gameplayBindings.end(); ++it)
            if ((it->first & 0xff) == code && it->second == Map) return true;
        return false;
    }

    bool IsProspectOpenKey(int code)
    {
        for (Bindings::const_iterator it = g_gameplayBindings.begin(); it != g_gameplayBindings.end(); ++it)
            if ((it->first & 0xff) == code && it->second == Prospect) return true;
        return false;
    }

    bool IsResearchOpenKey(int code)
    {
        for (Bindings::const_iterator it = g_researchBindings.begin(); it != g_researchBindings.end(); ++it)
            if ((it->first & 0xff) == code && it->second == Research) return true;
        return false;
    }

    Action GameplayOf(int keyCode, bool shift, bool control, bool alt)
    {
        const int modifiers = (shift ? kShiftBinding : 0) |
                              (control ? kControlBinding : 0) |
                              (alt ? kAltBinding : 0);
        Bindings::const_iterator found =
            g_gameplayBindings.find(keyCode | modifiers);
        // Shift alone falls through: an explicitly shifted binding wins,
        // otherwise shifted queries keep their ordinary meaning. Control and Alt never fall
        // through, because Alt+F4 must not become plain F4 -- and note that
        // only SHIFT is dropped here, so Shift+Alt+F4 becomes Alt+F4, which is
        // bound to nothing, rather than becoming plain F4.
        //
        // Dropping shift while the other two are kept is what lets the camera
        // keys read Shift as "a fine step" instead of as a different verb,
        // without every one of them needing two lines in the config file.
        if (found == g_gameplayBindings.end() && shift)
        {
            found = g_gameplayBindings.find(
                keyCode | (control ? kControlBinding : 0) |
                (alt ? kAltBinding : 0));
        }
        if (found != g_gameplayBindings.end() && found->second == Research &&
            ResearchOf(keyCode, shift, control, alt) != Research) return None;
        if (found != g_gameplayBindings.end() && found->second == Build &&
            BuildOf(keyCode, shift, control, alt) != Build) return None;
        if (found != g_gameplayBindings.end() &&
            (found->second == Map || found->second == Prospect || found->second == Jobs || found->second == JobsToggle) &&
            g_gameplayBindings.find(keyCode | modifiers) == g_gameplayBindings.end()) return None;
        return found != g_gameplayBindings.end() ? found->second : None;
    }

    const char* Name(Action action)
    {
        switch (action)
        {
        case Next:     return "next";
        case Previous: return "previous";
        case First:    return "first";
        case Last:     return "last";
        case SectionNext:     return "next section";
        case SectionPrevious: return "previous section";
        case Decrease: return "decrease";
        case Increase: return "increase";
        case Back:     return "back";
        case Activate: return "activate";
        case Repeat:   return "repeat";
        case CharacterStatus: return "character status";
        case Health:          return "health";
        case TimeMoney:       return "time and money";
        case PauseToggle:     return "pause";
        case SpeedNormal:     return "normal speed";
        case SpeedFast:       return "fast speed";
        case SpeedFastest:    return "fastest speed";
        case StopMovement:    return "stop movement";
        case WalkSpeedNext:   return "next walking speed";
        case WalkSpeedPrevious: return "previous walking speed";
        case SneakToggle:     return "toggle sneak";
        case SneakStatus:     return "sneak detection status";
        case SneakLight:      return "sneak light";
        case Behaviour:       return "behaviour modes";
        case Jobs:            return "jobs list";
        case JobsToggle:      return "toggle jobs";
        case JobsRemove:      return "remove job";
        case JobsUp:          return "move job up";
        case JobsDown:        return "move job down";
        case Sonar:           return "sonar";
        case MarkerMenu: return "marker_menu";
        case MarkerPrevious: return "marker_previous";
        case MarkerNext: return "marker_next";
        case HostileWatchToggle: return "hostile_watch_toggle";
        case HostileWatchScan: return "hostile_watch_scan";
        case CombatWatchToggle: return "combat_watch_toggle";
        case CombatWatchScan: return "combat_watch_scan";
        case CombatFightingScan: return "combat_fighting_scan";
        case CombatFightingToggle: return "combat_fighting_toggle";
        case CombatFeedbackToggle: return "combat_feedback_toggle";
        case NeutralWatchToggle: return "neutral_watch_toggle";
        case NeutralWatchScan: return "neutral_watch_scan";
        case AnimalWatchToggle: return "animal_watch_toggle";
        case AnimalWatchScan: return "animal_watch_scan";
        case AllyWatchToggle: return "ally_watch_toggle";
        case AllyWatchScan: return "ally_watch_scan";
        case SonarSettings:   return "sonar settings";
        case ModSettings:     return "mod settings";
        case SonarCategoryPrevious: return "previous sonar category";
        case SonarCategoryNext: return "next sonar category";
        case SonarCategoryNeutrals: return "neutral sonar category";
        case SonarCategoryHostiles: return "hostile sonar category";
        case SonarCategoryResources: return "resource sonar category";
        case SonarCategoryInteractables: return "interactable sonar category";
        case SonarCategoryContainers: return "container sonar category";
        case SonarCategoryItems: return "pickup item sonar category";
        case SonarCategoryBuildings: return "building sonar category";
        case SonarCategoryNavigation: return "navigation sonar category";
        case SonarItemPrevious: return "previous sonar item";
        case SonarItemNext: return "next sonar item";
        case SonarAllyPrevious: return "previous allied character";
        case SonarAllyNext: return "next allied character";
        case SonarOrder:      return "sonar order";
        case SonarSteal:      return "sonar steal";
        case SonarGoTo:       return "sonar go to";
        case SonarActions:    return "sonar actions";
        case ExplorerItemPrevious: return "previous cursor object";
        case ExplorerItemNext: return "next cursor object";
        case Journal:         return "message log";
        case Notices:         return "notice history";
        case Sheet:           return "character sheet";
        case Derived:         return "derived statistics";
        case TargetStats:     return "target statistics";
        case Describe:        return "description";
        case Pack:            return "inventory";
        case Research:        return "research";
        case Squad:           return "squads";
        case Map:             return "management tabs";
        case Prospect:        return "prospecting";
        case Build:           return "construction";
        case ResearchRemove:  return "remove research";
        case ResearchUp:      return "move research up";
        case ResearchDown:    return "move research down";
        case LocationReport:  return "where in the world";
        case AdjacentRegions: return "adjacent regions";
        case CameraTurnLeft:  return "turn the camera left";
        case CameraTurnRight: return "turn the camera right";
        case CameraAngleUp:   return "raise the camera angle";
        case CameraAngleDown: return "lower the camera angle";
        case CameraZoomIn:    return "camera closer";
        case CameraZoomOut:   return "camera further out";
        case CameraReport:    return "camera heading and angle";
        case CameraPreset1:   return "camera preset 1";
        case CameraPreset2:   return "camera preset 2";
        case CameraPreset3:   return "camera preset 3";
        default:       return "none";
        }
    }

    bool Code(const std::string& name, int& keyCode)
    {
        return Lookup(Lower(Trim(name)), keyCode);
    }
}
