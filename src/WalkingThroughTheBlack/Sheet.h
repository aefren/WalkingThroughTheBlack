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
    // While it is open, unmodified 1-0 use Kenshi's native squad slots and
    // rebuild the same group without moving the current row.
    void Open();

    // V reads modifiers, current HUD attributes and contextual self actions.
    // Stat values/descriptions share a snapshot; actions refresh on entry and
    // confirmation. It does not open the C window.
    void OpenDerived();

    // V is bound to the identity it opened on; selection changes close it.
    void Tick(bool eligible);

    // Speaks the game's own description of the row the cursor is on.
    //
    // Read through CharacterStatsWindow::getStat, without retaining a widget
    // or relying on mouse events to populate a description panel.
    void Describe();

    void HandleKey(int keyCode, bool shift, bool control, bool alt);

    // Drops the snapshot and any input ownership without speaking. Called when
    // Kenshi replaces the in-game HUD.
    void Reset();
}
