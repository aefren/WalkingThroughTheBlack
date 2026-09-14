// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "MapAccess.h"
#include "Config.h"
#include "Cursor.h"
#include "Game.h"
#include "GameplayInput.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Panels.h"
#include "ResearchAccess.h"
#include "Ring.h"
#include "Speech.h"
#include "SquadAccess.h"
#include "Text.h"
#include "Widgets.h"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace
{
    enum Page { Map, FactionPage, ResearchPage, Craft, Squads, Messages, AI, Unknown };
    enum Kind { Plain, Relation, FactionName, Check, Choice, Button };
    struct Row
    {
        std::string id, key, text, description, value;
        Kind kind;
        int top;
        bool enabled, checked;
        Row() : kind(Plain), top(0), enabled(true), checked(false) {}
    };
    typedef std::vector<Row> Rows;
    Rows g_rows[3];
    size_t g_index[3] = {0, 0, 0}, g_section = 0;
    size_t g_tab = MyGUI::ITEM_NONE, g_choice = 0;
    Page g_page = Map;
    bool g_open = false, g_content = false, g_direct = false, g_wired = false;
    unsigned g_loading = 0;
    bool g_barrier[256] = {false};
    MyGUI::Widget* g_root = NULL;
    MyGUI::Widget* g_sink = NULL;
    MyGUI::EditBox* g_edit = NULL;
    int g_finishEdit = 0;
    std::string g_editBefore, g_editFaction, g_choiceId;
    std::vector<std::string> g_choices;
    std::vector<int> g_choiceValues;
    int g_choiceBefore = 0;
    std::set<MyGUI::Widget*> g_editWired;
    MyGUI::EventPair<MyGUI::EventHandle_WidgetVoid, MyGUI::EventHandle_EditPtr> g_changed, g_accept;
    MyGUI::EventHandle_WidgetWidget g_lostFocus, g_setFocus;

    void ClearDelegates()
    {
        g_changed.m_event.clear(); g_changed.m_eventObsolete.clear();
        g_accept.m_event.clear(); g_accept.m_eventObsolete.clear();
        g_lostFocus.clear(); g_setFocus.clear();
    }
    class Unlinker : public MyGUI::IUnlinkWidget
    {
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            if (widget == g_root) g_root = NULL;
            if (widget == g_sink) g_sink = NULL;
            if (widget == g_edit) { g_edit = NULL; g_finishEdit = 0; ClearDelegates(); }
            g_editWired.erase(widget);
        }
    } g_unlinker;

    bool Foreground()
    {
        DWORD process = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &process);
        return process == GetCurrentProcessId();
    }
    bool Under(MyGUI::Widget* widget, MyGUI::Widget* root)
    {
        if (root == NULL) return false;
        for (; widget != NULL; widget = widget->getParent()) if (widget == root) return true;
        return false;
    }
    ManagementScreen* Screen(bool visible = true)
    {
        ManagementScreen* screen = ManagementScreen::getSingleton();
        if (screen == NULL || screen->mMainWidget == NULL || screen->tabs == NULL ||
            (g_open && screen->mMainWidget != g_root) || !Under(screen->tabs, screen->mMainWidget)) return NULL;
        if (visible && (!screen->getVisible() || !screen->mMainWidget->getInheritedVisible() ||
            screen->getCurrentTab() < 0 || static_cast<size_t>(screen->getCurrentTab()) >= screen->tabs->getItemCount())) return NULL;
        return screen;
    }
    MyGUI::TabItem* Tab(ManagementScreen* screen, size_t index)
    {
        if (index >= screen->tabs->getItemCount()) throw std::runtime_error("management tab disappeared");
        return screen->tabs->getItemAt(index);
    }
    Page Identify(ManagementScreen* screen, size_t index)
    {
        MyGUI::TabItem* tab = Tab(screen, index);
        const char* names[] = {"MapTab", "FactionTab", "ResearchTab", "CraftTab", "SquadsTab", "MessagesTab"};
        for (int i = 0; i < 6; ++i)
            if (Widgets::Find(screen->mMainWidget, names[i]) == tab) return static_cast<Page>(i);
        if (Under(Widgets::Find(screen->mMainWidget, "AIOptions"), tab) &&
            Under(Widgets::Find(screen->mMainWidget, "AIToolTip"), tab)) return AI;
        return Unknown;
    }
    size_t FindTab(ManagementScreen* screen, Page page)
    {
        for (size_t i = 0; i < screen->tabs->getItemCount(); ++i)
            if (Identify(screen, i) == page) return i;
        throw std::runtime_error("management requested tab missing");
    }
    bool Supported() { return g_page == FactionPage || g_page == AI || g_page == ResearchPage || g_page == Squads; }
    void Say(const std::string& text) { Speech::Say(text, Speech::Interrupt, "management"); }
    std::string Join(const std::string& a, const std::string& b)
    { return a.empty() ? b : b.empty() ? a : L10n::Format("management.join", a, b); }
    void Barrier()
    {
        for (int i = 0; i < 256; ++i) g_barrier[i] = ::key != NULL && ::key->keyboard != NULL &&
            ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i));
    }
    void HoldFocus()
    {
        if (g_sink == NULL || g_edit != NULL || Cursor::OwnsGameplay() || !Foreground()) return;
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input == NULL) return;
        g_sink->setVisible(true); input->setKeyFocusWidget(g_sink);
        GameplayInput::Hold(GameplayInput::List);
    }
    void ClearRows()
    {
        for (size_t i = 0; i < 3; ++i) { g_rows[i].clear(); g_index[i] = 0; }
        g_section = 0; g_choiceId.clear(); g_choices.clear(); g_choiceValues.clear(); g_choice = 0;
    }
    std::string FactionId()
    {
        if (::ou == NULL || ::ou->player == NULL || ::ou->player->getFaction() == NULL ||
            ::ou->player->getFaction()->data == NULL) return std::string();
        return ::ou->player->getFaction()->data->stringID;
    }
    void RestoreEditEvents(MyGUI::EditBox* edit)
    {
        edit->eventEditTextChange = g_changed; edit->eventEditSelectAccept = g_accept;
        edit->eventKeyLostFocus = g_lostFocus; edit->eventKeySetFocus = g_setFocus;
        g_edit = NULL; g_finishEdit = 0;
    }
    void FinishEdit(bool apply)
    {
        if (g_edit == NULL) return;
        MyGUI::EditBox* edit = g_edit;
        const std::string submitted = Widgets::Caption(edit);
        ManagementScreen* screen = Screen();
        const bool same = screen != NULL && screen->getCurrentTab() == static_cast<int>(g_tab) && g_page == FactionPage &&
            screen->factionScreen != NULL && screen->factionScreen->nameText == edit &&
            FactionId() == g_editFaction && ::ou->player->factionName == g_editBefore;
        apply = apply && same && !Text::Clean(submitted).empty();
        if (!apply) edit->setCaption(same ? g_editBefore :
            (::ou != NULL && ::ou->player != NULL ? ::ou->player->factionName : g_editBefore));
        // Native loseFocus also commits and re-enables gameplay. Move focus
        // while all four native event owners are still borrowed.
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input != NULL && input->getKeyFocusWidget() == edit) input->resetKeyFocusWidget(edit);
        RestoreEditEvents(edit);
        if (apply) screen->factionScreen->notifyEditTextChange(edit);
        GameplayInput::Hold(GameplayInput::List);
        Barrier(); HoldFocus();
        Log::Write("Management: faction name submitted '" + submitted + "', apply " + Text::Number(apply ? 1 : 0) + ".");
        if (Foreground() && !Cursor::OwnsGameplay())
            Say(apply && ::ou != NULL && ::ou->player != NULL ?
                L10n::Format("management.name_result", ::ou->player->factionName) : L10n::T("management.cancelled"));
        g_editBefore.clear(); g_editFaction.clear();
    }
    void Close(bool native, int code, bool announce)
    {
        if (!g_open) return;
        ManagementScreen* screen = NULL;
        try { screen = Screen(false); } catch (...) { Log::Write("Management: close lost native root."); }
        ResearchAccess::Reset(); SquadAccess::Reset();
        try { FinishEdit(false); }
        catch (...)
        {
            Log::Write("Management: edit cleanup failed; restoring native events.");
            if (g_edit != NULL)
            {
                try
                {
                    MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
                    if (input != NULL && input->getKeyFocusWidget() == g_edit) input->resetKeyFocusWidget(g_edit);
                }
                catch (...) { Log::Write("Management: could not reset edit focus."); }
                RestoreEditEvents(g_edit);
            }
        }
        g_open = false; g_content = false; g_root = NULL; ClearRows();
        try
        {
            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            if (input != NULL && g_sink != NULL && input->getKeyFocusWidget() == g_sink) input->resetKeyFocusWidget(g_sink);
            if (g_sink != NULL) g_sink->setVisible(false);
            if (native && screen != NULL) screen->setVisible(false, screen->getCurrentTab());
        }
        catch (...) { Log::Write("Management: native close failed."); }
        Modal::Leave(code);
        Log::Write("Management: closed; native " + Text::Number(native ? 1 : 0) + ".");
        if (announce) Say(L10n::T("management.closed"));
    }
    void Failed(const char* reason)
    {
        Log::Write(std::string("Management: failure: ") + reason);
        Close(true, 0, false); Say(L10n::T("management.unavailable"));
    }
    bool Earlier(const Row& a, const Row& b) { return a.top != b.top ? a.top < b.top : a.id < b.id; }
    std::string FocusId(size_t section)
    { return g_index[section] == 0 || g_index[section] > g_rows[section].size() ? std::string() : g_rows[section][g_index[section] - 1].id; }
    void Replace(size_t section, Rows& rows)
    {
        const std::string id = FocusId(section);
        std::sort(rows.begin(), rows.end(), Earlier);
        std::set<std::string> ids;
        for (size_t i = 0; i < rows.size(); ++i)
            if (!ids.insert(rows[i].id).second) throw std::runtime_error("ambiguous management row identity");
        g_rows[section].swap(rows); g_index[section] = 0;
        for (size_t i = 0; i < g_rows[section].size(); ++i)
            if (g_rows[section][i].id == id) { g_index[section] = i + 1; break; }
    }
    void Reveal(MyGUI::Widget* widget)
    {
        for (MyGUI::Widget* at = widget; at != NULL && at != g_root; at = at->getParent())
        {
            if (at->getTypeName() != "ScrollView") continue;
            MyGUI::ScrollView* scroll = static_cast<MyGUI::ScrollView*>(at);
            MyGUI::IntPoint offset = scroll->getViewOffset();
            const MyGUI::IntCoord view = scroll->getViewCoord();
            const int top = widget->getAbsoluteTop() - scroll->getAbsoluteTop() - view.top;
            const int bottom = top + widget->getHeight();
            if (top < 0) offset.top -= top;
            else if (bottom > view.height) offset.top -= bottom - view.height;
            scroll->setViewOffset(offset);
        }
    }
    std::string Description(DataPanelLine* line)
    {
        std::string text = Panels::Description(line->w1);
        if (text.empty()) text = Panels::Description(line->w2);
        for (int i = 0; text.empty() && i < line->getNumWidgets(); ++i) text = Panels::Description(line->getWidget(i));
        return text;
    }
    Row ReadLine(DataPanelLine* line, MyGUI::Widget* parent, MyGUI::Widget*& widget)
    {
        Row row; row.key = line->keyValue; row.id = row.key;
        row.description = Description(line);
        row.text = Join(Widgets::Caption(line->w1), Widgets::Caption(line->w2));
        widget = line->w1 != NULL ? line->w1 : line->w2;
        if (line->getType() == DataPanelLine::DPL_CHECK)
        {
            DataPanelLine_CheckBox* check = static_cast<DataPanelLine_CheckBox*>(line);
            widget = check->button; row.kind = Check;
            row.text = Widgets::Caption(check->text);
            if (check->button == NULL || check->valuePtr == NULL) throw std::runtime_error("AI checkbox missing");
            row.checked = check->button->getStateSelected();
            row.value = L10n::T(row.checked ? "state.checked" : "state.unchecked");
            if (row.description.empty()) row.description = Panels::Description(widget);
        }
        else if (line->getType() == DataPanelLine::DPL_DROPBOX)
        {
            DataPanelLine_DropBox* choice = static_cast<DataPanelLine_DropBox*>(line);
            widget = choice->listBox; row.kind = Choice;
            row.text = Widgets::Caption(line->w1);
            if (widget == NULL || choice->valPtr == NULL) throw std::runtime_error("AI choice missing");
            row.value = Widgets::Caption(choice->listBox);
            if (row.description.empty()) row.description = Panels::Description(widget);
        }
        else if (line->getType() == DataPanelLine::DPL_BUTTON)
        {
            DataPanelLine_Button* button = static_cast<DataPanelLine_Button*>(line);
            widget = button->button; row.kind = Button;
            row.text = Widgets::Caption(widget); row.id += "|" + button->userData.toString();
        }
        else if (line->getType() == DataPanelLine::DPL_TEXT)
        {
            widget = static_cast<DataPanelLine_Text*>(line)->editBox;
            row.text = Widgets::Caption(widget);
        }
        else if (line->getType() == DataPanelLine::DPL_PROGRESS)
        {
            DataPanelLine_Progress* progress = static_cast<DataPanelLine_Progress*>(line);
            widget = progress->textBox;
            row.text = Join(Widgets::Caption(progress->textBox), Widgets::Caption(progress->progressText));
        }
        if (row.text.empty()) row.text = line->s1;
        if (widget == NULL && line->getNumWidgets() != 0) widget = line->getWidget(0);
        if (widget == NULL || !Under(widget, parent)) throw std::runtime_error("management row belongs to another panel");
        row.top = widget->getAbsoluteTop(); row.enabled = widget->getInheritedEnabled();
        row.id = Text::Number(static_cast<size_t>(row.kind)) + ":" + row.id;
        return row;
    }
    DatapanelGUI* Panel(ManagementScreen* screen)
    {
        if (g_page == AI) return screen->aiScreen;
        return screen->factionScreen != NULL ? screen->factionScreen->infoPanel : NULL;
    }
    MyGUI::Widget* PanelRoot(ManagementScreen* screen)
    { return Widgets::Find(screen->mMainWidget, g_page == AI ? "AIOptions" : "FactionInfoPanel"); }
    DataPanelLine* FindLine(ManagementScreen* screen, const Row& row, MyGUI::Widget*& widget)
    {
        DatapanelGUI* panel = Panel(screen);
        if (panel == NULL) return NULL;
        const int category = panel->getCurrentCategory();
        for (int i = 0; i < panel->getNumLines(category); ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL || line->keyValue != row.key) continue;
            Row current = ReadLine(line, PanelRoot(screen), widget);
            if (current.id == row.id) return line;
        }
        widget = NULL; return NULL;
    }
    void Snapshot(ManagementScreen* screen)
    {
        if (g_page != AI && g_page != FactionPage) return;
        if (g_page == FactionPage)
        {
            FactionsScreen* faction = screen->factionScreen;
            if (faction == NULL || !Under(faction->mainWidget, Tab(screen, g_tab)) || faction->nameText == NULL)
                throw std::runtime_error("native faction screen missing");
            // refresh() set the native timer to zero on tab entry. Let update()
            // materialize the list, including a legitimately empty list.
            faction->update();
            screen = Screen();
            if (screen == NULL || screen->factionScreen != faction) throw std::runtime_error("faction replaced during update");
            Rows relations;
            for (std::map<Faction*, FactionsScreen::FactionRelationsLine*, std::less<Faction*>,
                Ogre::STLAllocator<std::pair<Faction* const, FactionsScreen::FactionRelationsLine*>, Ogre::GeneralAllocPolicy> >::const_iterator
                it = faction->lines.begin(); it != faction->lines.end(); ++it)
            {
                FactionsScreen::FactionRelationsLine* line = it->second;
                if (line == NULL || line->faction == NULL || line->faction->data == NULL ||
                    !Under(line->mMainWidget, faction->scrollList) || !line->mMainWidget->getInheritedVisible()) continue;
                Row row; row.kind = Relation; row.id = line->faction->data->stringID;
                row.text = Join(Widgets::CaptionBySuffix(line->mMainWidget, "FactionName"),
                    Widgets::Caption(line->valueText));
                row.top = line->mMainWidget->getAbsoluteTop(); relations.push_back(row);
            }
            Replace(0, relations);
            Rows name; Row row; row.id = FactionId(); row.kind = FactionName;
            row.text = Widgets::Caption(faction->nameText); row.enabled = faction->nameText->getInheritedEnabled();
            name.push_back(row); Replace(1, name);
        }
        else screen->refreshAI();
        screen = Screen();
        if (screen == NULL) throw std::runtime_error("management panel replaced during refresh");
        DatapanelGUI* panel = Panel(screen);
        if (panel == NULL) throw std::runtime_error("native management datapanel missing");
        Rows rows;
        const int category = panel->getCurrentCategory();
        for (int i = 0; i < panel->getNumLines(category); ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL) continue;
            MyGUI::Widget* widget = NULL;
            Row row = ReadLine(line, PanelRoot(screen), widget);
            if (widget->getInheritedVisible() && !Text::Clean(row.text).empty()) rows.push_back(row);
        }
        Replace(g_page == AI ? 0 : 2, rows);
    }
    std::string SectionName()
    {
        const char* sections[] = {"management.relations", "management.faction_name", "management.information"};
        return L10n::T(g_page == AI ? "management.ai" : sections[g_section]);
    }
    void Announce()
    {
        ManagementScreen* screen = Screen();
        if (screen == NULL) throw std::runtime_error("management window unavailable for speech");
        std::string text;
        if (!g_content)
        {
            text = L10n::Format("management.tab", screen->tabs->getItemNameAt(g_tab).asUTF8(),
                Text::Number(g_tab + 1), Text::Number(screen->tabs->getItemCount()));
            text = Join(text, L10n::T(Supported() ? "management.enter" : "management.not_adapted"));
            text = Join(text, L10n::Format("management.tabs_guide", Config::KeyDecrease(),
                Config::KeyIncrease(), Config::KeyActivate()));
            text = Join(text, L10n::Format("management.close_guide", Config::KeyBack(), Config::KeyMap()));
        }
        else if (!g_choiceId.empty())
        {
            text = L10n::Format("management.choice", g_choices.at(g_choice), Text::Number(g_choice + 1), Text::Number(g_choices.size()));
            text = Join(text, L10n::Format("management.choice_guide", Config::KeyActivate(), Config::KeyBack()));
        }
        else if (g_index[g_section] != 0 && g_index[g_section] <= g_rows[g_section].size())
        {
            const Row& row = g_rows[g_section][g_index[g_section] - 1];
            text = Join(row.text, row.value);
            if (row.kind == Button) text = Join(text, L10n::T("role.button"));
            if (!row.enabled) text = Join(text, L10n::T("management.disabled"));
            MyGUI::Widget* widget = NULL;
            if (row.kind == FactionName) widget = screen->factionScreen->nameText;
            else if (row.kind == Relation)
            {
                FactionsScreen* faction = screen->factionScreen;
                for (std::map<Faction*, FactionsScreen::FactionRelationsLine*, std::less<Faction*>,
                    Ogre::STLAllocator<std::pair<Faction* const, FactionsScreen::FactionRelationsLine*>, Ogre::GeneralAllocPolicy> >::const_iterator
                    it = faction->lines.begin(); it != faction->lines.end(); ++it)
                    if (it->second != NULL && it->first != NULL && it->first->data != NULL && it->first->data->stringID == row.id)
                    { widget = it->second->mMainWidget; break; }
            }
            else FindLine(screen, row, widget);
            if (widget != NULL) Reveal(widget);
        }
        else
        {
            text = Join(SectionName(), L10n::Format("management.rows", Text::Number(g_rows[g_section].size())));
            if (g_page == AI) text = Join(text, L10n::T("management.ai_scope"));
            text = Join(text, L10n::Format("management.content_guide", Config::KeyNext(),
                Config::KeyActivate(), Config::KeyDescribe()));
            text = Join(text, L10n::Format("management.back_guide", Config::KeyBack()));
            if (g_page == FactionPage) text = Join(text, L10n::Format("management.sections_guide", Config::KeyDecrease(), Config::KeyIncrease()));
        }
        Log::Write("Management: tab " + Text::Number(g_tab) + ", content " + Text::Number(g_content ? 1 : 0) +
            ", section " + Text::Number(g_section) + ", row " + Text::Number(g_index[g_section]) + ": " + text);
        Say(text);
    }
    void SelectTab(size_t index)
    {
        ManagementScreen* screen = Screen(false);
        if (screen == NULL) throw std::runtime_error("management root missing");
        ResearchAccess::Reset(); SquadAccess::Reset();
        FinishEdit(false); ClearRows(); g_content = false;
        g_tab = index; g_page = Identify(screen, index);
        screen->setVisible(true, static_cast<int>(index));
        screen = Screen();
        if (screen == NULL || screen->getCurrentTab() != static_cast<int>(index) || !Tab(screen, index)->getInheritedVisible())
            throw std::runtime_error("native management tab did not open");
        Log::Write("Management: native window visible, selected tab " + Text::Number(index) + ".");
        Barrier(); HoldFocus();
    }
    void Enter()
    {
        if (!Supported()) { Announce(); return; }
        if (g_page == ResearchPage) ResearchAccess::Open(true, !g_direct);
        else if (g_page == Squads) SquadAccess::Open(true, !g_direct);
        else
        {
            Snapshot(Screen()); g_content = true; Barrier(); Announce();
            for (size_t s = 0; s < 3; ++s)
                for (size_t i = 0; i < g_rows[s].size(); ++i)
                    Log::Write("Management: native row '" + g_rows[s][i].id + "', y " + Text::Signed(g_rows[s][i].top) +
                        ", section " + Text::Number(s) + ": " + Join(g_rows[s][i].text, g_rows[s][i].value));
            return;
        }
        g_content = ResearchAccess::IsOpen() || SquadAccess::IsOpen();
        Barrier();
    }
    void Start(Page page, bool direct)
    {
        if (g_open || g_loading != 0 || ::ou == NULL || ::ou->player == NULL ||
            Cursor::OwnsGameplay() || Modal::Holder() != NULL || !Foreground()) return;
        ManagementScreen* screen = Screen(false);
        MyGUI::WidgetManager* manager = MyGUI::WidgetManager::getInstancePtr();
        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (screen == NULL || manager == NULL || gui == NULL) throw std::runtime_error("native management screen missing");
        const size_t tab = FindTab(screen, page);
        if (!g_wired) { manager->registerUnlinker(&g_unlinker); g_wired = true; }
        if (g_sink == NULL)
        {
            g_sink = gui->createWidgetT("Widget", "PanelEmpty", MyGUI::IntCoord(0, 0, 1, 1),
                MyGUI::Align::Default, "Main", "wttbManagementKeys");
            g_sink->setNeedMouseFocus(false); g_sink->setNeedKeyFocus(true);
        }
        if (!Modal::Enter("management")) return;
        g_root = screen->mMainWidget; g_open = true; g_direct = direct;
        SelectTab(tab);
        if (direct) Enter(); else Announce();
    }
    void OnEditKey(MyGUI::Widget* widget, MyGUI::KeyCode code, MyGUI::Char)
    {
        if (widget != g_edit || !Foreground() || code.getValue() < 0 || code.getValue() >= 256 || g_barrier[code.getValue()]) return;
        if (code == MyGUI::KeyCode::Return || code == MyGUI::KeyCode::NumpadEnter) g_finishEdit = 1;
        else if (code == MyGUI::KeyCode::Escape) g_finishEdit = -1;
    }
    void BeginEdit(ManagementScreen* screen)
    {
        g_edit = screen->factionScreen->nameText;
        if (g_edit == NULL || !g_edit->getInheritedEnabled()) throw std::runtime_error("faction name editor missing");
        g_editBefore = Widgets::Caption(g_edit); g_editFaction = FactionId();
        g_changed = g_edit->eventEditTextChange; g_accept = g_edit->eventEditSelectAccept;
        g_lostFocus = g_edit->eventKeyLostFocus; g_setFocus = g_edit->eventKeySetFocus;
        if (g_editWired.insert(g_edit).second) g_edit->eventKeyButtonPressed += MyGUI::newDelegate(OnEditKey);
        Barrier(); MyGUI::InputManager::getInstance().setKeyFocusWidget(g_edit);
        g_edit->setTextSelection(0, g_edit->getTextLength());
        Say(L10n::Format("management.editing", g_editBefore));
    }
    void Execute(const Row& before)
    {
        ManagementScreen* screen = Screen();
        if (screen == NULL) throw std::runtime_error("management action lost screen");
        Snapshot(screen);
        screen = Screen();
        if (screen == NULL) throw std::runtime_error("management action lost refreshed screen");
        if (FocusId(g_section) != before.id || g_index[g_section] == 0)
        { Say(L10n::T("management.changed")); return; }
        const Row current = g_rows[g_section][g_index[g_section] - 1];
        if (!current.enabled) { Say(L10n::T("management.disabled")); return; }
        if (current.text != before.text || current.value != before.value)
        { Say(L10n::T("management.changed")); return; }
        if (current.kind == FactionName) { BeginEdit(screen); return; }
        MyGUI::Widget* widget = NULL;
        DataPanelLine* line = FindLine(screen, current, widget);
        if (line == NULL || widget == NULL) { Announce(); return; }
        Barrier();
        if (current.kind == Choice)
        {
            MyGUI::ComboBox* box = static_cast<DataPanelLine_DropBox*>(line)->listBox;
            g_choices.clear(); g_choiceValues.clear();
            g_choiceBefore = *static_cast<DataPanelLine_DropBox*>(line)->valPtr;
            for (size_t i = 0; i < box->getItemCount(); ++i)
            {
                int* value = box->getItemDataAt<int>(i, false);
                if (value == NULL) throw std::runtime_error("formation option missing native identity");
                g_choices.push_back(box->getItemNameAt(i).asUTF8()); g_choiceValues.push_back(*value);
            }
            if (g_choices.empty()) { Say(L10n::T("management.empty_choice")); return; }
            g_choice = box->getIndexSelected() < g_choices.size() ? box->getIndexSelected() : 0;
            g_choiceId = current.id; Reveal(widget); Announce(); return;
        }
        if (current.kind == Check)
            static_cast<DataPanelLine_CheckBox*>(line)->notifyToggleCheck(widget);
        else if (current.kind == Button)
        {
            DataPanelLine_Button* button = static_cast<DataPanelLine_Button*>(line);
            if (button->userData.getPlatoon() == NULL) { Say(L10n::T("management.changed")); return; }
            button->pressCallback(widget);
        }
        else { Announce(); return; }
        screen = Screen();
        if (screen == NULL) return;
        Snapshot(screen); HoldFocus();
        if (Cursor::OwnsGameplay()) return;
        if (current.kind == Button) Say(L10n::T("management.contract_requested"));
        else if (FocusId(g_section) == current.id &&
            g_rows[g_section][g_index[g_section] - 1].checked != current.checked) Announce();
        else Say(L10n::T("management.rejected"));
    }
    void ApplyChoice()
    {
        ManagementScreen* screen = Screen();
        if (screen == NULL) throw std::runtime_error("formation screen missing");
        Snapshot(screen);
        screen = Screen();
        if (screen == NULL) throw std::runtime_error("formation refreshed screen missing");
        if (FocusId(g_section) != g_choiceId || g_index[g_section] == 0) { g_choiceId.clear(); Say(L10n::T("management.changed")); return; }
        const Row row = g_rows[g_section][g_index[g_section] - 1];
        MyGUI::Widget* widget = NULL;
        DataPanelLine* line = FindLine(screen, row, widget);
        if (line == NULL || row.kind != Choice || !row.enabled) throw std::runtime_error("formation control changed");
        DataPanelLine_DropBox* drop = static_cast<DataPanelLine_DropBox*>(line);
        MyGUI::ComboBox* box = drop->listBox;
        bool same = box->getItemCount() == g_choices.size() && *drop->valPtr == g_choiceBefore;
        for (size_t i = 0; same && i < g_choices.size(); ++i)
        {
            int* value = box->getItemDataAt<int>(i, false);
            same = value != NULL && *value == g_choiceValues[i] && box->getItemNameAt(i).asUTF8() == g_choices[i];
        }
        if (!same || g_choice >= box->getItemCount()) { g_choiceId.clear(); Say(L10n::T("management.changed")); return; }
        int* value = box->getItemDataAt<int>(g_choice, false);
        if (value == NULL) throw std::runtime_error("formation option has no native value");
        const int wanted = *value;
        const std::string id = g_choiceId;
        box->setIndexSelected(g_choice); drop->selectionChange(box, g_choice);
        g_choiceId.clear(); g_choices.clear(); Barrier();
        screen = Screen();
        if (screen == NULL) return;
        Snapshot(screen); HoldFocus();
        line = FindLine(screen, row, widget);
        const bool accepted = line != NULL && line->getType() == DataPanelLine::DPL_DROPBOX &&
            static_cast<DataPanelLine_DropBox*>(line)->valPtr != NULL &&
            *static_cast<DataPanelLine_DropBox*>(line)->valPtr == wanted;
        Log::Write("Management: formation '" + id + "', value " + Text::Signed(wanted) + ", confirmed " + Text::Number(accepted ? 1 : 0) + ".");
        if (!Cursor::OwnsGameplay()) { if (accepted) Announce(); else Say(L10n::T("management.rejected")); }
    }
    void ChildReturned(int code)
    {
        if (!g_content || (g_page != ResearchPage && g_page != Squads) || ResearchAccess::IsOpen() || SquadAccess::IsOpen()) return;
        if (g_direct) Close(true, code, true);
        else { g_content = false; Barrier(); HoldFocus(); Announce(); }
    }
}

namespace MapAccess
{
    bool IsOpen() { return g_open; }
    bool IsEditing() { return g_edit != NULL || SquadAccess::IsEditing(); }
    void Open() { try { Start(Map, false); } catch (const std::exception& e) { Failed(e.what()); } catch (...) { Failed("opening map"); } }
    void OpenResearch() { try { Start(ResearchPage, true); } catch (const std::exception& e) { Failed(e.what()); } catch (...) { Failed("opening research"); } }
    void OpenSquads() { try { Start(Squads, true); } catch (const std::exception& e) { Failed(e.what()); } catch (...) { Failed("opening squads"); } }
    void Tick(bool eligible)
    {
        try
        {
            if (!g_open || g_loading != 0) return;
            ManagementScreen* screen = Screen();
            if (screen == NULL) { Close(false, 0, false); return; }
            for (int i = 0; i < 256; ++i)
                if (::key != NULL && ::key->keyboard != NULL && !::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i))) g_barrier[i] = false;
            if (g_edit != NULL)
            {
                MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
                if (!Foreground() || input == NULL || input->getKeyFocusWidget() != g_edit ||
                    screen->getCurrentTab() != static_cast<int>(g_tab)) g_finishEdit = -1;
                if (g_finishEdit != 0) FinishEdit(g_finishEdit == 1);
                return;
            }
            if (!Foreground()) { g_choiceId.clear(); g_choices.clear(); Barrier(); return; }
            if (!eligible || Cursor::OwnsGameplay()) return;
            if (screen->getCurrentTab() != static_cast<int>(g_tab))
            {
                ResearchAccess::Reset(); SquadAccess::Reset(); ClearRows();
                g_tab = static_cast<size_t>(screen->getCurrentTab()); g_page = Identify(screen, g_tab);
                g_content = false; g_direct = false; Barrier(); HoldFocus(); Announce(); return;
            }
            ChildReturned(0);
            if (g_open && !ResearchAccess::IsOpen() && !SquadAccess::IsOpen()) HoldFocus();
        }
        catch (const std::exception& e) { Failed(e.what()); }
        catch (...) { Failed("updating management"); }
    }
    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open || g_loading != 0 || g_edit != NULL || SquadAccess::IsEditing() || !Foreground() ||
                Cursor::OwnsGameplay() || code < 0 || code >= 256 || g_barrier[code]) return;
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            const Keys::Action menu = !control && !alt ? Keys::Of(code, shift) : Keys::None;
            if (verb == Keys::Map) { Close(true, code, true); return; }
            ManagementScreen* screen = Screen();
            if (screen == NULL || screen->getCurrentTab() != static_cast<int>(g_tab)) return;
            if (ResearchAccess::IsOpen()) { ResearchAccess::HandleKey(code, shift, control, alt); ChildReturned(code); return; }
            if (SquadAccess::IsOpen()) { SquadAccess::HandleKey(code, shift, control, alt); ChildReturned(code); return; }
            if (!g_content)
            {
                if (menu == Keys::Back) { Close(true, code, true); return; }
                if (verb == Keys::Research || verb == Keys::Squad)
                { SelectTab(FindTab(screen, verb == Keys::Research ? ResearchPage : Squads)); Enter(); return; }
                if (menu == Keys::Activate) { Enter(); return; }
                if (menu == Keys::Increase || menu == Keys::Decrease || menu == Keys::SectionNext || menu == Keys::SectionPrevious)
                {
                    const size_t count = screen->tabs->getItemCount();
                    const size_t step = menu == Keys::Increase || menu == Keys::SectionNext ? 1 : count - 1;
                    SelectTab((g_tab + step) % count); Announce(); return;
                }
                if (menu == Keys::Repeat || verb == Keys::Describe) Announce();
                return;
            }
            if (menu == Keys::Back)
            {
                if (!g_choiceId.empty()) { g_choiceId.clear(); g_choices.clear(); }
                else g_content = false;
                Barrier(); Announce(); return;
            }
            if (!g_choiceId.empty())
            {
                if (menu == Keys::Activate) { ApplyChoice(); return; }
                if (menu == Keys::Next) g_choice = (g_choice + 1) % g_choices.size();
                else if (menu == Keys::Previous) g_choice = (g_choice + g_choices.size() - 1) % g_choices.size();
                else if (menu == Keys::First) g_choice = 0;
                else if (menu == Keys::Last) g_choice = g_choices.size() - 1;
                if (menu != Keys::None || verb == Keys::Describe) Announce();
                return;
            }
            if (menu == Keys::Activate && g_index[g_section] != 0)
            { const Row row = g_rows[g_section].at(g_index[g_section] - 1); Execute(row); return; }
            Snapshot(screen);
            if (verb == Keys::Describe && g_index[g_section] != 0)
            {
                const std::string description = g_rows[g_section][g_index[g_section] - 1].description;
                Say(description.empty() ? L10n::T("management.no_description") : description); return;
            }
            if (g_page == FactionPage && (menu == Keys::Increase || menu == Keys::Decrease || menu == Keys::SectionNext || menu == Keys::SectionPrevious))
            { g_section = (g_section + (menu == Keys::Increase || menu == Keys::SectionNext ? 1 : 2)) % 3; Announce(); return; }
            if (Ring::Move(menu, g_index[g_section], g_rows[g_section].size()) || menu == Keys::Repeat || menu == Keys::Activate || verb == Keys::Describe) Announce();
        }
        catch (const std::exception& e) { Failed(e.what()); }
        catch (...) { Failed("management key"); }
    }
    void Reset() { Close(false, 0, false); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
