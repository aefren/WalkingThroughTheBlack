// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// The character sheet: what C opens for a sighted player, said out loud.
//
// It does not read Kenshi's window, and that is a decision rather than a
// shortcut. CharacterStatsWindow is a layout of empty panels that DatapanelGUI
// fills at runtime, so the numbers ARE rendered as text and could be walked
// like a Phase 1 screen -- but they are only there while the window is open,
// they are spread across six panels laid out for the eye, and the window is a
// thing the player would have to be able to open first. The numbers themselves
// are one call away: Character::getStats, and the game's own formatter for the
// string the panel would have shown, bonuses included.
//
// So this is the sonar's shape, not the title screen's: one frozen snapshot,
// arrows down it, left and right to change which list it is. Somebody who has
// learned the sonar already knows how to read this.
//
// What it does NOT say yet is the DERIVED statistics -- carry weight, run
// speed, the combat multipliers. Those live past STAT_END in the same
// enumeration, and getStat is an index into a table that ends there. Reading
// them would be a read off the end of the game's own array, in the game's own
// process, with the campaign unsaved. They are worth having and they are worth
// measuring for first.
namespace Sheet
{
    bool IsOpen();

    // Takes a reading of the selected character and starts reading it out.
    void Open();

    // The derived statistics -- carry weight, run speed, the combat
    // multipliers -- as a list of their own.
    //
    // A separate key rather than a ninth group, because they are not the same
    // kind of thing and they do not come from the same place. Everything else
    // this module says is computed from CharStats; these are read off Kenshi's
    // own window, which therefore has to be open. They live past STAT_END in
    // the enumeration, where getStat indexes nothing, so the window is not one
    // source among several: it is the only one that is not a read off the end
    // of the game's own array.
    void OpenDerived();

    // Speaks the game's own description of the row the cursor is on.
    //
    // Kenshi writes that sentence when the mouse arrives on a stat and nowhere
    // else, so the mod arranges for the mouse to have arrived. See
    // Panels::Hover: this is the first use of a mechanism that every tooltip
    // in the game is waiting behind.
    void Describe();

    void HandleKey(int keyCode, bool shift, bool control, bool alt);

    // Drops the snapshot and any input ownership without speaking. Called when
    // Kenshi replaces the in-game HUD.
    void Reset();
}
