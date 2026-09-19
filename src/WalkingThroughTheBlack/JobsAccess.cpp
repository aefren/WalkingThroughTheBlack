// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#define WTTB_GAME_CHARACTER_ACTION
#include "Game.h"
#include "JobsAccess.h"
#include "Cursor.h"
#include "GameplayInput.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

namespace
{
    struct Row
    {
        // Opaque identity only: never dereferenced across callbacks/frames.
        size_t token;
        int task;
        std::string subject, text;
        Ogre::Vector3 location;
        bool enabled;
    };
    typedef std::vector<Row> Rows;
    Rows g_rows;
    size_t g_index = 0;
    std::string g_actor;
    bool g_open = false, g_wired = false;
    unsigned g_loading = 0, g_generation = 0;
    MyGUI::Widget* g_root = NULL;
    MyGUI::Widget* g_sink = NULL;
    bool g_barrier[256] = {false};

    class Unlinker : public MyGUI::IUnlinkWidget
    {
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            if (widget == g_root) { g_root = NULL; ++g_generation; }
            if (widget == g_sink) { g_sink = NULL; ++g_generation; }
        }
    } g_unlinker;

    void Say(const std::string& text)
    {
        Log::Write("Jobs: " + text);
        Speech::Say(text, Speech::Interrupt, "jobs");
    }

    Character* Selected()
    {
        Character* actor = ::ou != NULL && ::ou->player != NULL ?
            ::ou->player->selectedCharacter.getCharacter() : NULL;
        return actor != NULL && actor->isPlayerCharacter() ? actor : NULL;
    }

    OrdersPanel* Panel(MainBarGUI* bar)
    {
        Character* actor = Selected();
        if (g_loading != 0 || bar == NULL || bar->mMainWidget == NULL || actor == NULL ||
            !bar->mMainWidget->getVisible() || !bar->mMainWidget->getInheritedVisible() ||
            (g_open && (bar->mMainWidget != g_root || actor->getHandle().toString() != g_actor)))
            throw std::runtime_error("owner changed");
        OrdersPanel* panel = bar->ordersDataPanel;
        if (panel == NULL || panel->ordersCharacter.getCharacter() != actor ||
            panel->ordersCharacter.toString() != actor->getHandle().toString() ||
            panel->ordersItemBox == NULL) throw std::runtime_error("native panel owner mismatch");
        return panel;
    }

    MyGUI::ItemBox* Box(MainBarGUI* bar)
    {
        MyGUI::Widget* widget = Widgets::Find(bar->mMainWidget, "JobsPanel");
        if (widget == NULL || widget->getTypeName() != "ItemBox" ||
            !widget->getVisible() || !widget->getInheritedVisible() ||
            !widget->getEnabled() || !widget->getInheritedEnabled())
            throw std::runtime_error("jobs list unavailable");
        return static_cast<MyGUI::ItemBox*>(widget);
    }

    bool SameRow(const Row& a, const Row& b)
    {
        return a.token == b.token && a.task == b.task && a.subject == b.subject &&
            a.location.x == b.location.x && a.location.y == b.location.y &&
            a.location.z == b.location.z;
    }

    bool Same(const Rows& a, const Rows& b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) if (!SameRow(a[i], b[i])) return false;
        return true;
    }

    Rows Read(MainBarGUI* bar)
    {
        OrdersPanel* panel = Panel(bar);
        MyGUI::ItemBox* box = Box(bar);
        Character* actor = Selected();
        const int count = actor->getPermajobCount();
        if (count < 0 || static_cast<size_t>(count) != box->getItemCount() ||
            static_cast<size_t>(count) != panel->orders.size())
            throw std::runtime_error("native rows out of sync");
        Rows rows;
        for (int i = 0; i < count; ++i)
        {
            OrderData** entry = box->getItemDataAt<OrderData*>(static_cast<size_t>(i), false);
            const Tasker* task = actor->getPermajobData(i);
            if (entry == NULL || *entry == NULL || (*entry)->index != i ||
                task == NULL || (*entry)->task != task || task->getTaskData() == NULL)
                throw std::runtime_error("native row identity mismatch");
            Row row;
            row.token = reinterpret_cast<size_t>(task);
            row.task = task->key();
            row.subject = task->subject.toString();
            row.location = task->getLocation();
            row.enabled = (*entry)->enabled;
            row.text = Text::Clean((*entry)->text);
            // updateText prefixes the exact one-based index. Keep all native
            // wording, including the target, without speaking that index twice.
            const std::string prefix = Text::Signed(i + 1) + ": ";
            if (row.text.compare(0, prefix.size(), prefix) == 0) row.text.erase(0, prefix.size());
            if (row.text.empty()) throw std::runtime_error("empty native job text");
            rows.push_back(row);
        }
        return rows;
    }

    void Refresh(MainBarGUI* bar)
    {
        const unsigned generation = g_generation;
        Panel(bar)->refreshOrders();
        if (generation != g_generation || (g_open && g_root == NULL))
            throw std::runtime_error("refresh replaced session");
        Rows fresh = Read(bar);
        size_t index = (std::min)(g_index, fresh.empty() ? size_t(0) : fresh.size() - 1);
        if (g_index < g_rows.size())
            for (size_t i = 0; i < fresh.size(); ++i)
                if (SameRow(fresh[i], g_rows[g_index])) { index = i; break; }
        g_rows.swap(fresh);
        g_index = index;
    }

    void Focus(MainBarGUI* bar)
    {
        if (g_rows.empty()) return;
        MyGUI::ItemBox* box = Box(bar);
        MyGUI::IntCoord cell;
        box->requestCoordItem(box, cell, false);
        if (cell.height > 0 && g_index <= static_cast<size_t>((std::numeric_limits<int>::max)() / cell.height))
        {
            const int top = static_cast<int>(g_index) * cell.height;
            MyGUI::IntPoint offset = box->getViewOffset();
            const int height = box->getViewSize().height;
            if (top + offset.top < 0) offset.top = -top;
            else if (top + cell.height + offset.top > height) offset.top = height - top - cell.height;
            box->setViewOffset(offset);
        }
        box->setIndexSelected(g_index);
    }

    std::string Position()
    { return L10n::Format("jobs.position", Text::Number(g_index + 1), Text::Number(g_rows.size())); }

    void Announce(MainBarGUI* bar, const std::string& prefix = std::string())
    {
        Focus(bar);
        Say(prefix + (g_rows.empty() ? L10n::T("jobs.empty") :
            Position() + ". " + g_rows[g_index].text +
                (g_rows[g_index].enabled ? "" : ". " + L10n::T("jobs.off"))));
    }

    void Barrier()
    {
        for (int i = 0; i < 256; ++i)
            g_barrier[i] = ::key != NULL && ::key->keyboard != NULL &&
                ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i));
    }

    void Close(int code, bool announce)
    {
        ++g_generation;
        if (!g_open) return;
        g_open = false;
        g_root = NULL;
        g_actor.clear(); g_rows.clear(); g_index = 0;
        try
        {
            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            if (input != NULL && g_sink != NULL && input->getKeyFocusWidget() == g_sink)
                input->resetKeyFocusWidget(g_sink);
            if (g_sink != NULL) g_sink->setVisible(false);
        }
        catch (...) { Log::Write("Jobs: could not release widget focus."); }
        Modal::Leave(code);
        if (announce) Say(L10n::T("jobs.closed"));
    }

    void Failed(const char* reason)
    {
        Log::Write(std::string("Jobs: failure: ") + reason);
        Close(0, false);
        Say(L10n::T("jobs.unavailable"));
    }

    void Execute(MainBarGUI* bar, Keys::Action action)
    {
        Rows before = g_rows;
        Refresh(bar);
        if (!Same(before, g_rows)) { Announce(bar, L10n::T("jobs.changed") + ". "); return; }
        if (g_rows.empty()) { Announce(bar); return; }
        const size_t from = g_index;
        const unsigned generation = g_generation;
        OrdersPanel* panel = Panel(bar);
        Barrier();
        if (action == Keys::JobsRemove)
        {
            // The X's onRemove calls this handler. It uses only index, removes
            // from ordersCharacter and refreshes the panel synchronously.
            // A stack argument survives destruction/reallocation of native rows.
            OrderData data;
            data.index = static_cast<int>(from);
            panel->removeJob(&data);
            before.erase(before.begin() + from);
        }
        else
        {
            if ((action == Keys::JobsUp && from == 0) ||
                (action == Keys::JobsDown && from + 1 == before.size()))
            { Say(L10n::T(action == Keys::JobsUp ? "jobs.top" : "jobs.bottom")); return; }
            const size_t to = action == Keys::JobsUp ? from - 1 : from + 1;
            MyGUI::ItemBox* box = Box(bar);
            if (box->eventStartDrag.empty() || box->eventRequestDrop.empty() || box->eventDropResult.empty())
                throw std::runtime_error("native drag delegates missing");
            MyGUI::DDItemInfo drop(box, from, box, to);
            bool allowed = false;
            box->eventStartDrag(box, drop, allowed);
            if (generation != g_generation) return;
            if (Panel(bar) != panel || Box(bar) != box || !Same(Read(bar), before))
                throw std::runtime_error("drag source changed");
            if (allowed) box->eventRequestDrop(box, drop, allowed);
            if (generation != g_generation) return;
            if (Panel(bar) != panel || Box(bar) != box || !Same(Read(bar), before))
                throw std::runtime_error("drag target changed");
            if (!allowed) { Say(L10n::T("jobs.rejected")); return; }
            box->eventDropResult(box, drop, true);
            std::swap(before[from], before[to]);
        }
        if (generation != g_generation || !g_open) return;
        Refresh(bar);
        const bool accepted = Same(before, g_rows);
        Log::Write("Jobs: operation " + std::string(Keys::Name(action)) +
            ", actor " + g_actor + ", from " + Text::Number(from) +
            ", confirmed " + Text::Number(accepted ? 1 : 0) + ".");
        if (!accepted) { Announce(bar, L10n::T("jobs.rejected") + ". "); return; }
        Focus(bar);
        if (action == Keys::JobsRemove) Announce(bar, L10n::T("jobs.removed") + ". ");
        else Say(L10n::T(action == Keys::JobsUp ? "jobs.up" : "jobs.down") + ". " + Position());
    }
}

namespace JobsAccess
{
    bool IsOpen() { return g_open; }

    void Toggle(MainBarGUI* bar)
    {
        try
        {
            if (g_loading != 0 || g_open || Modal::Holder() != NULL || Cursor::OwnsGameplay()) return;
            const unsigned generation = g_generation;
            const std::string actor = Selected() != NULL ? Selected()->getHandle().toString() : "";
            MyGUI::Button* button = Panel(bar)->chaseCheckBox;
            if (button == NULL || !button->getVisible() || !button->getInheritedVisible() ||
                !button->getEnabled() || !button->getInheritedEnabled())
                throw std::runtime_error("jobs toggle unavailable");
            button->_riseMouseButtonClick();
            if (generation != g_generation || Selected() == NULL || Selected()->getHandle().toString() != actor) return;
            Panel(bar)->update(Selected());
            if (generation != g_generation) return;
            button = Panel(bar)->chaseCheckBox;
            if (button == NULL) throw std::runtime_error("jobs toggle lost");
            Say(L10n::T(button->getStateSelected() ? "jobs.enabled" : "jobs.disabled"));
        }
        catch (const std::exception& e) { Failed(e.what()); }
        catch (...) { Failed("toggle exception"); }
    }

    void Open(MainBarGUI* bar)
    {
        try
        {
            if (g_loading != 0 || g_open || Modal::Holder() != NULL || Cursor::OwnsGameplay()) return;
            Panel(bar);
            MyGUI::WidgetManager* manager = MyGUI::WidgetManager::getInstancePtr();
            MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
            if (manager == NULL || gui == NULL) throw std::runtime_error("MyGUI unavailable");
            if (!g_wired) { manager->registerUnlinker(&g_unlinker); g_wired = true; }
            if (g_sink == NULL)
            {
                g_sink = gui->createWidgetT("Widget", "PanelEmpty", MyGUI::IntCoord(0, 0, 1, 1),
                    MyGUI::Align::Default, "Main", "wttbJobsKeys");
                g_sink->setNeedMouseFocus(false);
                g_sink->setNeedKeyFocus(true);
            }
            if (!Modal::Enter("jobs")) return;
            g_open = true; ++g_generation;
            g_root = bar->mMainWidget;
            g_actor = Selected()->getHandle().toString();
            Refresh(bar);
            Barrier();
            Tick(bar, true);
            if (!g_open) return;
            for (size_t i = 0; i < g_rows.size(); ++i)
                Log::Write("Jobs: row " + Text::Number(i) + ", task " + Text::Signed(g_rows[i].task) +
                    ", subject " + g_rows[i].subject + ": " + g_rows[i].text);
            Announce(bar, Selected()->getName() + ". " +
                L10n::Format("jobs.count", Text::Number(g_rows.size())) + ". ");
        }
        catch (const std::exception& e) { Failed(e.what()); }
        catch (...) { Failed("open exception"); }
    }

    void Tick(MainBarGUI* bar, bool eligible)
    {
        if (!g_open) return;
        try
        {
            if (!eligible || g_loading != 0 || g_root == NULL || g_sink == NULL || Cursor::OwnsGameplay())
            { Close(0, false); return; }
            Panel(bar);
            g_sink->setVisible(true);
            MyGUI::InputManager::getInstance().setKeyFocusWidget(g_sink);
            GameplayInput::Hold(GameplayInput::List);
            for (int i = 0; i < 256; ++i)
                if (::key != NULL && ::key->keyboard != NULL &&
                    !::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i))) g_barrier[i] = false;
        }
        catch (const std::exception& e) { Failed(e.what()); }
        catch (...) { Failed("tick exception"); }
    }

    void HandleKey(MainBarGUI* bar, int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open || code < 0 || code >= 256 || g_barrier[code]) return;
            const Keys::Action job = Keys::JobsOf(code, shift, control, alt);
            const Keys::Action menu = !control && !alt ? Keys::Of(code, shift) : Keys::None;
            if (job == Keys::Jobs || menu == Keys::Back) { Close(code, true); return; }
            if (job == Keys::JobsRemove || job == Keys::JobsUp || job == Keys::JobsDown)
            { Execute(bar, job); return; }
            if (menu != Keys::Next && menu != Keys::Previous && menu != Keys::First &&
                menu != Keys::Last && menu != Keys::Repeat && menu != Keys::Activate) return;
            Rows before = g_rows;
            Refresh(bar);
            if (!Same(before, g_rows)) { Announce(bar, L10n::T("jobs.changed") + ". "); return; }
            if (!g_rows.empty())
            {
                if (menu == Keys::Next) g_index = (g_index + 1) % g_rows.size();
                else if (menu == Keys::Previous) g_index = (g_index + g_rows.size() - 1) % g_rows.size();
                else if (menu == Keys::First) g_index = 0;
                else if (menu == Keys::Last) g_index = g_rows.size() - 1;
            }
            Announce(bar);
        }
        catch (const std::exception& e) { Failed(e.what()); }
        catch (...) { Failed("key exception"); }
    }
    void Reset() { Close(0, false); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
