// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "ResearchAccess.h"
#include "Config.h"
#include "Cursor.h"
#include "Game.h"
#include "GameplayInput.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>
#include <vector>

namespace
{
    // No row borrows a game object. Queue identities are obtained through the
    // native tooltip callback, which resolves the opaque ResearchItem for us.
    struct Row
    {
        std::string id;
        std::string text;
        int top;
        Row() : top(0) {}
    };
    typedef std::vector<Row> Rows;
    Rows g_rows[3];
    size_t g_index[3] = {0, 0, 0}; // zero is the guide
    size_t g_section = 0;
    MyGUI::Widget* g_root = NULL;
    MyGUI::Widget* g_sink = NULL;
    bool g_open = false;
    bool g_embedded = false;
    bool g_returnToTabs = false;
    bool g_wired = false;
    unsigned g_loading = 0;
    bool g_barrier[256] = {false};

    class Unlinker : public MyGUI::IUnlinkWidget
    {
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            if (widget == g_root) g_root = NULL;
            if (widget == g_sink) g_sink = NULL;
        }
    } g_unlinker;

    void Say(const std::string& text)
    {
        Speech::Say(text, Speech::Interrupt, "research");
    }

    std::string Join(const std::string& a, const std::string& b)
    {
        return a.empty() ? b : b.empty() ? a : L10n::Format("research.join", a, b);
    }

    bool Under(MyGUI::Widget* child, MyGUI::Widget* parent)
    {
        for (; child != NULL; child = child->getParent())
            if (child == parent) return true;
        return false;
    }

    // A native screen can be replaced during a callback. Never carry its
    // pointers across an operation that rebuilds it.
    ManagementScreen* Screen(bool requireVisible = true)
    {
        ManagementScreen* screen = ManagementScreen::getSingleton();
        if (screen == NULL || screen->mMainWidget == NULL) return NULL;
        if (g_open && screen->mMainWidget != g_root) return NULL;
        MyGUI::Widget* tab = Widgets::Find(screen->mMainWidget, "ResearchTab");
        if (tab == NULL || tab->getTypeName() != "TabItem" || screen->tabs == NULL ||
            !Under(tab, screen->tabs)) return NULL;
        if (requireVisible && (!screen->getVisible() || !tab->getVisible() || !tab->getInheritedVisible() ||
            screen->getCurrentTab() != static_cast<int>(screen->tabs->getItemIndex(
                static_cast<MyGUI::TabItem*>(tab))))) return NULL;
        return screen;
    }

    MyGUI::ListBox* Categories(ManagementScreen* screen)
    {
        MyGUI::Widget* widget = Widgets::Find(screen->mMainWidget, "ResearchTypeList");
        if (widget == NULL || widget->getTypeName() != "ListBox")
            throw std::runtime_error("research category list missing");
        return static_cast<MyGUI::ListBox*>(widget);
    }

    MyGUI::ItemBox* Queue(ManagementScreen* screen)
    {
        MyGUI::Widget* widget = Widgets::Find(screen->mMainWidget, "ResearchQueueList");
        if (widget == NULL || widget->getTypeName() != "ItemBox")
            throw std::runtime_error("research queue missing");
        return static_cast<MyGUI::ItemBox*>(widget);
    }

    ManagementScreen::TechItemViewData* QueueData(MyGUI::ItemBox* box, size_t index)
    {
        if (index >= box->getItemCount()) throw std::runtime_error("research queue index changed");
        ManagementScreen::TechItemViewData* data =
            box->getItemDataAt<ManagementScreen::TechItemViewData>(index, false);
        if (data == NULL || data->item == NULL) throw std::runtime_error("research queue data missing");
        return data;
    }

    std::string QueueIdentity(ManagementScreen* screen, size_t index)
    {
        MyGUI::ItemBox* box = Queue(screen);
        const MyGUI::ToolTipInfo info(MyGUI::ToolTipInfo::Show, index, MyGUI::IntPoint());
        // Verified native callback only resolves currentResearch and requests
        // its description. It does not mutate the queue or require a cell.
        screen->researchQueueTooltip(NULL, info, *QueueData(box, index));
        if (screen->currentResearch == NULL) throw std::runtime_error("research identity missing");
        return screen->currentResearch->stringID;
    }

    bool Earlier(const Row& a, const Row& b)
    {
        return a.top != b.top ? a.top < b.top : a.id < b.id;
    }

    DataPanelLine_Research* Blueprint(ManagementScreen* screen, const std::string& id)
    {
        DatapanelGUI* panel = screen->availableList;
        if (panel == NULL) return NULL;
        const int category = panel->getCurrentCategory();
        const int count = panel->getNumLines(category);
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL || line->classType != DataPanelLine::DPL_RESEARCH) continue;
            DataPanelLine_Research* tech = static_cast<DataPanelLine_Research*>(line);
            if (tech->but != NULL && tech->but->getUserString("id") == id) return tech;
        }
        return NULL;
    }

    void ReadBlueprints(ManagementScreen* screen, Rows& rows)
    {
        DatapanelGUI* panel = screen->availableList;
        if (panel == NULL) throw std::runtime_error("research blueprints missing");
        MyGUI::Widget* anchor = Widgets::Find(screen->mMainWidget, "BlueprintsAvailablePanel");
        if (anchor == NULL) throw std::runtime_error("research blueprint anchor missing");
        const int category = panel->getCurrentCategory();
        const int count = panel->getNumLines(category);
        std::set<std::string> seen;
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL || line->classType != DataPanelLine::DPL_RESEARCH) continue;
            DataPanelLine_Research* tech = static_cast<DataPanelLine_Research*>(line);
            if (tech->but == NULL || !Under(tech->but, anchor))
                throw std::runtime_error("research blueprint belongs to another panel");
            if (!tech->but->getVisible() || !tech->but->getInheritedVisible()) continue;
            Row row;
            row.id = tech->but->getUserString("id");
            if (row.id.empty() || !seen.insert(row.id).second)
                throw std::runtime_error("research blueprint identity is ambiguous");
            row.text = Join(Widgets::Caption(line->w1), Widgets::Caption(line->w2));
            row.top = tech->but->getAbsoluteTop();
            rows.push_back(row);
        }
        std::sort(rows.begin(), rows.end(), Earlier);
    }

    void ReadQueue(ManagementScreen* screen, Rows& rows)
    {
        MyGUI::ItemBox* box = Queue(screen);
        const size_t count = box->getItemCount();
        std::set<std::string> seen;
        for (size_t i = 0; i < count; ++i)
        {
            ManagementScreen::TechItemViewData* data = QueueData(box, i);
            Row row;
            row.text = Join(Text::Clean(data->getName()), Text::Clean(data->getValue()));
            const float progress = data->getProgress();
            // Native fraction used to draw this row's progress bar. Comparisons
            // also exclude NaN/infinity; do not invent a value for invalid data.
            if (progress >= 0.0f && progress <= 1.0f)
                row.text = Join(row.text, L10n::Format("research.progress",
                    Text::Decimal(static_cast<double>(progress) * 100.0, 1)));
            row.id = QueueIdentity(screen, i);
            if (row.id.empty() || !seen.insert(row.id).second)
                throw std::runtime_error("research queue identity is ambiguous");
            rows.push_back(row);
        }
    }

    std::string FocusId(size_t section)
    {
        const size_t index = g_index[section];
        return index == 0 || index > g_rows[section].size() ? std::string() :
            g_rows[section][index - 1].id;
    }

    void KeepFocus(size_t section, const std::string& id)
    {
        if (!id.empty())
            for (size_t i = 0; i < g_rows[section].size(); ++i)
                if (g_rows[section][i].id == id) { g_index[section] = i + 1; return; }
        if (g_index[section] > g_rows[section].size()) g_index[section] = g_rows[section].size();
    }

    void Snapshot(ManagementScreen* screen)
    {
        Rows fresh[3];
        MyGUI::ListBox* categories = Categories(screen);
        for (size_t i = 0; i < categories->getItemCount(); ++i)
        {
            Row row;
            row.id = categories->getItemNameAt(i).asUTF8();
            row.text = Text::Clean(row.id);
            fresh[0].push_back(row);
        }
        ReadBlueprints(screen, fresh[1]);
        ReadQueue(screen, fresh[2]);
        for (size_t section = 0; section < 3; ++section)
        {
            const std::string id = FocusId(section);
            g_rows[section].swap(fresh[section]);
            KeepFocus(section, id);
        }
    }

    void Reveal(MyGUI::Widget* widget)
    {
        // Datapanel rows live in a ScrollView canvas; use its own coordinates.
        for (MyGUI::Widget* parent = widget->getParent(); parent != NULL; parent = parent->getParent())
        {
            if (parent->getTypeName() != "ScrollView") continue;
            MyGUI::ScrollView* scroll = static_cast<MyGUI::ScrollView*>(parent);
            const MyGUI::IntCoord view = scroll->getViewCoord();
            MyGUI::IntPoint offset = scroll->getViewOffset();
            const int top = widget->getAbsoluteTop() - scroll->getAbsoluteTop() - view.top;
            if (top < 0) offset.top -= top;
            else if (top + widget->getHeight() > view.height)
                offset.top -= top + widget->getHeight() - view.height;
            scroll->setViewOffset(offset);
            break;
        }
    }

    void RevealQueue(MyGUI::ItemBox* box, size_t index)
    {
        MyGUI::IntCoord cell;
        box->requestCoordItem(box, cell, false);
        if (cell.height <= 0 || cell.width <= 0) return;
        const MyGUI::IntSize view = box->getViewSize();
        const int columns = (std::max)(1, view.width / cell.width);
        const size_t row = index / static_cast<size_t>(columns);
        if (row > static_cast<size_t>((std::numeric_limits<int>::max)() / cell.height)) return;
        const int top = static_cast<int>(row) * cell.height;
        MyGUI::IntPoint offset = box->getViewOffset();
        if (top + offset.top < 0) offset.top = -top;
        else if (top + cell.height + offset.top > view.height)
            offset.top = view.height - top - cell.height;
        box->setViewOffset(offset);
        box->setIndexSelected(index);
    }

    void Focus(ManagementScreen* screen)
    {
        const std::string id = FocusId(g_section);
        if (id.empty() || g_section == 0)
        {
            // The panel has no technology id: the native resolver clears the
            // description. Do not leave the last queue row from Snapshot there.
            screen->mouseOverCallback(Widgets::Find(screen->mMainWidget,
                "BlueprintsAvailablePanel"), 0, 0);
        }
        else if (g_section == 1)
        {
            DataPanelLine_Research* tech = Blueprint(screen, id);
            if (tech == NULL) throw std::runtime_error("research focus disappeared");
            Reveal(tech->but);
            screen->mouseOverCallback(tech->but, tech->but->getAbsoluteLeft(),
                tech->but->getAbsoluteTop());
        }
        else
        {
            const size_t index = g_index[2] - 1;
            if (QueueIdentity(screen, index) != id) throw std::runtime_error("research queue moved");
            RevealQueue(Queue(screen), index);
        }
        // This is the same deferred work ManagementScreen::update performs.
        // Doing it after the correct native hover avoids stale descriptions.
        screen->refreshResearchListDescription();
    }

    std::string SectionName(ManagementScreen* screen)
    {
        const char* names[] = {"lbResearchTypes", "lbResearchBlueprints", "lbResearchQueue"};
        return Widgets::CaptionBySuffix(screen->mMainWidget, names[g_section]);
    }

    std::string Guide(ManagementScreen* screen)
    {
        std::string text = Widgets::Caption(screen->mMainWidget);
        MyGUI::Widget* message = Widgets::Find(screen->mMainWidget, "ResearchBenchMessage");
        // Kenshi hides this widget when the native research desk level is nonzero.
        // Installed MyGUI keeps parent visibility separate from the widget's own
        // visibility, and hiding the message does not clear its caption.
        const bool ownVisible = message != NULL && message->getVisible();
        const bool inheritedVisible = message != NULL && message->getInheritedVisible();
        Log::Write(std::string("Research: bench message present=") + (message != NULL ? "yes" : "no") +
            ", own_visible=" + (ownVisible ? "yes" : "no") +
            ", inherited_visible=" + (inheritedVisible ? "yes" : "no") +
            ", spoken=" + (ownVisible && inheritedVisible ? "yes" : "no") + ".");
        if (ownVisible && inheritedVisible)
            text = Join(text, Widgets::Caption(message));
        text = Join(text, L10n::Format("research.section", SectionName(screen),
            Text::Number(g_rows[g_section].size())));
        if (g_rows[g_section].empty()) text = Join(text, L10n::T("research.empty"));
        if (g_returnToTabs) text = Join(text, L10n::Format("management.back_guide", Config::KeyBack()));
        return text;
    }

    void Announce(ManagementScreen* screen, bool sectionChanged = false)
    {
        Focus(screen);
        const size_t index = g_index[g_section];
        std::string text = index == 0 ? Guide(screen) : g_rows[g_section][index - 1].text;
        if (index != 0 && sectionChanged) text = Join(SectionName(screen), text);
        Say(text);
        Log::Write("Research: section " + Text::Number(g_section) + ", row " +
            Text::Number(index) + ", id '" + FocusId(g_section) + "': " + text);
    }

    void Barrier()
    {
        for (int code = 0; code < 256; ++code)
            g_barrier[code] = ::key != NULL && ::key->keyboard != NULL &&
                ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(code));
    }

    void HoldFocus()
    {
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input == NULL || g_sink == NULL) return;
        g_sink->setVisible(true);
        input->setKeyFocusWidget(g_sink);
        GameplayInput::Hold(GameplayInput::List);
    }

    void Close(bool native, int keyCode, bool announce)
    {
        if (!g_open) return;
        const bool embedded = g_embedded;
        if (embedded) { native = false; announce = false; }
        g_embedded = false;
        ManagementScreen* screen = NULL;
        try { if (native && g_root != NULL) screen = Screen(); }
        catch (...) { Log::Write("Research: could not resolve the native window for closing."); }
        g_open = false;
        g_root = NULL;
        for (size_t i = 0; i < 3; ++i) { g_rows[i].clear(); g_index[i] = 0; }
        try
        {
            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            if (input != NULL && g_sink != NULL && input->getKeyFocusWidget() == g_sink)
                input->resetKeyFocusWidget(g_sink);
            if (g_sink != NULL) g_sink->setVisible(false);
            if (screen != NULL) screen->setVisible(false, screen->getCurrentTab());
        }
        catch (...) { Log::Write("Research: native close failed."); }
        if (!embedded) Modal::Leave(keyCode);
        Log::Write("Research: closed; native " + Text::Number(native ? 1 : 0) + ".");
        if (announce) Say(L10n::T("research.closed"));
    }

    void Failed(const char* reason = "unknown exception")
    {
        Log::Write(std::string("Research: failure: ") + reason);
        Close(true, 0, false);
        Log::Write("Research: unavailable; released the accessible session.");
        Say(L10n::T("research.unavailable"));
    }

    std::string PanelText(DatapanelGUI* panel)
    {
        if (panel == NULL) return std::string();
        Rows rows;
        const int category = panel->getCurrentCategory();
        for (int i = 0; i < panel->getNumLines(category); ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL) continue;
            MyGUI::Widget* anchor = line->w1 != NULL ? line->w1 : line->w2;
            if (anchor == NULL || !anchor->getInheritedVisible()) continue;
            Row row;
            row.id = line->keyValue;
            row.top = anchor->getAbsoluteTop();
            row.text = Join(Widgets::Caption(line->w1), Widgets::Caption(line->w2));
            if (!row.text.empty()) rows.push_back(row);
        }
        std::sort(rows.begin(), rows.end(), Earlier);
        std::string text;
        for (size_t i = 0; i < rows.size(); ++i) text = Join(text, rows[i].text);
        return text;
    }

    void Describe(ManagementScreen* screen)
    {
        Focus(screen);
        const std::string text = Join(PanelText(screen->info), PanelText(screen->info2));
        Say(text.empty() ? L10n::T("research.no_description") : text);
        Log::Write("Research: description for '" + FocusId(g_section) + "': " + text);
    }

    bool SameIds(const Rows& a, const Rows& b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) if (a[i].id != b[i].id) return false;
        return true;
    }

    bool Contains(const Rows& rows, const std::string& id)
    {
        for (size_t i = 0; i < rows.size(); ++i) if (rows[i].id == id) return true;
        return false;
    }

    void SelectCategory(ManagementScreen* screen)
    {
        if (g_index[0] == 0) return;
        MyGUI::ListBox* list = Categories(screen);
        const size_t index = g_index[0] - 1;
        const std::string category = FocusId(0);
        if (index >= list->getItemCount() || list->getItemNameAt(index).asUTF8() != category)
            throw std::runtime_error("research category changed");
        list->beginToItemAt(index);
        if (list->getIndexSelected() != index || screen->techCategory != category)
        {
            list->setIndexSelected(index);
            // Selection highlighting alone does not update Kenshi's category.
            // The native callback stores techCategory and rebuilds blueprints.
            screen->researchTypeSelect(list, index);
            screen = Screen();
            if (screen == NULL || screen->techCategory != category)
                throw std::runtime_error("research category was not applied");
            g_index[1] = 0;
            Log::Write("Research: native category selected: " + category);
        }
    }

    void Execute(ManagementScreen* screen, Keys::Action action)
    {
        const std::string id = FocusId(g_section);
        if (id.empty()) { Announce(screen); return; }
        const std::string label = g_rows[g_section][g_index[g_section] - 1].text;
        Rows before;
        ReadQueue(screen, before);
        if (!SameIds(before, g_rows[2]))
        {
            Snapshot(screen);
            Focus(screen);
            Say(L10n::T("research.changed"));
            return;
        }
        Barrier();
        std::string success;
        if (g_section == 1 && action == Keys::Activate)
        {
            if (Contains(before, id)) { Focus(screen); Say(L10n::T("research.already_queued")); return; }
            DataPanelLine_Research* tech = Blueprint(screen, id);
            if (tech == NULL) throw std::runtime_error("research action lost its blueprint");
            // Exactly the callback bound by Kenshi to this row's mouse button.
            // It performs native payment/requirements checks and rebuilds UI.
            screen->addButtonPress(tech->but, tech->but->getAbsoluteLeft(),
                tech->but->getAbsoluteTop(), MyGUI::MouseButton::Left);
            success = "research.added";
        }
        else if (g_section == 2 && action == Keys::ResearchRemove)
        {
            MyGUI::ItemBox* box = Queue(screen);
            const size_t index = g_index[2] - 1;
            if (QueueIdentity(screen, index) != id) throw std::runtime_error("research removal target changed");
            // The callback can destroy its own row. Keep its argument alive on
            // our stack for the whole native call, with the shared VC10 CRT.
            ManagementScreen::TechItemViewData data(*QueueData(box, index));
            screen->researchRemoved(static_cast<int>(index), data);
            success = "research.removed";
        }
        else if (g_section == 2 && (action == Keys::ResearchUp || action == Keys::ResearchDown))
        {
            const size_t from = g_index[2] - 1;
            if ((action == Keys::ResearchUp && from == 0) ||
                (action == Keys::ResearchDown && from + 1 >= before.size()))
            { Focus(screen); Say(L10n::T("research.edge")); return; }
            const size_t to = action == Keys::ResearchUp ? from - 1 : from + 1;
            MyGUI::ItemBox* box = Queue(screen);
            if (box->eventStartDrag.empty() || box->eventRequestDrop.empty() || box->eventDropResult.empty())
            { Focus(screen); Say(L10n::T("research.order_rejected")); return; }
            MyGUI::DDItemInfo drop(box, from, box, to);
            bool allowed = false;
            box->eventStartDrag(box, drop, allowed);
            if (allowed) box->eventRequestDrop(box, drop, allowed);
            // Both native validation and the mutation happen inside the native
            // delegates. Never swap the opaque research deque ourselves.
            if (!allowed) { Focus(screen); Say(L10n::T("research.order_rejected")); return; }
            box->eventDropResult(box, drop, true);
            std::swap(before[from], before[to]);
            success = "research.moved";
        }
        else { Focus(screen); return; }

        screen = Screen();
        if (screen == NULL) { Close(false, 0, false); return; }
        Snapshot(screen);
        const bool accepted = success == "research.added" ? Contains(g_rows[2], id) :
            success == "research.removed" ? !Contains(g_rows[2], id) : SameIds(before, g_rows[2]);
        Focus(screen);
        Log::Write("Research: action " + success + ", id '" + id + "', confirmed " +
            Text::Number(accepted ? 1 : 0) + ", queue " + Text::Number(g_rows[2].size()) + ".");
        // A native message box has its own accessible cursor and speech. Do not
        // interrupt its reason with our generic result.
        if (!Cursor::OwnsGameplay()) Say(accepted ? L10n::Format(success.c_str(), label) :
            L10n::T("research.rejected"));
    }
}

namespace ResearchAccess
{
    bool IsOpen() { return g_open; }

    void Open(bool embedded, bool returnToTabs)
    {
        try
        {
            if (g_loading != 0 || g_open || ::ou == NULL || ::ou->player == NULL || Cursor::OwnsGameplay() ||
                (embedded ? (Modal::Holder() == NULL || std::string(Modal::Holder()) != "management") :
                    Modal::Holder() != NULL)) return;
            ManagementScreen* screen = Screen(false);
            MyGUI::WidgetManager* manager = MyGUI::WidgetManager::getInstancePtr();
            MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
            if (screen == NULL || manager == NULL || gui == NULL)
            { Failed("native screen or MyGUI unavailable"); return; }
            if (!g_wired) { manager->registerUnlinker(&g_unlinker); g_wired = true; }
            if (g_sink == NULL)
            {
                g_sink = gui->createWidgetT("Widget", "PanelEmpty", MyGUI::IntCoord(0, 0, 1, 1),
                    MyGUI::Align::Default, "Main", "wttbResearchKeys");
                g_sink->setNeedMouseFocus(false);
                g_sink->setNeedKeyFocus(true);
            }
            if (!embedded && !Modal::Enter("research")) return;
            g_embedded = embedded;
            g_returnToTabs = embedded && returnToTabs;
            g_root = screen->mMainWidget;
            g_open = true;
            g_section = 0;
            const size_t tab = screen->tabs->getItemIndex(static_cast<MyGUI::TabItem*>(
                Widgets::Find(g_root, "ResearchTab")));
            if (tab >= screen->tabs->getItemCount()) throw std::runtime_error("research tab missing");
            if (!screen->getVisible() || screen->getCurrentTab() != static_cast<int>(tab))
                screen->setVisible(true, static_cast<int>(tab));
            screen = Screen();
            if (screen == NULL) throw std::runtime_error("research did not become visible");
            Snapshot(screen);
            Barrier();
            HoldFocus();
            Log::Write("Research: opened native window, tab " + Text::Number(tab) + ".");
            for (size_t s = 0; s < 3; ++s)
                for (size_t i = 0; i < g_rows[s].size(); ++i)
                    Log::Write("Research: section " + Text::Number(s) + ", row " + Text::Number(i) +
                        ", id '" + g_rows[s][i].id + "', y " + Text::Signed(g_rows[s][i].top) +
                        ": " + g_rows[s][i].text);
            Announce(screen);
        }
        catch (const std::exception& error) { Failed(error.what()); }
        catch (...) { Failed(); }
    }

    void Tick(bool eligible)
    {
        try
        {
            if (g_loading != 0) return;
            if (g_open && (g_root == NULL || Screen() == NULL)) { Close(false, 0, true); return; }
            if (!eligible || Cursor::OwnsGameplay()) return;
            // Only an explicit entry (research shortcut or management selector)
            // starts this session. Native visibility alone must not turn M
            // into Research or steal the management tab selector's keys.
            if (!g_open) return;
            HoldFocus();
            for (int code = 0; code < 256; ++code)
                if (::key != NULL && ::key->keyboard != NULL &&
                    !::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(code))) g_barrier[code] = false;
        }
        catch (const std::exception& error) { Failed(error.what()); }
        catch (...) { Failed(); }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open || code < 0 || code >= 256 || g_barrier[code]) return;
            const Keys::Action specific = Keys::ResearchOf(code, shift, control, alt);
            const Keys::Action menu = !control && !alt ? Keys::Of(code, shift) : Keys::None;
            if (specific == Keys::Research || menu == Keys::Back) { Close(true, code, true); return; }
            ManagementScreen* screen = Screen();
            if (screen == NULL) { Close(false, code, true); return; }
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            if (verb == Keys::TimeMoney) return; // HUD supplies the existing time query.
            if (specific == Keys::ResearchRemove || specific == Keys::ResearchUp ||
                specific == Keys::ResearchDown || (menu == Keys::Activate && g_section != 0))
            { Execute(screen, specific == Keys::None ? menu : specific); return; }
            if (verb == Keys::Describe) { Snapshot(screen); Describe(screen); return; }
            if (menu == Keys::Activate && g_section == 0)
            {
                SelectCategory(screen);
                screen = Screen();
                if (screen == NULL) throw std::runtime_error("research category closed window");
                Snapshot(screen);
                g_section = 1;
                Announce(screen, true);
                return;
            }
            if (menu == Keys::Increase || menu == Keys::SectionNext ||
                menu == Keys::Decrease || menu == Keys::SectionPrevious)
            {
                const size_t step = menu == Keys::Increase || menu == Keys::SectionNext ? 1 : 2;
                Snapshot(screen);
                g_section = (g_section + step) % 3;
                Announce(screen, true);
                return;
            }
            if (menu != Keys::Next && menu != Keys::Previous && menu != Keys::First &&
                menu != Keys::Last && menu != Keys::Repeat) return;
            Snapshot(screen);
            if (Ring::Move(menu, g_index[g_section], g_rows[g_section].size()) || menu == Keys::Repeat)
            {
                if (g_section == 0) SelectCategory(screen);
                screen = Screen();
                if (screen == NULL) throw std::runtime_error("research selection closed window");
                Snapshot(screen);
                Announce(screen);
            }
        }
        catch (const std::exception& error) { Failed(error.what()); }
        catch (...) { Failed(); }
    }

    void Reset() { Close(false, 0, false); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
