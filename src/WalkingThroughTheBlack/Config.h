// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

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
    struct CombatRadarSettings
    {
        unsigned radiusMetres, groupMetres, nearMetres, nearMs, farMs, staggerMs, scanSeconds;
        float panningStrength, pitchScale;
        unsigned pitchDistanceMetres, fadeMetres, otherFloorLowPassHz;
    };
    const CombatRadarSettings& GetCombatRadarSettings(bool fighting);

    struct SettingValue
    {
        std::string key;
        std::string value;
    };

    struct PositionalAudioSettings
    {
        float panningStrength;
        float pitchScale;
        unsigned pitchDistanceMetres;
        unsigned fadeMetres;
        unsigned nearMetres;
        unsigned nearMs;
        unsigned farMs;
        unsigned staggerMs;
    };

    bool TimeSpeak();
    bool WeatherSpeak();
    unsigned EnvironmentPollMs();
    unsigned WeatherSettleMs();
    // Exact FCS ids or model basenames, comma-separated. No substring matching.
    const std::string& StairModels();
    unsigned StairOwnerRadiusMetres();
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

    // How long the mod keeps watching for the pause to actually change before
    // it says anything, in thousandths of a second.
    //
    // The pause key is Kenshi's, not ours: the mod only hears the press and
    // then reports what the world did about it. Reading the state straight
    // after the press reads the state from BEFORE the press, so what it says
    // stops alternating with what the player pressed -- which is worse than
    // silence, because a wrong "paused" is indistinguishable from a right one.
    // Turn it up if the announcement ever lags the key; turning it to zero
    // restores the old single-look behaviour.
    unsigned PauseSettleMs();
    // Active UI time allowed for the requested native loot windows to appear.
    unsigned LootWaitMs();
    // Provisional spatial pickup limit for resources and downed characters.
    // Reading their inventories is independent of this limit.
    unsigned LootPickupMetres();

    // Cancel the selected characters' current movement and confirm it aloud.
    // R is Kenshi's own default; the mod calls the same public operation so a
    // rebound accessibility key remains truthful rather than merely narrating
    // a command the game may not have received.
    const std::string& KeyStopMovement();
    const std::string& KeyWalkSpeedNext();
    const std::string& KeyWalkSpeedPrevious();
    const std::string& KeySneak();
    const std::string& KeySneakStatus();
    const std::string& KeySneakLight();
    unsigned SneakStatusSettleMs();
    const std::string& KeyBehaviour();
    const std::string& KeyJobs();
    const std::string& KeyJobsToggle();
    const std::string& KeyJobsRemove();
    const std::string& KeyJobsUp();
    const std::string& KeyJobsDown();

    // The world sonar. The coordinate-to-metre ratio is deliberately exposed:
    // it is a reverse-engineered engine convention that must remain calibratable
    // rather than masquerading as an immutable fact.
    const std::string& KeyMarkerMenu();
    const std::string& KeyMarkerPrevious();
    const std::string& KeyMarkerNext();
    float MarkerPanningStrength();
    float MarkerPitchScale();
    unsigned MarkerPitchDistanceMetres();
    unsigned MarkerFadeMetres();
    unsigned MarkerNearMetres();
    unsigned MarkerNearMs();
    unsigned MarkerFarMs();
    unsigned MarkerStaggerMs();
    PositionalAudioSettings GetPositionalAudioSettings();
    void ApplyPositionalAudioSettings(const PositionalAudioSettings& settings);
    bool SavePositionalAudioSettings(const PositionalAudioSettings& settings);
    bool LoadSettingOverrides(std::vector<SettingValue>& settings);
    bool SaveSettingValues(const std::vector<SettingValue>& settings);
    unsigned RegionPitchDistanceMetres();
    unsigned RegionFadeMetres();
    unsigned SonarRadiusMetres();
    unsigned SonarMaxResults();
    unsigned SonarDoubleTapMs();
    bool SonarLocationBefore();
    void ApplySonarLocationBefore(bool before);
    unsigned SonarMiscMaxResults();
    unsigned SonarUnitsPerMetre();

    // Rotation applied to the spoken heading, in degrees. Kenshi's recovered
    // API names no world axis, so the sonar uses +Z as its north reference
    // and -X as east, consistent with Ogre's right-handed camera. The offset
    // rotates all eight labels when true north can be confirmed; the screen's
    // left/right convention is fixed and must never depend on this setting.
    unsigned SonarNorthOffsetDegrees();

    // Legacy setting, still parsed for compatibility. Unassigned physical
    // buildings now go to Misc under either value.
    bool SonarBuildingsInteractableOnly();

    // Name fragments that mark a building as an ore deposit, comma separated
    // and matched without case. Kenshi files a copper node exactly as it files
    // a workbench and no flag tells them apart, so the name is what is left --
    // and a name is language-shaped, which is precisely why this is a setting
    // and not a constant.

    // Exact names or FCS ids, comma separated, ignoring case and whitespace.
    // Resource detection uses a name-fragment rule for its own sonar category.
    const std::string& SonarNavigationStructures();
    const std::string& SonarEnvironmentalObjects();
    const std::string& SonarInteractableObjects();
    const std::string& SonarContainers();
    const std::string& SonarTrading();
    const std::string& SonarStationaryWeapons();
    const std::string& SonarBuildings();
    const std::string& SonarMisc();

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
    const std::string& KeySonarSettings();
    const std::string& KeySonarCategoryPrevious();
    const std::string& KeySonarCategoryNext();
    const std::string& KeySonarCategoryNeutrals();
    const std::string& KeySonarCategoryHostiles();
    const std::string& KeySonarCategoryResources();
    const std::string& KeySonarCategoryInteractables();
    const std::string& KeySonarCategoryContainers();
    const std::string& KeySonarCategoryItems();
    const std::string& KeySonarCategoryBuildings();
    const std::string& KeySonarCategoryNavigation();
    const std::string& KeySonarItemPrevious();
    const std::string& KeySonarItemNext();
    const std::string& KeySonarAllyPrevious();
    const std::string& KeySonarAllyNext();

    // World-target verbs: normal right-click, Alt+right-click for theft,
    // explicit movement, and the held-right menu.
    const std::string& KeySonarOrder();
    const std::string& KeySonarSteal();
    const std::string& KeySonarGoTo();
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
    const std::string& KeyNotices();
    bool NoticesSpeak();
    unsigned NoticesHistory();
    unsigned NoticesRepeatMs();
    unsigned NoticesPingVolume();

    // Kenshi's own key for its stats window. The mod takes it over and the
    // window stays shut: see blocked_gameplay_keys.
    const std::string& KeySheet();

    // The derived statistics, and the key that asks any list for the
    // game's own description of the row it is on.
    const std::string& KeyDerived();
    const std::string& KeyTargetStats();
    const std::string& KeyDescribe();

    // What the character is carrying. Kenshi's own key, taken over.
    const std::string& KeyPack();
    const std::string& KeyResearch();
    const std::string& KeySquad();
    const std::string& KeyMap();
    const std::string& KeyProspect();
    const std::string& KeyBuild();
    const std::string& KeyBuildSectionNext();
    const std::string& KeyBuildSectionPrevious();
    const std::string& KeyBuildNext();
    const std::string& KeyBuildPrevious();
    const std::string& KeyBuildLeft();
    const std::string& KeyBuildRight();
    const std::string& KeyBuildActivate();
    const std::string& KeyBuildDescribe();
    const std::string& KeyBuildNearby();
    const std::string& KeyBuildRepeat();
    const std::string& KeyBuildClose();
    const std::string& KeyBuildUndo();
    const std::string& KeyBuildFinish();
    const std::string& KeyBuildFloorUp();
    const std::string& KeyBuildFloorDown();
    const std::string& KeyBuildRotateLeft();
    const std::string& KeyBuildRotateRight();
    const std::string& KeyBuildHeightUp();
    const std::string& KeyBuildHeightDown();
    const std::string& KeyBuildTiltUp();
    const std::string& KeyBuildTiltDown();
    const std::string& KeyBuildHome();
    unsigned BuildStepMetres();
    unsigned BuildWaitMs();
    unsigned BuildNearbyRadiusMetres();
    unsigned BuildNearbyMax();
    float BuildRotationDegrees();
    float BuildHeightStep();
    float BuildTiltDegrees();
    const std::string& KeyResearchRemove();
    const std::string& KeyResearchUp();
    const std::string& KeyResearchDown();

    // Whether reading the sheet also puts Kenshi's own stats window on screen.
    //
    // Not for the player who cannot see it: for the one who can. It is the
    // only way to hold what the mod says against what the game shows, row by
    // row, and the first session with it found two places where they differ.
    bool SheetShowWindow();

    // The watcher: the half of the mod that speaks without being asked.
    //
    // Everything it reports is written into the journal history whatever these
    // say, so turning speech down never costs the player the information --
    // only the interruption. That is the whole reason the two are separate
    // settings.
    bool WatchSpeak();

    // How long a change has to hold before it counts as having happened.
    //
    // Kenshi's combat mode flickers around a fight, so a watcher without this
    // reports the flicker instead of the fight. It is the first dial to turn
    // if the mod ever chatters, and the one to turn down if it feels slow.
    // Death ignores it: that cannot flicker and must never wait.
    unsigned WatchSettleMs();

    // How many events may be spoken in one frame. The rest are recorded and
    // counted out loud ("four more events"), never silently dropped: a squad
    // of ten entering a fight is twenty seconds of speech during which the
    // fight carries on without the player.
    unsigned WatchMaxSpoken();

    // Timed enemy scans and greedy fixed-radius circles. Independent of the
    // squad's health/task watcher; audio reuses the marker spatial settings.
    unsigned WatchScanSeconds();
    const std::string& KeyHostileWatchToggle();
    const std::string& KeyHostileWatchScan();
    const std::string& KeyCombatWatchToggle();
    const std::string& KeyCombatWatchScan();
    const std::string& KeyCombatFightingScan();
    const std::string& KeyCombatFightingToggle();
    const std::string& KeyCombatFeedbackToggle();
    unsigned CombatWatchRadiusMetres();
    unsigned CombatWatchGroupMetres();
    unsigned CombatWatchNearMetres();
    unsigned CombatWatchNearMs();
    unsigned CombatWatchFarMs();
    unsigned CombatWatchStaggerMs();
    unsigned CombatWatchScanSeconds();
    const std::string& KeyNeutralWatchToggle();
    const std::string& KeyNeutralWatchScan();
    unsigned NeutralWatchRadiusMetres();
    unsigned NeutralWatchGroupMetres();
    unsigned NeutralWatchStaggerMs();
    unsigned NeutralWatchScanSeconds();
    const std::string& KeyAnimalWatchToggle();
    const std::string& KeyAnimalWatchScan();
    unsigned AnimalWatchRadiusMetres();
    unsigned AnimalWatchGroupMetres();
    unsigned AnimalWatchStaggerMs();
    unsigned AnimalWatchScanSeconds();
    const std::string& KeyAllyWatchToggle();
    const std::string& KeyAllyWatchScan();
    unsigned AllyWatchRadiusMetres();
    unsigned AllyWatchGroupMetres();
    unsigned AllyWatchStaggerMs();
    unsigned AllyWatchScanSeconds();
    unsigned HostileWatchRadiusMetres();
    unsigned RadarOtherFloorLowPassHz();
    unsigned MarkerSelectionOtherFloorLowPassHz();
    unsigned HostileWatchGroupMetres();
    unsigned HostileWatchNearMetres();
    unsigned HostileWatchMediumMetres();
    unsigned HostileWatchStaggerMs();

    // Blood levels worth a word, as percentages of the character's own
    // maximum, highest first.
    //
    // A percentage and not a raw value on purpose. getMaxBlood is the game's
    // own scale for that character, so a ratio rests on nothing anybody had to
    // guess at -- which is the sonar_units_per_metre lesson applied before the
    // fact rather than after it. Only downward crossings are spoken; healing
    // back up releases the band silently so that bleeding again is news again.
    const std::string& WatchBloodPercents();

    // How often the selected character's raw medical numbers go to the log,
    // in seconds; zero turns it off.
    //
    // This is a measuring instrument, not a feature. Hunger is announced
    // through Kenshi's own isReallyHungry() because the unit of the raw value
    // is unknown, and the only thing that will ever change that is having a
    // session's worth of readings to look at.
    unsigned WatchVitalsLogSeconds();

    // The world explorer: a cursor pushed across the world with the camera on
    // it, and Kenshi's own mouse pointer riding along.
    //
    // The two step sizes are what an arrow key is worth, plain and with shift.
    // They are metres, and they are settings for the ordinary reason plus one
    // of this module's own: how far a step should be depends on whether the
    // player is picking their way through a room or crossing a town, and no
    // default is right for both.
    unsigned ExplorerStepMetres();
    unsigned ExplorerLongStepMetres();

    // How many of the things in view get named before the list stops. The
    // count is always said in full; this is how much of it is read out.
    unsigned ExplorerViewMax();

    // How far the view key looks for LANDMARKS -- settlements -- in metres,
    // and how many of them it names.
    //
    // Landmarks are exempt from the neighbourhood radius the rest of the view
    // uses, and that exemption is the point of them. It is the same rule the
    // sonar already applies to your own squad: a thing you would want to be
    // told about at three hundred metres must not be cut by a radius chosen
    // for furniture.
    //
    // It exists because the view key was measured failing at exactly this. The
    // Hub sat on screen, plainly visible, a couple of hundred metres out, and
    // the key answered "2 things in view: Leaf, Iron Resource" -- because the
    // sweep is a hundred-metre sphere and the town was outside it, so it never
    // became a candidate for the visibility test at all. And when the cursor
    // had been pushed eighty metres towards the town, the same key answered
    // twenty-nine things and named the Longhouse, the Outhouse and the Small
    // Shack. Correct by the code and unreadable from outside.
    //
    // Naming the town rather than its furniture is also the honest answer to
    // the question. A sighted player looking that way does not see an outhouse
    // at a hundred and thirty-four metres. They see the Hub.
    unsigned ExplorerLandmarkRadiusMetres();
    unsigned ExplorerLandmarkMax();

    // Inclusive upper bound for Very near, below the Near upper bound.
    unsigned ExplorerViewVeryNearMetres();

    // Exclusive upper bounds, in spoken horizontal metres from the selected
    // character. Must increase; invalid combinations restore all three defaults.
    unsigned ExplorerViewNearMetres();
    unsigned ExplorerViewMediumMetres();
    unsigned ExplorerViewFarMetres();

    // How far from the cursor Kenshi's picking ray is allowed to land and
    // still be called "what is at the cursor", in metres.
    //
    // The ray is aimed at the cursor, so a hit that belongs to the cursor lands
    // on it: a barrel is struck on its near face, a person on the chest. A hit
    // that stops well short is a wall between the camera and the point, and
    // naming that would repeat the Camp-Bed-over-empty-ground lie by another
    // route. A setting because the right slack depends on how big the things
    // around you are, and because it is the dial to turn if the explorer ever
    // goes quiet over something that is plainly there.
    unsigned ExplorerFocusToleranceMetres();

    // Whether the explorer moves Kenshi's own mouse pointer onto the cursor.
    //
    // This is what naming an object rests on, and it is not optional in the
    // way it sounds. The physics ray that names things is fired at a screen
    // coordinate, but measurement showed that argument is not what steers it
    // -- an identical hit came back whether the argument was in pixels or in
    // screen fractions. What the ray actually follows is Kenshi's own live
    // pointer, which this setting is what writes. With it off the explorer
    // does not attempt a guess: it speaks terrain only, exactly as it did
    // before the ray existed. It writes the pointer position and NEVER a
    // button, says nothing out loud either way, and also buys the native
    // mouse scan kept beside the ray in the log for comparison.
    bool ExplorerMousePointer();

    // Navigation feedback. Arrival is measured horizontally; a failed or
    // non-progressing path gets this many unpaused seconds before a queued
    // warning, repeated at that interval. Never cancels the player's orders.
    unsigned MovementArrivalMetres();
    unsigned MovementFailureSeconds();

    // The box the explorer names things in, around its cursor, in metres:
    // half-width on the flat and half-height up and down.
    //
    // This is deliberately a BOX and not the sphere the game's own query takes,
    // because the two dimensions answer different questions. A metre across is
    // "what is standing on this spot". The vertical reach is what finds the
    // person on the beam, the walkway or the raised deck above it, and two
    // metres of it is roughly a person's height.
    //
    // It exists because a ray cannot do this and never will: it stops at the
    // first solid thing between the camera and the point, so a fallen beam
    // across a shack hides everybody behind it. A volume query asks the game
    // what is in a space and does not care what is in the way.
    //
    // The claim it makes is weaker than the ray's on purpose, and the wording
    // keeps them apart. The ray says what IS at the cursor, because it touched
    // it. This says what is NEAR the cursor. Collapsing the two is what made
    // the discarded proximity search announce a Camp Bed over empty ground.
    unsigned ExplorerNearbyRadiusMetres();
    unsigned ExplorerNearbyHeightMetres();
    // Legacy setting: zero disables Nearby; positive values seed the query
    // capacity but never limit how many objects are detected or spoken.
    unsigned ExplorerNearbyMax();

    // Whether the explorer names the settlement and the region on every
    // reading, or only when one of them has changed.
    //
    // Off by default, and that default is the feature rather than a saving. A
    // step is one metre and a town is hundreds across, so these two clauses
    // are identical on press after press: said every time they become the part
    // of the line nobody hears, and they sit at the end, where the bearing is.
    // Said only on change, silence carries "still where you were" and hearing
    // a region name means a border was just crossed -- which is a thing no
    // other part of the mod can tell a blind player.
    //
    // On for anyone who would rather have the full context every time, and for
    // anyone checking the two against what Alt+L says.
    bool ExplorerRepeatLocation();

    // How much of a settlement's claimed radius counts as being IN it, as a
    // percentage.
    //
    // Kenshi's own answer to "which town contains this point" is the town's
    // whole territory, and for the Hub that is 250 metres -- which is why the
    // cursor was told it was in the Hub two hundred and thirty-four metres out,
    // long past the walls. The answer was not wrong; the question was too wide.
    //
    // withinBordersRange is that radius with this dial on it. A quarter was
    // measured rather than picked: the Hub's walls stand 370 to 544 units from
    // its centre and a quarter of its 2500-unit radius is 625. Raise it to be
    // told about a town from further out, lower it to be told only well inside.
    unsigned ExplorerTownBordersPercent();

    // Whether a movement order is refused when Kenshi says no route exists.
    //
    // Off, and the measurement is in the comment on Navigation::Validate: after
    // one successful move, every subsequent query answered "no route", down to a
    // destination three metres away on open ground. The order is issued anyway
    // and Navigation::Tick reports a genuine failure from what the character
    // actually does, which is a measurement rather than a prediction. On for
    // anyone who wants the pre-flight refusal back.
    bool MovementCheckPath();

    const std::string& KeyExplorerForward();
    const std::string& KeyExplorerBackward();
    const std::string& KeyExplorerLeft();
    const std::string& KeyExplorerRight();
    const std::string& KeyExplorerHome();
    const std::string& KeyExplorerView();
    const std::string& KeyExplorerFloorUp();
    const std::string& KeyExplorerFloorDown();
    const std::string& KeyExplorerRepeat();
    const std::string& KeyExplorerItemPrevious();
    const std::string& KeyExplorerItemNext();

    // Settlement, terrain biome and region at the retained world cursor.
    const std::string& KeyLocationReport();
    const std::string& KeyAdjacentRegions();

    // The camera, which is not scenery here: its heading is what every clock
    // position the mod speaks is measured from, and its position is where the
    // explorer's picking ray is fired from. It had no keys until now, which
    // meant the mod's own frame of reference was set by whatever last moved
    // the camera and could be neither read nor changed.
    //
    // Alt, because these have to work with the sonar and the explorer shut as
    // well as open, and the unmodified keys inside those lists are spoken for.
    // Shift on any of them is a fine step.
    const std::string& KeyCameraTurnLeft();
    const std::string& KeyCameraTurnRight();
    const std::string& KeyCameraAngleUp();
    const std::string& KeyCameraAngleDown();
    const std::string& KeyCameraZoomIn();
    const std::string& KeyCameraZoomOut();

    // Says the heading, the elevation and the zoom, all of them measured from
    // the camera rather than remembered from what was last asked for. This is
    // the key that turns the mod's frame of reference from something inherited
    // into something a player can check.
    const std::string& KeyCameraReport();

    const std::string& KeyCameraPreset1();
    const std::string& KeyCameraPreset2();
    const std::string& KeyCameraPreset3();

    // What those three keys are, as an elevation name -- level, low, oblique,
    // high or overhead -- and a distance in metres.
    //
    // In the file rather than in the code because a preset is a question about
    // how this player plays, and because the two that matter are two different
    // INSTRUMENTS rather than two tastes: overhead has nothing between the
    // camera and the ground, so the explorer's ray is reliable and the mod can
    // stand behind "open ground"; low stops the ray at whatever stands at head
    // height, which is the question "what is in my way".
    const std::string& CameraPresets();

    // What Shift is worth on the two angles, in degrees. The unshifted step is
    // a whole compass point and a whole named elevation on purpose; these are
    // for the times that is too coarse.
    unsigned CameraFineYawDegrees();
    unsigned CameraFinePitchDegrees();

    // How near and how far the camera is allowed to be put, in metres.
    unsigned CameraZoomMinMetres();
    unsigned CameraZoomMaxMetres();

    // Keys removed from Kenshi's GLOBAL command map while the HUD exists.
    // This is runtime-only: the player's own key configuration is never saved
    // or rewritten by the mod.
    const std::string& BlockedGameplayKeys();
}
