// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "L10n.h"
#include "KeyValues.h"
#include "Log.h"
#include "Text.h"

#include <cstring>

namespace
{
    struct Entry
    {
        const char* key;
        const char* english;
    };

    // The English defaults. Every word the mod ADDS is here; nothing that
    // reaches the player's ears is written at a call site.
    //
    // Note what is NOT in this table: the name of a single Kenshi button. "New
    // Game", "Options", "Exit" are the game's words, read from the caption
    // MyGUI has already rendered, so a player running Kenshi in German hears
    // German. Only the connective tissue is ours -- the word "button", the
    // phrase that turns two numbers into a position.
    const Entry kEnglish[] =
    {
        { "plugin.loaded",     "{0}, version {1}" },

        // Screens, by the name the mod gives them. Kenshi's main menu has no
        // title of its own on screen, so this one is ours to write.
        { "screen.mainmenu",   "Main menu" },
        { "screen.character",  "Character creation" },
        { "screen.character_file", "Character file" },

        // What kind of thing the cursor has landed on. The vocabulary is the
        // same closed list the offline UI map uses.
        { "role.button",       "button" },
        { "role.edit",         "edit box" },
        { "role.combo",        "combo box" },
        { "role.list",         "list" },
        { "role.table",        "table" },
        { "role.tabbar",       "tab bar" },
        { "role.tab",          "tab" },
        { "role.grid",         "item grid" },
        { "role.scrollarea",   "scroll area" },
        { "role.scrollbar",    "scroll bar" },
        { "role.slider",       "slider" },
        { "role.menuitem",     "menu item" },
        { "role.progress",     "progress bar" },

        // Empty, and deliberately so. Plain text is the default kind of thing
        // on a screen: naming it adds a word to every single line the player
        // hears -- "CHOOSE YOUR BEGINNING, text, 1 of 14" -- and tells them
        // nothing, because they can already tell text from a control by the
        // absence of a role. Screen readers make the same choice. A translation
        // that sets this to something non-empty gets it spoken again.
        { "role.text",         "" },

        { "role.image",        "image" },
        { "role.window",       "window" },
        { "role.panel",        "panel" },

        // Where the cursor is, and what is in its way.
        { "ui.position",       "{0} of {1}" },

        // Which panel of the screen the cursor is standing in. Said on arrival,
        // when the player jumps panel, and when they ask where they are --
        // never on an ordinary step, which stays inside one panel anyway.
        { "ui.section",        "section {0} of {1}" },
        { "ui.unavailable",    "unavailable" },
        { "ui.empty",          "Nothing to read on this screen" },
        { "ui.editing",        "Editing {0}. Press Tab to finish" },

        // Some Kenshi windows have no exit control at all -- advanced options
        // is a Window skinned without a close button, closed by clicking the
        // button that opened it. A sighted player can see that; this is how a
        // blind player is told. {0} is the key currently bound to going back.
        { "ui.back_hint",      "Press {0} to go back" },

        { "ui.option_position", "option {0} of {1}" },
        { "ui.no_selection",   "no selection" },

        // State which MyGUI conveys visually and never puts in the caption.
        { "state.checked",     "checked" },
        { "state.unchecked",   "unchecked" },
        { "state.selected",    "selected" },
        { "state.not_selected", "not selected" },

        // Icon-only controls in the new-game flow. The current value beside
        // each arrow is still read from MyGUI and appended at runtime.
        { "control.previous_beginning", "Previous beginning" },
        { "control.next_beginning",     "Next beginning" },
        { "control.previous_race",      "Previous race" },
        { "control.next_race",          "Next race" },
        { "control.previous_subrace",   "Previous subrace" },
        { "control.next_subrace",       "Next subrace" },
        { "control.previous_gender",    "Previous gender" },
        { "control.next_gender",        "Next gender" },
        { "control.previous_character", "Previous character" },
        { "control.next_character",     "Next character" },
        { "field.name",                 "Name" },

        // The in-game HUD is queried without focus. Game-owned values are
        // interpolated exactly as they are rendered; only this connective
        // wording belongs to the mod.
        { "hud.no_character",           "No player character selected" },
        { "hud.character_name",         "{0}" },
        { "hud.character_status",       "{0}. {1}" },
        { "hud.health",                 "Hunger and health. {0}" },
        { "hud.health_unavailable",     "Hunger and health are unavailable" },
        { "hud.time_unavailable",       "Day, time and money are unavailable" },
        { "game.paused",                "Paused" },
        { "game.unpaused",              "Unpaused" },
        { "game.speed_normal",          "Normal speed" },
        { "game.speed_fast",            "Fast speed" },
        { "game.speed_fastest",         "Fastest speed" },

        // The world sonar. The guide is item zero, and it counts the list --
        // which is also how the list says which of the four filters it is,
        // since "three allies" needs no label on top of it.
        { "sonar.count.ally",          "{0} ally" },
        { "sonar.count.allies",        "{0} allies" },
        { "sonar.count.building",      "{0} building" },
        { "sonar.count.buildings",     "{0} buildings" },
        { "sonar.count.item",          "{0} item" },
        { "sonar.count.items",         "{0} items" },
        { "sonar.count.resource",      "{0} resource" },
        { "sonar.count.resources",     "{0} resources" },
        { "sonar.count.hostile",       "{0} hostile" },
        { "sonar.count.hostiles",      "{0} hostiles" },
        { "sonar.count.neutral",       "{0} neutral character" },
        { "sonar.count.neutrals",      "{0} neutral characters" },

        // Where the player is. Said before the totals, because every clock
        // position on the list is measured from the heading and there is no
        // other way to learn it without eyes. The eight points are spelt out
        // rather than abbreviated: a reader says "N" as a letter.
        { "sonar.facing",              "Facing {0}" },
        { "sonar.facing_unknown",      "Heading unavailable" },
        { "sonar.in_town",             "In {0}" },
        { "sonar.region",              "Region {0}" },
        { "sonar.floor",               "Floor {0}" },
        { "sonar.floor_below_ground",  "Basement level {0}" },
        { "compass.north",             "north" },
        { "compass.northeast",         "north-east" },
        { "compass.east",              "east" },
        { "compass.southeast",         "south-east" },
        { "compass.south",             "south" },
        { "compass.southwest",         "south-west" },
        { "compass.west",              "west" },
        { "compass.northwest",         "north-west" },

        // How far up or down a row is. Ground level is silent.
        { "sonar.floors_up_one",       "{0} floor up" },
        { "sonar.floors_up_many",      "{0} floors up" },
        { "sonar.floors_down_one",     "{0} floor down" },
        { "sonar.floors_down_many",    "{0} floors down" },
        { "sonar.append",              "{0}. {1}" },
        { "sonar.clock",               "{0} o'clock" },
        { "sonar.distance_none",       "right beside you" },
        { "sonar.distance_one",        "{0} metre" },
        { "sonar.distance_many",       "{0} metres" },
        { "sonar.unnamed",             "unnamed object" },
        { "sonar.closed",              "Nearby objects closed" },
        { "sonar.unavailable",         "Nearby objects are unavailable" },
        { "sonar.type.character",      "character" },
        { "sonar.type.building",       "building" },
        { "sonar.type.item",           "item" },
        { "sonar.type.weapon",         "weapon" },
        { "sonar.type.crossbow",       "crossbow" },
        { "sonar.type.armour",         "armour" },
        { "sonar.type.container",      "container" },
        { "sonar.type.town",           "town" },
        { "sonar.type.location",       "location" },
        { "sonar.type.road",           "road" },
        { "sonar.type.nest",           "nest" },
        { "sonar.type.object",         "object" },

        // Giving an order from the list. The wording says who, where and what,
        // in that order, because who is selected is the one thing the player
        // cannot see and the one thing that changes what the order does.
        { "sonar.order_needs_row",     "Choose something on the list first" },
        { "sonar.order_gone",          "{0} is no longer there" },
        { "sonar.order_move",          "{0} moves to {1}" },
        { "sonar.order_action",        "{0} moves to {1} and {2}" },
        { "sonar.order_action_anonymous", "Moving to {0} to {1}" },
        { "sonar.actions_open",        "{0}. {1} orders" },
        { "sonar.actions_none",        "No orders available for {0}" },
        { "sonar.actions_closed",      "Orders for {0} closed" },
        { "sonar.actions_gone",        "That list is no longer there" },
        { "sonar.chance",              "{0} per cent" },

        // The orders the list can offer, and the one place in the mod where
        // wording of our own stands in for Kenshi's. Kenshi has these words
        // and will not render them without a mouse over the object, so there
        // is nothing on screen to read: this is the exception the convention
        // names, not a shortcut past it.
        { "order.move",                    "Go to" },
        { "order.talk",                    "Talk to" },
        { "order.pick_up",                 "Pick up" },
        { "order.loot",                    "Loot" },
        { "order.shop",                    "Shop here" },
        { "order.attack",                  "Attack" },
        { "order.first_aid",               "First aid" },
        { "order.carry",                   "Carry" },
        { "order.disarm",                  "Take their weapons" },
        { "order.open_door",               "Open" },
        { "order.close_door",              "Close" },
        { "order.lock_door",               "Lock" },
        { "order.unlock_door",             "Unlock" },
        { "order.pick_lock",               "Pick the lock" },
        { "order.bash_door",               "Break down" },
        { "order.enter",                   "Go inside" },
        { "order.repair",                  "Repair" },
        { "order.dismantle",               "Dismantle" },
        { "order.knockout",                "Knock out quietly" },
        { "order.kidnap",                  "Kidnap" },
        { "order.use",                     "Use" },

        // Kenshi's own message log, said as it arrives and read back on
        // request. The speaker goes first because in a crowd it is the thing
        // that decides whether the rest matters, and the log is heard while
        // the player is doing something else.
        { "journal.line",              "{0}: {1}" },
        { "journal.append",            "{0}. {1}" },
        { "journal.count_one",         "Message log, {0} message" },
        { "journal.count_many",        "Message log, {0} messages" },
        { "journal.empty",             "The message log is empty" },
        { "journal.closed",            "Message log closed" },
        { "journal.unavailable",       "The message log is unavailable" }
    };

    KeyValues::Map g_overrides;
    bool g_hasOverrides = false;

    const char* EnglishFor(const char* key)
    {
        for (size_t i = 0; i < sizeof(kEnglish) / sizeof(kEnglish[0]); ++i)
        {
            if (std::strcmp(kEnglish[i].key, key) == 0)
            {
                return kEnglish[i].english;
            }
        }
        return NULL;
    }

    // Every occurrence, not just the first: a translation is free to repeat a
    // placeholder, and word order is exactly what a translator needs to move.
    // The search resumes past the inserted text, so a value that itself
    // contains "{0}" cannot loop.
    void Substitute(std::string& text, const char* placeholder, const std::string& value)
    {
        const size_t width = std::strlen(placeholder);
        std::string::size_type at = text.find(placeholder);
        while (at != std::string::npos)
        {
            text.replace(at, width, value);
            at = text.find(placeholder, at + value.size());
        }
    }
}

namespace L10n
{
    void Init(const std::wstring& folder, const std::string& languageCode)
    {
        g_overrides.clear();
        g_hasOverrides = false;

        if (folder.empty() || languageCode.empty() || languageCode == "en")
        {
            return;
        }

        try
        {
            const std::wstring path =
                folder + L"\\lang\\" + Text::ToWide(languageCode) + L".lang";

            if (!KeyValues::Read(path, g_overrides))
            {
                Log::Write("L10n: no translation for '" + languageCode + "'; speaking English.");
                g_overrides.clear();
                return;
            }

            g_hasOverrides = !g_overrides.empty();
            Log::Write("L10n: loaded " + Text::Number(g_overrides.size()) +
                       " strings for '" + languageCode + "'.");
        }
        catch (...)
        {
            g_overrides.clear();
            g_hasOverrides = false;
            Log::Write("L10n: could not load '" + languageCode + "'; speaking English.");
        }
    }

    std::string T(const char* key)
    {
        if (key == NULL || *key == '\0')
        {
            return std::string();
        }
        try
        {
            if (g_hasOverrides)
            {
                const KeyValues::Map::const_iterator found = g_overrides.find(key);
                // An empty value means the translator left the line blank. That
                // is a missing translation, not a request for silence.
                if (found != g_overrides.end() && !found->second.empty())
                {
                    return found->second;
                }
            }

            const char* english = EnglishFor(key);
            return english != NULL ? std::string(english) : std::string(key);
        }
        catch (...)
        {
            return std::string(key);
        }
    }

    std::string Format(const char* key, const std::string& first)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            return text;
        }
        catch (...)
        {
            return first;
        }
    }

    std::string Format(const char* key, const std::string& first, const std::string& second)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            Substitute(text, "{1}", second);
            return text;
        }
        catch (...)
        {
            return first + " " + second;
        }
    }

    std::string Format(const char* key, const std::string& first,
                       const std::string& second, const std::string& third)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            Substitute(text, "{1}", second);
            Substitute(text, "{2}", third);
            return text;
        }
        catch (...)
        {
            return first + " " + second + " " + third;
        }
    }
}
