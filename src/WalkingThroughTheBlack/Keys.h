// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// What the keyboard means to the mod, and nothing else.
//
// Kenshi's menus are built for a mouse: they have no keyboard focus, no tab
// order, no arrow-key navigation. So the mod brings its own cursor, and this is
// where the keys that drive it are decided.
//
// They are settings, not constants -- the standing rule of this series, and it
// applies to keys more than to anything else. A blind player's keyboard is
// already crowded with their screen reader's own layer, and whichever default
// we pick will collide with somebody's. Every action takes a LIST of keys so
// that a laptop without a numeric keypad and a full-size keyboard can both be
// served by the same shipped defaults.
//
// Key names are MyGUI's own, lowercased ("arrowdown", "numpadenter", "return"),
// with the obvious aliases accepted as well ("down", "enter", "esc").
namespace Keys
{
    enum Action
    {
        None = 0,
        Next,           // to the next thing in this section
        Previous,       // to the previous one
        First,          // to the top of this section
        Last,           // to the bottom of it
        SectionNext,    // to the next panel of the screen
        SectionPrevious,// to the previous one
        Decrease,   // move a value/list one step left
        Increase,   // move a value/list one step right
        Back,       // close the current auxiliary screen
        Activate,   // press it
        Repeat,     // say where I am again
        CharacterStatus, // selected character's name and visible state
        Health,          // hunger and health by body part
        TimeMoney,       // day, time and money
        PauseToggle,     // announce the resulting pause state
        SpeedNormal,
        SpeedFast,
        SpeedFastest,
        StopMovement,   // cancel movement through Kenshi and confirm it
        WalkSpeedNext,
        WalkSpeedPrevious,
        SneakToggle,
        SneakStatus,
        SneakLight,
        Behaviour,
        Jobs, JobsToggle, JobsRemove, JobsUp, JobsDown,
        Sonar,
        MarkerMenu,
        MarkerPrevious,
        MarkerNext,
        HostileWatchToggle,
        HostileWatchScan,
        CombatWatchToggle,
        CombatWatchScan,
        CombatFightingScan,
        CombatFightingToggle,
        CombatFeedbackToggle,
        NeutralWatchToggle,
        NeutralWatchScan,
        AnimalWatchToggle,
        AnimalWatchScan,
        AllyWatchToggle,
        AllyWatchScan,
        SonarSettings,
        ModSettings,
        SonarCategoryPrevious,
        SonarCategoryNext,
        SonarCategoryNeutrals,
        SonarCategoryHostiles,
        SonarCategoryResources,
        SonarCategoryInteractables,
        SonarCategoryContainers,
        SonarCategoryItems,
        SonarCategoryBuildings,
        SonarCategoryNavigation,
        SonarItemPrevious,
        SonarItemNext,
        SonarAllyPrevious, // previous player character, across every squad
        SonarAllyNext,
        SonarOrder,     // send the selection to the row the cursor is on
        SonarSteal,     // native Alt+right-click action on the target
        SonarGoTo,     // move to the target without its default interaction
        SonarActions,   // ask the game what else can be done to that row
        ExplorerItemPrevious, // retained objects from the last cursor reading
        ExplorerItemNext,

        // Settlement, terrain biome and region at the retained world cursor.
        LocationReport,
        AdjacentRegions, // regional neighbours at the retained world cursor

        Journal,        // open the game's own message log, and close it again
        Notices,        // screen notices and crime warnings, separate from dialogue

        // The character sheet: attributes and skills, read from the game's
        // own numbers rather than from the window C would have opened.
        Sheet,

        // The selected squad character's lower HUD modifier panel (V).
        Derived,

        // Statistics of the character focused in a world list (Shift+V).
        TargetStats,

        // Say the game's own description of whatever the cursor is on. Bound
        // once, shared by the character sheet and inventory.
        Describe,

        // What the character is carrying. Kenshi's own key for it, taken over
        // the same way C was.
        Pack,
        Research,
        Squad,
        Map,
        Prospect,
        Build, BuildUndo, BuildFinish, BuildNearby, BuildFloorUp, BuildFloorDown,
        BuildRotateLeft, BuildRotateRight, BuildHeightUp, BuildHeightDown, BuildTiltUp, BuildTiltDown,
        ResearchRemove,
        ResearchUp,
        ResearchDown,

        // The camera, which until now was a parameter of everything the mod
        // says and had no keys at all. These live beside the doors Alt opens
        // rather than inside any of them, because the heading they set is what
        // every clock position in the mod is measured from -- with the sonar
        // and the explorer shut as much as with either of them open.
        CameraTurnLeft,   // one compass point anticlockwise, or a fine step
        CameraTurnRight,
        CameraAngleUp,    // one named elevation towards straight down
        CameraAngleDown,
        CameraZoomIn,
        CameraZoomOut,
        CameraReport,     // heading, elevation and zoom, all measured
        CameraPreset1,    // an elevation and a distance, named in the config
        CameraPreset2,
        CameraPreset3
    };

    // Reads the bindings from Config. Unknown key names are logged and skipped,
    // never fatal: a typo costs one key, not the whole cursor.
    void Init();

    // What the player asked for, or None. `keyCode` is a MyGUI::KeyCode value;
    // the type is not in this header on purpose, so nothing that only needs to
    // ask "what does this key mean" has to pull in the game's headers.
    //
    // Shift turns Next into Previous, which is what makes shift+tab behave the
    // way it does in every other program the player uses.
    Action Of(int keyCode, bool shift);

    // In-game bindings live in a separate map. Space must remain Activate in
    // pre-game menus and become PauseToggle only while the HUD is active.
    Action GameplayOf(int keyCode, bool shift, bool control, bool alt);

    // World navigation has its own map: no Tab alias, no menu activation,
    // and Shift lengthens a step without reversing it. Alt/Control only match
    // explicit world bindings, so modified arrows remain camera commands.
    Action WorldOf(int keyCode, bool shift, bool control, bool alt);
    bool IsWorldKey(int keyCode);
    Action ResearchOf(int keyCode, bool shift, bool control, bool alt);
    Action JobsOf(int keyCode, bool shift, bool control, bool alt);
    bool IsJobsKey(int keyCode);
    Action BuildOf(int keyCode, bool shift, bool control, bool alt);
    bool IsBuildOpenKey(int keyCode);
    bool IsResearchOpenKey(int keyCode);
    bool IsSquadOpenKey(int keyCode);
    bool IsMapOpenKey(int keyCode);
    bool IsProspectOpenKey(int keyCode);

    // The action's name, for the log. Never NULL.
    const char* Name(Action action);

    // The first key bound to `action`, spelled the way the config file spells
    // it, or empty when nothing is bound.
    //
    // This is spoken, not logged: a window with no exit control has to tell the
    // player which key leaves it, and telling them a key they have rebound is
    // worse than telling them nothing.
    std::string KeyFor(Action action);

    // Converts one unmodified key name to its DirectInput/MyGUI scan code.
    // OIS and MyGUI deliberately use the same values. Used when the HUD removes
    // a key from Kenshi's runtime command map without changing its settings.
    bool Code(const std::string& name, int& keyCode);
}
