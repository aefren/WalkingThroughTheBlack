// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Panels.h"
#include "Game.h"
#include "Log.h"
#include "Text.h"
#include "Widgets.h"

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
}

namespace Panels
{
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
