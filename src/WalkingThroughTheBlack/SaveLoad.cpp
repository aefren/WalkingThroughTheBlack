// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "SaveLoad.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Text.h"

namespace
{
    MyGUI::EditBox* g_edit = NULL;
    bool g_finished = false;
    std::string g_before;
    MyGUI::EventPair<MyGUI::EventHandle_WidgetVoid, MyGUI::EventHandle_EditPtr> g_accept;

    void Section(Widgets::List& items, Widgets::Sections& sections,
                 size_t first, const char* name)
    {
        if (items.size() == first) return;
        Widgets::Section section;
        section.name = L10n::T(name);
        section.first = first;
        section.count = items.size() - first;
        for (size_t i = first; i < items.size(); ++i) items[i].section = sections.size();
        sections.push_back(section);
    }

    void Append(MyGUI::Widget* root, const char* suffix, Widgets::List& items)
    {
        Widgets::Item item;
        if (!Widgets::Read(root, Widgets::Find(root, suffix), item)) return;
        items.push_back(item);
    }
}

namespace SaveLoad
{
    void Scan(MyGUI::Widget* root, Widgets::List& items, Widgets::Sections& sections)
    {
        items.clear();
        sections.clear();
        if (root == NULL) return;
        MyGUI::Widget* widget = Widgets::Find(root, "GamesList");
        if (widget != NULL && widget->getTypeName() == "MultiListBox" &&
            widget->getInheritedVisible())
        {
            MyGUI::MultiListBox* list = static_cast<MyGUI::MultiListBox*>(widget);
            const size_t count = list->getItemCount();
            const size_t columns = list->getColumnCount();
            // Public row indexes are stable logical indexes, even after native
            // date sorting. Use the same index for every column and selection.
            for (size_t row = 0; row < count && columns != 0; ++row)
            {
                Widgets::Item item;
                item.widget = widget;
                item.row = row;
                item.control = Widgets::ControlTableRow;
                item.role = "role.save";
                item.actionable = true;
                item.enabled = widget->getInheritedEnabled();
                item.label = list->getItemNameAt(row).asUTF8();
                for (size_t col = 1; col < columns; ++col)
                {
                    const std::string value = list->getSubItemNameAt(col, row).asUTF8();
                    if (value.empty()) continue;
                    if (!item.value.empty()) item.value += ", ";
                    item.value += list->getColumnNameAt(col).asUTF8() + ": " + value;
                }
                if (list->getIndexSelected() == row) item.state = L10n::T("state.selected");
                items.push_back(item);
            }
        }
        if (items.empty())
        {
            Widgets::Item item;
            item.widget = widget;
            item.role = "role.text";
            item.label = L10n::T("saveload.empty");
            items.push_back(item);
        }
        Section(items, sections, 0, "saveload.games");
        size_t first = items.size();
        Append(root, "SaveEditBox", items);
        if (items.size() != first)
        {
            items.back().label = L10n::T("saveload.name");
            items.back().value = Widgets::Caption(items.back().widget);
        }
        Append(root, "ResetTickBox", items);
        Append(root, "SaveButton", items);
        Append(root, "LoadButton", items);
        Append(root, "CancelButton", items);
        Section(items, sections, first, "saveload.controls");
        first = items.size();
        Widgets::List info;
        Widgets::Sections ignored;
        Widgets::Scan(Widgets::Find(root, "InfoPanel"), info, ignored);
        items.insert(items.end(), info.begin(), info.end());
        Section(items, sections, first, "saveload.details");
    }

    bool Select(const Widgets::Item& item)
    {
        if (item.control != Widgets::ControlTableRow || item.widget == NULL ||
            !item.widget->getInheritedVisible() || !item.widget->getInheritedEnabled() ||
            item.widget->getTypeName() != "MultiListBox") return false;
        MyGUI::MultiListBox* list = static_cast<MyGUI::MultiListBox*>(item.widget);
        if (item.row >= list->getItemCount() || list->getColumnCount() == 0 ||
            list->getItemNameAt(item.row).asUTF8() != item.label) return false;
        list->setIndexSelected(item.row);
        Log::Write("Save/load: selected row " + Text::Number(item.row) + " '" + item.label + "'.");
        // This is the game's single-click selection, never double-click/load.
        list->eventListChangePosition(list, item.row);
        return true; // Native selection can rebuild InfoPanel; retain no pointer.
    }

    std::string Details(MyGUI::Widget* root)
    {
        Widgets::List items;
        Widgets::Sections ignored;
        Widgets::Scan(Widgets::Find(root, "InfoPanel"), items, ignored);
        std::string result;
        for (size_t i = 0; i < items.size(); ++i)
        {
            if (!result.empty()) result += ". ";
            result += items[i].label;
            if (!items[i].value.empty()) result += ", " + items[i].value;
        }
        return result.empty() ? L10n::T("saveload.no_details") : result;
    }

    void BeginEdit(MyGUI::Widget* widget)
    {
        RestoreEdit();
        g_edit = static_cast<MyGUI::EditBox*>(widget);
        g_before = Widgets::Caption(widget);
        g_finished = false;
        // The native accept delegate saves immediately. Return here finishes
        // the name; saving remains an explicit press of the native Save button.
        // Native key filtering and text-change handlers remain installed.
        g_accept = g_edit->eventEditSelectAccept;
    }

    bool Editing() { return g_edit != NULL && !g_finished; }

    void FinishEdit(bool commit)
    {
        if (!Editing()) return;
        if (!commit) g_edit->setCaption(g_before);
        Log::Write(std::string("Save/load: name edit ") + (commit ? "finished '" : "cancelled '") +
            Widgets::Caption(g_edit) + "'.");
        g_finished = true;
        // Restore only after the key and its MyGUI accept event have unwound.
    }

    void RestoreEdit()
    {
        if (g_edit == NULL || !g_finished) return;
        g_edit->eventEditSelectAccept = g_accept;
        g_edit = NULL;
        g_before.clear();
    }

    void Unlink(MyGUI::Widget* widget)
    {
        if (widget != g_edit) return;
        g_edit = NULL;
        g_before.clear();
        g_accept.m_event.clear();
        g_accept.m_eventObsolete.clear();
    }
}
