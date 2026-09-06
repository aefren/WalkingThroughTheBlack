// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Sheet.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"

#include <string>
#include <vector>

namespace
{
    // One stat, as the mod knows it before it asks the game anything.
    //
    // The fallback name is Kenshi's own enumerator with the underscores taken
    // out, and that is deliberate: it is derived from the game's identifier
    // rather than invented, so a wrong one is wrong in a way somebody can
    // trace. It is only ever reached when the game declines to name the stat
    // itself, and the log says when that happens.
    struct Definition
    {
        StatsEnumerated stat;
        const char* key;      // L10n key, "stat.<id>"
        const char* fallback; // English, used when Kenshi names nothing
    };

    // The groups, their members and their order, all copied from Kenshi's own
    // stats window with that window open beside the mod's reading. Not chosen
    // here and not derived from the enumeration: read off the screen, which is
    // the only place this arrangement exists.
    //
    // The game keeps it in CharacterStatsWindow::Stats, which carries each
    // stat's group, its drawn label and an "active" flag -- and that table
    // would settle all of this at runtime. It is out of reach: KenshiLib
    // exports the class's functions but not its statics, and both Stats and
    // StatsBuilt fail to link. Measured on 6 Sep 2026, not assumed.
    const Definition kAttributes[] =
    {
        { STAT_STRENGTH,        "stat.strength",        "Strength" },
        { STAT_TOUGHNESS,       "stat.toughness",       "Toughness" },
        { STAT_DEXTERITY,       "stat.dexterity",       "Dexterity" },
        { STAT_PERCEPTION,      "stat.perception",      "Perception" }
    };

    const Definition kWeapons[] =
    {
        { STAT_KATANAS,         "stat.katanas",         "Katanas" },
        { STAT_SABRES,          "stat.sabres",          "Sabres" },
        { STAT_HACKERS,         "stat.hackers",         "Hackers" },
        { STAT_HEAVYWEAPONS,    "stat.heavyweapons",    "Heavy weapons" },
        { STAT_BLUNT,           "stat.blunt",           "Blunt" },
        { STAT_POLEARMS,        "stat.polearms",        "Polearms" }
    };

    const Definition kCombat[] =
    {
        { STAT_MELEE_ATTACK,    "stat.melee_attack",    "Melee attack" },
        { STAT_MELEE_DEFENCE,   "stat.melee_defence",   "Melee defence" },
        { STAT_DODGE,           "stat.dodge",           "Dodge" },
        { STAT_MARTIALARTS,     "stat.martialarts",     "Martial arts" }
    };

    const Definition kRanged[] =
    {
        { STAT_TURRETS,         "stat.turrets",         "Turrets" },
        { STAT_CROSSBOWS,       "stat.crossbows",       "Crossbows" },
        { STAT_FRIENDLY_FIRE,   "stat.friendly_fire",   "Precision shooting" }
    };

    const Definition kThievery[] =
    {
        { STAT_STEALTH,         "stat.stealth",         "Stealth" },
        { STAT_LOCKPICKING,     "stat.lockpicking",     "Lockpicking" },
        { STAT_THIEVING,        "stat.thieving",        "Thievery" },
        { STAT_ASSASSINATION,   "stat.assassination",   "Assassination" }
    };

    const Definition kAthletics[] =
    {
        { STAT_ATHLETICS,       "stat.athletics",       "Athletics" },
        { STAT_SWIMMING,        "stat.swimming",        "Swimming" }
    };

    const Definition kSciences[] =
    {
        { STAT_MEDIC,           "stat.medic",           "Field medic" },
        { STAT_ENGINEERING,     "stat.engineering",     "Engineer" },
        { STAT_ROBOTICS,        "stat.robotics",        "Robotics" },
        { STAT_SCIENCE,         "stat.science",         "Science" }
    };

    const Definition kTrades[] =
    {
        { STAT_SMITHING_WEAPON, "stat.smithing_weapon", "Weapon smith" },
        { STAT_SMITHING_ARMOUR, "stat.smithing_armour", "Armour smith" },
        { STAT_SMITHING_BOW,    "stat.smithing_bow",    "Crossbow smith" },
        { STAT_LABOURING,       "stat.labouring",       "Labouring" },
        { STAT_FARMING,         "stat.farming",         "Farming" },
        { STAT_COOKING,         "stat.cooking",         "Cooking" }
    };

    struct GroupDef
    {
        const char* key;            // L10n key for the heading
        const Definition* stats;
        size_t count;
    };

    // Five members of StatsEnumerated appear in no group above, and leaving
    // them out is the point rather than an oversight: Kenshi does not draw
    // them either. Weaponry, Mass combat and Survival are in the game's
    // enumeration, not on the game's screen, and read zero; and Kenshi answers
    // "Vet" for BOTH Hive medic and Vet, so the mod was saying the same row
    // twice with the same number. A list that repeats itself is worse than a
    // list that is short.
    const GroupDef kGroups[] =
    {
        { "sheet.group_attributes", kAttributes,
          sizeof(kAttributes) / sizeof(kAttributes[0]) },
        { "sheet.group_weapons",    kWeapons,
          sizeof(kWeapons) / sizeof(kWeapons[0]) },
        { "sheet.group_combat",     kCombat,
          sizeof(kCombat) / sizeof(kCombat[0]) },
        { "sheet.group_ranged",     kRanged,
          sizeof(kRanged) / sizeof(kRanged[0]) },
        { "sheet.group_thievery",   kThievery,
          sizeof(kThievery) / sizeof(kThievery[0]) },
        { "sheet.group_athletics",  kAthletics,
          sizeof(kAthletics) / sizeof(kAthletics[0]) },
        { "sheet.group_sciences",   kSciences,
          sizeof(kSciences) / sizeof(kSciences[0]) },
        { "sheet.group_trades",     kTrades,
          sizeof(kTrades) / sizeof(kTrades[0]) }
    };

    const size_t kGroupCount = sizeof(kGroups) / sizeof(kGroups[0]);

    // One row of the frozen snapshot: text only. Nothing here points at the
    // game, for the reason the sonar's rows do not either -- out beyond the
    // widget tree there is no IUnlinkWidget to say when something died, and a
    // sheet is read while the world is stopped but not while it is gone.
    struct Row
    {
        std::string name;
        std::string value;
    };

    std::vector<Row> g_rows;
    std::string g_subject;   // whose sheet this is, and their average
    size_t g_group = 0;
    size_t g_index = 0;
    bool g_open = false;

    // Whether Kenshi named a single stat this session. Written to the log once,
    // because it decides whether the L10n fallbacks above are dead weight or
    // the only thing standing between the player and a list of numbers with no
    // labels -- and that is a measurement, not something to assume either way.
    bool g_namedByGame = false;
    bool g_nameSourceLogged = false;

    // Kenshi's own stats window, put on screen beside the reading when the
    // config asks for it. Held as a hand rather than a pointer for the reason
    // everything out here is: no IUnlinkWidget reaches this far.
    bool g_windowShown = false;
    hand g_windowOwner;

    // Kenshi's window, opened and closed explicitly rather than toggled. A
    // toggle would need us to know what state it is in, and the player can
    // close that window with the mouse at any time.
    void ShowWindow(const hand& owner)
    {
        if (g_windowShown || !Config::SheetShowWindow() || ::gui == NULL) return;
        try
        {
            ::gui->showCharacterStatsWindow(owner);
            g_windowOwner = owner;
            g_windowShown = true;
            Log::Write("Sheet: Kenshi's own stats window opened alongside.");
        }
        catch (...)
        {
            g_windowShown = false;
            Log::Write("Sheet: failed to open Kenshi's own stats window.");
        }
    }

    void HideWindow()
    {
        if (!g_windowShown) return;
        g_windowShown = false;
        if (::gui == NULL) return;
        try
        {
            ::gui->closeCharacterStatsWindow(g_windowOwner);
        }
        catch (...)
        {
            Log::Write("Sheet: failed to close Kenshi's own stats window.");
        }
    }

    Character* Selected()
    {
        if (::ou == NULL || ::ou->player == NULL) return NULL;
        return ::ou->player->selectedCharacter.getCharacter();
    }

    // Kenshi's name for the stat when it has one, ours when it does not.
    //
    // The game's is preferred for the reason the whole series prefers rendered
    // text: it is already in the language the player's Kenshi is running in,
    // and ours never will be for every language at once.
    std::string Name(const Definition& definition)
    {
        const std::string native = CharStats::getStatName(definition.stat);
        const std::string clean = Text::Clean(native);
        if (!clean.empty())
        {
            g_namedByGame = true;
            return clean;
        }
        const std::string translated = L10n::T(definition.key);
        // T returns the key itself when nothing defines it, which is right for
        // a line somebody has to notice and wrong to read out as a stat name.
        return translated == definition.key ? definition.fallback : translated;
    }

    // The number as the game's own window would have shown it -- the value with
    // its equipment and injury bonuses spelled out -- falling back to the bare
    // figure. Both go to the log, because a formatter that starts returning
    // something odd is only visible next to the number it was made from.
    std::string Value(CharStats* stats, const Definition& definition)
    {
        const float raw = stats->getStat(definition.stat, false);
        const float bare = stats->getStat(definition.stat, true);
        std::string shown = Text::Clean(
            stats->formatWholeStatStringWithBonuses(definition.stat));
        if (shown.empty())
        {
            shown = Text::Number(static_cast<unsigned long long>(
                raw < 0.0f ? 0.0f : raw));
        }
        // Three readings of the same stat, side by side, because the first
        // session found the game's own HUD showing "3 (+2)" where all three of
        // these said 1. Whatever carries the equipment bonus, it is not any of
        // them, and only having them together will say which one to reach for.
        Log::Write("Sheet: " + std::string(definition.key) + " modified " +
                   Text::Decimal(raw, 3) + ", unmodified " +
                   Text::Decimal(bare, 3) + ", formatted '" + shown + "'.");
        return shown;
    }

    // Builds the snapshot for whatever group is current. Separate from Open
    // because changing group must not touch the pause or the input ownership,
    // exactly as the sonar's filters are.
    bool Build()
    {
        Character* who = Selected();
        if (who == NULL) return false;
        CharStats* stats = who->getStats();
        if (stats == NULL)
        {
            Log::Write("Sheet: " + who->getName() + " has no stats block.");
            return false;
        }

        g_rows.clear();

        const GroupDef& group = kGroups[g_group];
        for (size_t i = 0; i < group.count; ++i)
        {
            Row row;
            row.name = Name(group.stats[i]);
            row.value = Value(stats, group.stats[i]);
            g_rows.push_back(row);
        }

        // The average is the one number that says something about the whole
        // sheet, which is what the guide line is for: it answers "how good is
        // this person" before the player walks thirty-four rows to find out.
        // Clamped at zero before it is cast, and that guard is not paranoia:
        // this game answers some questions with a negative -- a success chance
        // of -118 once came out of the unsigned formatter as nineteen digits.
        const float average = stats->getOverallSkillLevel_0_100();
        g_subject = L10n::Format("sheet.subject", who->getName(),
            Text::Number(static_cast<unsigned long long>(
                average > 0.0f ? average : 0.0f)));
        Log::Write("Sheet: overall skill level " + Text::Decimal(average, 3) + ".");

        if (!g_nameSourceLogged)
        {
            g_nameSourceLogged = true;
            Log::Write(g_namedByGame
                ? "Sheet: Kenshi named the stats itself; the mod's own names went unused."
                : "Sheet: Kenshi named nothing; every label came from the mod.");
        }
        return true;
    }

    std::string Guide()
    {
        const std::string count = L10n::Format(
            g_rows.size() == 1 ? "sheet.count_one" : "sheet.count_many",
            L10n::T(kGroups[g_group].key), Text::Number(g_rows.size()));
        return L10n::Format("sheet.append",
                            L10n::Format("sheet.append", count, g_subject),
                            Ring::Position(0, g_rows.size()));
    }

    std::string RowText(size_t rowIndex)
    {
        const Row& row = g_rows[rowIndex];
        return L10n::Format("sheet.append",
                            L10n::Format("sheet.row", row.name, row.value),
                            Ring::Position(rowIndex + 1, g_rows.size()));
    }

    void Announce()
    {
        const std::string text = g_index == 0 ? Guide() : RowText(g_index - 1);
        Log::Write("Sheet: " + text);
        Speech::Say(text, Speech::Interrupt, "sheet-cursor");
    }

    void Close(bool announce, int closingKey)
    {
        if (!g_open) return;
        g_open = false;
        HideWindow();
        Modal::Leave(closingKey);
        g_rows.clear();
        g_subject.clear();
        g_index = 0;
        Log::Write("Sheet: closed.");
        if (announce)
        {
            Speech::Say(L10n::T("sheet.closed"), Speech::Interrupt,
                        "sheet-close");
        }
    }
}

namespace Sheet
{
    bool IsOpen()
    {
        return g_open;
    }

    void Open()
    {
        try
        {
            if (g_open) return;

            if (Selected() == NULL)
            {
                Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                            "sheet-no-character");
                return;
            }

            if (!Modal::Enter("the character sheet")) return;

            // Every opening starts on the attributes, for the sonar's reason:
            // a group remembered across openings would mean C answered a
            // question asked ten minutes ago.
            g_group = 0;
            if (!Build())
            {
                Modal::Abandon();
                g_rows.clear();
                Speech::Say(L10n::T("sheet.unavailable"), Speech::Interrupt,
                            "sheet-unavailable");
                return;
            }

            ShowWindow(::ou->player->selectedCharacter);

            g_index = 0;
            g_open = true;
            Log::Write("Sheet: opened on " + g_subject + " with " +
                       Text::Number(g_rows.size()) + " rows.");
            Announce();
        }
        catch (...)
        {
            HideWindow();
            Modal::Abandon();
            g_rows.clear();
            g_subject.clear();
            g_open = false;
            Log::Write("Sheet: failed while reading the character sheet.");
            Speech::Say(L10n::T("sheet.unavailable"), Speech::Interrupt,
                        "sheet-unavailable");
        }
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;

            const Keys::Action action = Keys::Of(keyCode, shift);
            const Keys::Action verb =
                Keys::GameplayOf(keyCode, shift, control, alt);

            // The opening key closes it as well, which is what a hand already
            // resting on that key is going to do when the reading is done.
            if (action == Keys::Back || verb == Keys::Sheet)
            {
                Close(true, keyCode);
                return;
            }

            if (action == Keys::Increase || action == Keys::Decrease)
            {
                // Left and right change which list this is, and the cursor
                // returns to the guide, which names the new one by counting
                // it. The sonar's filters behave the same way, and that is the
                // point: two lists that are read the same way should be
                // driven the same way.
                const int step = action == Keys::Increase ? 1 : -1;
                const int span = static_cast<int>(kGroupCount);
                int next = static_cast<int>(g_group) + step;
                while (next < 0) next += span;
                while (next >= span) next -= span;
                const size_t previous = g_group;
                g_group = static_cast<size_t>(next);
                if (!Build())
                {
                    g_group = previous;
                    Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                                "sheet-no-character");
                    return;
                }
                g_index = 0;
                Announce();
                return;
            }

            if (Ring::Move(action, g_index, g_rows.size()))
            {
                Announce();
            }
        }
        catch (...)
        {
            Log::Write("Sheet: failed while moving the cursor; closing it safely.");
            Close(false, 0);
        }
    }

    void Reset()
    {
        Close(false, 0);
        HideWindow();
        g_nameSourceLogged = false;
        g_namedByGame = false;
    }
}
