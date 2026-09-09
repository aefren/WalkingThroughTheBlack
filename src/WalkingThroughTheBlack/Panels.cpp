// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Panels.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Text.h"
#include "Widgets.h"

#include <sstream>

namespace
{
    // Kenshi builds a datapanel in numbered categories -- its tabs. The stats
    // window uses one, but a panel that scrolls or tabs uses more, and a
    // reader that only looked at zero would silently miss most of a window.
    // Eight is well past anything seen so far and costs two calls each.
    const int kMaxCategories = 8;

    std::string BoxText(MyGUI::TextBox* box, const std::string& stored)
    {
        // The rendered caption first, the stored string second. They are
        // normally the same and the caption is the one the player can see, so
        // it wins when they are not.
        const std::string drawn = Widgets::Caption(box);
        return !drawn.empty() ? drawn : Text::Clean(stored);
    }

    std::string Tooltip(MyGUI::Widget* widget)
    {
        if (widget == NULL) return std::string();
        // ToolTip::setup stores this schema in widget user strings. Verified
        // against the installed 1.0.68 executable: TEXT = 0, MULTILINE = 1,
        // with zero-based tooltip_key_N / tooltip_val_N for the latter.
        // Reading the stored payload avoids a hover, a timer and stale text
        // from the previous caller of the shared HUD tooltip.
        const std::string type = widget->getUserString("tooltip_type");
        if (type == "0") return Text::Clean(widget->getUserString("tooltip_text"));
        if (type != "1") return std::string();

        size_t count = 0;
        std::istringstream input(widget->getUserString("tooltip_size"));
        if (!(input >> count) || count > widget->getUserStrings().size() / 2)
        {
            Log::Write("Panels: malformed multiline tooltip; not reading it.");
            return std::string();
        }
        std::string text;
        for (size_t i = 0; i < count; ++i)
        {
            const std::string suffix = Text::Number(i);
            const std::string label = Text::Clean(widget->getUserString("tooltip_key_" + suffix));
            const std::string value = Text::Clean(widget->getUserString("tooltip_val_" + suffix));
            const std::string piece = label.empty() ? value :
                (value.empty() ? label : L10n::Format("sheet.row", label, value));
            if (!piece.empty()) text = text.empty() ? piece :
                L10n::Format("sheet.append", text, piece);
        }
        return text;
    }

    std::string MainBarTooltip(DataPanelLine* line)
    {
        // DataPanelLine::setToolTipMainBar chooses w2, otherwise w1,
        // otherwise the first extra widget, then attaches to its client
        // widget when it has one. The call's import was resolved explicitly:
        // getClientWidget, not getParent. Do not search neighbouring rows.
        MyGUI::Widget* anchor = line->w2 != NULL ? line->w2 : line->w1;
        if (anchor == NULL && line->getNumWidgets() > 0)
            anchor = line->getWidget(0);
        if (anchor == NULL) return std::string();
        MyGUI::Widget* owner = anchor->getClientWidget();
        if (owner == NULL) owner = anchor;
        Log::Write("Panels: tooltip owner " + owner->getTypeName() + " '" +
                   owner->getName() + "', type '" +
                   owner->getUserString("tooltip_type") + "', size '" +
                   owner->getUserString("tooltip_size") + "'.");
        return Tooltip(owner);
    }
}

namespace Panels
{
    std::string Description(MyGUI::Widget* widget)
    {
        if (widget == NULL) return std::string();
        std::string result = Tooltip(widget);
        if (result.empty() && widget->getClientWidget() != widget)
            result = Tooltip(widget->getClientWidget());
        return result;
    }

    void ReadCurrent(DatapanelGUI* panel, Lines& out)
    {
        if (panel == NULL) return;
        const int category = panel->getCurrentCategory();
        const int count = panel->getNumLines(category);
        Log::Write("Panels: current category " + Text::Signed(category) +
                   ", " + Text::Signed(count) + " lines.");
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL) continue;
            Line entry;
            entry.label = BoxText(line->w1, line->s1);
            entry.value = BoxText(line->w2, line->s2);
            if (entry.label.empty() && entry.value.empty()) continue;
            entry.description = MainBarTooltip(line);
            if (entry.description.empty()) entry.description = Tooltip(line->w1);
            if (entry.description.empty()) entry.description = Tooltip(line->w2);
            for (int w = 0; entry.description.empty() && w < line->getNumWidgets(); ++w)
                entry.description = Tooltip(line->getWidget(w));
            Log::Write("Panels: '" + entry.label + "' = '" + entry.value +
                       "', tooltip '" + entry.description + "'.");
            out.push_back(entry);
        }
    }

    bool Line::IsHeading() const
    {
        return value.empty() && label.size() > 2 &&
               label[0] == '-' && label[label.size() - 1] == '-';
    }

    std::string Line::Heading() const
    {
        if (!IsHeading()) return std::string();
        return Text::Clean(label.substr(1, label.size() - 2));
    }

    void Read(DatapanelGUI* panel, Lines& out)
    {
        if (panel == NULL) return;
        try
        {
            for (int category = 0; category < kMaxCategories; ++category)
            {
                const int count = panel->getNumLines(category);
                for (int i = 0; i < count; ++i)
                {
                    DataPanelLine* line = panel->getLineByNum(category, i);
                    if (line == NULL) continue;
                    Line entry;
                    entry.label = BoxText(line->w1, line->s1);
                    entry.value = BoxText(line->w2, line->s2);
                    entry.widget = line->w1;
                    if (entry.label.empty() && entry.value.empty()) continue;
                    out.push_back(entry);
                }
            }
        }
        catch (...)
        {
            Log::Write("Panels: failed while reading a datapanel.");
        }
    }

    void Dump(DatapanelGUI* panel, const char* name)
    {
        const std::string who = name != NULL ? name : "a panel";
        if (panel == NULL)
        {
            Log::Write("Panels: " + who + " is not there.");
            return;
        }
        Lines lines;
        Read(panel, lines);
        Log::Write("Panels: " + who + " holds " + Text::Number(lines.size()) +
                   " lines.");
        for (size_t i = 0; i < lines.size(); ++i)
        {
            Log::Write("Panels:   " + Text::Number(i + 1) + ". '" +
                       lines[i].label + "' = '" + lines[i].value + "'" +
                       (lines[i].IsHeading() ? " [heading]" : "") +
                       (lines[i].widget != NULL ? "" : " [no widget]"));
        }
    }

    bool Hover(MyGUI::Widget* widget)
    {
        if (widget == NULL) return false;
        try
        {
            // Both events, because a handler may be hung on either: the focus
            // one is what a mouse arriving fires, and the move is what a mouse
            // sitting still keeps firing. Coordinates are the widget's own
            // top-left corner, which is inside it by definition.
            widget->_riseMouseSetFocus(NULL);
            widget->_riseMouseMove(widget->getAbsoluteLeft(),
                                   widget->getAbsoluteTop());
            return true;
        }
        catch (...)
        {
            Log::Write("Panels: failed while hovering a line.");
            return false;
        }
    }

    void Unhover(MyGUI::Widget* widget)
    {
        if (widget == NULL) return;
        try
        {
            widget->_riseMouseLostFocus(NULL);
        }
        catch (...)
        {
            Log::Write("Panels: failed while releasing a hovered line.");
        }
    }
}
