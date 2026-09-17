// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

namespace MyGUI { class Widget; }
class DatapanelGUI;
class Character;

// Kenshi's DatapanelGUI, read as text.
//
// A datapanel is the game's own label-and-value list: two MyGUI TextBoxes per
// row, built at runtime into a panel the layout leaves empty. Half of Kenshi's
// windows are made of them -- the stats window's six panels, the inventory's
// summary, the building windows -- so reading one is worth doing once, here,
// rather than in every module that meets one.
//
// This is the Phase 1 convention arriving in Phase 2: the text is the text the
// game already drew, in the game's own words and the player's own language,
// rather than something rebuilt from the data behind it. It is the only source
// for the things the mod cannot compute -- the derived statistics, which live
// past the end of the array getStat indexes -- and it is the better source for
// anything Kenshi words differently from its own API. The game answers
// "Attack" through CharStats::getStatName and draws "Melee attack"; what the
// player alongside can see is the second one.
//
// The price is that a datapanel only exists while its window does.
namespace Panels
{
    // Native stored tooltip, without moving the mouse or starting a timer.
    std::string Description(MyGUI::Widget* widget);
    struct Line
    {
        std::string label;      // the left-hand box
        std::string value;      // the right-hand box, often empty
        std::string description; // native tooltip, copied with the row
        MyGUI::Widget* widget;  // the left box itself, for Hover

        Line() : widget(0) {}

        // Kenshi writes its group headings as a line with no value and the
        // name wrapped in dashes -- "-Weapons-". They are how a flat panel
        // says where one group ends and the next begins.
        bool IsHeading() const;

        // The heading's name without the dashes. Empty when this is not one.
        std::string Heading() const;
    };

    typedef std::vector<Line> Lines;

    // The native bounty label/value producer used by the HUD. No cached widgets.
    bool ReadBounty(Character* character, Line& out);

    // Copy visible LifeBar captions by layout identity, never by geometry or
    // medical arithmetic. Blood, hunger, then anatomy; also building condition.
    void ReadHealthBars(MyGUI::Widget* medical, Lines& out, bool& partial);

    // Every line of every category of `panel`, in the order the panel holds
    // them. Nothing is thrown: an unreadable panel returns no lines.
    void Read(DatapanelGUI* panel, Lines& out);

    // The active category only, including tooltip text. Works even when the
    // HUD's extending panel is folded; no widget is retained by the caller.
    void ReadCurrent(DatapanelGUI* panel, Lines& out);

    // The same, written to the log under `name`. For working out what a window
    // actually contains, which is the only way anybody found out what was in
    // these panels in the first place.
    void Dump(DatapanelGUI* panel, const char* name);

    // Makes the game believe the mouse has arrived on `widget`.
    //
    // This is how a description or a tooltip gets filled: Kenshi writes those
    // on mouse-over and nowhere else, so a player who cannot point at a row
    // cannot have the sentence that explains it. Raising MyGUI's own event is
    // the same path the mouse takes, so whatever the game would have shown a
    // sighted player is what ends up in the window afterwards.
    //
    // UI thread only, like everything else that touches MyGUI. False when
    // there was no widget to hover.
    bool Hover(MyGUI::Widget* widget);

    // Undoes Hover, so the game is not left believing the mouse is parked on a
    // row of a window nobody is pointing at.
    void Unhover(MyGUI::Widget* widget);
}
