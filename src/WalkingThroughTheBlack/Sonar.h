// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include "Bearings.h"

#include <string>
#include <vector>

class hand;
class Character;

// Phase 2's cursor over the world.
//
// Unlike the Phase 1 cursor this does not traverse MyGUI: nearby world objects
// are not widgets. Open takes one frozen snapshot around the camera centre;
// arrows move through that snapshot and Backspace releases it.
// World shortcuts also browse fresh results without opening or pausing anything.
// Both scan and sound measure from the camera centre, through Listener.
namespace Sonar
{
    struct NearbyBuilding
    {
        std::string name;
        unsigned clock, metres;
        int floors;
        float distance;
    };

    bool IsOpen();
    void Open();

    // One key press, with the modifiers that were down when it arrived. The
    // modifiers matter because the list has two verbs on the same key: Enter
    // requests the native default right-click action, Ctrl+Enter asks the game
    // what else could be done to it -- the same pair of clicks Kenshi gives a
    // sighted player on the object itself.
    void HandleKey(int keyCode, bool shift, bool control, bool alt);

    // Called below UI/modal ownership, with gameplay available. Returns true
    // only for live sonar navigation or a verb on its most recently read target.
    bool HandleWorldKey(int keyCode, bool shift, bool control, bool alt);
    // Called only on a physical key-down edge, before other HUD consumers.
    // Modifier edges are ignored; another key/window cancels the first tap.
    void ObserveWorldPress(int keyCode, bool shift, bool control, bool alt,
                           bool worldAvailable);
    void CancelCategoryTap();
    // Returning to world exploration hands Enter/repeat back to its cursor.
    void ReleaseFocus();

    // Same one-shot item1 cue as Page Up/Down, without changing sonar focus.
    // The caller stops SonarSelection before cycling, including empty/missing
    // targets. Playback is synchronous to request, never to wait for completion.
    void PlayTargetSelection(const hand& target, const std::string& name);

    // Current native interior/roof/wall state for a live character. This is
    // the same reader used by Page Up/Down, but omits access and door details
    // when includeAccess is false. No game pointer survives the call.
    std::string DescribeCharacterLocation(Character* character,
                                          bool includeAccess = false);

    // Fresh membership in each target's current category, including native
    // detection and the sorted result cap. Does not change either sonar's
    // focus/category or speak. One query per distinct category in this batch.
    void FindAvailableTargets(const std::vector<hand>& targets,
                              std::vector<bool>& available);

    // Same native character query/category rules, without changing any cursor.
    // A saturated native query is conservatively reported as partial.
    bool FindHostiles(unsigned radiusMetres, std::vector<hand>& targets, bool& partial);
    bool FindNeutrals(unsigned radiusMetres, std::vector<hand>& targets, bool& partial);
    // Unfiltered native nearby characters, including casualties and every
    // faction. Skips the selected character only while the camera follows it;
    // callers filter states and cap final results.
    bool FindCharacters(unsigned radiusMetres, std::vector<hand>& targets, bool& partial);

    // Useful BUILDING objects around an arbitrary world point. This shares the
    // sonar's category rules but does not change its cursor or speak.
    bool FindNearbyBuildings(float x, float y, float z, const Bearings::View& from,
                             unsigned radiusMetres, unsigned maximum,
                             std::vector<NearbyBuilding>& buildings, bool& partial);

    // Reuse the same orders for an explicit target held by another world
    // cursor. These never rescan or replace sonar rows, category or live focus.
    // Enter preserves the player's pause; the action menu borrows a modal
    // session and restores it on Backspace or action. False means no order was
    // given/menu opened (including an existing modal owner or a gone target).
    bool OrderTarget(const hand& target, const std::string& name, bool goTo = false,
                     bool shifted = false, bool stealing = false);
    bool OpenTargetActions(const hand& target, const std::string& name);

    // Releases any pause/input ownership without speaking. Called when Kenshi
    // replaces the in-game HUD, including game load and return to title.
    void Tick(bool canQuery);
    void Reset();
}
