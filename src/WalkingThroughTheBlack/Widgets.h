// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

namespace MyGUI { class Widget; }

// Turning a MyGUI widget tree into a list a blind player can walk.
//
// This is the reading half of the mod and it is deliberately generic: it knows
// about MyGUI, it knows nothing about the title screen, the inventory or the
// map. Kenshi has 52 screens and 754 declared widgets (see reference\ui-map),
// and writing a reader for each of them is how an accessibility mod dies of
// fatigue. One walker, one role vocabulary, one reading order.
//
// What it deliberately does NOT do: reconstruct text from localisation keys or
// from the FCS. It reads the Caption MyGUI has already rendered, so the player
// hears their Kenshi in their language, not ours.
namespace Widgets
{
    // The descendant of `root` whose name ends in `suffix`, or NULL.
    //
    // Kenshi prefixes every widget name with the layout instance it came from,
    // so the name in the .layout file is a suffix of the name at runtime.
    // Three modules had grown a private copy of this; it lives here now.
    MyGUI::Widget* Find(MyGUI::Widget* root, const char* suffix);

    enum Control
    {
        ControlNone = 0,
        ControlButton,
        ControlEdit,
        ControlCombo,
        ControlList,
        ControlTableRow,
        ControlScroll,
        ControlSlider,
        ControlTabs
    };

    // One thing on screen worth hearing.
    struct Item
    {
        MyGUI::Widget* widget;

        // L10n key for the word that names what this is: "role.button",
        // "role.text"... Never NULL; "role.panel" is the fallback.
        const char* role;

        // The rendered caption, cleaned. May be empty: an icon-only button is
        // still worth landing on, it just has nothing to say for itself yet.
        std::string label;

        // Can the player DO something with it. Decides what the cursor lands on
        // versus what it merely reads out.
        bool actionable;

        // Enabled and with every ancestor enabled. A greyed-out button is still
        // listed -- knowing that Continue exists but is unavailable is exactly
        // the information a sighted player gets for free.
        bool enabled;

        // The part of the control that MyGUI does not put in its caption: the
        // selected list entry, a slider value, or checked/selected state.
        std::string value;
        std::string state;
        std::string description;

        // The interaction Cursor should perform without using cross-DLL RTTI.
        // Widgets assigns this only after checking getTypeName().
        Control control;

        // Which section of the screen this belongs to. Index into the Sections
        // list Scan fills alongside the items.
        size_t section;
        size_t row;

        Item() : widget(0), role("role.panel"), actionable(false), enabled(true),
                 control(ControlNone), section(0), row(0) { }
    };

    typedef std::vector<Item> List;

    // One panel of a screen: a run of consecutive items that belong together.
    //
    // Kenshi lays its screens out in panels, and the character editor is what
    // taught us that reading straight down the pixels is wrong. It is two
    // columns: the character on the left, thirty appearance sliders on the
    // right. Sorted by screen row, the two columns interleave -- name, then the
    // BODY tab, then the race arrows, then a face slider -- and fifty-six items
    // arrive in an order that belongs to no part of the screen. A newspaper is
    // not read that way and neither is this.
    //
    // So a section is read out whole before the next one begins, and the cursor
    // stays inside one until the player asks for another.
    struct Section
    {
        // The panel's own heading, when the panel starts with one: Kenshi's
        // "RACE STATS" and "RACE DESCRIPTION" are real text on screen and are
        // used as-is. Empty for panels that have no title, and empty is fine --
        // "section 3 of 5" orientates a player perfectly well, and inventing a
        // name for every panel of every screen is exactly the per-screen work
        // this mod exists to avoid.
        std::string name;

        size_t first;   // index of its first item
        size_t count;   // how many items it holds; never zero

        Section() : first(0), count(0) { }
    };

    typedef std::vector<Section> Sections;

    // Walks everything visible under `root`, fills `out` in reading order and
    // divides it into sections.
    //
    // Within a section: top to bottom, left to right, with widgets on the same
    // row grouped. Between sections: down a column before across to the next.
    //
    // Never throws; on any failure `out` is left as it was. An empty list means
    // "nothing to say here", never "something went wrong" -- that goes to the
    // log.
    void Scan(MyGUI::Widget* root, List& out, Sections& sections);

    // Options uses one flat list per selected native tab. Hidden tab pages
    // are never walked; the tab selector itself exposes every page.
    void ScanOptions(MyGUI::Widget* root, List& out, Sections& sections);
    bool Read(MyGUI::Widget* root, MyGUI::Widget* widget, Item& out);

    // The rendered caption of one widget, cleaned and ready to speak. Empty
    // when the widget has no text of its own.
    std::string Caption(MyGUI::Widget* widget);

    // Finds a descendant whose BaseLayout-prefixed name ends in `suffix` and
    // returns its rendered caption. Used for screen titles and the values next
    // to Kenshi's icon-only arrow buttons.
    std::string CaptionBySuffix(MyGUI::Widget* root, const char* suffix);

    // Changes a slider, combo box or list by one logical step. `direction` is
    // negative or positive. Returns false when the item has no adjustable
    // value or is already at the end of a non-wrapping control.
    bool Adjust(const Item& item, int direction);

    // Performs the native MyGUI action for buttons, lists and combo boxes.
    // Edit boxes are deliberately excluded: Cursor gives those real key focus
    // so the player can type using MyGUI's own editor.
    bool Activate(const Item& item);
}
