// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Sheet.h"
#include "TargetInfo.h"
#include "SelfActions.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Panels.h"
#include "Widgets.h"
#include "Ring.h"
#include "SonarCategories.h"
#include "Speech.h"
#include "Text.h"

#include <string>
#include <vector>
#include <algorithm>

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
        std::string description;
        StatsEnumerated stat;

        Row() : stat(STAT_END) {}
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
    bool g_windowLogged = false;

    // Kenshi's own stats window, put on screen beside the reading when the
    // config asks for it. Held as a hand rather than a pointer for the reason
    // everything out here is: no IUnlinkWidget reaches this far.
    bool g_windowShown = false;
    hand g_windowOwner;

    // Number keys are handled while Modal deliberately keeps Kenshi's normal
    // input disabled. Ask PlayerInterface for the same squad-slot selection,
    // then rebuild on the following HUD update so both the selected character
    // and the native window have finished changing.
    bool g_selectionPending = false;
    int g_selectionSlot = 0;
    hand g_selectionOwner;

    // V reads the HUD modifiers and their tooltip breakdowns as a separate
    // frozen list. The internal Derived action is retained for existing cfgs.
    bool g_derived = false;
    std::vector<Row> g_modifierSections[3];
    size_t g_modifierSection = 0;
    hand g_derivedOwner;
    std::vector<SelfActions::Option> g_selfActions;
    bool g_selfActionsAvailable = true;

    struct HudRow
    {
        Row text;
        int top;
    };

    bool HudRowAbove(const HudRow& a, const HudRow& b)
    {
        return a.top < b.top;
    }

    // Map enumeration is not display order. Use rendered captions and geometry,
    // including when an ancestor panel is folded. Retain only text afterwards.
    void ReadHudRows(Character* who, const char* name, std::vector<HudRow>& rows)
    {
        DatapanelGUI* panel = ::gui->mainbar->getDatapanel(name);
        if (panel == NULL) return;
        const int category = panel->getCurrentCategory();
        who->getGUIData(panel, category);
        const int count = panel->getNumLines(category);
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL || line->w1 == NULL || line->w2 == NULL)
            {
                // An incomplete earlier row must not shift Encumbrance's slot.
                rows.clear();
                Log::Write("Sheet: incomplete HUD row in " + std::string(name) + ".");
                return;
            }
            HudRow row;
            row.text.name = Text::Clean(Widgets::Caption(line->w1));
            row.text.value = Text::Clean(Widgets::Caption(line->w2));
            row.top = line->w2->getAbsoluteTop();
            row.text.description = Panels::Description(line->w2);
            if (row.text.description.empty())
                row.text.description = Panels::Description(line->w1);
            rows.push_back(row);
        }
        std::sort(rows.begin(), rows.end(), HudRowAbove);
        for (size_t i = 0; i < rows.size(); ++i)
            Log::Write("Sheet: " + std::string(name) + " y=" +
                Text::Signed(rows[i].top) + " '" + rows[i].text.name +
                "' = '" + rows[i].text.value + "'.");
    }

    // Kenshi's window, opened and closed explicitly rather than toggled. A
    // toggle would need us to know what state it is in, and the player can
    // close that window with the mouse at any time.
    void ShowWindow(const hand& owner, bool required)
    {
        if (g_windowShown || ::gui == NULL) return;
        if (!required && !Config::SheetShowWindow()) return;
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

    // Our own stats window among the ones Kenshi has open, found by the
    // character it belongs to. The vector is a plain member of the global
    // ForgottenGUI, so reaching it costs nothing -- unlike the class's static
    // stats table, which does not link at all.
    CharacterStatsWindow* Window(Character* who)
    {
        if (::gui == NULL || who == NULL) return NULL;
        for (size_t i = 0; i < ::gui->characterStatsWindows.size(); ++i)
        {
            CharacterStatsWindow* window = ::gui->characterStatsWindows[i];
            if (window != NULL && window->character == who) return window;
        }
        return NULL;
    }

    Character* Selected()
    {
        if (::ou == NULL || ::ou->player == NULL) return NULL;
        return ::ou->player->selectedCharacter.getCharacter();
    }

    int CharacterSlot(int keyCode)
    {
        switch (static_cast<OIS::KeyCode>(keyCode))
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

    // Everything the open stats window is made of, written to the log once a
    // session.
    //
    // This exists because two readings of that window in a row were wrong, and
    // both were wrong by being clever rather than by being careless. The
    // datapanel route -- getNumLines and getLineByNum, which link and which
    // half of Kenshi's windows are built from -- came back with nothing at
    // all: no derived panel, zero lines in the descriptions, zero lines in
    // every skills column, on a window that was visibly full of text at that
    // moment. So the question "where is that text" is now asked of the widget
    // tree, which is the reader the rest of the mod already runs on, and asked
    // in the log rather than in a guess.
    void LogWindow(CharacterStatsWindow* window)
    {
        if (g_windowLogged || window == NULL) return;
        g_windowLogged = true;

        Log::Write("Sheet: --- what the stats window is made of ---");
        Log::Write(std::string("Sheet: datapanels: attributes ") +
                   (window->attributesDatapanel != NULL ? "yes" : "NULL") +
                   ", skills " +
                   (window->skills1Datapanel != NULL ? "yes" : "NULL") +
                   (window->skills2Datapanel != NULL ? "/yes" : "/NULL") +
                   (window->skills3Datapanel != NULL ? "/yes" : "/NULL") +
                   (window->skills4Datapanel != NULL ? "/yes" : "/NULL") +
                   ", statistics " +
                   (window->statsDatapanel != NULL ? "yes" : "NULL") +
                   ", descriptions " +
                   (window->description1Datapanel != NULL ? "yes" : "NULL") +
                   (window->description2Datapanel != NULL ? "/yes" : "/NULL"));

        MyGUI::Widget* root = window->mMainWidget;
        if (root == NULL)
        {
            Log::Write("Sheet: the window has no BaseLayout root either.");
            return;
        }

        // Each named panel on its own, because the four skill columns read
        // straight down the pixels arrive shuffled together -- the same trap
        // the character editor set in Phase 1.
        static const char* kPanels[] =
        {
            "AttributesPanel", "Skills1Panel", "Skills2Panel", "Skills3Panel",
            "Skills4Panel", "StatisticsPanel", "Description1Panel",
            "Description2Panel"
        };
        for (size_t p = 0; p < sizeof(kPanels) / sizeof(kPanels[0]); ++p)
        {
            MyGUI::Widget* panel = Widgets::Find(root, kPanels[p]);
            if (panel == NULL)
            {
                Log::Write(std::string("Sheet:   ") + kPanels[p] + ": not in the tree.");
                continue;
            }
            Widgets::List items;
            Widgets::Sections sections;
            Widgets::Scan(panel, items, sections);
            Log::Write(std::string("Sheet:   ") + kPanels[p] + ": " +
                       Text::Number(items.size()) + " items.");
            for (size_t i = 0; i < items.size(); ++i)
            {
                Log::Write("Sheet:     " + Text::Number(i + 1) + ". " +
                           items[i].role + " '" + items[i].label + "'" +
                           (items[i].value.empty() ? "" : " = '" + items[i].value + "'"));
            }
        }
        Log::Write("Sheet: --- end of the stats window ---");
    }

    // The rows of one of the window's panels, as the widget tree has them.
    //
    // Not through DatapanelGUI, and that is a measurement rather than a
    // preference: getNumLines answers zero for every one of these panels on a
    // window that is visibly full of text. Whatever Kenshi builds this window
    // out of, its DataPanelLines are not it. The widget tree is, and it is
    // also what the rest of the mod has read since Phase 1.
    void ScanPanel(MyGUI::Widget* root, const char* name, Widgets::List& out)
    {
        MyGUI::Widget* panel = Widgets::Find(root, name);
        if (panel == NULL) return;
        Widgets::Sections sections;
        Widgets::List lines;
        Widgets::Scan(panel, lines, sections);
        // Scan replaces its output. Callers here concatenate several panels.
        out.insert(out.end(), lines.begin(), lines.end());
    }

    // A group heading -- "-Weapons-" -- rather than a stat.
    //
    // Told apart by having no value, which is what the panel itself shows: a
    // stat row is a name and a number, a heading is only a name. Not by the
    // dashes, because the caption arrives with Kenshi's colour markup still on
    // the front of it ("#492620 -Weapons- ") and a test on the first character
    // would quietly match nothing.
    bool IsHeading(const Widgets::Item& item)
    {
        return item.value.empty();
    }

    // The window's own labels for the group the cursor is in.
    //
    // Kenshi lays its skills out in four columns that do not match its own
    // groups -- one column holds Combat and Ranged, another Thievery and
    // Athletics -- so the columns are read in order, end to end, and cut again
    // on the headings between groups. That reconstructs exactly the eight
    // groups this module already has, because those eight were copied off this
    // window in the first place.
    void AttachWidgets(CharacterStatsWindow* window)
    {
        if (window == NULL || window->mMainWidget == NULL) return;
        MyGUI::Widget* root = window->mMainWidget;

        Widgets::List lines;
        if (g_group == 0)
        {
            ScanPanel(root, "AttributesPanel", lines);
        }
        else
        {
            Widgets::List all;
            ScanPanel(root, "Skills1Panel", all);
            ScanPanel(root, "Skills2Panel", all);
            ScanPanel(root, "Skills3Panel", all);
            ScanPanel(root, "Skills4Panel", all);

            // Group 0 is the attributes, which are not in these columns, so
            // the first heading found belongs to group 1.
            size_t at = 0;
            for (size_t i = 0; i < all.size(); ++i)
            {
                if (!IsHeading(all[i])) continue;
                ++at;
                if (at != g_group) continue;
                for (size_t j = i + 1; j < all.size() && !IsHeading(all[j]); ++j)
                {
                    lines.push_back(all[j]);
                }
                break;
            }
        }

        if (lines.size() != g_rows.size())
        {
            // Keep API names when the layout cannot be matched. Descriptions
            // are resolved by stat identity and do not depend on these rows.
            Log::Write("Sheet: the window shows " + Text::Number(lines.size()) +
                       " lines for group " + Text::Number(g_group) + " where the mod has " +
                       Text::Number(g_rows.size()) + ". Keeping API names for it.");
            return;
        }
        for (size_t i = 0; i < g_rows.size(); ++i)
        {
            // The window's own wording wins over the API's while the window is
            // there to supply it. Kenshi answers "Attack" through
            // getStatName and draws "Melee attack"; the second is what a
            // sighted player beside this one is reading, and two people at one
            // screen must not be given different names for the same row.
            if (!lines[i].label.empty()) g_rows[i].name = lines[i].label;
        }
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
            row.stat = group.stats[i].stat;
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

        CharacterStatsWindow* window = Window(who);
        LogWindow(window);
        AttachWidgets(window);

        if (!g_nameSourceLogged)
        {
            g_nameSourceLogged = true;
            Log::Write(g_namedByGame
                ? "Sheet: Kenshi named the stats itself; the mod's own names went unused."
                : "Sheet: Kenshi named nothing; every label came from the mod.");
        }
        return true;
    }

    // The modifiers belong to the extending HUD panel, not the C window.
    // Its map key is ExtendedStatsText ("Stats 2", category 7 in 1.0.68).
    // Ask the panel for its category instead of baking that number in here.
    bool BuildDerived()
    {
        if (!TargetInfo::SelectPlayer()) return false;
        g_modifierSections[0].clear();
        g_modifierSections[1].clear();
        g_modifierSections[2].clear();
        g_selfActions.clear();
        Character* who = Selected();
        if (who == NULL || ::gui == NULL || ::gui->mainbar == NULL) return false;
        DatapanelGUI* panel = ::gui->mainbar->getDatapanel("ExtendedStatsText");

        // Refresh through the same producer the panel normally calls. This
        // also fills it when the visual panel is folded or selection has just
        // changed. The game's own formatting and tooltip breakdowns survive.
        if (panel != NULL) who->getGUIData(panel, panel->getCurrentCategory());
        Panels::Lines lines;
        Panels::ReadCurrent(panel, lines);
        g_rows.clear();
        Panels::Line bounty;
        if (Panels::ReadBounty(who, bounty))
        {
            Row row;
            row.name = bounty.label;
            row.value = bounty.value;
            g_modifierSections[0].push_back(row);
        }
        for (size_t i = 0; i < lines.size(); ++i)
        {
            if (lines[i].IsHeading()) continue;
            Row row;
            row.name = lines[i].label;
            row.value = lines[i].value;
            row.description = lines[i].description;
            g_modifierSections[0].push_back(row);
        }
        std::vector<HudRow> state;
        ReadHudRows(who, "StateText", state);
        // The fixed StateText layout is State, Goal, Encumbrance, Athletics.
        // Preserve blank rows while sorting so a missing caption cannot shift it.
        // State and Goal are visible data too: HealthText only carries the
        // medical summary (for example Normal), and can differ from StateText
        // (for example Defensive).
        if (state.size() >= 3 && state[0].top < state[1].top &&
            state[1].top < state[2].top &&
            (state.size() == 3 || state[2].top < state[3].top))
        {
            for (size_t i = 0; i < 3; ++i)
                if (!state[i].text.name.empty() && !state[i].text.value.empty())
                    g_modifierSections[1].push_back(state[i].text);
        }
        else
            Log::Write("Sheet: StateText has no unambiguous state, goal and encumbrance rows.");
        std::vector<HudRow> stats;
        ReadHudRows(who, "StatsText", stats);
        for (size_t i = 0; i < stats.size(); ++i)
            if (!stats[i].text.name.empty() && !stats[i].text.value.empty())
                g_modifierSections[1].push_back(stats[i].text);
        g_rows = g_modifierSections[g_modifierSection];
        const std::string name = Text::Clean(who->getName());
        const std::string faction = SonarCategories::CharacterFaction(who);
        g_subject = L10n::Format("character.details",
            faction.empty() ? L10n::T("target.unknown") : faction,
            name.empty() ? L10n::T("sonar.unnamed") : name);
        g_derivedOwner = who->getHandle();
        // Actions must remain reachable even if both native stat panels are empty.
        return true;
    }

    bool DerivedOwnerCurrent()
    {
        Character* who = g_derivedOwner.isValid() ? g_derivedOwner.getCharacter() : NULL;
        return who != NULL && who == Selected() &&
            who->getHandle().toString() == g_derivedOwner.toString();
    }

    void BuildActionRows()
    {
        g_modifierSections[2].clear();
        g_selfActions.clear();
        g_selfActionsAvailable = DerivedOwnerCurrent() &&
            SelfActions::Build(Selected(), g_selfActions);
        for (size_t i = 0; i < g_selfActions.size(); ++i)
        {
            Row row;
            row.name = g_selfActions[i].label;
            row.description = g_selfActions[i].description;
            g_modifierSections[2].push_back(row);
        }
        g_rows = g_modifierSections[2];
        g_index = 0;
    }

    std::string Guide()
    {
        if (g_derived && g_modifierSection == 2)
        {
            std::string text = L10n::Format("self.guide", g_subject,
                Text::Number(g_selfActions.size())) + ". " +
                L10n::Format("self.controls", Keys::KeyFor(Keys::Activate),
                    Keys::KeyFor(Keys::Describe), Keys::KeyFor(Keys::Back));
            if (!g_selfActionsAvailable || g_selfActions.empty())
                text += ". " + L10n::T(g_selfActionsAvailable ? "self.empty" : "self.unavailable");
            return text;
        }
        const std::string count = L10n::Format(
            g_rows.size() == 1 ? "sheet.count_one" : "sheet.count_many",
            L10n::T(g_derived ? (g_modifierSection == 0 ? "sheet.group_derived" :
                "sheet.group_current") : kGroups[g_group].key),
            Text::Number(g_rows.size()));
        return L10n::Format("sheet.append",
                            L10n::Format("sheet.append", g_derived ? g_subject : count,
                                g_derived ? count : g_subject),
                            Ring::Position(0, g_rows.size()));
    }

    std::string RowText(size_t rowIndex)
    {
        const Row& row = g_rows[rowIndex];
        if (g_derived && g_modifierSection == 2)
            return L10n::Format("sheet.append", row.name,
                Ring::Position(rowIndex + 1, g_rows.size()));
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

    void AnnounceSelection()
    {
        Character* who = Selected();
        if (g_index == 0 || who == NULL)
        {
            Announce();
            return;
        }
        const std::string name = Text::Clean(who->getName());
        const std::string text = L10n::Format("sheet.append",
            name.empty() ? L10n::T("sonar.unnamed") : name,
            RowText(g_index - 1));
        Log::Write("Sheet: character comparison: " + text);
        Speech::Say(text, Speech::Interrupt, "sheet-cursor");
    }

    void RequestSelection(int slot)
    {
        Character* before = Selected();
        if (::ou == NULL || ::ou->player == NULL || before == NULL) return;
        g_selectionOwner = before->getHandle();
        g_selectionSlot = slot;
        ::ou->player->selectPlayerCharacter(slot - 1, false, false);
        g_selectionPending = true;
        Log::Write("Sheet: requested native character slot " +
                   Text::Number(slot) + "; comparison queued.");
    }

    void RefreshSelection()
    {
        if (!g_selectionPending) return;
        g_selectionPending = false;

        Character* who = Selected();
        if (who == NULL)
        {
            Log::Write("Sheet: character slot " + Text::Number(g_selectionSlot) +
                       " left no selected character.");
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "sheet-no-character");
            g_selectionOwner.setNull();
            g_selectionSlot = 0;
            return;
        }

        // A configured visible C window normally follows the world selection.
        // If this modal selection reached it before the GUI's own update, use
        // the window's native handoff explicitly and retain its new owner for
        // closeCharacterStatsWindow.
        if (g_windowShown && Window(who) == NULL && g_selectionOwner.isValid())
        {
            Character* previous = g_selectionOwner.getCharacter();
            CharacterStatsWindow* window = Window(previous);
            if (window != NULL)
                window->autoChangeSelectedObject(who->getHandle());
        }
        if (g_windowShown) g_windowOwner = who->getHandle();

        if (!Build())
        {
            Log::Write("Sheet: failed to refresh character slot " +
                       Text::Number(g_selectionSlot) + ".");
            Speech::Say(L10n::T("sheet.unavailable"), Speech::Interrupt,
                        "sheet-unavailable");
            g_selectionOwner.setNull();
            g_selectionSlot = 0;
            return;
        }

        Log::Write("Sheet: character slot " + Text::Number(g_selectionSlot) +
                   " refreshed at group " + Text::Number(g_group) +
                   ", cursor " + Text::Number(g_index) + ".");
        AnnounceSelection();
        g_selectionOwner.setNull();
        g_selectionSlot = 0;
    }

    void Close(bool announce, int closingKey)
    {
        if (!g_open) return;
        const bool modifiers = g_derived;
        g_open = false;
        HideWindow();
        Modal::Leave(closingKey);
        g_rows.clear();
        g_subject.clear();
        g_index = 0;
        g_derived = false;
        g_modifierSections[0].clear();
        g_modifierSections[1].clear();
        g_modifierSections[2].clear();
        g_selfActions.clear();
        g_derivedOwner.setNull();
        g_selectionPending = false;
        g_selectionOwner.setNull();
        g_selectionSlot = 0;
        Log::Write("Sheet: closed.");
        if (announce)
        {
            Speech::Say(L10n::T(modifiers ? "sheet.modifiers_closed" : "sheet.closed"), Speech::Interrupt,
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
            // Opened BEFORE the reading, not after. The first version had
            // this the other way round, so the first group was always built
            // against a window that did not exist yet and never got its
            // description lines -- while every later group got a complaint in
            // the log. One ordering mistake wearing two different faces.
            ShowWindow(::ou->player->selectedCharacter, false);

            g_group = 0;
            if (!Build())
            {
                Modal::Abandon();
                g_rows.clear();
                Speech::Say(L10n::T("sheet.unavailable"), Speech::Interrupt,
                            "sheet-unavailable");
                return;
            }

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

    void OpenDerived()
    {
        try
        {
            if (g_open) return;

            Character* who = Selected();
            if (who == NULL)
            {
                Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                            "sheet-no-character");
                return;
            }

            if (!Modal::Enter("the derived statistics")) return;

            g_derived = true;
            g_modifierSection = 0;
            if (!BuildDerived())
            {
                g_derived = false;
                HideWindow();
                Modal::Abandon();
                g_rows.clear();
                Speech::Say(L10n::T("sheet.no_derived"), Speech::Interrupt,
                            "sheet-unavailable");
                return;
            }

            g_index = 0;
            g_open = true;
            Log::Write("Sheet: derived statistics opened with " +
                       Text::Number(g_rows.size()) + " rows.");
            Announce();
        }
        catch (...)
        {
            g_derived = false;
            HideWindow();
            Modal::Abandon();
            g_rows.clear();
            g_subject.clear();
            g_open = false;
            Log::Write("Sheet: failed while reading the derived statistics.");
            Speech::Say(L10n::T("sheet.unavailable"), Speech::Interrupt,
                        "sheet-unavailable");
        }
    }

    void Describe()
    {
        try
        {
            if (!g_open) return;

            // The guide is not a row and has nothing to describe.
            if (g_index == 0)
            {
                Speech::Say(g_derived && g_modifierSection == 2 ? Guide() :
                            L10n::T("sheet.no_description"), Speech::Interrupt,
                            "sheet-description");
                return;
            }

            const Row& row = g_rows[g_index - 1];
            // The old hover path never populated the panels. The stat table
            // owns the game's description even when no mouse has visited it.
            // Use its accessor (the static map itself is not exported), and
            // never mistake currentStatIdDescription, an ID, for prose.
            std::string text = row.description;
            if (!g_derived && row.stat != STAT_END)
            {
                CharacterStatsWindow::BuildStats();
                const CharacterStatsWindow::Stat* stat =
                    CharacterStatsWindow::getStat(row.stat);
                if (stat != NULL)
                {
                    text = Text::Clean(stat->description);
                    Log::Write("Sheet: native description id '" + stat->id + "'.");
                }
            }
            Log::Write("Sheet: description for '" + row.name + "': '" +
                       text + "'.");
            Speech::Say(text.empty()
                            ? L10n::T("sheet.no_description")
                            : L10n::Format("sheet.described", row.name, text),
                        Speech::Interrupt, "sheet-description");
        }
        catch (...)
        {
            Log::Write("Sheet: failed while asking for a description.");
            Speech::Say(L10n::T("sheet.no_description"), Speech::Interrupt,
                        "sheet-description");
        }
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;

            const int characterSlot = CharacterSlot(keyCode);
            if (!g_derived && characterSlot != 0 &&
                !shift && !control && !alt)
            {
                RequestSelection(characterSlot);
                return;
            }

            const Keys::Action action = Keys::Of(keyCode, shift);
            const Keys::Action verb =
                Keys::GameplayOf(keyCode, shift, control, alt);

            // The opening key closes it as well, which is what a hand already
            // resting on that key is going to do when the reading is done.
            if (action == Keys::Back ||
                verb == (g_derived ? Keys::Derived : Keys::Sheet))
            {
                Close(true, keyCode);
                return;
            }

            if (g_derived && !DerivedOwnerCurrent())
            {
                Close(false, keyCode);
                Speech::Say(L10n::T("self.changed"), Speech::Interrupt, "sheet-actions");
                return;
            }

            if (verb == Keys::Describe)
            {
                Describe();
                return;
            }

            if (g_derived &&
                (action == Keys::Increase || action == Keys::Decrease))
            {
                g_modifierSection = (g_modifierSection +
                    (action == Keys::Increase ? 1 : 2)) % 3;
                if (g_modifierSection == 2) BuildActionRows();
                else g_rows = g_modifierSections[g_modifierSection];
                g_index = 0;
                Announce();
                return;
            }

            if (g_derived && g_modifierSection == 2 && action == Keys::Activate &&
                !shift && !control && !alt)
            {
                if (g_index == 0 || g_index > g_selfActions.size())
                {
                    Announce();
                    return;
                }
                const SelfActions::Option option = g_selfActions[g_index - 1];
                std::string result;
                if (SelfActions::Request(Selected(), option, result))
                    Close(false, keyCode);
                else
                    BuildActionRows();
                Speech::Say(result, Speech::Interrupt, "sheet-actions");
                return;
            }

            if (!g_derived &&
                (action == Keys::Increase || action == Keys::Decrease))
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
        g_windowLogged = false;
        g_nameSourceLogged = false;
        g_namedByGame = false;
    }

    void Tick(bool eligible)
    {
        if (!g_open || !eligible) return;
        try
        {
            if (!g_derived && g_selectionPending)
            {
                RefreshSelection();
                return;
            }
            if (!g_derived) return;
            if (!DerivedOwnerCurrent())
            {
                Close(false, 0);
                Speech::Say(L10n::T("self.changed"), Speech::Interrupt, "sheet-actions");
            }
        }
        catch (...)
        {
            Log::Write("Sheet: owner check failed; closing V.");
            Close(false, 0);
        }
    }
}
