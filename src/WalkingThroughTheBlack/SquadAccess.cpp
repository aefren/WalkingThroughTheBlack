// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "SquadAccess.h"
#include "Config.h"
#include "Cursor.h"
#define WTTB_GAME_SQUAD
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
    typedef SquadManagementScreen Native;
    typedef Native::SquadData Data;
    typedef Native::SquadCellView Cell;
    struct Row
    {
        std::string id, text;
        hand member;
    };
    typedef std::vector<Row> Rows;
    Rows g_squads, g_members;
    size_t g_index[3] = {0, 0, 0};
    size_t g_section = 0;
    std::string g_selected;
    MyGUI::Widget* g_root = NULL;
    MyGUI::Widget* g_sink = NULL;
    bool g_open = false, g_wired = false;
    bool g_embedded = false;
    bool g_returnToTabs = false;
    unsigned g_loading = 0;
    unsigned g_worldSelectionPending = 0;
    std::string g_worldMember, g_worldSquad;
    int g_worldSlot = -1;
    bool g_barrier[256] = {false};
    enum Transfer { NoTransfer, Move, Exchange };
    Transfer g_transfer = NoTransfer;
    Rows g_destinations;
    size_t g_destinationIndex = 0;
    bool g_destinationMenu = false;
    hand g_source, g_dismiss;
    std::string g_sourceSquad;
    bool g_dismissPending = false;
    // Address token only: never dereference it. Retain cancelled confirmations
    // until their callback arrives, even if the old root has been destroyed.
    Native* g_dismissOwner = NULL;
    const char* g_actionReason = NULL;
    MyGUI::EditBox* g_edit = NULL;
    std::string g_editSquad, g_editBefore;
    MyGUI::EventPair<MyGUI::EventHandle_WidgetVoid, MyGUI::EventHandle_EditPtr> g_editChanged;
    std::set<MyGUI::Widget*> g_editWired;
    int g_finishEdit = 0; // deferred until the edit's event has unwound
    enum Operation { NewSquad, Rename, DeleteSquad, SquadUp, SquadDown,
        MemberUp, MemberDown, MoveMember, ExchangeMember, Dismiss, OperationCount };
    const char* const kOperations[] = {"squad.new", "squad.rename", "squad.delete",
        "squad.up", "squad.down", "squad.member_up", "squad.member_down",
        "squad.move", "squad.exchange", "squad.dismiss"};

    void ClearEditDelegates()
    {
        g_editChanged.m_eventObsolete.clear();
        g_editChanged.m_event.clear();
    }
    class Unlinker : public MyGUI::IUnlinkWidget
    {
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            if (widget == g_root) g_root = NULL;
            if (widget == g_sink) g_sink = NULL;
            if (widget == g_edit)
            {
                g_edit = NULL;
                g_finishEdit = 0;
                ClearEditDelegates();
            }
            g_editWired.erase(widget);
        }
    } g_unlinker;

    void Say(const std::string& text) { Speech::Say(text, Speech::Interrupt, "squad"); }
    std::string Join(const std::string& a, const std::string& b)
    { return a.empty() ? b : b.empty() ? a : L10n::Format("squad.join", a, b); }
    bool Under(MyGUI::Widget* child, MyGUI::Widget* parent)
    {
        for (; child != NULL; child = child->getParent()) if (child == parent) return true;
        return false;
    }
    bool Foreground()
    {
        DWORD process = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &process);
        return process == GetCurrentProcessId();
    }
    ManagementScreen* Screen(bool visible = true)
    {
        ManagementScreen* screen = ManagementScreen::getSingleton();
        if (screen == NULL || screen->mMainWidget == NULL || screen->tabs == NULL ||
            (g_open && screen->mMainWidget != g_root)) return NULL;
        MyGUI::Widget* tab = Widgets::Find(screen->mMainWidget, "SquadsTab");
        if (tab == NULL || tab->getTypeName() != "TabItem" || !Under(tab, screen->tabs)) return NULL;
        if (visible && (!screen->getVisible() || !tab->getInheritedVisible() ||
            screen->getCurrentTab() != static_cast<int>(screen->tabs->getItemIndex(
                static_cast<MyGUI::TabItem*>(tab))))) return NULL;
        return screen;
    }
    Native* Owner()
    {
        ManagementScreen* screen = Screen();
        if (screen == NULL || screen->squadScreen == NULL || screen->squadScreen->panelSquads == NULL)
            throw std::runtime_error("squad owner unavailable");
        return screen->squadScreen;
    }
    MyGUI::ItemBox* Squads() { return Owner()->panelSquads->getItemBox(); }
    Data* At(size_t index)
    {
        MyGUI::ItemBox* box = Squads();
        if (index >= box->getItemCount()) throw std::runtime_error("squad index changed");
        Data** data = box->getItemDataAt<Data*>(index, false);
        if (data == NULL || *data == NULL || (*data)->platoon == NULL ||
            (*data)->platoon->me == NULL || !(*data)->platoon->isPlayer)
            throw std::runtime_error("squad data unavailable");
        return *data;
    }
    std::string Identity(Data* data) { return data->platoon->me->getPlatoonStringID(); }
    size_t FindSquad(const std::string& id)
    {
        for (size_t i = 0; i < Squads()->getItemCount(); ++i)
            if (Identity(At(i)) == id) return i;
        return MyGUI::ITEM_NONE;
    }
    std::string RowId(const Rows& rows, size_t index)
    { return index == 0 || index > rows.size() ? std::string() : rows[index - 1].id; }
    size_t FindRow(const Rows& rows, const std::string& id)
    {
        if (!id.empty()) for (size_t i = 0; i < rows.size(); ++i) if (rows[i].id == id) return i + 1;
        return 0;
    }
    bool Same(const Rows& a, const Rows& b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) if (a[i].id != b[i].id) return false;
        return true;
    }
    bool SameMember(const hand& left, const hand& right)
    {
        // Avoid hand's overloaded virtual equality (also required by Pack and
        // Sonar). Keep the full serialized identity and resolve only this call.
        Character* character = left.getCharacter();
        return character != NULL && character == right.getCharacter() &&
            left.toString() == right.toString();
    }
    // Native drag callbacks index this very container, not a sorted handle set.
    void ReadMembers(ActivePlatoon* platoon, Rows& rows)
    {
        rows.clear();
        lektor<RootObject*>* things = platoon->getThings();
        if (things == NULL) throw std::runtime_error("squad members unavailable");
        for (unsigned i = 0; i < things->size(); ++i)
        {
            RootObject* object = (*things)[i];
            if (object == NULL) throw std::runtime_error("squad member missing");
            Row row;
            row.member = object->getHandle();
            Character* character = row.member.getCharacter();
            if (character == NULL || character->getPlatoon() != platoon)
                throw std::runtime_error("squad member mismatch");
            row.id = row.member.toString();
            row.text = character->getName();
            rows.push_back(row);
        }
    }
    void ReadMembers(Data* data, Rows& rows) { ReadMembers(data->platoon, rows); }
    void Snapshot()
    {
        const std::string squadFocus = RowId(g_squads, g_index[0]);
        const std::string memberFocus = RowId(g_members, g_index[1]);
        Rows squads;
        for (size_t i = 0; i < Squads()->getItemCount(); ++i)
        {
            Data* data = At(i);
            Row row;
            row.id = Identity(data);
            if (row.id.empty() || FindRow(squads, row.id) != 0)
                throw std::runtime_error("squad identity is not unique");
            row.text = data->getName();
            squads.push_back(row);
        }
        g_squads.swap(squads);
        g_index[0] = FindRow(g_squads, squadFocus);
        const size_t selected = FindSquad(g_selected);
        if (selected == MyGUI::ITEM_NONE) { g_selected.clear(); g_members.clear(); }
        else ReadMembers(At(selected), g_members);
        g_index[1] = FindRow(g_members, memberFocus);
    }
    // ItemBox virtualizes cells. Scroll first and resolve its current identity
    // afterwards. A cell pointer is never retained across frames or native calls.
    void Reveal(MyGUI::ItemBox* box, size_t index)
    {
        if (index >= box->getItemCount()) throw std::runtime_error("squad reveal index changed");
        MyGUI::IntCoord cell;
        box->requestCoordItem(box, cell, false);
        if (cell.width <= 0 || cell.height <= 0) throw std::runtime_error("squad cell has no size");
        const MyGUI::IntSize view = box->getViewSize();
        const bool vertical = box->getVerticalAlignment();
        const int extent = vertical ? cell.height : cell.width;
        const int cross = vertical ? cell.width : cell.height;
        const int space = vertical ? view.height : view.width;
        const int lines = (std::max)(1, (vertical ? view.width : view.height) / cross);
        const size_t line = index / static_cast<size_t>(lines);
        if (line > static_cast<size_t>((std::numeric_limits<int>::max)() / extent))
            throw std::runtime_error("squad cell position overflow");
        const int start = static_cast<int>(line) * extent;
        MyGUI::IntPoint offset = box->getViewOffset();
        int& position = vertical ? offset.top : offset.left;
        if (start + position < 0) position = -start;
        else if (start + extent + position > space) position = space - start - extent;
        box->setViewOffset(offset);
        box->setIndexSelected(index);
    }
    Cell* CellAt(size_t index, bool reveal)
    {
        MyGUI::ItemBox* box = Squads();
        if (reveal) Reveal(box, index);
        MyGUI::Widget* widget = box->getWidgetByIndex(index);
        if (widget == NULL) return NULL;
        Cell** cell = widget->getUserData<Cell*>(false);
        if (cell == NULL || *cell == NULL || (*cell)->squad != At(index)) return NULL;
        return *cell;
    }
    Cell* SelectedCell()
    {
        const size_t index = FindSquad(g_selected);
        return index == MyGUI::ITEM_NONE ? NULL : CellAt(index, true);
    }
    void Barrier()
    {
        for (int i = 0; i < 256; ++i)
            g_barrier[i] = ::key != NULL && ::key->keyboard != NULL &&
                ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i));
    }
    void HoldFocus()
    {
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input == NULL || g_sink == NULL || g_edit != NULL || Cursor::OwnsGameplay()) return;
        g_sink->setVisible(true);
        input->setKeyFocusWidget(g_sink);
        GameplayInput::Hold(GameplayInput::List);
    }
    std::string Guide()
    {
        return Join(g_returnToTabs ? L10n::Format("management.back_guide", Config::KeyBack()) :
            L10n::Format("squad.guide", Config::KeySquad(), Config::KeyBack()),
            L10n::Format("squad.navigation", Config::KeyNext(), Config::KeySectionNext(), Config::KeyActivate()));
    }
    std::string SectionName()
    {
        const char* names[] = {"squad.squads", "squad.members", "squad.actions"};
        return L10n::T(names[g_section]);
    }
    void Announce(bool sectionChanged = false, const std::string& prefix = std::string())
    {
        std::string text;
        if (g_destinationMenu)
        {
            Character* source = g_source.getCharacter();
            if (source == NULL) text = L10n::T("squad.changed");
            else if (g_destinationIndex == 0)
                text = L10n::Format("squad.move_menu", source->getName(), Config::KeyActivate(), Config::KeyBack());
            else
            {
                const Row& destination = g_destinations[g_destinationIndex - 1];
                const size_t index = FindSquad(destination.id);
                if (index != MyGUI::ITEM_NONE) CellAt(index, true);
                text = L10n::Format("squad.move_choice", source->getName(), destination.text);
            }
            Log::Write("Squad: destination menu row " + Text::Number(g_destinationIndex) + ": " + text);
            Say(text); return;
        }
        if (g_section == 1 && g_index[1] == 0 && g_transfer != NoTransfer && !g_selected.empty())
        {
            Character* source = g_source.getCharacter();
            const size_t target = FindSquad(g_selected);
            if (source == NULL || target == MyGUI::ITEM_NONE) text = L10n::T("squad.changed");
            else if (g_transfer == Exchange && g_members.empty()) text = L10n::T("squad.exchange_empty");
            else text = L10n::Format(g_transfer == Move ? "squad.move_end" : "squad.exchange_target",
                source->getName(), At(target)->getName(), Config::KeyActivate());
        }
        else if (g_section == 0 && g_index[0] != 0)
        {
            Cell* cell = SelectedCell();
            text = g_squads[g_index[0] - 1].text;
            if (cell != NULL) text = Join(Widgets::Caption(cell->txtName), Widgets::Caption(cell->txtSquadSize));
            else text = Join(text, L10n::Format("squad.count", Text::Number(g_members.size())));
        }
        else if (g_section == 1 && g_index[1] != 0)
        {
            text = g_members[g_index[1] - 1].text;
            Cell* cell = SelectedCell();
            if (cell != NULL && cell->portraitsBox != NULL)
            {
                MyGUI::ItemBox* box = cell->portraitsBox->getItemBox();
                const size_t index = g_index[1] - 1;
                if (index < box->getItemCount())
                {
                    PortraitData** portrait = box->getItemDataAt<PortraitData*>(index, false);
                    if (portrait != NULL && *portrait != NULL &&
                        SameMember((*portrait)->getHandle(), g_members[index].member))
                    {
                        if (!(*portrait)->name.empty()) text = (*portrait)->name;
                        Reveal(box, index);
                    }
                }
            }
        }
        else if (g_section == 2 && g_index[2] != 0)
        {
            text = L10n::T(kOperations[g_index[2] - 1]);
            if (!g_selected.empty()) text = Join(text, At(FindSquad(g_selected))->getName());
            if (g_index[1] != 0 && g_index[2] - 1 >= MemberUp)
                text = Join(text, g_members[g_index[1] - 1].text);
        }
        else
        {
            text = Join(SectionName(), Widgets::Caption(Owner()->txtFactionSize));
            if (g_section == 1) text = Join(text, L10n::Format("squad.count", Text::Number(g_members.size())));
            text = Join(text, Guide());
            if (g_transfer != NoTransfer) text = Join(text, L10n::T("squad.destination"));
        }
        if (sectionChanged && g_index[g_section] != 0) text = Join(SectionName(), text);
        text = Join(prefix, text);
        Say(text);
        Log::Write("Squad: section " + Text::Number(g_section) + ", row " +
            Text::Number(g_index[g_section]) + ", squad '" + g_selected + "': " + text);
    }
    Rows Destinations()
    {
        Rows rows;
        for (size_t i = 0; i < g_squads.size(); ++i)
            if (g_squads[i].id != g_sourceSquad) rows.push_back(g_squads[i]);
        return rows;
    }
    void BeginMove()
    {
        if (g_index[1] == 0) { Say(L10n::T("squad.select_member")); return; }
        if (g_squads.size() <= 1) { Say(L10n::T("squad.no_destination")); return; }
        g_source = g_members[g_index[1] - 1].member;
        g_sourceSquad = g_selected;
        g_destinations = Destinations(); g_destinationIndex = 0;
        g_transfer = Move; g_destinationMenu = true;
        Barrier(); Announce();
    }
    void CancelTransfer()
    {
        g_destinationMenu = false; g_destinations.clear(); g_destinationIndex = 0;
        g_transfer = NoTransfer;
    }
    void FinishEdit(bool apply)
    {
        if (g_edit == NULL) return;
        MyGUI::EditBox* edit = g_edit;
        // Restore ownership even when the tab was hidden or the owner changed.
        // No native validation is called unless this is still the same cell.
        edit->eventEditTextChange = g_editChanged;
        g_edit = NULL;
        g_finishEdit = 0;
        Cell* cell = NULL;
        if (Screen() != NULL)
        {
            const size_t index = FindSquad(g_editSquad);
            cell = index == MyGUI::ITEM_NONE ? NULL : CellAt(index, false);
        }
        const bool same = cell != NULL && cell->txtName == edit;
        const std::string value = Widgets::Caption(edit);
        apply = apply && same && !Text::Clean(value).empty();
        if (same && !apply) edit->setCaption(g_editBefore);
        if (apply) edit->eventEditTextChange(edit);
        Barrier();
        HoldFocus();
        Log::Write("Squad: rename '" + g_editSquad + "', apply " + Text::Number(apply ? 1 : 0) +
            ", submitted '" + value + "'.");
        g_editSquad.clear();
    }
    void OnEditKey(MyGUI::Widget* widget, MyGUI::KeyCode code, MyGUI::Char)
    {
        if (widget != g_edit || !Foreground() || code.getValue() < 0 || code.getValue() >= 256 ||
            g_barrier[code.getValue()]) return;
        if (code == MyGUI::KeyCode::Return || code == MyGUI::KeyCode::NumpadEnter) g_finishEdit = 1;
        else if (code == MyGUI::KeyCode::Escape) g_finishEdit = -1;
    }
    void BeginEdit()
    {
        Cell* cell = SelectedCell();
        if (cell == NULL || cell->txtName == NULL) { Say(L10n::T("squad.select_squad")); return; }
        g_edit = cell->txtName;
        g_editSquad = g_selected;
        g_editBefore = Widgets::Caption(g_edit);
        g_editChanged = g_edit->eventEditTextChange;
        if (g_editWired.insert(g_edit).second)
            g_edit->eventKeyButtonPressed += MyGUI::newDelegate(OnEditKey);
        Barrier();
        MyGUI::InputManager::getInstance().setKeyFocusWidget(g_edit);
        g_edit->setTextSelection(0, g_edit->getTextLength());
        Say(L10n::Format("squad.editing", g_editBefore));
    }
    void Close(bool native, int code, bool announce)
    {
        if (!g_open) return;
        const bool embedded = g_embedded;
        if (embedded) { native = false; announce = false; }
        g_embedded = false;
        ManagementScreen* screen = NULL;
        try
        {
            screen = g_root == NULL ? NULL : Screen(false);
            if (g_edit != NULL) FinishEdit(false);
            if (g_dismissPending && screen != NULL && screen->squadScreen != NULL)
                screen->squadScreen->dismissChar = NULL;
        }
        catch (...) { Log::Write("Squad: could not cancel a pending edit/confirmation."); }
        g_edit = NULL;
        ClearEditDelegates();
        g_finishEdit = 0;
        g_dismissPending = false;
        g_worldSelectionPending = 0;
        CancelTransfer();
        g_sourceSquad.clear();
        g_squads.clear(); g_members.clear(); g_selected.clear();
        g_index[0] = g_index[1] = g_index[2] = 0;
        g_open = false; g_root = NULL;
        try
        {
            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            if (input != NULL && g_sink != NULL && input->getKeyFocusWidget() == g_sink)
                input->resetKeyFocusWidget(g_sink);
            if (g_sink != NULL) g_sink->setVisible(false);
            if (native && screen != NULL) screen->setVisible(false, screen->getCurrentTab());
        }
        catch (...) { Log::Write("Squad: native close failed."); }
        if (!embedded) Modal::Leave(code);
        Log::Write("Squad: closed; native " + Text::Number(native ? 1 : 0) + ".");
        if (announce) Say(L10n::T("squad.closed"));
    }
    void Failed(const char* reason)
    {
        Log::Write(std::string("Squad: failure: ") + reason);
        Close(true, 0, false);
        Say(L10n::T("squad.unavailable"));
    }
    bool Drop(MyGUI::ItemBox* source, size_t from, MyGUI::ItemBox* target, size_t to, bool exchange,
        bool portraits)
    {
        if (::key == NULL || source == NULL || target == NULL || from >= source->getItemCount() ||
            (to != MyGUI::ITEM_NONE && to >= target->getItemCount()))
        { Log::Write("Squad: drop rejected before dispatch: missing input/panel or invalid index."); return false; }
        wraps::BaseLayout** sender = source->getUserData<wraps::BaseLayout*>(false);
        wraps::BaseLayout** receiver = target->getUserData<wraps::BaseLayout*>(false);
        if (sender == NULL || *sender == NULL || receiver == NULL || *receiver == NULL)
        { Log::Write("Squad: drop rejected: native panel wrapper missing."); return false; }
        Native* owner = Owner();
        // Steam 1.0.65 callbacks read InputHandler::shift, even for a synthetic
        // drop. Scope it explicitly so held Shift cannot turn a move into a swap.
        struct Modifier
        {
            InputHandler* input; bool previous;
            explicit Modifier(bool value) : input(::key), previous(input->shift) { input->shift = value; }
            ~Modifier() { input->shift = previous; }
        } modifier(exchange);
        const MyGUI::DDItemInfo widgets(source, from, target, to);
        const wraps::DDItemInfo info(widgets);
        bool allowed = false;
        Log::Write("Squad: native drop begin; portraits " + Text::Number(portraits ? 1 : 0) +
            ", from " + Text::Number(from) + ", to " +
            (to == MyGUI::ITEM_NONE ? std::string("end") : Text::Number(to)) +
            ", source count " + Text::Number(source->getItemCount()) +
            ", target count " + Text::Number(target->getItemCount()) +
            ", exchange " + Text::Number(exchange ? 1 : 0) + ".");
        // Use the owner's verified callbacks, as Research does for category
        // selection. A synthetic widget event is not proof Kenshi received the
        // operation. Preserve both native checks before the mutation callback.
        if (portraits) owner->notifyStartDropPortrait(*sender, info, allowed);
        else owner->notifyStartDropSquad(*sender, info, allowed);
        Log::Write("Squad: native start accepted " + Text::Number(allowed ? 1 : 0) + ".");
        if (allowed)
        {
            if (portraits) owner->notifyRequestDropPortrait(*sender, info, allowed);
            else owner->notifyRequestDropSquad(*sender, info, allowed);
            Log::Write("Squad: native destination accepted " + Text::Number(allowed ? 1 : 0) + ".");
        }
        if (allowed)
        {
            if (portraits) owner->notifyEndDropPortrait(*sender, info, true);
            else owner->notifyEndDropSquad(*sender, info, true);
            Log::Write("Squad: native drop callback returned.");
        }
        return allowed;
    }
    size_t MemberIndex(Data* data, const hand& member)
    {
        Rows rows; ReadMembers(data, rows);
        for (size_t i = 0; i < rows.size(); ++i) if (SameMember(rows[i].member, member)) return i;
        return MyGUI::ITEM_NONE;
    }
    MyGUI::ItemBox* Portraits(Cell* cell, size_t member, const hand& expected)
    {
        if (cell == NULL || cell->portraitsBox == NULL) return NULL;
        MyGUI::ItemBox* box = cell->portraitsBox->getItemBox();
        if (member == MyGUI::ITEM_NONE) return box;
        if (member >= box->getItemCount()) return NULL;
        PortraitData** data = box->getItemDataAt<PortraitData*>(member, false);
        return data != NULL && *data != NULL && SameMember((*data)->getHandle(), expected) ? box : NULL;
    }
    size_t ResolvedMemberIndex(const Rows& rows, const Character* character)
    {
        if (character != NULL)
            for (size_t i = 0; i < rows.size(); ++i)
                if (rows[i].member.getCharacter() == character) return i;
        return MyGUI::ITEM_NONE;
    }
    bool TransferMember(const std::string& sourceId, const hand& member, const std::string& targetId,
        size_t targetIndex, bool exchange, bool dismiss, hand* transferred = NULL)
    {
        Log::Write("Squad: transfer requested; member '" + member.toString() + "', source '" + sourceId +
            "', target '" + targetId + "', dismiss " + Text::Number(dismiss ? 1 : 0) + ".");
        const size_t fromSquad = FindSquad(sourceId);
        const size_t toSquad = dismiss ? MyGUI::ITEM_NONE : FindSquad(targetId);
        if (fromSquad == MyGUI::ITEM_NONE || (!dismiss && toSquad == MyGUI::ITEM_NONE))
        { Log::Write("Squad: transfer rejected: squad identity missing."); return false; }
        const size_t from = MemberIndex(At(fromSquad), member);
        if (from == MyGUI::ITEM_NONE)
        { Log::Write("Squad: transfer rejected: source member identity missing."); return false; }
        Rows targetBefore;
        if (!dismiss) ReadMembers(At(toSquad), targetBefore);
        if (targetIndex != MyGUI::ITEM_NONE && targetIndex >= targetBefore.size())
        { Log::Write("Squad: transfer rejected: destination index changed."); return false; }
        if (exchange && targetIndex == MyGUI::ITEM_NONE)
        { Log::Write("Squad: transfer rejected: exchange requires a member."); return false; }
        const hand other = targetIndex == MyGUI::ITEM_NONE ? hand() : targetBefore[targetIndex].member;
        if (!dismiss && sourceId == targetId && from == targetIndex)
        { Log::Write("Squad: transfer rejected: source and destination are the same member."); return false; }
        CellAt(fromSquad, true);
        if (!dismiss) CellAt(toSquad, true);
        // Both wrappers must still represent the requested identities after
        // scrolling. Never borrow a recycled portrait panel as another squad.
        MyGUI::ItemBox* source = Portraits(CellAt(fromSquad, false), from, member);
        MyGUI::ItemBox* target = dismiss ? Owner()->panelDismiss->getItemBox() :
            Portraits(CellAt(toSquad, false), targetIndex, other);
        if (source == NULL || target == NULL)
        {
            Log::Write("Squad: transfer rejected: portrait panel identity unavailable.");
            g_actionReason = "squad.panels_unavailable";
            return false;
        }
        // Cross-squad drops replace the native handle. These address tokens are
        // used only across this synchronous callback, never dereferenced after
        // it or retained for the next key. ReadMembers validates the fresh rows.
        Character* const moving = member.getCharacter();
        Character* const exchanging = exchange ? other.getCharacter() : NULL;
        if (moving == NULL || (exchange && exchanging == NULL)) return false;
        Barrier();
        if (dismiss) { g_dismiss = member; g_dismissPending = true; g_dismissOwner = Owner(); }
        const bool allowed = Drop(source, from, target, targetIndex, exchange, true);
        if (dismiss)
        {
            if (!allowed || Owner()->dismissChar != member.getCharacter())
            { g_dismissPending = false; g_dismissOwner = NULL; }
            return allowed;
        }
        if (!allowed) return false;
        const size_t updatedTarget = FindSquad(targetId);
        const size_t updatedSource = FindSquad(sourceId);
        if (updatedTarget == MyGUI::ITEM_NONE || updatedSource == MyGUI::ITEM_NONE) return false;
        Rows targetAfter, sourceAfter;
        ReadMembers(At(updatedTarget), targetAfter);
        ReadMembers(At(updatedSource), sourceAfter);
        const size_t placed = ResolvedMemberIndex(targetAfter, moving);
        const bool moved = placed != MyGUI::ITEM_NONE &&
            (targetIndex == MyGUI::ITEM_NONE || placed == targetIndex);
        const bool swapped = !exchange || ResolvedMemberIndex(sourceAfter, exchanging) == from;
        const bool removed = sourceId == targetId || ResolvedMemberIndex(sourceAfter, moving) == MyGUI::ITEM_NONE;
        Log::Write("Squad: transfer verified; destination " + Text::Number(moved ? 1 : 0) +
            ", source removed " + Text::Number(removed ? 1 : 0) + ", exchange " + Text::Number(swapped ? 1 : 0) + ".");
        if (!moved || !swapped || !removed) return false;
        if (transferred != NULL) *transferred = targetAfter[placed].member;
        Log::Write("Squad: transferred member identity '" + member.toString() + "' -> '" +
            targetAfter[placed].id + "'.");
        return true;
    }
    void Result(bool success, bool refreshMembers = false)
    {
        Snapshot();
        HoldFocus();
        Log::Write("Squad: native action verified " + Text::Number(success ? 1 : 0) + ".");
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (!Cursor::OwnsGameplay() && (input == NULL || !input->isModalAny()))
        {
            const std::string result = L10n::T(success ? "squad.done" : g_actionReason != NULL ? g_actionReason : "squad.rejected");
            Log::Write("Squad: action result: " + result);
            if (success && refreshMembers) Announce(true, result);
            else Say(result);
        }
        g_actionReason = NULL;
    }
    void Execute()
    {
        if (g_index[2] == 0) { Announce(); return; }
        const Operation op = static_cast<Operation>(g_index[2] - 1);
        Log::Write(std::string("Squad: requested ") + kOperations[op] + ", squad '" + g_selected + "'.");
        Barrier();
        if (op == NewSquad)
        {
            const Rows before = g_squads;
            Owner()->onAddSquad(Owner()->btnAddSquad);
            Snapshot();
            for (size_t i = 0; i < g_squads.size(); ++i)
                if (FindRow(before, g_squads[i].id) == 0)
                {
                    g_selected = g_squads[i].id; g_index[0] = i + 1; g_index[1] = 0;
                    Snapshot(); g_section = 0; Announce(true); return;
                }
            Result(false); return;
        }
        const size_t selected = FindSquad(g_selected);
        if (selected == MyGUI::ITEM_NONE) { Say(L10n::T("squad.select_squad")); return; }
        if (op == Rename) { BeginEdit(); return; }
        if (op == DeleteSquad)
        {
            const std::string id = g_selected;
            Owner()->removeSquad(At(selected));
            Result(FindSquad(id) == MyGUI::ITEM_NONE); return;
        }
        if (op == SquadUp || op == SquadDown)
        {
            if ((op == SquadUp && selected == 0) || (op == SquadDown && selected + 1 == g_squads.size()))
            { Say(L10n::T("squad.edge")); return; }
            const size_t to = op == SquadUp ? selected - 1 : selected + 1;
            Drop(Squads(), selected, Squads(), to, false, false);
            Result(FindSquad(g_selected) == to); return;
        }
        if (g_index[1] == 0) { Say(L10n::T("squad.select_member")); return; }
        const hand member = g_members[g_index[1] - 1].member;
        if (op == MoveMember) { BeginMove(); return; }
        if (op == ExchangeMember)
        {
            g_source = member; g_sourceSquad = g_selected;
            g_transfer = Exchange;
            g_section = 0;
            Say(Join(g_members[g_index[1] - 1].text, L10n::T("squad.destination"))); return;
        }
        if (op == Dismiss)
        {
            if (Owner()->panelDismiss == NULL) { Result(false); return; }
            Result(TransferMember(g_selected, member, std::string(), MyGUI::ITEM_NONE, false, true)); return;
        }
        const size_t from = g_index[1] - 1;
        if ((op == MemberUp && from == 0) || (op == MemberDown && from + 1 == g_members.size()))
        { Say(L10n::T("squad.edge")); return; }
        const size_t to = op == MemberUp ? from - 1 : from + 1;
        Result(TransferMember(g_selected, member, g_selected, to, true, false));
    }
}

namespace SquadAccess
{
    bool ObserveWorldKey(int code, bool shift, bool control, bool alt)
    {
        if (g_loading != 0 || g_open || ::key == NULL || code < 0 || code >= 256) return false;
        const int binding = code | (shift ? InputHandler::SHIFT_MASK : 0) |
            (control ? InputHandler::CTRL_MASK : 0) | (alt ? InputHandler::ALT_MASK : 0);
        // getBoundCommand is unsafe for unbound keys. Read without inserting.
        int lookup = binding;
        const bool fallback = ::key->map.find(binding) == ::key->map.end();
        if (fallback && shift && !control && !alt) lookup = code;
        if (::key->map.find(lookup) == ::key->map.end()) return false;
        const InputHandler::Command* command = ::key->map.find(lookup)->second;
        if (command == NULL || command->gameMode != InputHandler::GLOBAL) return false;
        // Native numeric commands accept SHIFT through their masks, even when
        // controls.cfg only names the plain number. Never dispatch them twice.
        if (command->name.size() == 8 && command->name.compare(0, 7, "select_") == 0 &&
            command->name[7] >= '0' && command->name[7] <= '9')
        {
            g_worldSlot = -1;
            if (!shift || control || alt || !::key->controlEnabled ||
                ::key->gameMode != InputHandler::GLOBAL ||
                (fallback && (command->masks & InputHandler::SHIFT_MASK) == 0)) return false;
            g_worldSelectionPending = 0;
            try
            {
                if (::ou == NULL || ::ou->player == NULL) return true;
                Platoon* platoon = ::ou->player->getCurrentPlatoon();
                ActivePlatoon* active = platoon != NULL ? platoon->getActivePlatoon() : NULL;
                if (active == NULL || active->me != platoon || !active->isPlayer) return true;
                Rows members; ReadMembers(active, members);
                const int slot = command->name[7] - '0';
                if (static_cast<size_t>(slot) >= members.size()) return true;
                g_worldMember = members[slot].id;
                g_worldSquad = platoon->getPlatoonStringID();
                g_worldSlot = slot;
            }
            catch (...) { Log::Write("Squad: modified selection member unavailable."); }
            return true;
        }
        if (fallback) return false;
        if (command->name == "change_squad") g_worldSelectionPending |= 1;
        else if (command->name == "select_all") g_worldSelectionPending |= 2;
        else return false;
        g_worldSlot = -1;
        return true;
    }
    void WorldTick(bool eligible)
    {
        const unsigned pending = g_worldSelectionPending;
        const int slot = g_worldSlot;
        g_worldSelectionPending = 0;
        g_worldSlot = -1;
        if ((pending == 0 && slot < 0) || !eligible || g_loading != 0 || g_open) return;
        try
        {
            if (::ou == NULL || ::ou->player == NULL) return;
            PlayerInterface* player = ::ou->player;
            Platoon* platoon = player->getCurrentPlatoon();
            ActivePlatoon* active = platoon != NULL ? platoon->getActivePlatoon() : NULL;
            if (active == NULL || active->me != platoon || !active->isPlayer)
            {
                if (slot >= 0) return;
                Speech::Say(L10n::T("squad.selection_unavailable"), Speech::Interrupt, "squad-selection");
                return;
            }
            Rows members; ReadMembers(active, members);
            if (slot >= 0)
            {
                // Keep only identities between frames; a reordered squad or
                // regenerated handle must not announce a different character.
                if (platoon->getPlatoonStringID() != g_worldSquad ||
                    static_cast<size_t>(slot) >= members.size() ||
                    members[slot].id != g_worldMember) return;
                const bool selected = player->isObjectSelected(members[slot].member.getCharacter());
                // Read the native set's count without resolving/loading other
                // squads' characters just to announce a number.
                const size_t selectedCount = player->selectedCharacters.size();
                const std::string text = L10n::Format(selected ? "squad.member_selected" :
                    "squad.member_deselected", members[slot].text, Text::Number(selectedCount));
                Log::Write("Squad: modified native selection; slot " + Text::Number(slot + 1) +
                    ", member " + g_worldMember + ", squad " + g_worldSquad + ": " + text);
                Speech::Say(text, Speech::Interrupt, "squad-selection");
                return;
            }
            const std::string name = active->getName();
            std::string text;
            if ((pending & 1) != 0)
                text = L10n::Format("squad.current", name, Text::Number(members.size()));
            size_t selected = 0;
            if ((pending & 2) != 0)
            {
                for (size_t i = 0; i < members.size(); ++i)
                    if (player->isObjectSelected(members[i].member.getCharacter())) ++selected;
                std::string selection;
                if (members.empty()) selection = L10n::Format("squad.selection_empty", name);
                else if (selected == members.size())
                    selection = L10n::Format("squad.selected_all", Text::Number(selected), name);
                else selection = L10n::Format("squad.selected_count", Text::Number(selected),
                    Text::Number(members.size()), name);
                text = Join(text, selection);
            }
            Log::Write("Squad: native selection read; command flags " + Text::Number(pending) +
                ", squad '" + platoon->getPlatoonStringID() + "': " + text);
            Speech::Say(text, Speech::Interrupt, "squad-selection");
        }
        catch (...) { Log::Write("Squad: failed reading native world selection."); }
    }
    bool IsOpen() { return g_open; }
    bool IsEditing() { return g_edit != NULL; }
    void Open(bool embedded, bool returnToTabs)
    {
        try
        {
            if (g_loading != 0 || g_open || ::ou == NULL || ::ou->player == NULL ||
                Cursor::OwnsGameplay() || (embedded ?
                    (Modal::Holder() == NULL || std::string(Modal::Holder()) != "management") :
                    Modal::Holder() != NULL)) return;
            ManagementScreen* screen = Screen(false);
            MyGUI::WidgetManager* manager = MyGUI::WidgetManager::getInstancePtr();
            MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
            if (screen == NULL || manager == NULL || gui == NULL) throw std::runtime_error("native squad screen missing");
            if (!g_wired) { manager->registerUnlinker(&g_unlinker); g_wired = true; }
            if (g_sink == NULL)
            {
                g_sink = gui->createWidgetT("Widget", "PanelEmpty", MyGUI::IntCoord(0, 0, 1, 1),
                    MyGUI::Align::Default, "Main", "wttbSquadKeys");
                g_sink->setNeedMouseFocus(false); g_sink->setNeedKeyFocus(true);
            }
            if (!embedded && !Modal::Enter("squad")) return;
            g_embedded = embedded;
            g_returnToTabs = embedded && returnToTabs;
            g_root = screen->mMainWidget; g_open = true; g_section = 0;
            const size_t tab = screen->tabs->getItemIndex(static_cast<MyGUI::TabItem*>(Widgets::Find(g_root, "SquadsTab")));
            if (tab >= screen->tabs->getItemCount()) throw std::runtime_error("squad tab missing");
            if (!screen->getVisible() || screen->getCurrentTab() != static_cast<int>(tab))
                screen->setVisible(true, static_cast<int>(tab));
            if (Screen() == NULL) throw std::runtime_error("squad window did not become visible");
            Snapshot(); Barrier(); HoldFocus();
            Log::Write("Squad: opened native window, tab " + Text::Number(tab) + ".");
            for (size_t i = 0; i < g_squads.size(); ++i)
            {
                Log::Write("Squad: row " + Text::Number(i) + ", id '" + g_squads[i].id + "': " + g_squads[i].text);
                Rows members; ReadMembers(At(i), members);
                for (size_t j = 0; j < members.size(); ++j)
                    Log::Write("Squad: member " + Text::Number(j) + ", id '" + members[j].id + "': " + members[j].text);
            }
            Announce();
        }
        catch (const std::exception& error) { Failed(error.what()); }
        catch (...) { Failed("unknown exception opening"); }
    }
    void Tick(bool eligible)
    {
        try
        {
            if (g_loading != 0) return;
            if (g_open && (g_root == NULL || Screen() == NULL)) { Close(false, 0, true); return; }
            if (g_open)
            {
                for (int code = 0; code < 256; ++code)
                    if (::key != NULL && ::key->keyboard != NULL &&
                        !::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(code))) g_barrier[code] = false;
                if (g_edit != NULL)
                {
                    MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
                    if (!Foreground() || input == NULL || input->getKeyFocusWidget() != g_edit)
                        g_finishEdit = -1;
                    if (g_finishEdit != 0)
                    {
                        const bool apply = g_finishEdit == 1;
                        FinishEdit(apply); Snapshot();
                        if (Foreground()) Announce();
                    }
                    return;
                }
            }
            if (!Foreground()) { CancelTransfer(); Barrier(); return; }
            if (!eligible || Cursor::OwnsGameplay()) return;
            if (!g_open)
            {
                return;
            }
            if (g_dismissPending)
            {
                // A dismissed/cancelled native box no longer owns the cursor.
                Owner()->dismissChar = NULL;
                g_dismissPending = false;
                Snapshot(); Barrier(); Announce();
            }
            HoldFocus();
        }
        catch (const std::exception& error) { Failed(error.what()); }
        catch (...) { Failed("unknown exception updating"); }
    }
    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open || g_edit != NULL || code < 0 || code >= 256 || g_barrier[code]) return;
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            const Keys::Action menu = !control && !alt ? Keys::Of(code, shift) : Keys::None;
            if (verb == Keys::Squad) { Close(true, code, true); return; }
            if (menu == Keys::Back)
            {
                if (g_transfer != NoTransfer) { CancelTransfer(); Say(L10n::T("squad.cancelled")); Barrier(); }
                else Close(true, code, true);
                return;
            }
            const Rows squads = g_squads, members = g_members;
            Snapshot();
            if (g_destinationMenu)
            {
                const Rows before = g_destinations;
                const std::string focus = RowId(before, g_destinationIndex);
                g_destinations = Destinations();
                g_destinationIndex = FindRow(g_destinations, focus);
                if (g_destinations.empty())
                { CancelTransfer(); Say(L10n::T("squad.no_destination")); return; }
                if (FindSquad(g_sourceSquad) == MyGUI::ITEM_NONE ||
                    MemberIndex(At(FindSquad(g_sourceSquad)), g_source) == MyGUI::ITEM_NONE)
                { CancelTransfer(); Say(L10n::T("squad.changed")); return; }
                if (menu == Keys::Activate)
                {
                    if (!Same(before, g_destinations) || !Same(members, g_members))
                    { Say(L10n::T("squad.changed")); return; }
                    if (g_destinationIndex == 0) { Announce(); return; }
                    const std::string target = g_destinations[g_destinationIndex - 1].id;
                    g_actionReason = NULL;
                    hand transferred;
                    const bool ok = TransferMember(g_sourceSquad, g_source, target, MyGUI::ITEM_NONE, false, false, &transferred);
                    if (ok)
                    {
                        const std::string member = transferred.toString();
                        CancelTransfer(); g_selected = target; g_section = 1;
                        Snapshot(); g_index[0] = FindRow(g_squads, target);
                        g_index[1] = FindRow(g_members, member);
                    }
                    Result(ok, ok); return;
                }
                if (verb == Keys::Describe || menu == Keys::Repeat ||
                    Ring::Move(menu, g_destinationIndex, g_destinations.size())) Announce();
                return;
            }
            if (menu == Keys::Activate && (!Same(squads, g_squads) || !Same(members, g_members)))
            { Say(L10n::T("squad.changed")); return; }
            if (verb == Keys::Describe || menu == Keys::Repeat) { Announce(); return; }
            if (menu == Keys::Activate)
            {
                g_actionReason = NULL;
                if (g_section == 0 && g_index[0] != 0) { g_section = 1; Announce(true); }
                else if (g_section == 1 && g_transfer != NoTransfer)
                {
                    const size_t to = g_index[1] == 0 ? MyGUI::ITEM_NONE : g_index[1] - 1;
                    const bool ok = TransferMember(g_sourceSquad, g_source, g_selected, to, g_transfer == Exchange, false);
                    CancelTransfer(); Result(ok);
                }
                else if (g_section == 1 && g_index[1] != 0) BeginMove();
                else if (g_section == 2 && g_transfer == NoTransfer) Execute();
                else Announce();
                return;
            }
            if (menu == Keys::Increase || menu == Keys::Decrease ||
                menu == Keys::SectionNext || menu == Keys::SectionPrevious)
            {
                const size_t sections = g_transfer == NoTransfer ? 3 : 2;
                const size_t step = menu == Keys::Increase || menu == Keys::SectionNext ? 1 : sections - 1;
                g_section = (g_section + step) % sections;
                Announce(true); return;
            }
            const size_t count = g_section == 0 ? g_squads.size() : g_section == 1 ? g_members.size() : OperationCount;
            if (Ring::Move(menu, g_index[g_section], count))
            {
                if (g_section == 0 && g_index[0] != 0)
                {
                    const std::string selected = g_squads[g_index[0] - 1].id;
                    if (selected != g_selected) { g_selected = selected; g_index[1] = 0; g_members.clear(); }
                    Snapshot();
                }
                Announce();
            }
        }
        catch (const std::exception& error) { Failed(error.what()); }
        catch (...) { Failed("unknown exception handling key"); }
    }
    bool AllowDismiss(SquadManagementScreen* screen, int result)
    {
        try
        {
            if (screen != g_dismissOwner || g_dismissOwner == NULL) return true;
            g_dismissOwner = NULL;
            if (result != 2) return true;
            Character* character = g_dismiss.getCharacter();
            const bool allowed = g_dismissPending && g_loading == 0 && g_open && screen == Owner() && character != NULL &&
                screen->dismissChar == character && character->getPlatoon() != NULL &&
                character->getPlatoon()->isPlayer && screen->factionSize > 1;
            Log::Write("Squad: dismissal confirmation identity valid " + Text::Number(allowed ? 1 : 0) + ".");
            if (!allowed) screen->dismissChar = NULL;
            return allowed;
        }
        catch (...) { if (screen != NULL) screen->dismissChar = NULL; return false; }
    }
    void Reset() { g_worldSelectionPending = 0; g_worldSlot = -1; Close(false, 0, false); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
