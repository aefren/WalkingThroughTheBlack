// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Every tunable number in one place, readable from a plain text file next to
// the DLL: WalkingThroughTheBlack.cfg.
//
// The rule this exists to enforce, inherited from three previous mods: a
// constant a player might want to change is a constant that does NOT live in
// the code. Cadences, delays, ranges and volumes are personal -- what is
// comfortable for one screen-reader user is unbearable for another -- and
// nobody is going to rebuild a DLL to try 200 milliseconds instead of 150.
//
// Every value has a compiled-in default, so a missing or half-edited file is
// never a failure. Out-of-range numbers are clamped, not rejected.
namespace Config
{
    // Reads the file if it is there. Safe to call once; later calls are ignored.
    void Init(const std::wstring& folder);

    // Language for what the mod SAYS. English by default; see L10n.
    const std::string& Language();

    // How long after the plugin loads the startup announcement is spoken.
    // Kenshi's window is still being announced by the reader when we load, and
    // a line spoken into that gap is lost even though Tolk reports success.
    unsigned AnnounceDelayMs();

    // De-duplication window in the speech layer: identical text within it is
    // spoken once. Two independent hooks describing the same event in the same
    // frame is the normal case, not the exception.
    unsigned DedupeMs();

    // Safety valve on the queued channel. Not a design limit -- the FIFO drops
    // nothing under any sane load -- but an unbounded queue in a game that can
    // fire hundreds of events in a second is a mod that talks for two minutes
    // about what already happened.
    unsigned QueueMax();

    // The keys that drive the keyboard cursor over Kenshi's menus. Each one is
    // a comma-separated LIST, because there is no single right answer: a
    // laptop has no numeric keypad, and every blind player's keyboard already
    // carries their screen reader's own layer of shortcuts. Names are MyGUI's,
    // lowercased; Keys parses them and reports anything it does not recognise.
    // Write out everything the cursor can see on a screen, the first time it
    // arrives there, one line per item.
    //
    // This is the mod's own black box. A blind player reporting "it skips the
    // difficulty" cannot describe a widget tree, and the mod cannot be asked to
    // reproduce it on somebody else's machine. The log can: it says what was
    // found, what type it was, what it was going to be called and in what
    // order. Kenshi has 52 screens and the log is how the other 51 get read
    // without guessing.
    bool LogScreens();

    // How much of the screen's height a panel must fill before the cursor
    // treats it as a place of its own, as a percentage.
    //
    // Measured from the layout and never from what is inside the panel. An
    // earlier version counted items, which looked equivalent and was not:
    // Kenshi rebuilds the race stats and the appearance sliders for every race,
    // so panels crossed an item threshold in one direction for a Greenlander
    // and the other for a Skeleton, and the sections moved under a player who
    // had just learnt them. Geometry does not move.
    //
    // Lower it for more sections, raise it for fewer. A screen with fewer than
    // two such panels is never divided at all.
    unsigned SectionPanelPercent();

    const std::string& KeyNext();
    const std::string& KeyPrevious();
    const std::string& KeyFirst();
    const std::string& KeyLast();
    const std::string& KeySectionNext();
    const std::string& KeySectionPrevious();
    const std::string& KeyDecrease();
    const std::string& KeyIncrease();
    const std::string& KeyBack();
    const std::string& KeyActivate();
    const std::string& KeyRepeat();

    // In-game HUD queries. Unlike the menu cursor, these are read from OIS so
    // they work without stealing MyGUI's keyboard focus from Kenshi.
    const std::string& KeyCharacterStatus();
    const std::string& KeyHealth();
    const std::string& KeyTimeMoney();
    const std::string& KeyPause();
    const std::string& KeySpeedNormal();
    const std::string& KeySpeedFast();
    const std::string& KeySpeedFastest();

    // The world sonar. The coordinate-to-metre ratio is deliberately exposed:
    // it is a reverse-engineered engine convention that must remain calibratable
    // rather than masquerading as an immutable fact.
    unsigned SonarRadiusMetres();
    unsigned SonarMaxResults();
    unsigned SonarUnitsPerMetre();

    // Rotation applied to the spoken heading, in degrees. Kenshi's recovered
    // API names no world axis, so the sonar calls +Z north and +X east -- the
    // handedness its clock positions already use. The heading is internally
    // consistent either way; this setting exists so that the day somebody can
    // confirm where true north is, the eight labels move onto it without a new
    // DLL. Same reasoning as SonarUnitsPerMetre, same kind of unknown.
    unsigned SonarNorthOffsetDegrees();

    // Whether the buildings list drops everything the player cannot do
    // anything with. Kenshi files carpets, ceiling lamps, signs and wall
    // fittings as buildings exactly like it files doors, beds, shop counters
    // and machines, so an unjudged list is mostly scenery. On by default; the
    // setting exists because the judgement is ours and the player may disagree
    // with it about some particular thing.
    bool SonarBuildingsInteractableOnly();

    // Name fragments that mark a building as an ore deposit, comma separated
    // and matched without case. Kenshi files a copper node exactly as it files
    // a workbench and no flag tells them apart, so the name is what is left --
    // and a name is language-shaped, which is precisely why this is a setting
    // and not a constant.
    const std::string& SonarResourceNames();

    // Buildings the list must never offer, by name fragment or by FCS id,
    // comma separated and matched without case.
    //
    // Kenshi plants invisible markers so its characters know where to sit,
    // sleep and stand guard. They are buildings, they are usable, they report
    // that they are physically there and visible, and there is nothing at the
    // place they name. No flag tells them apart, so they are excluded by
    // identity -- and by both kinds of identity, because a name is readable but
    // translated and an id is permanent but unreadable.
    const std::string& SonarExcludedBuildings();

    const std::string& KeySonar();

    // Inside the nearby-object list: order the selected characters towards the
    // row, and ask the game what else can be done to it.
    //
    // These are the sonar's two verbs and they mirror Kenshi's mouse exactly:
    // the first is a right click on the thing, the second a shifted right
    // click, which is the click that opens Kenshi's own menu of orders.
    const std::string& KeySonarOrder();
    const std::string& KeySonarActions();

    // Whether opening that list also asks the game about every task it knows
    // and writes the answers to the log.
    //
    // The list of orders a player can be offered is our reading of which of
    // Kenshi's 291 internal tasks belong to a person rather than to the AI,
    // and this is the only way to check that reading against the game instead
    // of against ourselves. It costs one sweep per opening and says nothing
    // out loud.
    bool SonarProbeAllOrders();

    // Kenshi's own message log, the DIALOGUE tab of the window M opens.
    //
    // Whether every line the game writes there is spoken as it arrives. On by
    // default, because that log is where a blind player finds out that they
    // arrived, that somebody spoke to them or that a squad was attacked --
    // none of which the game says out loud otherwise. It is a setting because
    // a busy town writes a lot of lines and the player is the only one who can
    // say how many is too many.
    bool JournalSpeak();

    // How many of those lines are kept for the review list. The history is the
    // mod's own copy: Kenshi renders the whole log into a single edit box, and
    // reading a box like that back is a different piece of work.
    unsigned JournalHistory();

    // Opens the review list over that history, and closes it again.
    const std::string& KeyJournal();

    // Keys removed from Kenshi's GLOBAL command map while the HUD exists.
    // This is runtime-only: the player's own key configuration is never saved
    // or rewritten by the mod.
    const std::string& BlockedGameplayKeys();
}
