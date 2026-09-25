// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Descriptions.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"

#include <vector>

namespace
{
    std::vector<std::string> g_rows;
    std::string g_name;
    std::string g_parent;
    size_t g_index = 0;
    bool g_open = false;
    bool g_borrowed = false;

    bool Decorative(const std::string& text)
    {
        return !text.empty() && text.find_first_not_of("-=_ ") == std::string::npos;
    }

    void Append(std::vector<std::string>& rows, const std::string& label,
                const std::string& value)
    {
        const std::string piece = label.empty() ? value :
            (value.empty() ? label : L10n::Format("pack.join", label, value));
        if (!piece.empty() && !Decorative(piece)) rows.push_back(piece);
    }

    void ReadRows(RootObject* object, std::string& name,
                  std::vector<std::string>& rows)
    {
        if (object == NULL || !object->isValid()) return;
        name = Text::Clean(object->getName());
        std::string description;
        const GameData* data = object->getGameData();
        if (data != NULL)
        {
            const auto found = data->sdata.find("description");
            if (found != data->sdata.end()) description = Text::Clean(found->second);
        }

        std::vector<std::string> tooltip;
        std::string introduction;
        Item* item = object->typeIsAnItem() ? object->getHandle().getItem() : NULL;
        if (item != NULL)
        {
            // Same virtual producers used by the visible inventory tooltip.
            // Copy every pair now: neither Item nor Ogre storage survives in
            // the menu state.
            for (int panel = 1; panel <= 2; ++panel)
            {
                Ogre::vector<StringPair>::type lines;
                if (panel == 1) item->getTooltipData1(lines);
                else item->getTooltipData2(lines);
                for (size_t i = 0; i < lines.size(); ++i)
                {
                    std::string label = Text::Clean(lines[i].s1);
                    std::string value = Text::Clean(lines[i].s2);
                    // Match by authored data rather than position. Some item
                    // classes put this paragraph in either half of the pair.
                    if (!description.empty() && label == description)
                    {
                        introduction = label;
                        label.clear();
                    }
                    if (!description.empty() && value == description)
                    {
                        introduction = value;
                        value.clear();
                    }
                    Append(tooltip, label, value);
                }
            }
            Log::Write("Descriptions: authored paragraph " +
                std::string(introduction.empty() ? "not found in tooltip." :
                                                   "placed after the guide."));
        }

        if (!introduction.empty()) rows.push_back(introduction);
        rows.insert(rows.end(), tooltip.begin(), tooltip.end());
        if (rows.empty() && !description.empty()) rows.push_back(description);
        if (data != NULL && item == NULL)
            Log::Write("Descriptions: FCS " + data->stringID +
                       (description.empty() ? " has no description field." :
                                              " has description."));
    }

    std::string Guide()
    {
        const std::string controls = L10n::Format("tooltip.controls",
            Keys::KeyFor(Keys::Next), Keys::KeyFor(Keys::Previous),
            Keys::KeyFor(Keys::Back));
        return L10n::Format("tooltip.guide", g_name, Text::Number(g_rows.size()),
                            controls);
    }

    void Announce()
    {
        const std::string text = g_index == 0 ? Guide() :
            L10n::Format("pack.append", g_rows[g_index - 1],
                         Ring::Position(g_index, g_rows.size()));
        Log::Write("Descriptions menu: " + text);
        Speech::Say(text, Speech::Interrupt, "tooltip-menu");
    }

    void Close(int code)
    {
        if (!g_open) return;
        const bool borrowed = g_borrowed;
        g_open = false;
        g_borrowed = false;
        g_index = 0;
        g_rows.clear();
        g_name.clear();
        g_parent.clear();
        if (!borrowed) Modal::Leave(code);
    }
}

namespace Descriptions
{
    std::string Read(RootObject* object)
    {
        std::string name;
        std::vector<std::string> rows;
        ReadRows(object, name, rows);
        std::string text;
        for (size_t i = 0; i < rows.size(); ++i)
            text = text.empty() ? rows[i] : L10n::Format("pack.append", text, rows[i]);
        Log::Write("Descriptions: " + name + ": " +
                   (text.empty() ? std::string("(none)") : text));
        return text;
    }

    bool Open(RootObject* object)
    {
        bool acquired = false;
        try
        {
            std::string name;
            std::vector<std::string> rows;
            ReadRows(object, name, rows);
            if (rows.empty()) return false;

            const char* holder = Modal::Holder();
            const bool borrowed = holder != NULL;
            if (!borrowed && !Modal::Enter("item tooltip")) return false;
            acquired = !borrowed;
            g_rows.swap(rows);
            g_name = name;
            g_parent = borrowed ? holder : std::string();
            g_index = 0;
            g_borrowed = borrowed;
            g_open = true;
            Log::Write("Descriptions menu: opened " + g_name + " with " +
                       Text::Number(g_rows.size()) + " parts, " +
                       (borrowed ? "borrowing " + g_parent : "owning pause") + ".");
            Announce();
            return true;
        }
        catch (...)
        {
            Log::Write("Descriptions menu: failed while opening.");
            if (g_open) Close(0);
            else if (acquired) Modal::Leave(0);
            return false;
        }
    }

    bool IsOpen() { return g_open; }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        if (!g_open) return;
        try
        {
            const Keys::Action action = Keys::Of(keyCode, shift);
            const Keys::Action verb = Keys::GameplayOf(keyCode, shift, control, alt);
            if (!control && !alt && action == Keys::Back)
            {
                Close(keyCode);
                Speech::Say(L10n::T("tooltip.closed"), Speech::Interrupt,
                            "tooltip-menu");
                return;
            }
            if (control || alt) return;
            if (Ring::Move(action, g_index, g_rows.size()) ||
                action == Keys::Repeat || verb == Keys::Describe) Announce();
        }
        catch (...)
        {
            Log::Write("Descriptions menu: failed while handling input; closing.");
            Close(0);
        }
    }

    void Tick(bool canQuery)
    {
        if (!g_open) return;
        const char* holder = Modal::Holder();
        if (!canQuery || (g_borrowed &&
            (holder == NULL || g_parent != holder))) Close(0);
    }

    void Reset() { Close(0); }
}
