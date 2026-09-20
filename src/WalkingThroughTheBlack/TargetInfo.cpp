// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "TargetInfo.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Panels.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <stdexcept>

namespace
{
    // Text only after Open returns. The paused snapshot cannot outlive a
    // borrowed character/widget pointer, including during load or reset.
    std::vector<std::string> g_rows;
    std::string g_name;
    size_t g_index = 0;
    bool g_open = false;
    bool g_borrowed = false;
    bool g_building = false;
    unsigned g_pending = 0;
    unsigned g_loading = 0;
    unsigned g_generation = 0;
    hand g_target;
    std::vector<std::string> g_descriptions;

    bool Same(const hand& a, const hand& b)
    {
        // VC100 dispatches hand equality incorrectly in this SDK. Compare all
        // five identity fields, including container and generation.
        return a.type == b.type && a.container == b.container &&
            a.containerSerial == b.containerSerial && a.index == b.index &&
            a.serial == b.serial;
    }

    bool Ready()
    {
        return g_loading == 0 && ::ou != NULL && ::ou->player != NULL &&
            ::gui != NULL && ::gui->mainbar != NULL &&
            ::gui->mainbar->mMainWidget != NULL &&
            ::gui->mainbar->mMainWidget->getInheritedVisible() &&
            !::gui->isLoading() && !::ou->player->isLevelEditMode() &&
            !::ou->player->isObjectPlacementMode();
    }

    void Say(const std::string& text)
    {
        Log::Write("TargetInfo: " + text);
        Speech::Say(text, Speech::Interrupt, "target-info");
    }

    void Add(const std::string& label, const std::string& value)
    {
        g_rows.push_back(L10n::Format("sheet.row", label,
            value.empty() ? L10n::T("target.unknown") : value));
        g_descriptions.push_back(std::string());
        Log::Write("TargetInfo: row " + Text::Number(g_rows.size()) + ": " + g_rows.back());
    }

    struct BuildingRow
    {
        std::string text, description;
        int top, left;
    };

    bool Above(const BuildingRow& a, const BuildingRow& b)
    {
        return a.top != b.top ? a.top < b.top : a.left < b.left;
    }

    void ReadInventoryItems(Inventory* inventory, bool& partial)
    {
        std::set<Item*> seen;
        lektor<InventorySection*>& sections = inventory->getAllSections();
        for (unsigned s = 0; s < sections.size(); ++s)
        {
            InventorySection* section = sections[s];
            if (section == NULL || !section->getEnabled()) continue;
            const Ogre::vector<InventorySection::SectionItem>::type& items = section->getItems();
            for (size_t i = 0; i < items.size(); ++i)
            {
                Item* item = items[i].item;
                if (item == NULL || !seen.insert(item).second) continue;
                const std::string name = Text::Clean(item->getName());
                if (name.empty() || item->quantity < 1)
                {
                    partial = true;
                    Log::Write("TargetInfo: visible inventory item unavailable.");
                    continue;
                }
                Add(name, L10n::Format("pack.stack", Text::Signed(item->quantity)));
                Log::Write("TargetInfo: inventory row " + name + ", quantity " +
                           Text::Signed(item->quantity) + ".");
            }
        }
    }

    void ReadNativePanel(DatapanelGUI* panel, bool ownVisibility = false)
    {
        if (panel == NULL || !Same(panel->getObject(), g_target))
            throw std::runtime_error("native panel owner mismatch");
        const int category = panel->getCurrentCategory();
        Panels::Lines descriptions;
        Panels::ReadCurrent(panel, descriptions);
        std::vector<BuildingRow> rows;
        const int count = panel->getNumLines(category);
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL) continue;
            BuildingRow row;
            MyGUI::Widget* anchor = line->w1 != NULL ? line->w1 : line->w2;
            std::vector<std::string> pieces;
            for (int w = -2; w < line->getNumWidgets(); ++w)
            {
                MyGUI::Widget* widget = w == -2 ? line->w1 :
                    (w == -1 ? line->w2 : line->getWidget(w));
                if (widget == NULL || !widget->getInheritedVisible() ||
                    (ownVisibility && !widget->getVisible())) continue;
                if (anchor == NULL) anchor = widget;
                const std::string text = Text::Clean(Widgets::Caption(widget));
                if (!text.empty() && std::find(pieces.begin(), pieces.end(), text) == pieces.end())
                    pieces.push_back(text);
                if (row.description.empty()) row.description = Panels::Description(widget);
            }
            if (anchor == NULL || pieces.empty()) continue;
            const std::string label = Text::Clean(Widgets::Caption(line->w1));
            const std::string value = Text::Clean(Widgets::Caption(line->w2));
            for (size_t d = 0; d < descriptions.size(); ++d)
                if (descriptions[d].label == label && descriptions[d].value == value &&
                    !descriptions[d].description.empty())
                    row.description = descriptions[d].description;
            row.top = anchor->getAbsoluteTop();
            row.left = anchor->getAbsoluteLeft();
            for (size_t p = 0; p < pieces.size(); ++p)
                row.text = row.text.empty() ? pieces[p] :
                    L10n::Format("sheet.append", row.text, pieces[p]);
            rows.push_back(row);
        }
        std::stable_sort(rows.begin(), rows.end(), Above);
        for (size_t i = 0; i < rows.size(); ++i)
        {
            g_rows.push_back(rows[i].text);
            g_descriptions.push_back(rows[i].description);
            Log::Write("TargetInfo: native row " + rows[i].text);
        }
    }

    void BuildSnapshot()
    {
        MainBarGUI* mainbar = ::gui->mainbar;
        // NameText contains both the actual name and Kenshi's faction, including
        // factions excluded from the sonar's relationship classification.
        ReadNativePanel(mainbar->getDatapanel("NameText"));
        g_name.clear();
        for (size_t i = 0; i < g_rows.size(); ++i)
            g_name = g_name.empty() ? g_rows[i] :
                L10n::Format("sheet.append", g_name, g_rows[i]);
        bool partial = g_name.empty();
        if (partial) g_name = L10n::T("sonar.unnamed");
        g_rows.clear();
        g_descriptions.clear();
        // Kenshi shares this optional banner between slavery, escaped-slave
        // status and bounties. Read its rendered text rather than inferring
        // slavery from a faction, shackles or the character's name.
        if (g_target.getCharacter() != NULL)
        {
            MyGUI::Widget* banner = Widgets::Find(mainbar->mMainWidget, "BountyPanel");
            if (banner != NULL && banner->getVisible() && banner->getInheritedVisible())
            {
                // MainBarGUI registers the data panel as BountyPanel, while
                // its child widget is BountyText (unlike NameText/StatsText).
                DatapanelGUI* panel = mainbar->getDatapanel("BountyPanel");
                MyGUI::Widget* text = Widgets::Find(banner, "BountyText");
                Log::Write(std::string("TargetInfo: character banner panel=") +
                    (panel != NULL ? "present" : "missing") + "; owner=" +
                    (panel != NULL ? panel->getObject().toString() : "none") +
                    "; expected=" + g_target.toString() + "; text=" +
                    (text == NULL ? "missing" :
                    (text->getVisible() && text->getInheritedVisible() ? "visible" : "hidden")));
                if (panel != NULL && Same(panel->getObject(), g_target) &&
                    text != NULL && text->getVisible() && text->getInheritedVisible())
                {
                    const size_t before = g_rows.size();
                    ReadNativePanel(panel, true);
                    if (g_rows.size() == before) partial = true;
                    Log::Write("TargetInfo: character banner rows " + Text::Number(g_rows.size() - before));
                }
                else
                {
                    partial = true;
                    Log::Write("TargetInfo: visible character banner unavailable or owner mismatch.");
                }
            }
        }
        MyGUI::Widget* status = Widgets::Find(mainbar->mMainWidget, "HealthText");
        const std::string state = status != NULL && status->getInheritedVisible()
            ? Text::Clean(Widgets::Caption(status)) : std::string();
        if (!state.empty())
        {
            g_rows.push_back(state);
            g_descriptions.push_back(Panels::Description(status));
        }
        else partial = true;
        ReadNativePanel(mainbar->getDatapanel("StateText"));
        ReadNativePanel(mainbar->getDatapanel("StatsText"));
        ReadNativePanel(mainbar->getDatapanel("ExtendedStatsText"));
        DatapanelGUI* medical = reinterpret_cast<DatapanelGUI*>(mainbar->getMedicalPanel());
        if (medical == NULL || !Same(medical->getObject(), g_target))
            throw std::runtime_error("medical panel owner mismatch");
        Panels::Lines bars;
        Panels::ReadHealthBars(Widgets::Find(mainbar->mMainWidget, "MedicalPanel"), bars, partial);
        for (size_t i = 0; i < bars.size(); ++i)
        {
            Add(bars[i].label, bars[i].value);
            g_descriptions.back() = bars[i].description;
        }
        Building* building = g_target.getBuilding();
        Inventory* inventory = building != NULL ? building->getInventory() : NULL;
        InventoryGUI* window = inventory != NULL ? inventory->getInventoryGUI() : NULL;
        // A previous resource window can remain visible when selecting a house.
        // Never attach its output to the new HUD owner.
        if (window != NULL && window->isVisible() &&
            window->getInventory() == inventory && window->getCallbackObject() == building)
        {
            // Selecting some buildings opens their native inventory alongside
            // the HUD. Include every visible stack in this same frozen list;
            // otherwise an icon-only item such as a research book has no speech.
            ReadInventoryItems(inventory, partial);
            MyGUI::Widget* root = window->getWidget();
            MyGUI::Widget* title = Widgets::Find(root, "OutputTitleText");
            MyGUI::Widget* product = Widgets::Find(root, "OutputText");
            if (title != NULL && product != NULL && title->getInheritedVisible() &&
                product->getInheritedVisible())
            {
                const std::string label = Text::Clean(Widgets::Caption(title));
                const std::string value = Text::Clean(Widgets::Caption(product));
                if (!label.empty() && !value.empty()) Add(label, value);
                else partial = true;
                MyGUI::Widget* progress = Widgets::Find(root, "OutputProgressBar");
                if (progress != NULL && progress->getInheritedVisible() &&
                    progress->getTypeName() == "ProgressBar")
                {
                    MyGUI::ProgressBar* bar = static_cast<MyGUI::ProgressBar*>(progress);
                    const size_t range = bar->getProgressRange();
                    const size_t position = bar->getProgressPosition();
                    if (range != 0 && position <= range)
                        Add(L10n::T("target.production_progress"),
                            L10n::Format("target.percent", Text::Decimal(
                                100.0f * static_cast<float>(position) / static_cast<float>(range), 0)));
                    else partial = true;
                }
            }
        }
        if (partial)
        {
            g_rows.push_back(L10n::T("target.partial"));
            g_descriptions.push_back(std::string());
        }
        for (size_t i = 0; i < g_rows.size(); ++i)
            Log::Write("TargetInfo: snapshot row " + Text::Number(i + 1) + ": " + g_rows[i]);
    }

    void Announce()
    {
        // No row counts or repeated instructions on each press.
        Say(g_index == 0 ? L10n::Format(g_building ? "target.building_title" : "target.title", g_name) : g_rows[g_index - 1]);
    }

    void Close(int code)
    {
        if (!g_open) return;
        g_open = false;
        g_pending = 0;
        if (!g_borrowed) Modal::Leave(code);
        g_borrowed = false;
        g_rows.clear();
        g_descriptions.clear();
        g_target.setNull();
        g_name.clear();
        g_index = 0;
    }
}

namespace TargetInfo
{
    bool IsOpen() { return g_open; }

    bool SelectPlayer()
    {
        if (!Ready() || g_open) return false;
        Character* who = ::ou->player->selectedCharacter.getCharacter();
        if (who == NULL || !who->isValid()) return false;
        const hand own = who->getHandle();
        if (!Same(::gui->getSelectedObject(), own))
        {
            // selectObject(false) would clear the group; true would toggle it.
            // objectSelected(true) retains membership and restores HUD focus.
            ::ou->player->objectSelected(who, true);
            ::gui->selectedObjectsChanged();
        }
        return Same(::gui->getSelectedObject(), own);
    }

    void Tick(bool canQuery)
    {
        if (!g_open) return;
        try
        {
            if (!canQuery || !Ready() || !g_target.isValid() ||
                g_target.getRootObject() == NULL ||
                !Same(::gui->getSelectedObject(), g_target))
            {
                Close(0);
                Say(L10n::T("target.unavailable"));
                return;
            }
            if (g_pending != 0 && --g_pending == 0)
            {
                const unsigned generation = g_generation;
                BuildSnapshot();
                if (generation != g_generation || !Ready() || !g_open ||
                    !Same(::gui->getSelectedObject(), g_target))
                    throw std::runtime_error("world changed during snapshot");
                Announce();
            }
        }
        catch (...) { Close(0); Say(L10n::T("target.unavailable")); }
    }

    void Open(const hand& target, bool borrowed)
    {
        if (g_open) return;
        bool acquired = false;
        const unsigned generation = g_generation;
        const char* stage = "resolve";
        try
        {
            if (!Ready()) { Say(L10n::T("target.unavailable")); return; }
            RootObject* object = target.isValid() ? target.getRootObject() : NULL;
            Building* building = target.isValid() ? target.getBuilding() : NULL;
            Character* character = building == NULL && target.isValid() ? target.getCharacter() : NULL;
            if (object == NULL || !object->isValid() || (building == NULL && character == NULL))
            {
                Say(L10n::T("target.no_object"));
                return;
            }
            hand expected = target;
            if (building != NULL && building->getDoor() != NULL)
                expected = building->getDoor()->getHandle();
            if (borrowed)
            {
                if (Modal::Holder() == NULL) return;
            }
            else
            {
                if (!Modal::Enter("target statistics")) return;
                acquired = true;
            }
            g_rows.clear();
            g_descriptions.clear();
            stage = "selectObject";
            ::ou->player->selectObject(object, false);
            if (generation != g_generation || !Ready())
                throw std::runtime_error("world changed during selection");
            // The normal GameWorld::processThreadMessages calls this same
            // fan-out. We are already in the UI thread: complete it before
            // reading, rather than pairing new identity with old captions.
            ::gui->selectedObjectsChanged();
            if (generation != g_generation || !Ready() || !expected.isValid() ||
                !Same(::gui->getSelectedObject(), expected))
                throw std::runtime_error("native selection was not applied");
            Log::Write("TargetInfo: native selection requested [" + target.toString() +
                "], applied [" + expected.toString() + "].");
            stage = "read native panels";
            g_target = expected;
            building = expected.getBuilding();
            g_building = building != NULL;
            // MainBar's hook runs inside the native UI update. Allow a full
            // intervening update so the medical overlay also has the new owner.
            g_pending = 2;
            g_index = 0;
            g_borrowed = borrowed;
            g_open = true;
            Log::Write("TargetInfo: opened [" + target.toString() +
                "], borrowed=" + (borrowed ? "yes" : "no") + ".");
        }
        catch (...)
        {
            Log::Write(std::string("TargetInfo: failed at ") + stage + ".");
            if (acquired && Modal::Holder() != NULL &&
                std::string(Modal::Holder()) == "target statistics") Modal::Abandon();
            g_open = false;
            g_borrowed = false;
            g_rows.clear();
            g_descriptions.clear();
            g_target.setNull();
            g_name.clear();
            Say(L10n::T("target.unavailable"));
        }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        if (!g_open) return;
        try
        {
            const Keys::Action action = Keys::Of(code, shift);
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            if (verb == Keys::TargetStats || (!control && !alt && action == Keys::Back))
            {
                Close(code);
                Say(L10n::T("target.closed"));
                return;
            }
            if (control || alt || g_pending != 0) return;
            if (verb == Keys::Describe)
            {
                Say(g_index > 0 && !g_descriptions[g_index - 1].empty()
                    ? g_descriptions[g_index - 1] : L10n::T("sheet.no_description"));
                return;
            }
            if (action == Keys::Repeat || Ring::Move(action, g_index, g_rows.size()))
                Announce();
        }
        catch (...)
        {
            Close(code);
            Say(L10n::T("target.unavailable"));
        }
    }

    void Reset() { ++g_generation; Close(0); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
