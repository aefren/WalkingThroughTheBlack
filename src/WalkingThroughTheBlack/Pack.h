// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// What the selected character is carrying: what I opens for a sighted player,
// said out loud.
//
// Called Pack and not Inventory because Kenshi already has a class by that
// name and this file has to name both in the same breath.
//
// Unlike the character sheet, there was never a choice about where to read
// this from. Kenshi's inventory window is a grid of icons: an image and a
// quantity label per item, laid out on a Tetris board of squares. Reading what
// it renders gives the slot captions from the layout and some loose numbers
// and not one item name. So the game's own data is the only source --
// Inventory::getAllSections, and the items in each.
//
// The grid itself is dropped on purpose. A SectionItem carries x, y, width and
// height because the board is a real space where a katana takes four squares
// and a rag takes one; for someone reading by ear that is noise, not
// information, and the list is linear. Those coordinates start mattering the
// day something has to be PUT somewhere: the action menu asks Kenshi to place
// the whole stack in the selected inventory section and keeps any remainder
// in its original footprint. Container contents are additional sections.
namespace Pack
{
    bool IsOpen();

    // Takes a reading of what the selected character carries and starts
    // reading it out alongside its native inventory window.
    void Open();

    // End the spoken session if its native window closes or selection changes.
    void Tick(bool eligible);

    void HandleKey(int keyCode, bool shift, bool control, bool alt);

    // Drops the snapshot and any input ownership without speaking. Called when
    // Kenshi replaces the in-game HUD.
    void Reset();
}
