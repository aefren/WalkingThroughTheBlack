// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Config.h"
#include "KeyValues.h"
#include "Log.h"
#include "Text.h"

#include <cstdlib>

namespace
{
    const wchar_t* const kFileName = L"\\WalkingThroughTheBlack.cfg";

    bool g_ready = false;

    std::string g_language = "en";
    unsigned g_announceDelayMs = 3000;
    unsigned g_dedupeMs = 150;
    unsigned g_queueMax = 64;

    // On by default while the mod is still learning Kenshi's screens. It is the
    // only way a fault a blind player hears becomes something anybody can read.
    bool g_logScreens = true;

    // Thirty per cent, calibrated on the character editor: its character panel
    // fills two fifths of the screen and its appearance panel all of it, while
    // the race description, the race stats and the confirm button beneath them
    // are a quarter, a quarter and a tenth. The line falls in the gap between
    // those two groups, with room on either side.
    unsigned g_sectionPanelPercent = 30;

    // Two ways to reach every action, on purpose. Arrows are what a player
    // reaches for in a menu; tab is what they reach for when the arrows are
    // already spoken for. "numpad5" for "say that again" is the convention this
    // series has used since Fear & Hunger, with f1 next to it for keyboards
    // that have no keypad.
    std::string g_keyNext     = "arrowdown, tab";
    std::string g_keyPrevious = "arrowup";
    std::string g_keyFirst    = "home";
    std::string g_keyLast     = "end";

    // The arrows stay inside one panel of a screen; these move between panels.
    // Kenshi's own menus do nothing with page up and page down, and the shape
    // of the gesture is already familiar from every document a player reads.
    std::string g_keySectionNext     = "pagedown";
    std::string g_keySectionPrevious = "pageup";
    std::string g_keyDecrease = "arrowleft";
    std::string g_keyIncrease = "arrowright";

    // Backspace and NOT escape, which is the obvious choice and the wrong one.
    //
    // Kenshi reads the keyboard twice: MyGUI gets it through injectKeyPress,
    // and the game's own InputHandler gets it straight from OIS. The mod can
    // only take the first one. Escape is handled on the second path, so binding
    // "go back" to it fires both -- the mod closes the advanced options window
    // and Kenshi closes the whole new-game screen behind it, and the player who
    // wanted one step back lands on the main menu.
    //
    // Backspace means nothing to Kenshi outside a text field, so it does one
    // thing. Inside a text field it deletes a character, which is why the edit
    // handler leaves it alone.
    std::string g_keyBack     = "backspace";
    std::string g_keyActivate = "return, numpadenter, space";
    std::string g_keyRepeat   = "numpad5, f1";

    // Phase 2 HUD queries. S is also a camera key in Kenshi. H moves an editor
    // gizmo, which is harmless in ordinary play but must not happen alongside
    // a health query. Both therefore appear in the runtime block list along
    // with the other five camera keys. Shift+T keeps plain T available.
    std::string g_keyCharacterStatus = "s";
    std::string g_keyHealth = "h";
    std::string g_keyTimeMoney = "shift+t";
    std::string g_keyPause = "space";
    std::string g_keySpeedNormal = "f2";
    std::string g_keySpeedFast = "f3";
    std::string g_keySpeedFastest = "f4";
    std::string g_keySonar = "alt+a";
    std::string g_keySonarOrder = "return, numpadenter";
    std::string g_keySonarActions = "shift+return, shift+numpadenter";
    bool g_sonarProbeAllOrders = false;

    // Alt+D for the dialogue log, next to Alt+A for the nearby-object list.
    // Plain D is a camera key and is already taken out of Kenshi's command map,
    // so the modified pair are the two things Alt does in this mod: look
    // around you, and hear what you missed.
    std::string g_keyJournal = "alt+d";
    bool g_journalSpeak = true;

    // A hundred lines is roughly an evening of a small squad in a quiet place
    // and a few minutes of a fight in a busy one. Kept small on purpose: this
    // is what you missed, not an archive.
    unsigned g_journalHistory = 100;
    unsigned g_sonarRadiusMetres = 100;
    unsigned g_sonarMaxResults = 200;
    unsigned g_sonarUnitsPerMetre = 100;
    unsigned g_sonarNorthOffsetDegrees = 0;
    bool g_sonarBuildingsInteractableOnly = true;
    std::string g_sonarResourceNames = "resource";
    std::string g_sonarExcludedBuildings = "(invisible), 16851-gamedata.base";
    std::string g_blockedGameplayKeys = "q, w, e, a, s, d, h";

    // Clamps rather than rejects, and says so in the log. A player who typed
    // 999999 gets the maximum and an explanation, not silence and no clue.
    void ReadNumber(const KeyValues::Map& values, const char* key,
                    unsigned lowest, unsigned highest, unsigned& target)
    {
        const KeyValues::Map::const_iterator found = values.find(key);
        if (found == values.end())
        {
            return;
        }

        char* end = NULL;
        const unsigned long parsed = std::strtoul(found->second.c_str(), &end, 10);
        if (end == found->second.c_str() || (end != NULL && *end != '\0'))
        {
            Log::Write(std::string("Config: ") + key + " is not a number ('" +
                       found->second + "'); keeping " + Text::Number(target) + ".");
            return;
        }

        unsigned value = static_cast<unsigned>(parsed);
        if (parsed > highest)
        {
            value = highest;
        }
        if (value < lowest)
        {
            value = lowest;
        }
        if (value != parsed)
        {
            Log::Write(std::string("Config: ") + key + "=" + found->second +
                       " is out of range; using " + Text::Number(value) + ".");
        }
        target = value;
    }

    // Anything but "false", "no", "0" or "off" counts as on. A setting a player
    // half-edited should fail towards saying more, not towards silence.
    void ReadFlag(const KeyValues::Map& values, const char* key, bool& target)
    {
        const KeyValues::Map::const_iterator found = values.find(key);
        if (found == values.end())
        {
            return;
        }
        const std::string& value = found->second;
        target = !(value == "false" || value == "no" || value == "0" || value == "off");
    }

    // An empty value is a deliberate "unbind this", not a mistake, so it is
    // kept. Only a missing line falls back to the default.
    void ReadText(const KeyValues::Map& values, const char* key, std::string& target)
    {
        const KeyValues::Map::const_iterator found = values.find(key);
        if (found != values.end())
        {
            target = found->second;
        }
    }
}

namespace Config
{
    void Init(const std::wstring& folder)
    {
        if (g_ready || folder.empty())
        {
            return;
        }
        g_ready = true;

        try
        {
            KeyValues::Map values;
            if (!KeyValues::Read(folder + kFileName, values))
            {
                Log::Write("Config: no WalkingThroughTheBlack.cfg; using defaults.");
                return;
            }

            const KeyValues::Map::const_iterator language = values.find("language");
            if (language != values.end() && !language->second.empty())
            {
                g_language = language->second;
            }

            ReadNumber(values, "announce_delay_ms", 0, 60000, g_announceDelayMs);
            ReadNumber(values, "dedupe_ms", 0, 5000, g_dedupeMs);
            ReadNumber(values, "speech_queue_max", 1, 1024, g_queueMax);

            ReadFlag(values, "log_screens", g_logScreens);
            ReadNumber(values, "section_panel_percent", 1, 100, g_sectionPanelPercent);
            ReadNumber(values, "sonar_radius_metres", 1, 1000, g_sonarRadiusMetres);
            ReadNumber(values, "sonar_max_results", 1, 1000, g_sonarMaxResults);
            ReadNumber(values, "sonar_units_per_metre", 1, 1000,
                       g_sonarUnitsPerMetre);
            ReadNumber(values, "sonar_north_offset_degrees", 0, 359,
                       g_sonarNorthOffsetDegrees);
            ReadFlag(values, "sonar_buildings_interactable_only",
                     g_sonarBuildingsInteractableOnly);
            ReadText(values, "sonar_resource_names", g_sonarResourceNames);
            ReadText(values, "sonar_excluded_buildings",
                     g_sonarExcludedBuildings);

            ReadText(values, "key_next",     g_keyNext);
            ReadText(values, "key_previous", g_keyPrevious);
            ReadText(values, "key_first",    g_keyFirst);
            ReadText(values, "key_last",     g_keyLast);
            ReadText(values, "key_section_next",     g_keySectionNext);
            ReadText(values, "key_section_previous", g_keySectionPrevious);
            ReadText(values, "key_decrease", g_keyDecrease);
            ReadText(values, "key_increase", g_keyIncrease);
            ReadText(values, "key_back",     g_keyBack);
            ReadText(values, "key_activate", g_keyActivate);
            ReadText(values, "key_repeat",   g_keyRepeat);
            ReadText(values, "key_character_status", g_keyCharacterStatus);
            ReadText(values, "key_health",           g_keyHealth);
            ReadText(values, "key_time_money",       g_keyTimeMoney);
            ReadText(values, "key_pause",            g_keyPause);
            ReadText(values, "key_speed_normal",     g_keySpeedNormal);
            ReadText(values, "key_speed_fast",       g_keySpeedFast);
            ReadText(values, "key_speed_fastest",    g_keySpeedFastest);
            ReadText(values, "key_sonar",            g_keySonar);
            ReadText(values, "key_sonar_order",      g_keySonarOrder);
            ReadText(values, "key_sonar_actions",    g_keySonarActions);
            ReadFlag(values, "sonar_probe_all_orders", g_sonarProbeAllOrders);
            ReadText(values, "key_journal",          g_keyJournal);
            ReadFlag(values, "journal_speak", g_journalSpeak);
            ReadNumber(values, "journal_history", 1, 1000, g_journalHistory);
            ReadText(values, "blocked_gameplay_keys", g_blockedGameplayKeys);

            Log::Write("Config: language=" + g_language +
                       ", announce_delay_ms=" + Text::Number(g_announceDelayMs) +
                       ", dedupe_ms=" + Text::Number(g_dedupeMs) +
                       ", speech_queue_max=" + Text::Number(g_queueMax) + ".");
        }
        catch (...)
        {
            Log::Write("Config: unexpected failure while reading the file; using defaults.");
        }
    }

    const std::string& Language()     { return g_language; }
    unsigned AnnounceDelayMs()        { return g_announceDelayMs; }
    unsigned DedupeMs()               { return g_dedupeMs; }
    unsigned QueueMax()               { return g_queueMax; }

    bool LogScreens()                 { return g_logScreens; }
    unsigned SectionPanelPercent()    { return g_sectionPanelPercent; }

    const std::string& KeyNext()      { return g_keyNext; }
    const std::string& KeyPrevious()  { return g_keyPrevious; }
    const std::string& KeyFirst()     { return g_keyFirst; }
    const std::string& KeyLast()      { return g_keyLast; }
    const std::string& KeySectionNext()     { return g_keySectionNext; }
    const std::string& KeySectionPrevious() { return g_keySectionPrevious; }
    const std::string& KeyDecrease()  { return g_keyDecrease; }
    const std::string& KeyIncrease()  { return g_keyIncrease; }
    const std::string& KeyBack()      { return g_keyBack; }
    const std::string& KeyActivate()  { return g_keyActivate; }
    const std::string& KeyRepeat()    { return g_keyRepeat; }
    const std::string& KeyCharacterStatus() { return g_keyCharacterStatus; }
    const std::string& KeyHealth()          { return g_keyHealth; }
    const std::string& KeyTimeMoney()       { return g_keyTimeMoney; }
    const std::string& KeyPause()           { return g_keyPause; }
    const std::string& KeySpeedNormal()     { return g_keySpeedNormal; }
    const std::string& KeySpeedFast()       { return g_keySpeedFast; }
    const std::string& KeySpeedFastest()    { return g_keySpeedFastest; }
    unsigned SonarRadiusMetres()            { return g_sonarRadiusMetres; }
    unsigned SonarMaxResults()              { return g_sonarMaxResults; }
    unsigned SonarUnitsPerMetre()           { return g_sonarUnitsPerMetre; }
    unsigned SonarNorthOffsetDegrees()      { return g_sonarNorthOffsetDegrees; }
    bool SonarBuildingsInteractableOnly()
                                            { return g_sonarBuildingsInteractableOnly; }
    const std::string& SonarResourceNames() { return g_sonarResourceNames; }
    const std::string& SonarExcludedBuildings()
                                            { return g_sonarExcludedBuildings; }
    const std::string& KeySonar()            { return g_keySonar; }
    const std::string& KeySonarOrder()       { return g_keySonarOrder; }
    const std::string& KeySonarActions()     { return g_keySonarActions; }
    bool SonarProbeAllOrders()              { return g_sonarProbeAllOrders; }
    const std::string& KeyJournal()          { return g_keyJournal; }
    bool JournalSpeak()                     { return g_journalSpeak; }
    unsigned JournalHistory()               { return g_journalHistory; }
    const std::string& BlockedGameplayKeys(){ return g_blockedGameplayKeys; }
}
