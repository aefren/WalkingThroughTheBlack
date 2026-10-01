// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Config.h"
#include "KeyValues.h"
#include "Log.h"
#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <algorithm>
#include <cstdlib>
#include <float.h>
#include <fstream>
#include <iterator>
#include <locale>
#include <map>
#include <sstream>

namespace
{
    const wchar_t* const kFileName = L"\\WalkingThroughTheBlack.cfg";

    bool g_ready = false;
    std::wstring g_folder;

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

    // Four hundred milliseconds. Kenshi applies the pause on its own input
    // path, not ours, and the mod must never announce what it asked for --
    // only what it then measured. This is how long it keeps looking.
    unsigned g_pauseSettleMs = 400;
    unsigned g_lootWaitMs = 3000;
    unsigned g_lootPickupMetres = 15;
    std::string g_keySpeedNormal = "f2";
    std::string g_keySpeedFast = "f3";
    std::string g_keySpeedFastest = "f4";
    std::string g_keyStopMovement = "r";
    std::string g_keyWalkSpeedNext = "w";
    std::string g_keyWalkSpeedPrevious = "shift+w";
    std::string g_keySneak = "e";
    std::string g_keySneakStatus = "alt+e";
    std::string g_keySneakLight = "alt+l";
    unsigned g_sneakStatusSettleMs = 250;
    std::string g_keyBehaviour = "shift+a";
    std::string g_keyJobs = "shift+j";
    std::string g_keyJobsToggle = "j";
    std::string g_keyJobsRemove = "delete";
    std::string g_keyJobsUp = "ctrl+arrowup";
    std::string g_keyJobsDown = "ctrl+arrowdown";
    std::string g_keyMarkerMenu = "alt+m";
    std::string g_keyMarkerPrevious = "leftbracket";
    std::string g_keyMarkerNext = "rightbracket";
    float g_markerPanningStrength = 1.0f;
    float g_markerPitchScale = 1.0f;
    unsigned g_markerPitchDistanceMetres = 100;
    unsigned g_MarkerFadeMetres = 20;
    unsigned g_MarkerNearMetres = 200;
    unsigned g_MarkerNearMs = 1000;
    unsigned g_MarkerFarMs = 2000;
    unsigned g_markerStaggerMs = 500;
    unsigned g_regionPitchDistanceMetres = 5000;
    unsigned g_regionFadeMetres = 1000;
    std::string g_keySonar = "alt+shift+e";
    std::string g_keySonarSettings = "alt+shift+l";
    std::string g_keySonarCategoryPrevious = "home";
    std::string g_keySonarCategoryNext = "end";
    std::string g_keySonarCategoryNeutrals = "alt+1";
    std::string g_keySonarCategoryHostiles = "alt+2";
    std::string g_keySonarCategoryResources = "alt+3";
    std::string g_keySonarCategoryInteractables = "alt+4";
    std::string g_keySonarCategoryContainers = "alt+5";
    std::string g_keySonarCategoryItems = "alt+6";
    std::string g_keySonarCategoryBuildings = "alt+7";
    std::string g_keySonarCategoryNavigation = "alt+8";
    std::string g_keySonarItemPrevious = "pageup";
    std::string g_keySonarItemNext = "pagedown";
    std::string g_keySonarAllyPrevious = "shift+leftbracket";
    std::string g_keySonarAllyNext = "shift+rightbracket";
    std::string g_keySonarOrder = "return, numpadenter";
    std::string g_keySonarSteal = "alt+return, alt+numpadenter";
    std::string g_keySonarGoTo = "g";
    std::string g_keySonarActions = "ctrl+return, ctrl+numpadenter";
    bool g_sonarProbeAllOrders = false;
    bool g_sonarLocationBefore = false;

    // Alt+D for the dialogue log, next to Alt+L for the nearby-object list.
    // Plain D is a camera key and is already taken out of Kenshi's command map,
    // so the modified pair are the two things Alt does in this mod: look
    // around you, and hear what you missed.
    std::string g_keyJournal = "alt+d";
    std::string g_keyNotices = "alt+h";
    bool g_noticesSpeak = true;
    unsigned g_noticesHistory = 100;
    unsigned g_noticesRepeatMs = 4000;
    unsigned g_noticesPingVolume = 100;
    std::string g_keySheet = "c";
    std::string g_keyDerived = "v";
    std::string g_keyTargetStats = "shift+v";
    std::string g_keyDescribe = "d";
    std::string g_keyPack = "i";
    std::string g_keyResearch = "t";
    std::string g_keySquad = "shift+s";
    std::string g_keyMap = "m";
    std::string g_keyProspect = "p";
    std::string g_keyBuild = "b";
    std::string g_keyBuildSectionNext = "pagedown";
    std::string g_keyBuildSectionPrevious = "pageup";
    std::string g_keyBuildNext = "arrowdown";
    std::string g_keyBuildPrevious = "arrowup";
    std::string g_keyBuildLeft = "arrowleft";
    std::string g_keyBuildRight = "arrowright";
    std::string g_keyBuildActivate = "return,numpadenter";
    std::string g_keyBuildDescribe = "d";
    std::string g_keyBuildNearby = "shift+d";
    std::string g_keyBuildRepeat = "f1,numpad5";
    std::string g_keyBuildClose = "escape";
    std::string g_keyBuildUndo = "backspace";
    std::string g_keyBuildFinish = "ctrl+return,ctrl+numpadenter";
    std::string g_keyBuildFloorUp = "alt+pageup";
    std::string g_keyBuildFloorDown = "alt+pagedown";
    std::string g_keyBuildRotateLeft = "comma";
    std::string g_keyBuildRotateRight = "period";
    std::string g_keyBuildHeightUp = "equals";
    std::string g_keyBuildHeightDown = "minus";
    std::string g_keyBuildTiltUp = "rightbracket,add";
    std::string g_keyBuildTiltDown = "leftbracket,subtract";
    std::string g_keyBuildHome = "home";
    unsigned g_buildStepMetres = 1;
    unsigned g_buildWaitMs = 2000;
    unsigned g_buildNearbyRadiusMetres = 20;
    unsigned g_buildNearbyMax = 8;
    float g_buildRotationDegrees = 15.0f;
    float g_buildHeightStep = 0.1f;
    float g_buildTiltDegrees = 1.0f;
    std::string g_keyResearchRemove = "delete";
    std::string g_keyResearchUp = "ctrl+arrowup";
    std::string g_keyResearchDown = "ctrl+arrowdown";
    bool g_sheetShowWindow = true;
    bool g_journalSpeak = true;

    // A hundred lines is roughly an evening of a small squad in a quiet place
    // and a few minutes of a fight in a busy one. Kept small on purpose: this
    // is what you missed, not an archive.
    unsigned g_journalHistory = 100;

    bool g_watchSpeak = true;
    bool g_timeSpeak = true;
    bool g_weatherSpeak = true;
    unsigned g_environmentPollMs = 500;
    unsigned g_weatherSettleMs = 1500;

    // A second and a half. Long enough that Kenshi's combat mode can flicker
    // twice without producing a word, short enough that a squadmate hitting
    // the ground is news while it still matters.
    unsigned g_watchSettleMs = 1500;

    // Three. Two is the common case -- somebody goes down and somebody else
    // enters combat in the same moment -- and a fourth sentence would be
    // arriving five seconds after the thing it describes.
    unsigned g_watchMaxSpoken = 3;

    // Enemy alerts: fixed-radius circles, rescanned in real seconds.
    std::string g_keyHostileWatchToggle = "alt+shift+w";
    std::string g_keyHostileWatchScan = "alt+w";
    unsigned g_hostileWatchRadiusMetres = 150;
    unsigned g_hostileWatchGroupMetres = 40;
    unsigned g_hostileWatchNearMetres = 15;
    unsigned g_hostileWatchMediumMetres = 50;
    unsigned g_hostileWatchStaggerMs = 500;
    unsigned g_watchScanSeconds = 2;
    unsigned g_radarOtherFloorLowPassHz = 100;
    unsigned g_markerSelectionOtherFloorLowPassHz = 500;
    std::string g_keyCombatWatchToggle = "alt+shift+c";
    std::string g_keyCombatWatchScan = "alt+c";
    std::string g_keyCombatFightingScan = "alt+f";
    std::string g_keyCombatFightingToggle = "alt+shift+f";
    std::string g_keyCombatFeedbackToggle = "alt+x";
    unsigned g_combatWatchRadiusMetres = 150;
    unsigned g_combatWatchGroupMetres = 40;
    unsigned g_combatWatchNearMetres = 200;
    unsigned g_combatWatchNearMs = 1000;
    unsigned g_combatWatchFarMs = 2000;
    unsigned g_combatWatchStaggerMs = 500;
    unsigned g_combatWatchScanSeconds = 2;
    Config::CombatRadarSettings g_casualtyRadar = {150, 40, 200, 1000, 2000, 500, 2, 1.0f, 1.0f, 100, 20, 100};
    Config::CombatRadarSettings g_fightingRadar = g_casualtyRadar;
    std::string g_keyNeutralWatchToggle = "alt+shift+u";
    std::string g_keyNeutralWatchScan = "alt+u";
    unsigned g_neutralWatchRadiusMetres = 150;
    unsigned g_neutralWatchGroupMetres = 40;
    unsigned g_neutralWatchStaggerMs = 500;
    unsigned g_neutralWatchScanSeconds = 2;
    std::string g_keyAnimalWatchToggle = "alt+shift+n";
    std::string g_keyAnimalWatchScan = "alt+n";
    unsigned g_animalWatchRadiusMetres = 150;
    unsigned g_animalWatchGroupMetres = 40;
    unsigned g_animalWatchStaggerMs = 500;
    unsigned g_animalWatchScanSeconds = 2;
    std::string g_keyAllyWatchToggle = "alt+shift+a";
    std::string g_keyAllyWatchScan = "alt+a";
    unsigned g_allyWatchRadiusMetres = 150;
    unsigned g_allyWatchGroupMetres = 25;
    unsigned g_allyWatchStaggerMs = 500;
    unsigned g_allyWatchScanSeconds = 2;

    // Three quarters, half and a quarter. Coarse on purpose: this is meant to
    // be the difference between "hurt", "in trouble" and "get out", not a
    // running commentary on a wound.
    std::string g_watchBloodPercents = "75, 50, 25";

    // Half a minute. Enough to trace hunger across a session without making
    // the log unreadable, which is the file a bug report has to be able to
    // quote from.
    unsigned g_watchVitalsLogSeconds = 30;
    // Three metres and ten.
    //
    // The step began at one, reasoning that it has to be able to land ON
    // something rather than stride over it, and that a person or a barrel is
    // about a metre wide. Using it said otherwise: at one metre, crossing the
    // ground between anything worth examining costs dozens of presses, each
    // one spending a spoken line, and the cursor spends nearly all of its time
    // on empty dirt. Three metres is what came back from playing with it --
    // still short enough to stop on a person, long enough that the space
    // between them is crossed in a few presses rather than twenty.
    //
    // Both numbers finally mean what they say: until the scale was measured,
    // one "metre" here was ten of them.
    unsigned g_explorerStepMetres = 3;
    // Fifty metres with Shift is the deliberate travel jump: the plain step
    // keeps its precision while the modified arrows cross open ground quickly.
    unsigned g_explorerLongStepMetres = 50;
    unsigned g_explorerViewMax = 8;
    unsigned g_explorerViewVeryNearMetres = 20;
    unsigned g_explorerViewNearMetres = 50;
    unsigned g_explorerViewMediumMetres = 300;
    unsigned g_explorerViewFarMetres = 500;

    // Two kilometres, and three of them named.
    //
    // Generous on purpose: a settlement is the one thing in Kenshi that stays
    // useful as a bearing at a distance where nothing else does, and it is the
    // landmark a blind player has no other way to find. The frustum does most
    // of the filtering -- a town behind the camera is not in view -- and the
    // count is what stops a horizon full of them from becoming a paragraph.
    unsigned g_explorerLandmarkRadiusMetres = 2000;
    unsigned g_explorerLandmarkMax = 3;

    // Three metres: a barrel is struck about half a metre before the cursor, a
    // standing person a metre or two above the ground it is standing on, and a
    // wall in front of the point is further away than either.
    unsigned g_explorerFocusToleranceMetres = 3;
    bool g_explorerMousePointer = true;
    // Three metres across, not one.
    //
    // One was the cautious first guess and the 4 September run showed why
    // it is the wrong tool: two hundred and ten sweeps of the cursor, two
    // hundred of them finding nothing, and the nearest person in that whole
    // area twenty-two metres off. With a one-metre box and a one-metre step
    // the cursor has to land almost exactly on somebody, which makes this a
    // way to CONFIRM what you are already on rather than a way to find
    // anything. Three metres forgives the aim, and because every entry now
    // carries its own distance, sweeping towards somebody reads three, two,
    // one -- which is a bearing to follow rather than a claim to doubt.
    unsigned g_explorerNearbyRadiusMetres = 3;
    unsigned g_explorerNearbyHeightMetres = 2;
    unsigned g_explorerNearbyMax = 3;
    bool g_explorerRepeatLocation = false;

    // A quarter of a town's claimed radius counts as being IN the town.
    //
    // Measured, not chosen. The Hub's radius is 2500 units -- 250 metres, its
    // whole territory -- and withinBordersRange turned out to be that radius
    // times this fraction. Every defensive wall the explorer's ray struck in
    // the 5 September session stood between 370 and 544 units of the town
    // centre, and a quarter of 2500 is 625: it clears the furthest wall with
    // about fifteen per cent to spare. One town and eleven samples, hence a
    // setting.
    unsigned g_explorerTownBordersPercent = 25;

    // Off, because measurement showed the check cannot be trusted. See the
    // comment on Navigation::Validate: after one successful move, every later
    // query answered "no route" -- including to a point three metres away.
    bool g_movementCheckPath = false;
    unsigned g_movementArrivalMetres = 2;
    unsigned g_movementFailureSeconds = 20;

    // Alt and E for explore, beside alt and A for what is around you and alt
    // and D for what you missed. Plain E is a camera key and is already out of
    // Kenshi's command map.
    std::string g_keyExplorerForward = "arrowup";
    std::string g_keyExplorerBackward = "arrowdown";
    std::string g_keyExplorerLeft = "arrowleft";
    std::string g_keyExplorerRight = "arrowright";
    std::string g_keyExplorerHome = "alt+home";
    std::string g_keyExplorerView = "alt+end";
    std::string g_keyExplorerFloorUp = "alt+pageup";
    std::string g_keyExplorerFloorDown = "alt+pagedown";
    std::string g_keyExplorerRepeat = "numpad5, f1";
    std::string g_keyExplorerItemPrevious = "ctrl+pageup";
    std::string g_keyExplorerItemNext = "ctrl+pagedown";

    // Plain Z, beside the camera's Alt+Z, and the pair is the mnemonic: Alt+Z
    // says where the camera is, Z says where in the world you are. Free in
    // Kenshi's own map, and suppressed during menus or text entry.
    std::string g_keyLocationReport = "z";
    std::string g_keyAdjacentRegions = "shift+z";

    // Alt and the arrows: one family, one modifier, and a mapping that holds
    // without looking -- the arrows look around.
    //
    // Plain arrows move the cursor; Alt changes the camera.
    std::string g_keyCameraTurnLeft = "alt+arrowleft";
    std::string g_keyCameraTurnRight = "alt+arrowright";
    std::string g_keyCameraAngleUp = "alt+arrowup";
    std::string g_keyCameraAngleDown = "alt+arrowdown";

    // Alt+Home and Alt+End control the world cursor. Zoom uses plus and
    // minus; both spellings are bound because the keypad has its own.
    std::string g_keyCameraZoomIn = "alt+add, alt+equals";
    std::string g_keyCameraZoomOut = "alt+subtract, alt+minus";

    std::string g_keyCameraReport = "alt+z";
    std::string g_keyCameraPreset1 = "alt+shift+1";
    std::string g_keyCameraPreset2 = "alt+shift+2";
    std::string g_keyCameraPreset3 = "alt+shift+3";

    // Overhead to see, oblique to play, low to find out what is in the way.
    std::string g_cameraPresets = "overhead 40, oblique 20, low 8";

    // Fifteen degrees is a third of a compass point, so three fine steps land
    // back on a wind and the fine step never strands the heading somewhere the
    // coarse step cannot recover from.
    unsigned g_cameraFineYawDegrees = 15;
    unsigned g_cameraFinePitchDegrees = 5;
    unsigned g_cameraZoomMinMetres = 5;
    // Two hundred, because Kenshi stops the camera at about two thousand
    // world units and that is what two thousand turns out to be worth.
    unsigned g_cameraZoomMaxMetres = 200;

    unsigned g_sonarRadiusMetres = 80;
    unsigned g_sonarMaxResults = 200;
    unsigned g_sonarDoubleTapMs = 400;
    unsigned g_sonarMiscMaxResults = 500;
    std::string g_sonarMisc;
    // TEN, measured, where this said a hundred for four months.
    //
    // The scale was a guess from the start -- the recovered API documents no
    // unit -- and everything the mod says about distance rests on it. The
    // anchor that settled it is Character::getRadius, the one length in a
    // scan whose real size is known: it answers FOUR units for a human, and
    // a person is about four tenths of a metre through the shoulders.
    //
    // Three independent readings from the same 4 September scan agree. A
    // neighbour the list called "one metre" stood seventy-five units off,
    // which is seven and a half. Somebody the list put half a metre above
    // the player was fifty-nine units up -- two storeys, and the town is
    // ruins with people on the roofs. And the goats and slavemongers filling
    // the list at a supposed eighty-six metres were eight thousand six
    // hundred units away: the next settlement over, pulled in because a
    // hundred-metre radius was quietly asking for a kilometre.
    unsigned g_sonarUnitsPerMetre = 10;
    // Native map: -Z is north, +X is east. Confirmed against the map arrow
    // and Venge's shared borders on 15 September 2026 (docs/regiones.md).
    unsigned g_sonarNorthOffsetDegrees = 180;
    bool g_sonarBuildingsInteractableOnly = true;
    // Verified BUILDING record ids from the installed base data. Native
    // functions classify other variants; display names never supply defaults.
    std::string g_sonarNavigationStructures = "1092-gamedata.base, 1112-gamedata.base, 5431-new_furniture_otto.mod";
    std::string g_sonarEnvironmentalObjects =
        "5355-furniture_otto.mod, 895-gamedata.base, 5353-furniture_otto.mod, "
        "5465-new_furniture_otto.mod, 5351-furniture_otto.mod, 3472-otto.mod, "
        "5437-new_furniture_otto.mod, 5418-lights_otto.mod, 42309-Newwworld.mod";
    std::string g_sonarInteractableObjects =
        "16845-nodes_otto1.mod, 3461-otto.mod, 5359-furniture_otto.mod, "
        "16848-nodes_otto1.mod, 3468-otto.mod, 40560-Newwworld.mod, 3460-otto.mod";
    std::string g_sonarContainers = "3464-otto.mod, 3462-otto.mod";
    std::string g_sonarTrading = "3469-otto.mod";
    std::string g_sonarStationaryWeapons = "2881-gamedata.base, 2887-gamedata.base";
    std::string g_sonarBuildings =
        "4092-TwoStorey.mod, 3384-TwoStorey.mod, 3793-TwoStorey.mod, "
        "4014-TwoStorey.mod, 3795-TwoStorey.mod";
    std::string g_stairModels =
        "Storm_House_01_InteriorStairs.mesh, Storm_House_02_InteriorStairs.mesh, "
        "Storm_House_03_Interior[Stairs].mesh, Storm_House_04_InteriorStairs.mesh, "
        "Storm_House_05_Interior[Stairs].mesh, Storm_House_06_InteriorStairs.mesh, "
        "Storm_House_07_InteriorStairs.mesh, Storm_House_08_Interior[Stairs].mesh, "
        "Storm_House_09_Interior_Staircase01.mesh, bravo-stairs.mesh, "
        "AshDome_SpiralStairs_00.mesh, AshDome_SpiralStairs_01.mesh, "
        "AshDome_SpiralStairs_02.mesh, "
        "moor03-stairs.mesh, moor04-base-stairs.mesh, moor04-basextra-stairs.mesh, "
        "moor04-upperxtra-stairs.mesh, moor05-stairs.mesh, moor07-stairs.mesh, "
        "moor08-stairs.mesh, moorhouse01-stairs.mesh, moorhouse01_Int_Staircase.mesh, "
        "moorstairs.mesh, Storm_House_09_Interior_02 [STAIRCASE-MESH.mesh, "
        "Storm_House_09_Interior_03_[STAIRCASE_MESH].mesh, "
        "Outpost01_Non-Concrete_Interior_Level01_STAIRCASE.mesh, "
        "Outpost01_Non-Concrete_Interior_GroundFloor_STAIRCASE.mesh, "
        "Vast_FactorySHED_StairsUP.mesh";
    unsigned g_stairOwnerRadiusMetres = 100;
    std::string g_sonarExcludedBuildings = "16851-gamedata.base, 97847-__March 18.mod";
    std::string g_blockedGameplayKeys = "q, w, e, a, s, d, h, c, v, i";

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

    void ReadReal(const KeyValues::Map& values, const char* key,
                  float lowest, float highest, float& target)
    {
        const KeyValues::Map::const_iterator found = values.find(key);
        if (found == values.end()) return;
        std::istringstream input(found->second);
        input.imbue(std::locale::classic());
        double parsed = 0;
        if (!(input >> parsed) || !_finite(parsed) ||
            input.peek() != std::char_traits<char>::eof())
        {
            Log::Write(std::string("Config: ") + key + " is not a finite decimal ('" +
                found->second + "'); keeping " + Text::Decimal(target, 3) + ".");
            return;
        }
        const double bounded = parsed < lowest ? lowest : parsed > highest ? highest : parsed;
        target = static_cast<float>(bounded);
        if (bounded != parsed)
            Log::Write(std::string("Config: ") + key + "=" + found->second +
                " is out of range; using " + Text::Decimal(target, 3) + ".");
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

    bool IsLegacyAltF(const std::string& binding)
    {
        // Match the old single binding using the same case and whitespace
        // rules as Keys::Bind. Leave alternative lists/custom modifiers alone.
        std::string key = binding;
        for (size_t i = 0; i < key.size(); ++i)
            if (key[i] >= 'A' && key[i] <= 'Z') key[i] = static_cast<char>(key[i] - 'A' + 'a');
        bool alt = false;
        for (;;)
        {
            const size_t first = key.find_first_not_of(" \t");
            if (first == std::string::npos) return false;
            key = key.substr(first, key.find_last_not_of(" \t") - first + 1);
            if (key.compare(0, 4, "alt+") != 0) return alt && key == "f";
            alt = true;
            key.erase(0, 4);
        }
    }

    bool IsLegacySonarGoTo(const std::string& binding)
    {
        // The previous shipped default was this exact two-key list. Ignore
        // case and insignificant whitespace, as Keys::Bind does, but preserve
        // every custom key, modifier and alternative list.
        std::string compact;
        for (size_t i = 0; i < binding.size(); ++i)
        {
            char c = binding[i];
            if (c == ' ' || c == '\t') continue;
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            compact.push_back(c);
        }
        return compact == "alt+return,alt+numpadenter";
    }

    bool IsExactBinding(const std::string& binding, const char* expected)
    {
        std::string compact;
        for (size_t i = 0; i < binding.size(); ++i)
        {
            char c = binding[i];
            if (c == ' ' || c == '\t') continue;
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            compact.push_back(c);
        }
        return compact == expected;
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

    std::string TrimKey(const std::string& text)
    {
        size_t first = 0;
        while (first < text.size() && (text[first] == ' ' || text[first] == '\t')) ++first;
        size_t last = text.size();
        while (last > first && (text[last - 1] == ' ' || text[last - 1] == '\t')) --last;
        return text.substr(first, last - first);
    }

    Config::PositionalAudioSettings BoundedAudio(
        const Config::PositionalAudioSettings& source)
    {
        Config::PositionalAudioSettings value = source;
        value.panningStrength = value.panningStrength < 0.0f ? 0.0f :
            value.panningStrength > 1.0f ? 1.0f : value.panningStrength;
        value.pitchScale = value.pitchScale < 0.5f ? 0.5f :
            value.pitchScale > 2.0f ? 2.0f : value.pitchScale;
        value.pitchDistanceMetres = (std::max)(1u, (std::min)(10000u, value.pitchDistanceMetres));
        value.fadeMetres = (std::max)(1u, (std::min)(10000u, value.fadeMetres));
        value.nearMetres = (std::max)(1u, (std::min)(10000u, value.nearMetres));
        value.nearMs = (std::max)(100u, (std::min)(60000u, value.nearMs));
        value.farMs = (std::max)(100u, (std::min)(60000u, value.farMs));
        value.staggerMs = (std::max)(1u, (std::min)(10000u, value.staggerMs));
        return value;
    }

    bool WriteSettings(const std::wstring& path,
                       const std::map<std::string, std::string>& replacements)
    {
        std::ifstream input(path.c_str(), std::ios::binary);
        if (!input.is_open())
        {
            Log::Write("Config: positional audio save failed opening the CFG for reading.");
            return false;
        }
        const std::string original((std::istreambuf_iterator<char>(input)),
                                   std::istreambuf_iterator<char>());
        if (input.bad())
        {
            Log::Write("Config: positional audio save failed reading the CFG.");
            return false;
        }
        // Windows cannot replace a file while our CRT stream holds it open
        // without delete sharing. Release it before the atomic replacement.
        input.close();
        if (input.fail())
        {
            Log::Write("Config: positional audio save failed closing the CFG input.");
            return false;
        }

        std::map<std::string, bool> found;

        std::string updated;
        size_t at = 0;
        while (at < original.size())
        {
            const size_t newline = original.find('\n', at);
            const size_t end = newline == std::string::npos ? original.size() : newline;
            size_t bodyEnd = end;
            if (bodyEnd > at && original[bodyEnd - 1] == '\r') --bodyEnd;
            const std::string line = original.substr(at, bodyEnd - at);
            std::string replacement = line;
            size_t first = 0;
            while (first < line.size() && (line[first] == ' ' || line[first] == '\t')) ++first;
            if (first < line.size() && line[first] != '#')
            {
                const size_t equals = line.find('=', first);
                if (equals != std::string::npos)
                {
                    const std::string key = TrimKey(line.substr(first, equals - first));
                    const std::map<std::string, std::string>::const_iterator wanted =
                        replacements.find(key);
                    if (wanted != replacements.end())
                    {
                        replacement = line.substr(0, equals + 1) + " " + wanted->second;
                        found[key] = true;
                    }
                }
            }
            updated += replacement;
            if (bodyEnd != end) updated += '\r';
            if (newline != std::string::npos) updated += '\n';
            at = newline == std::string::npos ? original.size() : newline + 1;
        }

        if (!updated.empty() && updated[updated.size() - 1] != '\n') updated += "\r\n";
        bool heading = false;
        for (std::map<std::string, std::string>::const_iterator it = replacements.begin();
             it != replacements.end(); ++it)
        {
            if (found[it->first]) continue;
            if (!heading)
            {
                updated += "\r\n# Saved from the in-game positional audio settings.\r\n";
                heading = true;
            }
            updated += it->first + " = " + it->second + "\r\n";
        }

        const std::wstring temporary = path + L".tmp";
        std::ofstream output(temporary.c_str(), std::ios::binary | std::ios::trunc);
        if (!output.is_open())
        {
            Log::Write("Config: positional audio save failed opening the temporary file.");
            return false;
        }
        output.write(updated.data(), static_cast<std::streamsize>(updated.size()));
        output.close();
        if (output.fail())
        {
            Log::Write("Config: positional audio save failed writing or closing the temporary file.");
            DeleteFileW(temporary.c_str());
            return false;
        }
        if (MoveFileExW(temporary.c_str(), path.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) == FALSE)
        {
            const DWORD error = GetLastError();
            Log::Write("Config: positional audio save failed replacing the CFG; Win32 error " +
                       Text::Number(error) + ".");
            DeleteFileW(temporary.c_str());
            return false;
        }
        return true;
    }
}

namespace
{
    void RadarValues(std::map<std::string, std::string>& out,
        const Config::CombatRadarSettings& radar, bool fighting)
    {
        const std::string prefix = fighting ? "combat_fighting_" : "combat_watch_";
        out[prefix + "radius_metres"] = Text::Number(radar.radiusMetres);
        out[prefix + "group_metres"] = Text::Number(radar.groupMetres);
        out[prefix + "near_metres"] = Text::Number(radar.nearMetres);
        out[prefix + "near_ms"] = Text::Number(radar.nearMs);
        out[prefix + "far_ms"] = Text::Number(radar.farMs);
        out[prefix + "stagger_ms"] = Text::Number(radar.staggerMs);
        out[prefix + "scan_seconds"] = Text::Number(radar.scanSeconds);
        out[prefix + "panning_strength"] = Text::Decimal(radar.panningStrength, 3);
        out[prefix + "pitch_scale"] = Text::Decimal(radar.pitchScale, 3);
        out[prefix + "pitch_distance_metres"] = Text::Number(radar.pitchDistanceMetres);
        out[prefix + "fade_metres"] = Text::Number(radar.fadeMetres);
        out[prefix + "other_floor_lowpass_hz"] = Text::Number(radar.otherFloorLowPassHz);
    }

    void LoadSeparateRadars(const KeyValues::Map& values)
    {
        // Seed once from the old shared settings, then persist independent keys.
        // Existing independent entries always win; comments are not overrides.
        g_casualtyRadar.radiusMetres = g_combatWatchRadiusMetres;
        g_casualtyRadar.groupMetres = g_combatWatchGroupMetres;
        g_casualtyRadar.nearMetres = g_combatWatchNearMetres;
        g_casualtyRadar.nearMs = g_combatWatchNearMs;
        g_casualtyRadar.farMs = g_combatWatchFarMs;
        g_casualtyRadar.staggerMs = g_combatWatchStaggerMs;
        g_casualtyRadar.scanSeconds = g_combatWatchScanSeconds;
        g_casualtyRadar.panningStrength = g_markerPanningStrength;
        g_casualtyRadar.pitchScale = g_markerPitchScale;
        g_casualtyRadar.pitchDistanceMetres = g_markerPitchDistanceMetres;
        g_casualtyRadar.fadeMetres = g_MarkerFadeMetres;
        g_casualtyRadar.otherFloorLowPassHz = g_radarOtherFloorLowPassHz;
        g_fightingRadar = g_casualtyRadar;
        ReadReal(values, "combat_watch_panning_strength", 0, 1, g_casualtyRadar.panningStrength);
        ReadReal(values, "combat_watch_pitch_scale", 0.5, 2, g_casualtyRadar.pitchScale);
        ReadNumber(values, "combat_watch_pitch_distance_metres", 1, 10000, g_casualtyRadar.pitchDistanceMetres);
        ReadNumber(values, "combat_watch_fade_metres", 1, 10000, g_casualtyRadar.fadeMetres);
        ReadNumber(values, "combat_watch_other_floor_lowpass_hz", 20, 20000, g_casualtyRadar.otherFloorLowPassHz);
        ReadNumber(values, "combat_fighting_radius_metres", 1, 1000, g_fightingRadar.radiusMetres);
        ReadNumber(values, "combat_fighting_group_metres", 1, 1000, g_fightingRadar.groupMetres);
        ReadNumber(values, "combat_fighting_near_metres", 1, 10000, g_fightingRadar.nearMetres);
        ReadNumber(values, "combat_fighting_near_ms", 100, 60000, g_fightingRadar.nearMs);
        ReadNumber(values, "combat_fighting_far_ms", 100, 60000, g_fightingRadar.farMs);
        ReadNumber(values, "combat_fighting_stagger_ms", 1, 10000, g_fightingRadar.staggerMs);
        ReadNumber(values, "combat_fighting_scan_seconds", 1, 60, g_fightingRadar.scanSeconds);
        ReadReal(values, "combat_fighting_panning_strength", 0, 1, g_fightingRadar.panningStrength);
        ReadReal(values, "combat_fighting_pitch_scale", 0.5, 2, g_fightingRadar.pitchScale);
        ReadNumber(values, "combat_fighting_pitch_distance_metres", 1, 10000, g_fightingRadar.pitchDistanceMetres);
        ReadNumber(values, "combat_fighting_fade_metres", 1, 10000, g_fightingRadar.fadeMetres);
        ReadNumber(values, "combat_fighting_other_floor_lowpass_hz", 20, 20000, g_fightingRadar.otherFloorLowPassHz);
        std::map<std::string, std::string> snapshot, missing;
        RadarValues(snapshot, g_casualtyRadar, false);
        RadarValues(snapshot, g_fightingRadar, true);
        for (std::map<std::string, std::string>::const_iterator it = snapshot.begin();
             it != snapshot.end(); ++it)
            if (values.find(it->first) == values.end()) missing[it->first] = it->second;
        if (!missing.empty())
        {
            if (WriteSettings(g_folder + kFileName, missing))
                Log::Write("Config: saved independent casualty and fighting radar values.");
            else
                Log::Write("Config: could not persist radar separation; independent values apply for this session only.");
        }
    }

}

namespace Config
{
    const CombatRadarSettings& GetCombatRadarSettings(bool fighting)
    {
        return fighting ? g_fightingRadar : g_casualtyRadar;
    }

    void Init(const std::wstring& folder)
    {
        if (g_ready || folder.empty())
        {
            return;
        }
        g_ready = true;
        g_folder = folder;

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
            ReadNumber(values, "sonar_double_tap_ms", 100, 1500, g_sonarDoubleTapMs);
            ReadFlag(values, "sonar_location_before", g_sonarLocationBefore);
            ReadNumber(values, "sonar_misc_max_results", 1, 500, g_sonarMiscMaxResults);
            ReadText(values, "sonar_misc", g_sonarMisc);
            ReadNumber(values, "sonar_units_per_metre", 1, 1000,
                       g_sonarUnitsPerMetre);
            ReadNumber(values, "sonar_north_offset_degrees", 0, 359,
                       g_sonarNorthOffsetDegrees);
            ReadFlag(values, "sonar_buildings_interactable_only",
                     g_sonarBuildingsInteractableOnly);
            ReadText(values, "sonar_navigation_structures", g_sonarNavigationStructures);
            ReadText(values, "sonar_environmental_objects", g_sonarEnvironmentalObjects);
            ReadText(values, "sonar_interactable_objects", g_sonarInteractableObjects);
            ReadText(values, "sonar_containers", g_sonarContainers);
            ReadText(values, "sonar_trading", g_sonarTrading);
            ReadText(values, "sonar_stationary_weapons", g_sonarStationaryWeapons);
            ReadText(values, "sonar_buildings", g_sonarBuildings);
            ReadText(values, "stair_models", g_stairModels);
            ReadNumber(values, "stair_owner_radius_metres", 1, 1000,
                       g_stairOwnerRadiusMetres);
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
            ReadNumber(values, "pause_settle_ms", 0, 5000, g_pauseSettleMs);
            ReadNumber(values, "loot_wait_ms", 250, 15000, g_lootWaitMs);
            ReadNumber(values, "loot_pickup_metres", 1, 1000, g_lootPickupMetres);
            ReadText(values, "key_speed_normal",     g_keySpeedNormal);
            ReadText(values, "key_speed_fast",       g_keySpeedFast);
            ReadText(values, "key_speed_fastest",    g_keySpeedFastest);
            ReadText(values, "key_stop_movement",    g_keyStopMovement);
            ReadText(values, "key_walk_speed_next", g_keyWalkSpeedNext);
            ReadText(values, "key_walk_speed_previous", g_keyWalkSpeedPrevious);
            ReadText(values, "key_sneak", g_keySneak);
            ReadText(values, "key_sneak_status", g_keySneakStatus);
            ReadText(values, "key_sneak_light", g_keySneakLight);
            ReadNumber(values, "sneak_status_settle_ms", 0, 5000,
                       g_sneakStatusSettleMs);
            ReadText(values, "key_behaviour", g_keyBehaviour);
            ReadText(values, "key_jobs", g_keyJobs);
            ReadText(values, "key_jobs_toggle", g_keyJobsToggle);
            ReadText(values, "key_jobs_remove", g_keyJobsRemove);
            ReadText(values, "key_jobs_up", g_keyJobsUp);
            ReadText(values, "key_jobs_down", g_keyJobsDown);
            ReadText(values, "key_marker_menu", g_keyMarkerMenu);
            ReadText(values, "key_marker_previous", g_keyMarkerPrevious);
            ReadText(values, "key_marker_next", g_keyMarkerNext);
            ReadReal(values, "marker_panning_strength", 0.0f, 1.0f, g_markerPanningStrength);
            ReadReal(values, "marker_pitch_scale", 0.5f, 2.0f, g_markerPitchScale);
            ReadNumber(values, "marker_pitch_distance_metres", 1, 10000, g_markerPitchDistanceMetres);
            if (values.find("marker_pan_metres") != values.end() ||
                values.find("marker_pitch_metres") != values.end())
                Log::Write("Config: legacy marker_pan_metres/marker_pitch_metres ignored; "
                    "markers now use angular panning and forward/back pitch.");
            ReadNumber(values, "marker_fade_metres", 1, 10000, g_MarkerFadeMetres);
            ReadNumber(values, "marker_near_metres", 1, 10000, g_MarkerNearMetres);
            ReadNumber(values, "marker_near_ms", 100, 60000, g_MarkerNearMs);
            ReadNumber(values, "marker_far_ms", 100, 60000, g_MarkerFarMs);
            ReadNumber(values, "marker_stagger_ms", 1, 10000, g_markerStaggerMs);
            ReadNumber(values, "region_pitch_distance_metres", 1, 100000,
                       g_regionPitchDistanceMetres);
            ReadNumber(values, "region_fade_metres", 1, 100000,
                       g_regionFadeMetres);
            ReadText(values, "key_sonar",            g_keySonar);
            ReadText(values, "key_sonar_settings", g_keySonarSettings);
            if (IsExactBinding(g_keySonar, "alt+l"))
            {
                g_keySonar = "alt+shift+e";
                Log::Write("Config: key_sonar moved from Alt+L to Alt+Shift+E; Alt+L now reads light.");
            }
            // Alt+A now belongs to the allied-character radar. Move only the
            // two exact historical defaults; every genuinely custom binding
            // (including lists and unbound values) remains untouched.
            if (IsExactBinding(g_keySonar, "alt+a"))
            {
                g_keySonar = "alt+shift+e";
                Log::Write("Config: key_sonar moved from Alt+A to Alt+Shift+E; Alt+A now scans allied characters.");
            }
            if (IsExactBinding(g_keySonarSettings, "alt+shift+a"))
            {
                g_keySonarSettings = "alt+shift+l";
                Log::Write("Config: key_sonar_settings moved from Alt+Shift+A to Alt+Shift+L; Alt+Shift+A now toggles the allied-character radar.");
            }
            ReadText(values, "key_sonar_category_previous", g_keySonarCategoryPrevious);
            ReadText(values, "key_sonar_category_next", g_keySonarCategoryNext);
            ReadText(values, "key_sonar_category_neutrals", g_keySonarCategoryNeutrals);
            ReadText(values, "key_sonar_category_hostiles", g_keySonarCategoryHostiles);
            ReadText(values, "key_sonar_category_resources", g_keySonarCategoryResources);
            ReadText(values, "key_sonar_category_interactables", g_keySonarCategoryInteractables);
            ReadText(values, "key_sonar_category_containers", g_keySonarCategoryContainers);
            ReadText(values, "key_sonar_category_items", g_keySonarCategoryItems);
            ReadText(values, "key_sonar_category_buildings", g_keySonarCategoryBuildings);
            ReadText(values, "key_sonar_category_navigation", g_keySonarCategoryNavigation);
            ReadText(values, "key_sonar_item_previous", g_keySonarItemPrevious);
            ReadText(values, "key_sonar_item_next", g_keySonarItemNext);
            ReadText(values, "key_sonar_ally_previous", g_keySonarAllyPrevious);
            ReadText(values, "key_sonar_ally_next", g_keySonarAllyNext);
            ReadText(values, "key_sonar_order",      g_keySonarOrder);
            ReadText(values, "key_sonar_go_to",      g_keySonarGoTo);
            if (values.find("key_sonar_steal") == values.end() &&
                IsLegacySonarGoTo(g_keySonarGoTo))
            {
                g_keySonarGoTo = "g";
                Log::Write("Config: key_sonar_go_to moved from Alt+Enter to G; Alt+Enter now requests the native theft action.");
            }
            ReadText(values, "key_sonar_steal",      g_keySonarSteal);
            ReadText(values, "key_sonar_actions",    g_keySonarActions);
            ReadFlag(values, "sonar_probe_all_orders", g_sonarProbeAllOrders);
            ReadText(values, "key_journal",          g_keyJournal);
            ReadText(values, "key_notices",          g_keyNotices);
            ReadText(values, "key_sheet",            g_keySheet);
            ReadText(values, "key_derived",          g_keyDerived);
            ReadText(values, "key_target_stats",     g_keyTargetStats);
            ReadText(values, "key_describe",         g_keyDescribe);
            ReadText(values, "key_pack",             g_keyPack);
            ReadText(values, "key_research",         g_keyResearch);
            ReadText(values, "key_squad",            g_keySquad);
            ReadText(values, "key_map",              g_keyMap);
            ReadText(values, "key_prospect",         g_keyProspect);
            ReadText(values, "key_build", g_keyBuild);
            ReadText(values, "key_build_section_next", g_keyBuildSectionNext);
            ReadText(values, "key_build_section_previous", g_keyBuildSectionPrevious);
            ReadText(values, "key_build_next", g_keyBuildNext);
            ReadText(values, "key_build_previous", g_keyBuildPrevious);
            ReadText(values, "key_build_left", g_keyBuildLeft);
            ReadText(values, "key_build_right", g_keyBuildRight);
            ReadText(values, "key_build_activate", g_keyBuildActivate);
            ReadText(values, "key_build_describe", g_keyBuildDescribe);
            ReadText(values, "key_build_nearby", g_keyBuildNearby);
            ReadText(values, "key_build_repeat", g_keyBuildRepeat);
            ReadText(values, "key_build_close", g_keyBuildClose);
            ReadText(values, "key_build_undo", g_keyBuildUndo);
            ReadText(values, "key_build_finish", g_keyBuildFinish);
            ReadText(values, "key_build_floor_up", g_keyBuildFloorUp);
            ReadText(values, "key_build_floor_down", g_keyBuildFloorDown);
            ReadText(values, "key_build_rotate_left", g_keyBuildRotateLeft);
            ReadText(values, "key_build_rotate_right", g_keyBuildRotateRight);
            ReadText(values, "key_build_height_up", g_keyBuildHeightUp);
            ReadText(values, "key_build_height_down", g_keyBuildHeightDown);
            ReadText(values, "key_build_tilt_up", g_keyBuildTiltUp);
            ReadText(values, "key_build_tilt_down", g_keyBuildTiltDown);
            ReadText(values, "key_build_home", g_keyBuildHome);
            ReadNumber(values, "build_step_metres", 1, 10, g_buildStepMetres);
            ReadNumber(values, "build_wait_ms", 250, 10000, g_buildWaitMs);
            ReadNumber(values, "build_nearby_radius_metres", 1, 100, g_buildNearbyRadiusMetres);
            ReadNumber(values, "build_nearby_max", 1, 50, g_buildNearbyMax);
            ReadReal(values, "build_rotation_degrees", 1.0f, 90.0f, g_buildRotationDegrees);
            ReadReal(values, "build_height_step", 0.01f, 1.0f, g_buildHeightStep);
            ReadReal(values, "build_tilt_degrees", 0.1f, 15.0f, g_buildTiltDegrees);
            ReadText(values, "key_research_remove",  g_keyResearchRemove);
            ReadText(values, "key_research_up",      g_keyResearchUp);
            ReadText(values, "key_research_down",    g_keyResearchDown);
            ReadFlag(values, "sheet_show_window", g_sheetShowWindow);
            ReadFlag(values, "journal_speak", g_journalSpeak);
            ReadNumber(values, "journal_history", 1, 1000, g_journalHistory);
            ReadFlag(values, "notices_speak", g_noticesSpeak);
            ReadNumber(values, "notices_history", 1, 1000, g_noticesHistory);
            ReadNumber(values, "notices_repeat_ms", 0, 60000, g_noticesRepeatMs);
            ReadNumber(values, "notices_ping_volume", 0, 100, g_noticesPingVolume);

            ReadFlag(values, "watch_speak", g_watchSpeak);
            ReadFlag(values, "time_speak", g_timeSpeak);
            ReadFlag(values, "weather_speak", g_weatherSpeak);
            ReadNumber(values, "environment_poll_ms", 100, 5000, g_environmentPollMs);
            ReadNumber(values, "weather_settle_ms", 0, 10000, g_weatherSettleMs);
            ReadNumber(values, "watch_settle_ms", 0, 10000, g_watchSettleMs);
            ReadNumber(values, "watch_max_spoken", 1, 20, g_watchMaxSpoken);
            ReadText(values, "key_hostile_watch_toggle", g_keyHostileWatchToggle);
            ReadText(values, "key_hostile_watch_scan", g_keyHostileWatchScan);
            ReadNumber(values, "radar_other_floor_lowpass_hz", 20, 20000, g_radarOtherFloorLowPassHz);
            ReadNumber(values, "marker_selection_other_floor_lowpass_hz", 20, 20000,
                g_markerSelectionOtherFloorLowPassHz);
            ReadText(values, "key_combat_watch_toggle", g_keyCombatWatchToggle);
            ReadText(values, "key_combat_watch_scan", g_keyCombatWatchScan);
            ReadText(values, "key_combat_fighting_scan", g_keyCombatFightingScan);
            ReadText(values, "key_combat_fighting_toggle", g_keyCombatFightingToggle);
            // Alt+F was the historical marker-menu default. It now belongs to
            // the fighting-only scan; migrate that exact collision in existing
            // CFG files while preserving every other custom assignment.
            if (IsLegacyAltF(g_keyMarkerMenu) && IsLegacyAltF(g_keyCombatFightingScan))
            {
                g_keyMarkerMenu = "alt+m";
                Log::Write("Config: key_marker_menu moved from Alt+F to Alt+M; Alt+F now scans fighting characters.");
            }
            ReadText(values, "key_combat_feedback_toggle", g_keyCombatFeedbackToggle);
            ReadNumber(values, "combat_watch_radius_metres", 1, 1000, g_combatWatchRadiusMetres);
            ReadNumber(values, "combat_watch_group_metres", 1, 1000, g_combatWatchGroupMetres);
            ReadNumber(values, "combat_watch_near_metres", 1, 10000, g_combatWatchNearMetres);
            ReadNumber(values, "combat_watch_near_ms", 100, 60000, g_combatWatchNearMs);
            ReadNumber(values, "combat_watch_far_ms", 100, 60000, g_combatWatchFarMs);
            ReadNumber(values, "combat_watch_stagger_ms", 1, 10000, g_combatWatchStaggerMs);
            ReadNumber(values, "combat_watch_scan_seconds", 1, 60, g_combatWatchScanSeconds);
            LoadSeparateRadars(values);
            ReadText(values, "key_neutral_watch_toggle", g_keyNeutralWatchToggle);
            ReadText(values, "key_neutral_watch_scan", g_keyNeutralWatchScan);
            ReadNumber(values, "neutral_watch_radius_metres", 1, 1000, g_neutralWatchRadiusMetres);
            ReadNumber(values, "neutral_watch_group_metres", 1, 1000, g_neutralWatchGroupMetres);
            ReadNumber(values, "neutral_watch_stagger_ms", 1, 10000, g_neutralWatchStaggerMs);
            ReadNumber(values, "neutral_watch_scan_seconds", 1, 60, g_neutralWatchScanSeconds);
            ReadText(values, "key_animal_watch_toggle", g_keyAnimalWatchToggle);
            ReadText(values, "key_animal_watch_scan", g_keyAnimalWatchScan);
            ReadNumber(values, "animal_watch_radius_metres", 1, 1000, g_animalWatchRadiusMetres);
            ReadNumber(values, "animal_watch_group_metres", 1, 1000, g_animalWatchGroupMetres);
            ReadNumber(values, "animal_watch_stagger_ms", 1, 10000, g_animalWatchStaggerMs);
            ReadNumber(values, "animal_watch_scan_seconds", 1, 60, g_animalWatchScanSeconds);
            ReadText(values, "key_ally_watch_toggle", g_keyAllyWatchToggle);
            ReadText(values, "key_ally_watch_scan", g_keyAllyWatchScan);
            ReadNumber(values, "ally_watch_radius_metres", 1, 1000, g_allyWatchRadiusMetres);
            ReadNumber(values, "ally_watch_group_metres", 1, 1000, g_allyWatchGroupMetres);
            ReadNumber(values, "ally_watch_stagger_ms", 1, 10000, g_allyWatchStaggerMs);
            ReadNumber(values, "ally_watch_scan_seconds", 1, 60, g_allyWatchScanSeconds);
            ReadNumber(values, "hostile_watch_radius_metres", 1, 1000, g_hostileWatchRadiusMetres);
            ReadNumber(values, "hostile_watch_group_metres", 1, 1000, g_hostileWatchGroupMetres);
            ReadNumber(values, "hostile_watch_near_metres", 1, 1000, g_hostileWatchNearMetres);
            ReadNumber(values, "hostile_watch_medium_metres", 1, 1000, g_hostileWatchMediumMetres);
            if (g_hostileWatchMediumMetres < g_hostileWatchNearMetres)
            {
                Log::Write("Config: hostile_watch_medium_metres raised to hostile_watch_near_metres.");
                g_hostileWatchMediumMetres = g_hostileWatchNearMetres;
            }
            ReadNumber(values, "hostile_watch_stagger_ms", 1, 10000, g_hostileWatchStaggerMs);
            if (values.find("watch_hostile_metres") != values.end())
                Log::Write("Config: watch_hostile_metres retired; use hostile_watch_radius_metres and Alt+Shift+W.");
            ReadNumber(values, "watch_scan_seconds", 1, 60,
                       g_watchScanSeconds);
            ReadText(values, "watch_blood_percents", g_watchBloodPercents);
            ReadNumber(values, "watch_vitals_log_seconds", 0, 3600,
                       g_watchVitalsLogSeconds);
            ReadNumber(values, "explorer_step_metres", 1, 500,
                       g_explorerStepMetres);
            ReadNumber(values, "explorer_long_step_metres", 1, 1000,
                       g_explorerLongStepMetres);
            ReadNumber(values, "explorer_view_max", 1, 100, g_explorerViewMax);
            ReadNumber(values, "explorer_view_near_metres", 1, 20000, g_explorerViewNearMetres);
            ReadNumber(values, "explorer_view_medium_metres", 1, 20000, g_explorerViewMediumMetres);
            ReadNumber(values, "explorer_view_far_metres", 1, 20000, g_explorerViewFarMetres);
            if (g_explorerViewNearMetres >= g_explorerViewMediumMetres ||
                g_explorerViewMediumMetres >= g_explorerViewFarMetres)
            {
                Log::Write("Config: view distance thresholds must increase; using 50, 300, 500 metres.");
                g_explorerViewNearMetres = 50;
                g_explorerViewMediumMetres = 300;
                g_explorerViewFarMetres = 500;
            }
            ReadNumber(values, "explorer_view_very_near_metres", 0, 20000,
                       g_explorerViewVeryNearMetres);
            // Preserve existing custom bands when adding this smaller one.
            if (g_explorerViewVeryNearMetres >= g_explorerViewNearMetres)
            {
                g_explorerViewVeryNearMetres = g_explorerViewNearMetres - 1;
                Log::Write("Config: Very near must end below Near; using " +
                           Text::Number(g_explorerViewVeryNearMetres) + " metres.");
            }
            ReadNumber(values, "explorer_landmark_radius_metres", 0, 20000,
                       g_explorerLandmarkRadiusMetres);
            ReadNumber(values, "explorer_landmark_max", 1, 20,
                       g_explorerLandmarkMax);
            ReadNumber(values, "explorer_focus_tolerance_metres", 1, 50,
                       g_explorerFocusToleranceMetres);
            ReadFlag(values, "explorer_mouse_pointer", g_explorerMousePointer);
            ReadNumber(values, "explorer_nearby_radius_metres", 0, 20,
                       g_explorerNearbyRadiusMetres);
            ReadNumber(values, "explorer_nearby_height_metres", 0, 20,
                       g_explorerNearbyHeightMetres);
            ReadNumber(values, "explorer_nearby_max", 0, 20,
                       g_explorerNearbyMax);
            ReadFlag(values, "explorer_repeat_location",
                     g_explorerRepeatLocation);
            ReadNumber(values, "explorer_town_borders_percent", 1, 400,
                       g_explorerTownBordersPercent);
            ReadFlag(values, "movement_check_path", g_movementCheckPath);
            ReadNumber(values, "movement_arrival_metres", 1, 20,
                       g_movementArrivalMetres);
            ReadNumber(values, "movement_failure_seconds", 1, 60,
                       g_movementFailureSeconds);
            ReadText(values, "key_explorer_forward", g_keyExplorerForward);
            ReadText(values, "key_explorer_backward", g_keyExplorerBackward);
            ReadText(values, "key_explorer_left", g_keyExplorerLeft);
            ReadText(values, "key_explorer_right", g_keyExplorerRight);
            ReadText(values, "key_explorer_home", g_keyExplorerHome);
            ReadText(values, "key_explorer_view", g_keyExplorerView);
            ReadText(values, "key_explorer_floor_up", g_keyExplorerFloorUp);
            ReadText(values, "key_explorer_floor_down", g_keyExplorerFloorDown);
            ReadText(values, "key_explorer_repeat", g_keyExplorerRepeat);
            ReadText(values, "key_explorer_item_previous", g_keyExplorerItemPrevious);
            ReadText(values, "key_explorer_item_next", g_keyExplorerItemNext);
            ReadText(values, "key_location_report", g_keyLocationReport);
            ReadText(values, "key_adjacent_regions", g_keyAdjacentRegions);
            ReadText(values, "key_camera_turn_left",  g_keyCameraTurnLeft);
            ReadText(values, "key_camera_turn_right", g_keyCameraTurnRight);
            ReadText(values, "key_camera_angle_up",   g_keyCameraAngleUp);
            ReadText(values, "key_camera_angle_down", g_keyCameraAngleDown);
            ReadText(values, "key_camera_zoom_in",    g_keyCameraZoomIn);
            ReadText(values, "key_camera_zoom_out",   g_keyCameraZoomOut);
            ReadText(values, "key_camera_report",     g_keyCameraReport);
            ReadText(values, "key_camera_preset_1",   g_keyCameraPreset1);
            ReadText(values, "key_camera_preset_2",   g_keyCameraPreset2);
            ReadText(values, "key_camera_preset_3",   g_keyCameraPreset3);
            ReadText(values, "camera_presets",        g_cameraPresets);
            ReadNumber(values, "camera_fine_yaw_degrees", 1, 45,
                       g_cameraFineYawDegrees);
            ReadNumber(values, "camera_fine_pitch_degrees", 1, 45,
                       g_cameraFinePitchDegrees);
            ReadNumber(values, "camera_zoom_min_metres", 1, 500,
                       g_cameraZoomMinMetres);
            ReadNumber(values, "camera_zoom_max_metres", 1, 1000,
                       g_cameraZoomMaxMetres);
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
    unsigned PauseSettleMs()                { return g_pauseSettleMs; }
    unsigned LootWaitMs()                   { return g_lootWaitMs; }
    unsigned LootPickupMetres()             { return g_lootPickupMetres; }
    const std::string& KeySpeedNormal()     { return g_keySpeedNormal; }
    const std::string& KeySpeedFast()       { return g_keySpeedFast; }
    const std::string& KeySpeedFastest()    { return g_keySpeedFastest; }
    const std::string& KeyStopMovement()    { return g_keyStopMovement; }
    const std::string& KeyWalkSpeedNext()    { return g_keyWalkSpeedNext; }
    const std::string& KeyWalkSpeedPrevious(){ return g_keyWalkSpeedPrevious; }
    const std::string& KeySneak()            { return g_keySneak; }
    const std::string& KeySneakStatus()      { return g_keySneakStatus; }
    const std::string& KeySneakLight()       { return g_keySneakLight; }
    unsigned SneakStatusSettleMs()           { return g_sneakStatusSettleMs; }
    const std::string& KeyBehaviour()        { return g_keyBehaviour; }
    const std::string& KeyJobs()             { return g_keyJobs; }
    const std::string& KeyJobsToggle()       { return g_keyJobsToggle; }
    const std::string& KeyJobsRemove()       { return g_keyJobsRemove; }
    const std::string& KeyJobsUp()           { return g_keyJobsUp; }
    const std::string& KeyJobsDown()         { return g_keyJobsDown; }
    const std::string& KeyMarkerMenu() { return g_keyMarkerMenu; }
    const std::string& KeyMarkerPrevious() { return g_keyMarkerPrevious; }
    const std::string& KeyMarkerNext() { return g_keyMarkerNext; }
    float MarkerPanningStrength() { return g_markerPanningStrength; }
    float MarkerPitchScale() { return g_markerPitchScale; }
    unsigned MarkerPitchDistanceMetres() { return g_markerPitchDistanceMetres; }
    unsigned MarkerFadeMetres() { return g_MarkerFadeMetres; }
    unsigned MarkerNearMetres() { return g_MarkerNearMetres; }
    unsigned MarkerNearMs() { return g_MarkerNearMs; }
    unsigned MarkerFarMs() { return g_MarkerFarMs; }
    unsigned MarkerStaggerMs() { return g_markerStaggerMs; }
    PositionalAudioSettings GetPositionalAudioSettings()
    {
        PositionalAudioSettings settings;
        settings.panningStrength = g_markerPanningStrength;
        settings.pitchScale = g_markerPitchScale;
        settings.pitchDistanceMetres = g_markerPitchDistanceMetres;
        settings.fadeMetres = g_MarkerFadeMetres;
        settings.nearMetres = g_MarkerNearMetres;
        settings.nearMs = g_MarkerNearMs;
        settings.farMs = g_MarkerFarMs;
        settings.staggerMs = g_markerStaggerMs;
        return settings;
    }
    void ApplyPositionalAudioSettings(const PositionalAudioSettings& requested)
    {
        const PositionalAudioSettings settings = BoundedAudio(requested);
        g_markerPanningStrength = settings.panningStrength;
        g_markerPitchScale = settings.pitchScale;
        g_markerPitchDistanceMetres = settings.pitchDistanceMetres;
        g_MarkerFadeMetres = settings.fadeMetres;
        g_MarkerNearMetres = settings.nearMetres;
        g_MarkerNearMs = settings.nearMs;
        g_MarkerFarMs = settings.farMs;
        g_markerStaggerMs = settings.staggerMs;
    }
    bool SavePositionalAudioSettings(const PositionalAudioSettings& requested)
    {
        try
        {
            if (g_folder.empty()) return false;
            const PositionalAudioSettings settings = BoundedAudio(requested);
            std::map<std::string, std::string> values;
            values["marker_panning_strength"] = Text::Decimal(settings.panningStrength, 3);
            values["marker_pitch_scale"] = Text::Decimal(settings.pitchScale, 3);
            values["marker_pitch_distance_metres"] = Text::Number(settings.pitchDistanceMetres);
            values["marker_fade_metres"] = Text::Number(settings.fadeMetres);
            values["marker_near_metres"] = Text::Number(settings.nearMetres);
            values["marker_near_ms"] = Text::Number(settings.nearMs);
            values["marker_far_ms"] = Text::Number(settings.farMs);
            values["marker_stagger_ms"] = Text::Number(settings.staggerMs);
            if (!WriteSettings(g_folder + kFileName, values)) return false;
            ApplyPositionalAudioSettings(settings);
            Log::Write("Config: positional audio settings saved and applied.");
            return true;
        }
        catch (...)
        {
            Log::Write("Config: failed to save positional audio settings.");
            return false;
        }
    }
    bool LoadSettingOverrides(std::vector<SettingValue>& settings)
    {
        try
        {
            if (g_folder.empty()) return false;
            std::map<std::string, std::string> defaults;
            std::ifstream input((g_folder + kFileName).c_str(), std::ios::binary);
            std::string line;
            while (std::getline(input, line))
            {
                if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
                size_t first = line.find_first_not_of(" \t");
                if (first == std::string::npos || line[first] != '#') continue;
                first = line.find_first_not_of(" \t", first + 1);
                if (first == std::string::npos) continue;
                const size_t equals = line.find('=', first);
                if (equals == std::string::npos) continue;
                const std::string key = TrimKey(line.substr(first, equals - first));
                defaults[key] = TrimKey(line.substr(equals + 1));
            }
            KeyValues::Map values;
            if (!KeyValues::Read(g_folder + kFileName, values)) return false;
            // Old installed CFGs lack the new comments; use effective values.
            RadarValues(defaults, g_casualtyRadar, false);
            RadarValues(defaults, g_fightingRadar, true);
            defaults["notices_speak"] = g_noticesSpeak ? "true" : "false";
            defaults["notices_history"] = Text::Number(g_noticesHistory);
            defaults["notices_repeat_ms"] = Text::Number(g_noticesRepeatMs);
            defaults["sonar_double_tap_ms"] = Text::Number(g_sonarDoubleTapMs);
            defaults["sonar_location_before"] = g_sonarLocationBefore ? "true" : "false";
            defaults["notices_ping_volume"] = Text::Number(g_noticesPingVolume);
            for (size_t i = 0; i < settings.size(); ++i)
            {
                const std::map<std::string, std::string>::const_iterator fallback =
                    defaults.find(settings[i].key);
                if (fallback != defaults.end()) settings[i].value = fallback->second;
                const KeyValues::Map::const_iterator found = values.find(settings[i].key);
                if (found != values.end()) settings[i].value = found->second;
            }
            return true;
        }
        catch (...)
        {
            Log::Write("Config: failed to load settings for the in-game menu.");
            return false;
        }
    }
    bool SaveSettingValues(const std::vector<SettingValue>& settings)
    {
        try
        {
            if (g_folder.empty() || settings.empty()) return false;
            std::map<std::string, std::string> values;
            for (size_t i = 0; i < settings.size(); ++i)
                values[settings[i].key] = settings[i].value;
            if (!WriteSettings(g_folder + kFileName, values)) return false;
            Log::Write("Config: in-game settings saved; restart-required values remain pending.");
            return true;
        }
        catch (...)
        {
            Log::Write("Config: failed to save the in-game settings.");
            return false;
        }
    }
    unsigned RegionPitchDistanceMetres() { return g_regionPitchDistanceMetres; }
    unsigned RegionFadeMetres() { return g_regionFadeMetres; }
    unsigned SonarRadiusMetres()            { return g_sonarRadiusMetres; }
    unsigned SonarMaxResults()              { return g_sonarMaxResults; }
    unsigned SonarDoubleTapMs()             { return g_sonarDoubleTapMs; }
    bool SonarLocationBefore()              { return g_sonarLocationBefore; }
    void ApplySonarLocationBefore(bool before) { g_sonarLocationBefore = before; }
    unsigned SonarMiscMaxResults()          { return g_sonarMiscMaxResults; }
    const std::string& SonarMisc()          { return g_sonarMisc; }
    unsigned SonarUnitsPerMetre()           { return g_sonarUnitsPerMetre; }
    unsigned SonarNorthOffsetDegrees()      { return g_sonarNorthOffsetDegrees; }
    bool SonarBuildingsInteractableOnly()
                                            { return g_sonarBuildingsInteractableOnly; }
    const std::string& SonarNavigationStructures() { return g_sonarNavigationStructures; }
    const std::string& SonarEnvironmentalObjects() { return g_sonarEnvironmentalObjects; }
    const std::string& SonarInteractableObjects() { return g_sonarInteractableObjects; }
    const std::string& SonarContainers() { return g_sonarContainers; }
    const std::string& SonarTrading() { return g_sonarTrading; }
    const std::string& SonarStationaryWeapons() { return g_sonarStationaryWeapons; }
    const std::string& SonarBuildings() { return g_sonarBuildings; }
    const std::string& StairModels() { return g_stairModels; }
    unsigned StairOwnerRadiusMetres() { return g_stairOwnerRadiusMetres; }
    const std::string& SonarExcludedBuildings()
                                            { return g_sonarExcludedBuildings; }
    const std::string& KeySonarSettings() { return g_keySonarSettings; }
    const std::string& KeySonar()            { return g_keySonar; }
    const std::string& KeySonarCategoryPrevious() { return g_keySonarCategoryPrevious; }
    const std::string& KeySonarCategoryNext() { return g_keySonarCategoryNext; }
    const std::string& KeySonarCategoryNeutrals() { return g_keySonarCategoryNeutrals; }
    const std::string& KeySonarCategoryHostiles() { return g_keySonarCategoryHostiles; }
    const std::string& KeySonarCategoryResources() { return g_keySonarCategoryResources; }
    const std::string& KeySonarCategoryInteractables() { return g_keySonarCategoryInteractables; }
    const std::string& KeySonarCategoryContainers() { return g_keySonarCategoryContainers; }
    const std::string& KeySonarCategoryItems() { return g_keySonarCategoryItems; }
    const std::string& KeySonarCategoryBuildings() { return g_keySonarCategoryBuildings; }
    const std::string& KeySonarCategoryNavigation() { return g_keySonarCategoryNavigation; }
    const std::string& KeySonarItemPrevious() { return g_keySonarItemPrevious; }
    const std::string& KeySonarItemNext() { return g_keySonarItemNext; }
    const std::string& KeySonarAllyPrevious() { return g_keySonarAllyPrevious; }
    const std::string& KeySonarAllyNext() { return g_keySonarAllyNext; }
    const std::string& KeySonarOrder()       { return g_keySonarOrder; }
    const std::string& KeySonarSteal()       { return g_keySonarSteal; }
    const std::string& KeySonarGoTo()        { return g_keySonarGoTo; }
    const std::string& KeySonarActions()     { return g_keySonarActions; }
    bool SonarProbeAllOrders()              { return g_sonarProbeAllOrders; }
    const std::string& KeyJournal()          { return g_keyJournal; }
    const std::string& KeyNotices()          { return g_keyNotices; }
    bool NoticesSpeak()                     { return g_noticesSpeak; }
    unsigned NoticesHistory()               { return g_noticesHistory; }
    unsigned NoticesRepeatMs()              { return g_noticesRepeatMs; }
    unsigned NoticesPingVolume()            { return g_noticesPingVolume; }
    const std::string& KeySheet()            { return g_keySheet; }
    const std::string& KeyDerived()          { return g_keyDerived; }
    const std::string& KeyTargetStats()      { return g_keyTargetStats; }
    const std::string& KeyDescribe()         { return g_keyDescribe; }
    const std::string& KeyPack()             { return g_keyPack; }
    const std::string& KeyResearch()         { return g_keyResearch; }
    const std::string& KeySquad()            { return g_keySquad; }
    const std::string& KeyMap()              { return g_keyMap; }
    const std::string& KeyProspect()         { return g_keyProspect; }
    const std::string& KeyBuild() { return g_keyBuild; }
    const std::string& KeyBuildSectionNext() { return g_keyBuildSectionNext; }
    const std::string& KeyBuildSectionPrevious() { return g_keyBuildSectionPrevious; }
    const std::string& KeyBuildNext() { return g_keyBuildNext; }
    const std::string& KeyBuildPrevious() { return g_keyBuildPrevious; }
    const std::string& KeyBuildLeft() { return g_keyBuildLeft; }
    const std::string& KeyBuildRight() { return g_keyBuildRight; }
    const std::string& KeyBuildActivate() { return g_keyBuildActivate; }
    const std::string& KeyBuildDescribe() { return g_keyBuildDescribe; }
    const std::string& KeyBuildNearby() { return g_keyBuildNearby; }
    const std::string& KeyBuildRepeat() { return g_keyBuildRepeat; }
    const std::string& KeyBuildClose() { return g_keyBuildClose; }
    const std::string& KeyBuildUndo() { return g_keyBuildUndo; }
    const std::string& KeyBuildFinish() { return g_keyBuildFinish; }
    const std::string& KeyBuildFloorUp() { return g_keyBuildFloorUp; }
    const std::string& KeyBuildFloorDown() { return g_keyBuildFloorDown; }
    const std::string& KeyBuildRotateLeft() { return g_keyBuildRotateLeft; }
    const std::string& KeyBuildRotateRight() { return g_keyBuildRotateRight; }
    const std::string& KeyBuildHeightUp() { return g_keyBuildHeightUp; }
    const std::string& KeyBuildHeightDown() { return g_keyBuildHeightDown; }
    const std::string& KeyBuildTiltUp() { return g_keyBuildTiltUp; }
    const std::string& KeyBuildTiltDown() { return g_keyBuildTiltDown; }
    const std::string& KeyBuildHome() { return g_keyBuildHome; }
    unsigned BuildStepMetres() { return g_buildStepMetres; }
    unsigned BuildWaitMs() { return g_buildWaitMs; }
    unsigned BuildNearbyRadiusMetres() { return g_buildNearbyRadiusMetres; }
    unsigned BuildNearbyMax() { return g_buildNearbyMax; }
    float BuildRotationDegrees() { return g_buildRotationDegrees; }
    float BuildHeightStep() { return g_buildHeightStep; }
    float BuildTiltDegrees() { return g_buildTiltDegrees; }
    const std::string& KeyResearchRemove()   { return g_keyResearchRemove; }
    const std::string& KeyResearchUp()       { return g_keyResearchUp; }
    const std::string& KeyResearchDown()     { return g_keyResearchDown; }
    bool SheetShowWindow()                  { return g_sheetShowWindow; }
    bool JournalSpeak()                     { return g_journalSpeak; }
    unsigned JournalHistory()               { return g_journalHistory; }
    bool WatchSpeak()                       { return g_watchSpeak; }
    bool TimeSpeak()                        { return g_timeSpeak; }
    bool WeatherSpeak()                     { return g_weatherSpeak; }
    unsigned EnvironmentPollMs()            { return g_environmentPollMs; }
    unsigned WeatherSettleMs()              { return g_weatherSettleMs; }
    unsigned WatchSettleMs()                { return g_watchSettleMs; }
    unsigned WatchMaxSpoken()               { return g_watchMaxSpoken; }
    const std::string& KeyHostileWatchToggle() { return g_keyHostileWatchToggle; }
    const std::string& KeyHostileWatchScan() { return g_keyHostileWatchScan; }
    const std::string& KeyCombatWatchToggle() { return g_keyCombatWatchToggle; }
    const std::string& KeyCombatWatchScan() { return g_keyCombatWatchScan; }
    const std::string& KeyCombatFightingScan() { return g_keyCombatFightingScan; }
    const std::string& KeyCombatFightingToggle() { return g_keyCombatFightingToggle; }
    const std::string& KeyCombatFeedbackToggle() { return g_keyCombatFeedbackToggle; }
    unsigned CombatWatchRadiusMetres() { return g_combatWatchRadiusMetres; }
    unsigned CombatWatchGroupMetres() { return g_combatWatchGroupMetres; }
    unsigned CombatWatchNearMetres() { return g_combatWatchNearMetres; }
    unsigned CombatWatchNearMs() { return g_combatWatchNearMs; }
    unsigned CombatWatchFarMs() { return g_combatWatchFarMs; }
    unsigned CombatWatchStaggerMs() { return g_combatWatchStaggerMs; }
    unsigned CombatWatchScanSeconds() { return g_combatWatchScanSeconds; }
    const std::string& KeyNeutralWatchToggle() { return g_keyNeutralWatchToggle; }
    const std::string& KeyNeutralWatchScan() { return g_keyNeutralWatchScan; }
    unsigned NeutralWatchRadiusMetres() { return g_neutralWatchRadiusMetres; }
    unsigned NeutralWatchGroupMetres() { return g_neutralWatchGroupMetres; }
    unsigned NeutralWatchStaggerMs() { return g_neutralWatchStaggerMs; }
    unsigned NeutralWatchScanSeconds() { return g_neutralWatchScanSeconds; }
    const std::string& KeyAnimalWatchToggle() { return g_keyAnimalWatchToggle; }
    const std::string& KeyAnimalWatchScan() { return g_keyAnimalWatchScan; }
    unsigned AnimalWatchRadiusMetres() { return g_animalWatchRadiusMetres; }
    unsigned AnimalWatchGroupMetres() { return g_animalWatchGroupMetres; }
    unsigned AnimalWatchStaggerMs() { return g_animalWatchStaggerMs; }
    unsigned AnimalWatchScanSeconds() { return g_animalWatchScanSeconds; }
    const std::string& KeyAllyWatchToggle() { return g_keyAllyWatchToggle; }
    const std::string& KeyAllyWatchScan() { return g_keyAllyWatchScan; }
    unsigned AllyWatchRadiusMetres() { return g_allyWatchRadiusMetres; }
    unsigned AllyWatchGroupMetres() { return g_allyWatchGroupMetres; }
    unsigned AllyWatchStaggerMs() { return g_allyWatchStaggerMs; }
    unsigned AllyWatchScanSeconds() { return g_allyWatchScanSeconds; }
    unsigned HostileWatchRadiusMetres() { return g_hostileWatchRadiusMetres; }
    unsigned RadarOtherFloorLowPassHz() { return g_radarOtherFloorLowPassHz; }
    unsigned MarkerSelectionOtherFloorLowPassHz() { return g_markerSelectionOtherFloorLowPassHz; }
    unsigned HostileWatchGroupMetres() { return g_hostileWatchGroupMetres; }
    unsigned HostileWatchNearMetres() { return g_hostileWatchNearMetres; }
    unsigned HostileWatchMediumMetres() { return g_hostileWatchMediumMetres; }
    unsigned HostileWatchStaggerMs() { return g_hostileWatchStaggerMs; }
    unsigned WatchScanSeconds()             { return g_watchScanSeconds; }
    const std::string& WatchBloodPercents() { return g_watchBloodPercents; }
    unsigned WatchVitalsLogSeconds()        { return g_watchVitalsLogSeconds; }
    unsigned ExplorerStepMetres()           { return g_explorerStepMetres; }
    unsigned ExplorerLongStepMetres()       { return g_explorerLongStepMetres; }
    unsigned ExplorerViewMax()              { return g_explorerViewMax; }
    unsigned ExplorerViewVeryNearMetres()    { return g_explorerViewVeryNearMetres; }
    unsigned ExplorerViewNearMetres()        { return g_explorerViewNearMetres; }
    unsigned ExplorerViewMediumMetres()      { return g_explorerViewMediumMetres; }
    unsigned ExplorerViewFarMetres()         { return g_explorerViewFarMetres; }
    unsigned ExplorerLandmarkRadiusMetres() { return g_explorerLandmarkRadiusMetres; }
    unsigned ExplorerLandmarkMax()          { return g_explorerLandmarkMax; }
    unsigned ExplorerFocusToleranceMetres()
                                            { return g_explorerFocusToleranceMetres; }
    bool ExplorerMousePointer()             { return g_explorerMousePointer; }
    unsigned ExplorerNearbyRadiusMetres()   { return g_explorerNearbyRadiusMetres; }
    unsigned ExplorerNearbyHeightMetres()   { return g_explorerNearbyHeightMetres; }
    unsigned ExplorerNearbyMax()            { return g_explorerNearbyMax; }
    bool ExplorerRepeatLocation()           { return g_explorerRepeatLocation; }
    unsigned ExplorerTownBordersPercent()   { return g_explorerTownBordersPercent; }
    bool MovementCheckPath()                { return g_movementCheckPath; }
    unsigned MovementArrivalMetres()        { return g_movementArrivalMetres; }
    unsigned MovementFailureSeconds()       { return g_movementFailureSeconds; }
    const std::string& KeyExplorerForward() { return g_keyExplorerForward; }
    const std::string& KeyExplorerBackward() { return g_keyExplorerBackward; }
    const std::string& KeyExplorerLeft() { return g_keyExplorerLeft; }
    const std::string& KeyExplorerRight() { return g_keyExplorerRight; }
    const std::string& KeyExplorerHome() { return g_keyExplorerHome; }
    const std::string& KeyExplorerView() { return g_keyExplorerView; }
    const std::string& KeyExplorerFloorUp() { return g_keyExplorerFloorUp; }
    const std::string& KeyExplorerFloorDown() { return g_keyExplorerFloorDown; }
    const std::string& KeyExplorerRepeat() { return g_keyExplorerRepeat; }
    const std::string& KeyExplorerItemPrevious() { return g_keyExplorerItemPrevious; }
    const std::string& KeyExplorerItemNext() { return g_keyExplorerItemNext; }
    const std::string& KeyLocationReport()   { return g_keyLocationReport; }
    const std::string& KeyAdjacentRegions()  { return g_keyAdjacentRegions; }
    const std::string& KeyCameraTurnLeft()   { return g_keyCameraTurnLeft; }
    const std::string& KeyCameraTurnRight()  { return g_keyCameraTurnRight; }
    const std::string& KeyCameraAngleUp()    { return g_keyCameraAngleUp; }
    const std::string& KeyCameraAngleDown()  { return g_keyCameraAngleDown; }
    const std::string& KeyCameraZoomIn()     { return g_keyCameraZoomIn; }
    const std::string& KeyCameraZoomOut()    { return g_keyCameraZoomOut; }
    const std::string& KeyCameraReport()     { return g_keyCameraReport; }
    const std::string& KeyCameraPreset1()    { return g_keyCameraPreset1; }
    const std::string& KeyCameraPreset2()    { return g_keyCameraPreset2; }
    const std::string& KeyCameraPreset3()    { return g_keyCameraPreset3; }
    const std::string& CameraPresets()       { return g_cameraPresets; }
    unsigned CameraFineYawDegrees()          { return g_cameraFineYawDegrees; }
    unsigned CameraFinePitchDegrees()        { return g_cameraFinePitchDegrees; }
    unsigned CameraZoomMinMetres()           { return g_cameraZoomMinMetres; }
    unsigned CameraZoomMaxMetres()           { return g_cameraZoomMaxMetres; }
    const std::string& BlockedGameplayKeys(){ return g_blockedGameplayKeys; }
}
