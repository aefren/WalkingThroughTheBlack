// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Widgets.h"
#include "Config.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Panels.h"
#include "Text.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <set>

namespace
{
    struct Role
    {
        const char* type;
        const char* key;
        bool actionable;
        Widgets::Control control;
    };

    // Kenshi's custom appearance controls are first-class controls here: they
    // are what makes the character editor more than a row of named buttons.
    const Role kRoles[] =
    {
        { "Button",        "role.button",      true,  Widgets::ControlButton },
        { "StrangeButton", "role.button",      true,  Widgets::ControlButton },
        { "EditBox",       "role.edit",        true,  Widgets::ControlEdit   },
        { "Edit",          "role.edit",        true,  Widgets::ControlEdit   },
        { "ComboBox",      "role.combo",       true,  Widgets::ControlCombo  },
        { "ListBox",       "role.list",        true,  Widgets::ControlList   },
        { "List",          "role.list",        true,  Widgets::ControlList   },
        { "MultiListBox",  "role.table",       true,  Widgets::ControlList   },
        { "TabControl",    "role.tabbar",      false, Widgets::ControlNone   },
        { "TabItem",       "role.tab",         true,  Widgets::ControlButton },
        { "ItemBox",       "role.grid",        true,  Widgets::ControlButton },
        { "ScrollView",    "role.scrollarea",  false, Widgets::ControlNone   },
        { "ScrollBar",     "role.scrollbar",   true,  Widgets::ControlScroll },
        { "VScroll",       "role.scrollbar",   true,  Widgets::ControlScroll },
        { "HScroll",       "role.scrollbar",   true,  Widgets::ControlScroll },
        { "ListScrollBar", "role.slider",      true,  Widgets::ControlScroll },
        { "Slider",        "role.slider",      true,  Widgets::ControlSlider },
        { "MultiSlider",   "role.panel",       false, Widgets::ControlNone   },
        { "MenuItem",      "role.menuitem",    true,  Widgets::ControlButton },
        { "ProgressBar",   "role.progress",    false, Widgets::ControlNone   },
        { "TextBox",       "role.text",        false, Widgets::ControlNone   },
        { "StaticText",    "role.text",        false, Widgets::ControlNone   },
        { "ImageBox",      "role.image",       false, Widgets::ControlNone   },
        { "StaticImage",   "role.image",       false, Widgets::ControlNone   },
        { "Window",        "role.window",      false, Widgets::ControlNone   },
        { "Widget",        "role.panel",       false, Widgets::ControlNone   }
    };

    const Role* RoleOf(const std::string& typeName)
    {
        for (size_t i = 0; i < sizeof(kRoles) / sizeof(kRoles[0]); ++i)
        {
            if (typeName == kRoles[i].type)
            {
                return &kRoles[i];
            }
        }
        return 0;
    }

    bool EndsWith(const std::string& text, const char* suffix)
    {
        if (suffix == 0)
        {
            return false;
        }
        const size_t count = std::strlen(suffix);
        return text.size() >= count && text.compare(text.size() - count, count, suffix) == 0;
    }

    bool SameText(const std::string& a, const std::string& b)
    {
        if (a.size() != b.size())
        {
            return false;
        }
        for (size_t i = 0; i < a.size(); ++i)
        {
            char left = a[i];
            char right = b[i];
            if (left >= 'A' && left <= 'Z') left = static_cast<char>(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z') right = static_cast<char>(right - 'A' + 'a');
            if (left != right)
            {
                return false;
            }
        }
        return true;
    }

    // Text lives in the skin's text sub-widget, not in Widget itself. Asking
    // the sub-widget works for buttons, text boxes and Kenshi's custom skins
    // without relying on RTTI across the DLL boundary.
    std::string CaptionOf(MyGUI::Widget* widget)
    {
        MyGUI::ISubWidgetText* text = widget->getSubWidgetText();
        if (text == 0)
        {
            MyGUI::Widget* client = widget->getClientWidget();
            if (client != 0 && client != widget)
            {
                text = client->getSubWidgetText();
            }
        }
        if (text == 0)
        {
            // A Window keeps its title in a caption widget belonging to the
            // skin, not in a sub-widget of its own, so the generic path above
            // finds nothing and the window announces itself as nameless. This
            // is how "ADVANCED OPTIONS" gets spoken -- and every other Kenshi
            // window after it, since they are all built the same way.
            if (widget->getTypeName() == "Window")
            {
                return static_cast<MyGUI::Window*>(widget)->getCaption().asUTF8();
            }
            return std::string();
        }
        // Do not clean here. Speech::Say is the single cleanup point for the
        // whole mod; keeping it there prevents UI readers from drifting into
        // subtly different markup and whitespace rules.
        return text->getCaption().asUTF8();
    }

    MyGUI::Widget* FindBySuffix(MyGUI::Widget* root, const char* suffix)
    {
        if (root == 0)
        {
            return 0;
        }
        if (EndsWith(root->getName(), suffix))
        {
            return root;
        }
        const size_t children = root->getChildCount();
        for (size_t i = 0; i < children; ++i)
        {
            MyGUI::Widget* found = FindBySuffix(root->getChildAt(i), suffix);
            if (found != 0)
            {
                return found;
            }
        }
        return 0;
    }

    std::string CaptionAt(MyGUI::Widget* root, const char* suffix)
    {
        MyGUI::Widget* found = FindBySuffix(root, suffix);
        return found != 0 ? CaptionOf(found) : std::string();
    }

    struct Nearby
    {
        MyGUI::Widget* target;
        MyGUI::Widget* best;
        long score;

        Nearby(MyGUI::Widget* value) : target(value), best(0), score(0x7fffffffL) { }
    };

    // Runtime datapanel lines do not name their checkbox and slider pieces.
    // What they do preserve is layout: the option name and its control share a
    // row. This turns that visible relationship into a label without shipping
    // a single Kenshi string.
    void FindNearbyText(MyGUI::Widget* at, Nearby& result)
    {
        if (at == 0 || !at->getInheritedVisible())
        {
            return;
        }

        if (at != result.target)
        {
            const std::string& type = at->getTypeName();
            if (type == "TextBox" || type == "StaticText" || type == "EditBox" || type == "Edit")
            {
                const std::string caption = CaptionOf(at);
                if (!caption.empty())
                {
                    const int targetY = result.target->getAbsoluteTop() + result.target->getHeight() / 2;
                    const int candidateY = at->getAbsoluteTop() + at->getHeight() / 2;
                    const int vertical = std::abs(targetY - candidateY);

                    // The tolerance is the height of the control being labelled
                    // and nothing else. It used to take the taller of the two,
                    // which meant a paragraph of word-wrapped text -- a race
                    // description, say -- widened its own catchment until it
                    // could be claimed from the far side of the screen. What is
                    // being asked here is "is this text on my row", and only
                    // the row's own height answers that.
                    const int tolerance = std::max(8, result.target->getHeight());
                    if (vertical <= tolerance)
                    {
                        const int targetX = result.target->getAbsoluteLeft();
                        const int candidateX = at->getAbsoluteLeft();
                        const int horizontal = std::abs(targetX - candidateX);
                        const long rightPenalty = candidateX > targetX ? 1000L : 0L;
                        const long score = static_cast<long>(vertical) * 10000L + horizontal + rightPenalty;
                        if (score < result.score)
                        {
                            result.best = at;
                            result.score = score;
                        }
                    }
                }
            }
        }

        const size_t children = at->getChildCount();
        for (size_t i = 0; i < children; ++i)
        {
            FindNearbyText(at->getChildAt(i), result);
        }
    }

    std::string NearbyLabel(MyGUI::Widget* root, MyGUI::Widget* widget)
    {
        Nearby nearby(widget);
        FindNearbyText(root, nearby);
        return nearby.best != 0 ? CaptionOf(nearby.best) : std::string();
    }

    struct KnownControl
    {
        const char* name;
        const char* labelKey;
        const char* valueName;
    };

    const KnownControl kKnownControls[] =
    {
        { "RaceLeftButton",     "control.previous_race",      "RaceText" },
        { "RaceRightButton",    "control.next_race",          "RaceText" },
        { "SubRaceLeftButton",  "control.previous_subrace",   "SubRaceText" },
        { "SubRaceRightButton", "control.next_subrace",       "SubRaceText" },
        { "GenderLeftButton",   "control.previous_gender",    "GenderText" },
        { "GenderRightButton",  "control.next_gender",        "GenderText" },
        { "CharLeftArrow",      "control.previous_character", "CharIndexText" },
        { "CharRightArrow",     "control.next_character",     "CharIndexText" }
    };

    bool ApplyKnownControl(MyGUI::Widget* root, MyGUI::Widget* widget, Widgets::Item& item)
    {
        const std::string& name = widget->getName();
        // Scope generic file-control names to Kenshi's native character dialog.
        if ((EndsWith(name, "ListFiles") || EndsWith(name, "CurrentFolder") ||
             EndsWith(name, "ButtonUp") || EndsWith(name, "EditFileName")) &&
            FindBySuffix(root, "ListFiles") != 0 &&
            FindBySuffix(root, "CurrentFolder") != 0 &&
            FindBySuffix(root, "ButtonOpenSave") != 0)
        {
            if (EndsWith(name, "ListFiles") && widget->getTypeName() == "ListBox")
            {
                item.label = L10n::T("character_file.files");
                return true;
            }
            if (EndsWith(name, "CurrentFolder") && widget->getTypeName() == "ComboBox")
            {
                item.label = L10n::T("character_file.folder");
                item.value = CaptionOf(widget);
                return true;
            }
            if (EndsWith(name, "ButtonUp") && widget->getTypeName() == "Button")
            {
                item.label = L10n::T("character_file.up");
                return true;
            }
            if (EndsWith(name, "EditFileName") && widget->getTypeName() == "EditBox")
            {
                item.label = L10n::T("character_file.name");
                item.value = CaptionOf(widget);
                return true;
            }
        }
        for (size_t i = 0; i < sizeof(kKnownControls) / sizeof(kKnownControls[0]); ++i)
        {
            if (EndsWith(name, kKnownControls[i].name))
            {
                item.label = L10n::T(kKnownControls[i].labelKey);
                item.value = CaptionAt(root, kKnownControls[i].valueName);
                return true;
            }
        }

        // These names are considered only on the screen that also contains
        // TitleTextBox. "LeftButton" alone is too generic across Kenshi.
        if (FindBySuffix(root, "TitleTextBox") != 0)
        {
            if (EndsWith(name, "LeftButton"))
            {
                item.label = L10n::T("control.previous_beginning");
                item.value = CaptionAt(root, "TitleTextBox");
                return true;
            }
            if (EndsWith(name, "RightButton"))
            {
                item.label = L10n::T("control.next_beginning");
                item.value = CaptionAt(root, "TitleTextBox");
                return true;
            }
        }

        if (EndsWith(name, "NameText") && FindBySuffix(root, "BodyTabButton") != 0)
        {
            item.label = L10n::T("field.name");
            item.value = CaptionOf(widget);
            if (SameText(item.label, item.value))
            {
                item.value.clear();
            }
            return true;
        }
        return false;
    }

    void AddState(const Role& role, bool known, const std::string& ownCaption,
                  Widgets::Item& item)
    {
        if (role.control != Widgets::ControlButton || item.widget->getTypeName() != "Button")
        {
            return;
        }

        const std::string& name = item.widget->getName();
        MyGUI::Button* button = static_cast<MyGUI::Button*>(item.widget);

        if (EndsWith(name, "TabButton"))
        {
            item.role = "role.tab";
            item.state = L10n::T(button->getStateSelected() ? "state.selected" : "state.not_selected");
            return;
        }
        if (EndsWith(name, "ClothesButton"))
        {
            item.state = L10n::T(button->getStateSelected() ? "state.checked" : "state.unchecked");
            return;
        }

        // An unnamed button with a nearby row label is how DatapanelGUI draws
        // a checkbox. Known arrow buttons are excluded because their selected
        // bit has no meaning.
        if (!known && ownCaption.empty() && !item.label.empty())
        {
            item.state = L10n::T(button->getStateSelected() ? "state.checked" : "state.unchecked");
        }
    }

    void Enrich(MyGUI::Widget* root, const Role& role, MyGUI::Widget* widget, Widgets::Item& item)
    {
        const std::string ownCaption = CaptionOf(widget);
        item.label = ownCaption;
        item.role = role.key;
        item.actionable = role.actionable;
        item.control = role.control;
        item.enabled = widget->getInheritedEnabled();

        const bool known = ApplyKnownControl(root, widget, item);

        if (role.control == Widgets::ControlEdit)
        {
            MyGUI::EditBox* edit = static_cast<MyGUI::EditBox*>(widget);
            if (edit->getEditReadOnly() || edit->getEditStatic() || edit->getEditWordWrap())
            {
                item.actionable = false;
                item.control = Widgets::ControlNone;
                item.role = "role.text";
            }
        }
        else if (role.control == Widgets::ControlSlider)
        {
            MyGUI::Slider* slider = static_cast<MyGUI::Slider*>(widget);
            item.label = slider->mSliderName != 0 ? CaptionOf(slider->mSliderName) : item.label;
            item.value = slider->mSliderValue != 0 ? CaptionOf(slider->mSliderValue) : std::string();
        }
        else if (widget->getTypeName() == "ListScrollBar")
        {
            MyGUI::ListScrollBar* list = static_cast<MyGUI::ListScrollBar*>(widget);
            item.label = list->mListName != 0 ? CaptionOf(list->mListName) : item.label;
            item.value = list->mListValue != 0 ? CaptionOf(list->mListValue) : std::string();
            const std::string position = list->mListIndex != 0 ? CaptionOf(list->mListIndex) : std::string();
            if (!position.empty() && !SameText(position, item.value))
            {
                item.value = item.value.empty() ? position : item.value + ", " + position;
            }
        }
        else if (role.control == Widgets::ControlCombo)
        {
            MyGUI::ComboBox* combo = static_cast<MyGUI::ComboBox*>(widget);
            const size_t selected = combo->getIndexSelected();
            if (selected != MyGUI::ITEM_NONE && selected < combo->getItemCount())
            {
                item.value = combo->getItemNameAt(selected).asUTF8();
                if (SameText(item.label, item.value)) item.label.clear();
                item.state = L10n::Format("ui.option_position",
                                          Text::Number(selected + 1),
                                          Text::Number(combo->getItemCount()));
            }
            else
            {
                item.state = L10n::T("ui.no_selection");
            }
        }
        else if (role.control == Widgets::ControlList && widget->getTypeName() == "ListBox")
        {
            MyGUI::ListBox* list = static_cast<MyGUI::ListBox*>(widget);
            const size_t selected = list->getIndexSelected();
            if (selected != MyGUI::ITEM_NONE && selected < list->getItemCount())
            {
                item.value = list->getItemNameAt(selected).asUTF8();
                item.state = L10n::Format("ui.option_position",
                                          Text::Number(selected + 1),
                                          Text::Number(list->getItemCount()));
            }
            else
            {
                item.state = known && EndsWith(widget->getName(), "ListFiles")
                    ? (list->getItemCount() == 0 ? L10n::T("character_file.empty") :
                        L10n::Format("character_file.no_selection", Text::Number(list->getItemCount())))
                    : L10n::T("ui.no_selection");
            }
        }
        else if (role.control == Widgets::ControlScroll)
        {
            MyGUI::ScrollBar* scroll = static_cast<MyGUI::ScrollBar*>(widget);
            const size_t range = scroll->getScrollRange();
            if (range > 0 && item.value.empty())
            {
                item.value = L10n::Format("ui.option_position",
                                          Text::Number(scroll->getScrollPosition() + 1),
                                          Text::Number(range));
            }
        }

        // Only a control the player can act on may borrow a label from its row,
        // and this restriction is the whole difference between a screen that
        // reads and one that does not.
        //
        // A checkbox drawn by DatapanelGUI has no caption and needs the name
        // sitting beside it. A panel has no caption because it is a panel: it is
        // scaffolding, it holds other things, and it has nothing to say. Left
        // unrestricted, this handed the background image of the main menu the
        // version string, gave the description frame the paragraph inside it,
        // and made the character editor open by announcing "female" -- a tall,
        // silent NamePanel that had helped itself to the nearest words.
        if (item.label.empty() && !known && role.actionable)
        {
            item.label = NearbyLabel(root, widget);
        }
        AddState(role, known, ownCaption, item);
    }

    struct Placed
    {
        Widgets::Item item;
        int row;
        int left;
        size_t order;
    };

    bool Before(const Placed& a, const Placed& b)
    {
        if (a.row != b.row) return a.row < b.row;
        if (a.left != b.left) return a.left < b.left;
        return a.order < b.order;
    }

    std::string JoinValue(const std::string& a, const std::string& b)
    {
        if (a.empty()) return b;
        if (b.empty()) return a;
        return a + ", " + b;
    }

    // Kenshi writes "Difficulty:" and "Default" as two separate TextBoxes side
    // by side on one row -- that is what DataPanelLine is, a w1 and a w2 -- and
    // the same shape turns up in the stats window, the inventory and every
    // datapanel in the game. Read as two items it costs the player a keypress
    // to learn the value of a thing they have just been told the name of, and
    // worse, the name alone is a sentence that means nothing: "Difficulty".
    //
    // So a row of plain text is one item. Geometry rather than DataPanelLine on
    // purpose: the pairing is visible on screen and holds for every panel in
    // the game, while reaching the structure would need a different hook per
    // screen and would still miss the label/value pairs Kenshi lays out by hand
    // in its .layout files.
    //
    // Only text merges. The moment anything on the row can be pressed, typed
    // into or dragged, it is a control of its own and keeps its own line.
    bool Mergeable(const Widgets::Item& item)
    {
        return !item.actionable &&
               item.control == Widgets::ControlNone &&
               item.state.empty() &&
               std::strcmp(item.role, "role.text") == 0;
    }

    void MergeRows(std::vector<Placed>& placed)
    {
        std::vector<Placed> merged;
        merged.reserve(placed.size());

        for (size_t i = 0; i < placed.size(); ++i)
        {
            const bool joins = !merged.empty() &&
                               merged.back().row == placed[i].row &&
                               Mergeable(merged.back().item) &&
                               Mergeable(placed[i].item) &&
                               !merged.back().item.label.empty() &&
                               !placed[i].item.label.empty();
            if (joins)
            {
                merged.back().item.value =
                    JoinValue(merged.back().item.value, placed[i].item.label);
                continue;
            }
            merged.push_back(placed[i]);
        }

        placed.swap(merged);
    }

    // Kenshi builds a chooser out of three widgets: a left arrow, the current
    // value, and a right arrow. Race, subrace, gender, which character, which
    // beginning -- all of them. Both arrows already carry that value, because
    // the value is the thing the player pressed the arrow to find out. Left
    // alone, the middle widget makes the row read:
    //
    //     "Previous race, Greenlander, button"
    //     "Greenlander"
    //     "Next race, Greenlander, button"
    //
    // Three items and the same word three times, on a screen that has five such
    // rows. Dropping the echo costs nothing: the value is still announced from
    // either side of it, and it is announced again the moment it changes.
    //
    // Only an exact match, only plain text, and only when that text has nothing
    // of its own to add -- a merged "Strength, 12" keeps its value and is never
    // a candidate.
    void DropEchoedValues(std::vector<Placed>& placed)
    {
        std::set<std::string> announced;
        for (size_t i = 0; i < placed.size(); ++i)
        {
            if (placed[i].item.actionable && !placed[i].item.value.empty())
            {
                announced.insert(placed[i].item.value);
            }
        }
        if (announced.empty())
        {
            return;
        }

        std::vector<Placed> kept;
        kept.reserve(placed.size());
        for (size_t i = 0; i < placed.size(); ++i)
        {
            const Widgets::Item& item = placed[i].item;
            const bool echo = !item.actionable &&
                              item.value.empty() &&
                              !item.label.empty() &&
                              std::strcmp(item.role, "role.text") == 0 &&
                              announced.find(item.label) != announced.end();
            if (!echo)
            {
                kept.push_back(placed[i]);
            }
        }
        placed.swap(kept);
    }

    // Which panel an item belongs to: the ancestor that is a direct child of
    // the screen root. An item that IS a direct child of the root is its own
    // panel, which is how loose buttons sitting straight on a screen end up
    // grouped together further down.
    MyGUI::Widget* SectionOf(MyGUI::Widget* root, MyGUI::Widget* widget)
    {
        MyGUI::Widget* at = widget;
        while (at != 0 && at->getParent() != root && at->getParent() != 0)
        {
            at = at->getParent();
        }
        return at != 0 ? at : widget;
    }

    struct Group
    {
        MyGUI::Widget* panel;
        std::vector<Placed> items;
        bool substantial;

        Group() : panel(0), substantial(false) { }
    };

    // Is this panel a place of its own on the screen?
    //
    // Measured from the layout, never from what is currently inside it, and
    // that distinction is the whole point. Counting items looked right and was
    // not: Kenshi rebuilds the race stats and the appearance sliders for every
    // race, so a panel that held nine things for a Greenlander held six for a
    // Skeleton, crossed the threshold in one direction and not the other, and
    // the sections moved under a player who had just learnt where they were. A
    // screen reader's map has to survive the screen changing.
    //
    // Panel geometry does not move. The character editor is the same five boxes
    // in the same five places whatever race is in it, so the sections are too.
    bool Substantial(MyGUI::Widget* root, MyGUI::Widget* panel)
    {
        const int screen = root->getHeight();
        if (screen <= 0 || panel == 0)
        {
            return false;
        }
        // Height rather than area: Kenshi builds its screens as tall side
        // columns beside a tall main area, and height is what separates them.
        // The character editor's own numbers are the calibration -- the
        // character panel fills two fifths of the screen and the appearance
        // panel all of it, while the description, the stats and the confirm
        // button are a quarter, a quarter and a tenth.
        return panel->getHeight() * 100 >= screen * static_cast<int>(Config::SectionPanelPercent());
    }

    // A section has to be worth the keystroke that reaches it.
    //
    // A big panel stands on its own: that is what sections are for. A small one
    // does not, and neither does a widget sitting straight on the screen with
    // no panel at all. Small neighbours run together instead, so the race
    // description, the race stats and the confirm button under them are one
    // place to go rather than three -- and a title followed by two arrows is
    // one place rather than three, which is what "choose your beginning"
    // needed.
    //
    // Asymmetric on purpose. A run that swallowed whatever came next would put
    // the character's eleven controls and the thirty appearance sliders in one
    // section and undo the whole point; a panel large enough to be a section is
    // never absorbed into anything.
    //
    // The run also has to be tracked rather than inferred from the size of what
    // has been gathered so far. Asking "does the group I am adding to hold one
    // item" merges them in pairs and no further, which is how "choose your
    // beginning" first came out as five sections, two of them a single button.
    void Regroup(std::vector<Group>& groups)
    {
        std::vector<Group> merged;
        merged.reserve(groups.size());
        bool openRun = false;

        for (size_t i = 0; i < groups.size(); ++i)
        {
            const bool small = !groups[i].substantial;
            if (small && openRun)
            {
                for (size_t j = 0; j < groups[i].items.size(); ++j)
                {
                    merged.back().items.push_back(groups[i].items[j]);
                }
                continue;
            }

            merged.push_back(groups[i]);
            if (small)
            {
                merged.back().panel = 0;   // no longer one panel's worth
            }
            openRun = small;
        }

        groups.swap(merged);
    }

    void BuildSections(MyGUI::Widget* root, std::vector<Placed>& placed,
                       Widgets::List& out, Widgets::Sections& sections)
    {
        out.clear();
        sections.clear();
        if (placed.empty())
        {
            return;
        }

        // Panels appear in the order their first item does, and their items keep
        // the order they already had. Nothing is re-sorted here, and that is the
        // point: grouping is a rearrangement of the reading order, never a
        // replacement for it.
        //
        // An earlier version sorted panels down a column before across to the
        // next one, which read the character editor beautifully and broke the
        // screen before it -- the right-hand arrow of "choose your beginning"
        // sits in the right third of the panel, so column-first ordering moved
        // it away from the left-hand arrow it belongs beside. Grouping alone
        // fixes the interleaving; the ordering was solving a smaller problem at
        // a much larger price.
        std::vector<Group> groups;
        for (size_t i = 0; i < placed.size(); ++i)
        {
            MyGUI::Widget* panel = SectionOf(root, placed[i].item.widget);

            size_t found = groups.size();
            for (size_t g = 0; g < groups.size(); ++g)
            {
                if (groups[g].panel == panel)
                {
                    found = g;
                    break;
                }
            }
            if (found == groups.size())
            {
                Group group;
                group.panel = panel;
                group.substantial = Substantial(root, panel);
                groups.push_back(group);
                found = groups.size() - 1;
            }
            groups[found].items.push_back(placed[i]);
        }

        // A screen is only divided when it has at least two places to divide
        // it into. One panel and a scattering of loose widgets is one idea, and
        // cutting it up costs the player a key to reach the button at the
        // bottom and buys them nothing: the main menu, "choose your beginning"
        // and the advanced options window are all like that. The character
        // editor has two -- the character and its appearance -- and is the
        // screen sections were built for.
        size_t places = 0;
        for (size_t g = 0; g < groups.size(); ++g)
        {
            if (groups[g].substantial) ++places;
        }
        if (places < 2)
        {
            for (size_t g = 0; g < groups.size(); ++g)
            {
                groups[g].substantial = false;
            }
        }

        Regroup(groups);

        for (size_t g = 0; g < groups.size(); ++g)
        {
            Widgets::Section section;
            section.first = out.size();
            section.count = groups[g].items.size();

            for (size_t i = 0; i < groups[g].items.size(); ++i)
            {
                Widgets::Item item = groups[g].items[i].item;
                item.section = sections.size();
                out.push_back(item);
            }

            // The panel's heading, when it opens with one. Kenshi writes
            // "RACE STATS" as the first text of the stats panel, so the screen
            // names its own sections and the mod does not have to.
            const Widgets::Item& lead = out[section.first];
            if (!lead.actionable && !lead.label.empty() && lead.value.empty())
            {
                section.name = lead.label;
            }

            sections.push_back(section);
        }
    }

    bool OwnsItsChildren(const std::string& type)
    {
        return type == "EditBox" || type == "Edit" || type == "ComboBox" ||
               type == "ListBox" || type == "List" || type == "Slider" ||
               type == "ListScrollBar";
    }

    void Walk(MyGUI::Widget* root, MyGUI::Widget* widget, int band,
              const std::string& spokenByParent, bool isRoot,
              std::vector<Placed>& out, bool options = false)
    {
        if (widget == 0 || !widget->getVisible())
        {
            return;
        }

        const std::string& type = widget->getTypeName();
        if (options && type == "TabControl")
        {
            MyGUI::TabControl* tabs = static_cast<MyGUI::TabControl*>(widget);
            Placed placed;
            placed.item.widget = widget;
            placed.item.role = "role.tab";
            placed.item.control = Widgets::ControlTabs;
            placed.item.actionable = true;
            placed.item.enabled = widget->getInheritedEnabled();
            const size_t selected = tabs->getIndexSelected();
            const size_t count = tabs->getItemCount();
            if (selected < count)
            {
                placed.item.label = tabs->getItemNameAt(selected).asUTF8();
                placed.item.state = L10n::Format("ui.option_position",
                    Text::Number(selected + 1), Text::Number(count));
            }
            placed.row = band > 0 ? widget->getAbsoluteTop() / band : 0;
            placed.left = widget->getAbsoluteLeft();
            placed.order = out.size();
            out.push_back(placed);
            if (selected < count)
                Walk(root, tabs->getItemAt(selected), band, std::string(), true, out, true);
            return;
        }
        const Role* role = RoleOf(type);
        std::string spoken = spokenByParent;

        if (role != 0 && !isRoot)
        {
            Widgets::Item item;
            item.widget = widget;
            Enrich(root, *role, widget, item);

            const std::string primary = !item.label.empty() ? item.label : item.value;
            if ((item.actionable || !primary.empty()) && primary != spokenByParent)
            {
                Placed placed;
                placed.item = item;
                placed.row = band > 0 ? widget->getAbsoluteTop() / band : 0;
                placed.left = widget->getAbsoluteLeft();
                placed.order = out.size();
                out.push_back(placed);
                if (!primary.empty()) spoken = primary;
            }
        }

        if (OwnsItsChildren(type))
        {
            return;
        }

        const size_t children = widget->getChildCount();
        for (size_t i = 0; i < children; ++i)
        {
            Walk(root, widget->getChildAt(i), band, spoken, false, out, options);
        }
    }

    bool AdjustScroll(MyGUI::ScrollBar* scroll, int direction)
    {
        if (scroll == 0 || direction == 0)
        {
            return false;
        }
        const size_t range = scroll->getScrollRange();
        if (range <= 1)
        {
            return false;
        }

        const size_t old = scroll->getScrollPosition();
        size_t step = scroll->getScrollPage();
        if (step == 0) step = 1;
        size_t value = old;

        if (direction < 0)
        {
            value = old > step ? old - step : 0;
        }
        else
        {
            const size_t last = range - 1;
            value = old < last - std::min(step, last) ? old + step : last;
        }

        if (value == old)
        {
            return false;
        }
        scroll->setScrollPosition(value);
        scroll->eventScrollChangePosition(scroll, value);
        return true;
    }

    size_t WrappedSelection(size_t selected, size_t count, int direction)
    {
        if (count == 0)
        {
            return MyGUI::ITEM_NONE;
        }
        if (selected == MyGUI::ITEM_NONE || selected >= count)
        {
            return direction < 0 ? count - 1 : 0;
        }
        if (direction < 0)
        {
            return selected == 0 ? count - 1 : selected - 1;
        }
        return selected + 1 >= count ? 0 : selected + 1;
    }
}

namespace Widgets
{
    bool Read(MyGUI::Widget* root, MyGUI::Widget* widget, Item& out)
    {
        if (widget == NULL || !widget->getInheritedVisible()) return false;
        const Role* role = RoleOf(widget->getTypeName());
        if (role == NULL) return false;
        out = Item();
        out.widget = widget;
        Enrich(root, *role, widget, out);
        return true;
    }

    void ScanOptions(MyGUI::Widget* root, List& out, Sections& sections)
    {
        if (root == NULL) return;
        std::vector<Placed> placed;
        // A narrow row band keeps adjacent small-font controls in order.
        Walk(root, root, 1, std::string(), true, placed, true);
        std::stable_sort(placed.begin(), placed.end(), Before);
        std::set<MyGUI::Widget*> labels;
        for (size_t i = 0; i < placed.size(); ++i)
        {
            Item& item = placed[i].item;
            item.description = Panels::Description(item.widget);
            if (!item.actionable || item.control == ControlTabs) continue;
            Nearby nearby(item.widget);
            FindNearbyText(root, nearby);
            if (nearby.best != NULL)
            {
                const std::string label = CaptionOf(nearby.best);
                // Only consume the text that actually labels this control.
                if (label == item.label)
                {
                    labels.insert(nearby.best);
                    if (item.description.empty())
                        item.description = Panels::Description(nearby.best);
                }
            }
        }
        List next;
        MyGUI::Widget* tooltip = Find(root, "TooltipPanel");
        for (size_t i = 0; i < placed.size(); ++i)
        {
            Item item = placed[i].item;
            if (item.widget == tooltip || labels.count(item.widget) != 0) continue;
            // Scrolling is a presentation detail, not an adjustable setting.
            if (item.control == ControlScroll &&
                item.widget->getTypeName() != "ListScrollBar") continue;
            item.section = 0;
            next.push_back(item);
        }
        Sections groups;
        if (!next.empty())
        {
            Section section;
            section.count = next.size();
            groups.push_back(section);
        }
        out.swap(next);
        sections.swap(groups);
    }

    MyGUI::Widget* Find(MyGUI::Widget* root, const char* suffix)
    {
        if (root == NULL || suffix == NULL) return NULL;
        const std::string tail = suffix;
        const std::string& name = root->getName();
        if (name.size() >= tail.size() &&
            name.compare(name.size() - tail.size(), tail.size(), tail) == 0)
        {
            return root;
        }
        const size_t count = root->getChildCount();
        for (size_t i = 0; i < count; ++i)
        {
            MyGUI::Widget* found = Find(root->getChildAt(i), suffix);
            if (found != NULL) return found;
        }
        return NULL;
    }

    void Scan(MyGUI::Widget* root, List& out, Sections& sections)
    {
        if (root == 0)
        {
            return;
        }

        try
        {
            const int height = root->getHeight();
            const int band = height > 50 ? height / 50 : 1;

            std::vector<Placed> placed;
            Walk(root, root, band, std::string(), true, placed);
            std::stable_sort(placed.begin(), placed.end(), Before);
            MergeRows(placed);
            DropEchoedValues(placed);
            BuildSections(root, placed, out, sections);
        }
        catch (...)
        {
            Log::Write("Widgets: failed while reading the widget tree.");
        }
    }

    std::string Caption(MyGUI::Widget* widget)
    {
        if (widget == 0)
        {
            return std::string();
        }
        try
        {
            return CaptionOf(widget);
        }
        catch (...)
        {
            return std::string();
        }
    }

    std::string CaptionBySuffix(MyGUI::Widget* root, const char* suffix)
    {
        try
        {
            return CaptionAt(root, suffix);
        }
        catch (...)
        {
            return std::string();
        }
    }

    bool Adjust(const Item& item, int direction)
    {
        if (item.widget == 0 || !item.enabled || direction == 0)
        {
            return false;
        }
        try
        {
            if (item.control == ControlTabs)
            {
                MyGUI::TabControl* tabs = static_cast<MyGUI::TabControl*>(item.widget);
                const size_t selected = WrappedSelection(tabs->getIndexSelected(), tabs->getItemCount(), direction);
                if (selected == MyGUI::ITEM_NONE) return false;
                tabs->setIndexSelected(selected);
                tabs->eventTabChangeSelect.m_eventObsolete(tabs, selected);
                tabs->eventTabChangeSelect.m_event(tabs, selected);
                return true;
            }
            if (item.control == ControlSlider)
            {
                MyGUI::Slider* slider = static_cast<MyGUI::Slider*>(item.widget);
                return AdjustScroll(slider->mScrollbar, direction);
            }
            if (item.control == ControlScroll)
            {
                return AdjustScroll(static_cast<MyGUI::ScrollBar*>(item.widget), direction);
            }
            if (item.control == ControlCombo)
            {
                MyGUI::ComboBox* combo = static_cast<MyGUI::ComboBox*>(item.widget);
                const size_t selected = WrappedSelection(combo->getIndexSelected(), combo->getItemCount(), direction);
                if (selected == MyGUI::ITEM_NONE) return false;
                combo->setIndexSelected(selected);
                combo->eventComboChangePosition(combo, selected);
                return true;
            }
            if (item.control == ControlList && item.widget->getTypeName() == "ListBox")
            {
                MyGUI::ListBox* list = static_cast<MyGUI::ListBox*>(item.widget);
                const size_t selected = WrappedSelection(list->getIndexSelected(), list->getItemCount(), direction);
                if (selected == MyGUI::ITEM_NONE) return false;
                list->setIndexSelected(selected);
                list->beginToItemAt(selected);
                list->eventListChangePosition(list, selected);
                return true;
            }
        }
        catch (...)
        {
            Log::Write("Widgets: failed while changing a control.");
        }
        return false;
    }

    bool Activate(const Item& item)
    {
        if (item.widget == 0 || !item.enabled || item.control == ControlEdit)
        {
            return false;
        }
        try
        {
            if (item.control == ControlCombo)
            {
                MyGUI::ComboBox* combo = static_cast<MyGUI::ComboBox*>(item.widget);
                size_t selected = combo->getIndexSelected();
                if (selected == MyGUI::ITEM_NONE && combo->getItemCount() != 0)
                {
                    selected = 0;
                    combo->setIndexSelected(selected);
                    combo->eventComboChangePosition(combo, selected);
                }
                if (selected != MyGUI::ITEM_NONE)
                {
                    // This EventPair preserves MyGUI 3.0's one-argument
                    // callback beside the newer two-argument callback. Its
                    // generic operator() cannot express both signatures, so
                    // raise the two halves exactly as ComboBox itself does.
                    combo->eventComboAccept.m_eventObsolete(combo);
                    combo->eventComboAccept.m_event(combo, selected);
                    return true;
                }
                return false;
            }
            if (item.control == ControlList && item.widget->getTypeName() == "ListBox")
            {
                MyGUI::ListBox* list = static_cast<MyGUI::ListBox*>(item.widget);
                size_t selected = list->getIndexSelected();
                if (selected == MyGUI::ITEM_NONE && list->getItemCount() != 0)
                {
                    selected = 0;
                    list->setIndexSelected(selected);
                    list->beginToItemAt(selected);
                    list->eventListChangePosition(list, selected);
                }
                if (selected != MyGUI::ITEM_NONE)
                {
                    list->eventListSelectAccept(list, selected);
                    return true;
                }
                return false;
            }
            if (item.control == ControlButton)
            {
                item.widget->_riseMouseButtonClick();
                return true;
            }
        }
        catch (...)
        {
            Log::Write("Widgets: failed while activating a control.");
        }
        return false;
    }
}
