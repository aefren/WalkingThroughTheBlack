// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Cursor.h"
#include "Config.h"
#include "Game.h"
#include "GameplayInput.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Notices.h"
#include "Options.h"
#include "SaveLoad.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cctype>
#include <algorithm>
#include <list>
#include <set>
#include <string>
#include <vector>

namespace
{
    const char* const kCatcherName = "WalkingThroughTheBlack_Keys";

    // Is Kenshi the window the player is actually looking at?
    //
    // MyGUI repeats a held key from its own frame handler, and it stops only
    // when the matching release arrives. Alt+Tab never delivers that release --
    // the game is in the background by then -- so MyGUI goes on pressing Tab
    // forever, and since Tab moves the cursor, the mod reads out the whole
    // screen to somebody who is now in another program.
    //
    // Two guards, because either one alone leaves a hole: this one stops us
    // acting on anything while Kenshi is not in front, and the frame handler
    // clears MyGUI's stuck key so the burst does not arrive all at once when
    // the player comes back.
    bool GameInForeground()
    {
        const HWND front = GetForegroundWindow();
        if (front == NULL)
        {
            return false;
        }
        DWORD process = 0;
        GetWindowThreadProcessId(front, &process);
        return process == GetCurrentProcessId();
    }

    // Alt is never one of ours. Whatever Alt+key means it belongs to Windows or
    // to Kenshi, and Alt+Tab in particular must not move the cursor on its way
    // out of the window. MyGUI tracks shift and control but not alt, so this
    // asks Windows directly.
    bool AltHeld()
    {
        return (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
    }

    struct Screen
    {
        MyGUI::Widget* root;
        std::string screenKey;
        std::string titleSuffix;
        int priority;
        bool modalScreen;
        MyGUI::Widget* backWidget;
        Cursor::VisibilityTest visibilityTest;
        void* visibilityContext;
        std::string prologue;
        unsigned serial;
        Cursor::FrameHandler frameHandler;
        Cursor::KeyHandler keyHandler;
        Cursor::Profile profile;
        MyGUI::Widget* remembered;
        size_t rememberedRow;
        MyGUI::Widget* pendingBinding;
        bool capturing;
        bool releaseKeys;
        Options::Bindings bindingsBefore;

        Screen() : root(0), priority(0), modalScreen(false), backWidget(0),
                   visibilityTest(0), visibilityContext(0), serial(0),
                   frameHandler(0), keyHandler(0), profile(Cursor::Generic),
                   remembered(0), rememberedRow(0), pendingBinding(0), capturing(false), releaseKeys(false) { }
    };

    // A list rather than a vector, and the reason is a crash that has not
    // happened yet. Registering a screen happens from a game constructor, and
    // game constructors run in the middle of our own calls: pressing BEGIN
    // builds the character editor, which registers, while the code that pressed
    // it is still on the stack. A vector would move its contents out from under
    // any Screen* held across that call. std::list does not move anything.
    typedef std::list<Screen> Screens;

    Screens g_screens;
    unsigned g_serial = 0;

    MyGUI::Widget* g_root = 0;
    MyGUI::Widget* g_catcher = 0;
    MyGUI::EditBox* g_editing = 0;
    std::set<MyGUI::Widget*> g_wiredEdits;

    Widgets::List g_items;
    Widgets::Sections g_sections;
    size_t g_index = 0;
    size_t g_section = 0;

    bool g_wired = false;
    bool g_announced = false;
    bool g_stoodDown = false;
    bool g_hadFocus = true;   // what the last frame made of the foreground window
    unsigned g_emptyFrames = 0;  // how long we have waited for a screen to fill
    int g_lastCustomKey = 0;

    void GameplayControl(bool own, bool forceRelease = false)
    {
        if (::key == 0) return;
        if (own)
        {
            GameplayInput::Hold(GameplayInput::Screen);
        }
        else if (GameplayInput::HeldBy(GameplayInput::Screen))
        {
            if (!forceRelease && g_lastCustomKey != 0 && ::key->keyboard != 0 &&
                ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(g_lastCustomKey)))
                return;
            GameplayInput::Release(GameplayInput::Screen);
            g_lastCustomKey = 0;
        }
    }

    void Rescan();
    void Announce(bool withScreenName, bool withSection = false);
    void Move(size_t index);
    void Step(int delta);
    void StopEditing(bool announce, bool commit = true);
    void LogScreen(Screen* screen);

    std::string Join(const std::string& a, const std::string& b)
    {
        if (a.empty()) return b;
        if (b.empty()) return a;
        if (a == b) return a;
        return a + ", " + b;
    }

    Screen* ScreenFor(MyGUI::Widget* root)
    {
        for (Screens::iterator it = g_screens.begin(); it != g_screens.end(); ++it)
        {
            if (it->root == root)
            {
                return &(*it);
            }
        }
        return 0;
    }

    Screen* BestVisibleScreen()
    {
        Screen* best = 0;
        for (Screens::iterator it = g_screens.begin(); it != g_screens.end(); ++it)
        {
            Screen& screen = *it;
            if (screen.root == 0 || !screen.root->getInheritedVisible())
            {
                continue;
            }
            if (screen.visibilityTest != 0 &&
                !screen.visibilityTest(screen.visibilityContext))
            {
                continue;
            }
            if (best == 0 || screen.priority > best->priority ||
                (screen.priority == best->priority && screen.serial > best->serial))
            {
                best = &screen;
            }
        }
        return best;
    }

    std::string ScreenName(Screen* screen)
    {
        if (screen == 0 || screen->root == 0)
        {
            return std::string();
        }

        std::string name;
        if (!screen->titleSuffix.empty())
        {
            name = Widgets::CaptionBySuffix(screen->root, screen->titleSuffix.c_str());
        }
        if (name.empty())
        {
            name = Widgets::Caption(screen->root);
        }
        if (name.empty() && !screen->screenKey.empty())
        {
            name = L10n::T(screen->screenKey.c_str());
        }
        return name;
    }

    bool IsTextEntry(MyGUI::Widget* widget)
    {
        for (MyGUI::Widget* at = widget; at != 0; at = at->getParent())
        {
            const std::string& type = at->getTypeName();
            if (type == "EditBox" || type == "Edit")
            {
                return true;
            }
        }
        return false;
    }

    void Speak(const std::string& text, const char* tag)
    {
        // Everything the cursor says describes where the player is NOW. Old
        // focus is an obstacle, not an event worth preserving in the FIFO.
        Speech::Say(text, Speech::Interrupt, tag);
    }

    std::string Describe(size_t index)
    {
        if (index >= g_items.size())
        {
            return L10n::T("ui.empty");
        }

        const Widgets::Item& item = g_items[index];
        std::string text = Join(item.label, item.value);
        text = Join(text, L10n::T(item.role));
        text = Join(text, item.state);
        if (!item.enabled)
        {
            text = Join(text, L10n::T("ui.unavailable"));
        }
        // Counted inside the panel, because that is the only count the player
        // can act on: the arrows do not leave it. "2 of 6" in the race stats
        // means something; "34 of 56" on a screen made of five panels means
        // that the screen is big.
        size_t within = index + 1;
        size_t total = g_items.size();
        if (item.section < g_sections.size())
        {
            const Widgets::Section& section = g_sections[item.section];
            within = index - section.first + 1;
            total = section.count;
        }
        text = Join(text, L10n::Format("ui.position",
                                       Text::Number(within),
                                       Text::Number(total)));
        return text;
    }

    // The section always follows the item, never the other way round. A panel
    // that Kenshi rebuilds keeps its widgets in the same places, so holding on
    // to the widget and re-deriving which panel it is in survives a rebuild
    // that holding on to an index would not.
    void SyncSection()
    {
        g_section = (g_index < g_items.size()) ? g_items[g_index].section : 0;
        if (g_section >= g_sections.size())
        {
            g_section = 0;
        }
    }

    bool ProspectWidgetVisible(MyGUI::Widget* widget)
    {
        return widget != NULL && widget->getVisible() && widget->getInheritedVisible();
    }

    bool ProspectRowBefore(const Widgets::Item& left, const Widgets::Item& right)
    {
        return left.widget->getAbsoluteTop() < right.widget->getAbsoluteTop();
    }

    void ReadProspecting(Widgets::List& items, Widgets::Sections& sections)
    {
        Widgets::List next;
        Widgets::Sections groups;
        if (!ProspectWidgetVisible(g_root)) { items.clear(); sections.clear(); return; }
        Widgets::Section overview;
        overview.name = Widgets::CaptionBySuffix(g_root, "lbOverview");
        // Scan each native datapanel independently. Their labels and values
        // overlap geometrically, but the two columns must never be merged.
        const char* panels[] = {"OverviewDatapanel1", "OverviewDatapanel2"};
        for (size_t p = 0; p < 2; ++p)
        {
            MyGUI::Widget* panel = Widgets::Find(g_root, panels[p]);
            if (!ProspectWidgetVisible(panel)) continue;
            Widgets::List rows;
            Widgets::Sections unused;
            Widgets::Scan(panel, rows, unused);
            const size_t first = next.size();
            for (size_t i = 0; i < rows.size(); ++i)
            {
                Widgets::Item row = rows[i];
                if (!ProspectWidgetVisible(row.widget)) continue;
                row.section = 0;
                row.actionable = false;
                row.control = Widgets::ControlNone;
                row.role = "role.text";
                // Native environment continuations have a blank label. Keep
                // them with Environment, never with the other column's skill.
                if (row.label.find_first_not_of(" \t\r\n") == std::string::npos && next.size() > first)
                    next.back().value = Join(next.back().value, row.value);
                else next.push_back(row);
            }
        }
        overview.count = next.size();
        if (overview.count != 0) groups.push_back(overview);

        Widgets::Section resources;
        resources.first = next.size();
        resources.name = Widgets::CaptionBySuffix(g_root, "lbResources");
        MyGUI::Widget* list = Widgets::Find(g_root, "ResourcesList");
        Widgets::List resourceRows;
        if (ProspectWidgetVisible(list))
        {
            for (size_t i = 0; i < list->getChildCount(); ++i)
            {
                MyGUI::Widget* nativeRow = list->getChildAt(i);
                MyGUI::Widget* button = Widgets::Find(nativeRow, "CheckboxButton");
                MyGUI::Widget* value = Widgets::Find(nativeRow, "ValueText");
                if (!ProspectWidgetVisible(button) || button->getTypeName() != "Button") continue;
                Widgets::Item row;
                row.widget = button;
                row.label = Widgets::Caption(button);
                row.value = ProspectWidgetVisible(value) ? Widgets::Caption(value) : L10n::T("ui.unavailable");
                row.role = "role.button";
                row.control = Widgets::ControlButton;
                row.actionable = true;
                row.enabled = button->getEnabled() && button->getInheritedEnabled();
                row.state = L10n::T(static_cast<MyGUI::Button*>(button)->getStateSelected()
                    ? "state.selected" : "state.not_selected");
                row.section = groups.size();
                resourceRows.push_back(row);
            }
        }
        std::stable_sort(resourceRows.begin(), resourceRows.end(), ProspectRowBefore);
        next.insert(next.end(), resourceRows.begin(), resourceRows.end());
        resources.count = resourceRows.size();
        if (resources.count != 0) groups.push_back(resources);
        items.swap(next);
        sections.swap(groups);
    }

    void Rescan()
    {
        MyGUI::Widget* previous = (g_index < g_items.size()) ? g_items[g_index].widget : 0;
        size_t row = g_index < g_items.size() ? g_items[g_index].row : 0;

        Screen* screen = ScreenFor(g_root);
        if (previous == 0 && screen != 0)
        {
            previous = screen->remembered;
            row = screen->rememberedRow;
        }
        if (screen != 0 && screen->profile == Cursor::OptionsMenu)
            Options::Scan(static_cast<OptionsWindow*>(screen->visibilityContext), g_items, g_sections);
        else if (screen != 0 && screen->profile == Cursor::AdvancedOptionsMenu)
            Options::Scan(static_cast<NewGameOptionsWindow*>(screen->visibilityContext), g_items, g_sections);
        else if (screen != 0 && screen->profile == Cursor::SaveLoadMenu)
            SaveLoad::Scan(g_root, g_items, g_sections);
        else if (screen != 0 && screen->profile == Cursor::ProspectingMenu)
            ReadProspecting(g_items, g_sections);
        else
            Widgets::Scan(g_root, g_items, g_sections);

        g_index = 0;
        if (previous != 0)
        {
            for (size_t i = 0; i < g_items.size(); ++i)
            {
                if (g_items[i].widget == previous && g_items[i].row == row)
                {
                    g_index = i;
                    break;
                }
            }
        }
        SyncSection();
    }

    // What the cursor says, in one sentence, built from the outside in:
    // the screen, then the panel, then the thing under the cursor.
    //
    // `withScreenName` is arrival and "where am I". `withSection` is that plus
    // every move that changes panel. A step inside a panel says neither: the
    // player already knows where they are, and repeating it on every press is
    // how a screen reader becomes something to be endured.
    void Announce(bool withScreenName, bool withSection)
    {
        std::string text = Describe(g_index);
        Screen* screen = ScreenFor(g_root);
        if (screen != 0 && g_index < g_items.size())
        {
            screen->remembered = g_items[g_index].widget;
            screen->rememberedRow = g_items[g_index].row;
        }

        const std::string here = g_index < g_items.size() ? g_items[g_index].label : std::string();
        const std::string screenName = withScreenName ? ScreenName(screen) : std::string();

        if (withSection || withScreenName)
        {
            std::string lead;
            if (g_section < g_sections.size())
            {
                // The panel's own heading, unless it has already been said --
                // because the cursor is standing on it, or because the screen
                // is a single panel and its heading is also the screen's name.
                // "CHOOSE YOUR BEGINNING. CHOOSE YOUR BEGINNING. Difficulty."
                // is what happens without this.
                const std::string& name = g_sections[g_section].name;
                if (!name.empty() && name != here && name != screenName)
                {
                    lead = name;
                }
                // A screen that was never divided has no panel to report.
                if (g_sections.size() > 1)
                {
                    lead = Join(lead, L10n::Format("ui.section",
                                                   Text::Number(g_section + 1),
                                                   Text::Number(g_sections.size())));
                }
            }
            if (!lead.empty())
            {
                text = lead + ". " + text;
            }
        }

        if (!screenName.empty() && screenName != here)
        {
            text = screenName + ". " + text;
        }
        // Kenshi's advanced options is a Window skinned without a close button
        // (Kenshi_WindowC, not Kenshi_WindowCX), and nothing inside it accepts
        // or cancels: a sighted player leaves by clicking the button that
        // opened it, back on the screen underneath. There is no way to discover
        // that by walking the widgets, because the way out is not on this
        // screen. So the screen says it.
        //
        // Only with the screen name -- on arrival and when the player asks
        // where they are -- never on every step.
        if (withScreenName && screen != 0 &&
            (screen->backWidget != 0 || screen->profile == Cursor::ProspectingMenu))
        {
            const std::string key = Keys::KeyFor(Keys::Back);
            if (!key.empty())
            {
                text += ". " + L10n::Format("ui.back_hint", key);
            }
        }
        if (screen != 0 && !screen->prologue.empty())
        {
            text = screen->prologue + ". " + text;
            screen->prologue.clear();
        }
        if (withScreenName && screen != 0 && screen->profile == Cursor::OptionsMenu)
            text += ". " + L10n::Format("options.help",
                Keys::KeyFor(Keys::SectionPrevious), Keys::KeyFor(Keys::SectionNext),
                Keys::KeyFor(Keys::Describe));
        if (withScreenName && screen != 0 && screen->profile == Cursor::AdvancedOptionsMenu)
            text += ". " + L10n::Format("advanced_options.help",
                Keys::KeyFor(Keys::Describe));
        if (withScreenName && screen != 0 && screen->profile == Cursor::ProspectingMenu)
            text += ". " + L10n::Format("prospect.guide",
                Keys::KeyFor(Keys::Previous) + "/" + Keys::KeyFor(Keys::Next),
                Keys::KeyFor(Keys::SectionPrevious) + "/" + Keys::KeyFor(Keys::SectionNext),
                Keys::KeyFor(Keys::Activate));
        if (withScreenName && screen != 0 && screen->profile == Cursor::SaveLoadMenu)
            text += ". " + L10n::Format("saveload.help",
                Keys::KeyFor(Keys::SectionPrevious), Keys::KeyFor(Keys::SectionNext),
                Keys::KeyFor(Keys::Describe));
        if (withScreenName && screen != 0 && screen->profile == Cursor::Confirmation)
        {
            const std::string message = Widgets::CaptionBySuffix(g_root, "MessageText");
            if (!message.empty() && here != message) text = message + ". " + text;
        }
        Speak(text, "cursor");
    }

    void SelectSaveRow()
    {
        if (g_index >= g_items.size() || g_items[g_index].control != Widgets::ControlTableRow) return;
        const Widgets::Item item = g_items[g_index];
        Screen* screen = ScreenFor(g_root);
        if (screen != NULL)
        {
            screen->remembered = item.widget;
            screen->rememberedRow = item.row;
        }
        SaveLoad::Select(item);
        if (g_root != NULL) Rescan();
    }

    // The bounds of the panel the cursor is standing in. Everything the arrows,
    // Home and End do happens between these two.
    bool SectionBounds(size_t& first, size_t& count)
    {
        if (g_section >= g_sections.size())
        {
            return false;
        }
        first = g_sections[g_section].first;
        count = g_sections[g_section].count;
        return count != 0 && first + count <= g_items.size();
    }

    void Move(size_t offset)
    {
        Rescan();
        if (g_items.empty())
        {
            Speak(L10n::T("ui.empty"), "cursor-empty");
            return;
        }

        size_t first = 0;
        size_t count = 0;
        if (!SectionBounds(first, count))
        {
            first = 0;
            count = g_items.size();
        }

        g_index = first + (offset < count ? offset : count - 1);
        SelectSaveRow();
        Announce(false);
    }

    void Step(int delta)
    {
        Rescan();
        if (g_items.empty())
        {
            Speak(L10n::T("ui.empty"), "cursor-empty");
            return;
        }

        size_t first = 0;
        size_t count = 0;
        if (!SectionBounds(first, count))
        {
            first = 0;
            count = g_items.size();
        }

        // Wraps inside the panel and never leaves it. That is the whole point
        // of sections: a player exploring the race stats with the down arrow
        // comes back round to the top of the race stats, and does not fall
        // through into thirty appearance sliders they did not ask for.
        const int span = static_cast<int>(count);
        int next = static_cast<int>(g_index - first) + delta;
        while (next < 0) next += span;
        while (next >= span) next -= span;

        g_index = first + static_cast<size_t>(next);
        SelectSaveRow();
        Announce(false);
    }

    void StepSection(int delta)
    {
        Rescan();
        Screen* screen = ScreenFor(g_root);
        if (screen != 0 && screen->profile == Cursor::OptionsMenu)
        {
            for (size_t i = 0; i < g_items.size(); ++i)
            {
                if (g_items[i].control != Widgets::ControlTabs) continue;
                g_index = i;
                Widgets::Adjust(g_items[i], delta);
                Rescan();
                LogScreen(screen);
                Announce(false);
                return;
            }
            return;
        }
        if (g_items.empty() || g_sections.empty())
        {
            Speak(L10n::T("ui.empty"), "cursor-empty");
            return;
        }

        const int span = static_cast<int>(g_sections.size());
        int next = static_cast<int>(g_section) + delta;
        while (next < 0) next += span;
        while (next >= span) next -= span;

        g_section = static_cast<size_t>(next);
        g_index = g_sections[g_section].first;
        SelectSaveRow();
        Announce(false, true);
    }

    void OnEditKey(MyGUI::Widget* sender, MyGUI::KeyCode key, MyGUI::Char /*character*/)
    {
        try
        {
            if (sender != g_editing || AltHeld() || !GameInForeground())
            {
                return;
            }
            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            const bool shift = input != 0 && input->isShiftPressed();
            const Keys::Action action = Keys::Of(key.getValue(), shift);
            Screen* screen = ScreenFor(g_root);
            if (screen != NULL && screen->profile == Cursor::SaveLoadMenu && screen->releaseKeys) return;

            if (key == MyGUI::KeyCode::Escape && (Options::NumericEditing() || SaveLoad::Editing()))
            {
                StopEditing(true, false);
                return;
            }

            // Space is an Activate binding for buttons, but while an edit box
            // owns focus it is text. Return and numpad Enter finish editing.
            if (key == MyGUI::KeyCode::Return || key == MyGUI::KeyCode::NumpadEnter)
            {
                StopEditing(true);
                return;
            }

            // While an edit box has the keyboard it is a text field first and a
            // place on a screen second. Everything that means something to a
            // person typing stays native, whatever it is bound to elsewhere:
            // Home and End move the caret, backspace deletes, the left and
            // right arrows walk the text. Only the keys that move between
            // items -- and Return, above -- take the player back out.
            switch (action)
            {
            case Keys::Next:     StopEditing(false); Step(1); break;
            case Keys::Previous: StopEditing(false); Step(-1); break;
            case Keys::Repeat:   Rescan(); Announce(false); break;
            default: break; // characters, caret movement and deletion stay native
            }
        }
        catch (...)
        {
            Log::Write("Cursor: failed while leaving an edit box.");
            g_editing = 0;
            Options::FinishNumericEdit(false);
            SaveLoad::FinishEdit(false);
        }
    }

    void BeginEditing(const Widgets::Item& item)
    {
        if (item.widget == 0 || item.control != Widgets::ControlEdit)
        {
            return;
        }

        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input == 0)
        {
            return;
        }

        StopEditing(false);
        g_editing = static_cast<MyGUI::EditBox*>(item.widget);
        Screen* screen = ScreenFor(g_root);
        if (screen != 0 && screen->profile == Cursor::OptionsMenu)
            Options::BeginNumericEdit(static_cast<OptionsWindow*>(screen->visibilityContext), item.widget);
        if (screen != 0 && screen->profile == Cursor::SaveLoadMenu)
        {
            SaveLoad::BeginEdit(item.widget);
            screen->releaseKeys = true;
        }
        if (g_wiredEdits.insert(g_editing).second)
        {
            // Kept for the lifetime of the EditBox. Removing a delegate from
            // inside its own callback deletes the object whose invoke() is on
            // the stack; a dormant callback guarded by g_editing is safer.
            g_editing->eventKeyButtonPressed += MyGUI::newDelegate(OnEditKey);
        }
        g_editing->setTextCursor(g_editing->getTextLength());
        input->setKeyFocusWidget(g_editing);
        if (g_editing != 0 && screen != 0 &&
            (screen->profile == Cursor::OptionsMenu || screen->profile == Cursor::SaveLoadMenu))
        {
            // Replacing an option must not append digits to its previous value
            // and hit the native upper limit. Select after native focus handlers.
            g_editing->setTextSelection(0, g_editing->getTextLength());
            Log::Write(std::string(screen->profile == Cursor::OptionsMenu ? "Options" : "Save/load") +
                ": begin editing '" + item.label + "', value '" +
                Widgets::Caption(g_editing) + "'; selected all.");
        }

        const std::string name = !item.label.empty() ? item.label : item.value;
        Speak(L10n::Format("ui.editing", name), "cursor-edit");
    }

    void StopEditing(bool announce, bool commit)
    {
        if (g_editing == 0)
        {
            return;
        }

        Screen* screen = ScreenFor(g_root);
        const bool optionEdit = screen != 0 && screen->profile == Cursor::OptionsMenu;
        if (optionEdit)
            Log::Write("Options: leaving edit '" + g_editing->getName() +
                "', text '" + Widgets::Caption(g_editing) + "'.");
        g_editing = 0;
        Options::FinishNumericEdit(commit);
        SaveLoad::FinishEdit(commit);
        if (screen != NULL && screen->profile == Cursor::SaveLoadMenu) screen->releaseKeys = true;

        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input != 0 && g_catcher != 0)
        {
            input->setKeyFocusWidget(g_catcher);
        }

        if ((announce || optionEdit) && g_root != 0)
        {
            Rescan();
            if (optionEdit && g_index < g_items.size())
                Log::Write("Options: after edit '" + g_items[g_index].label +
                    "', value '" + g_items[g_index].value + "'.");
            if (announce) Announce(false);
        }
    }

    void Adjust(int direction)
    {
        if (g_index >= g_items.size())
        {
            return;
        }
        if (!g_items[g_index].enabled)
        {
            Speak(Join(g_items[g_index].label, L10n::T("ui.unavailable")), "cursor-disabled");
            return;
        }

        if (Widgets::Adjust(g_items[g_index], direction))
        {
            if (g_root == 0 || !g_root->getInheritedVisible())
            {
                return;
            }
            Rescan();
        }
        Announce(false);
    }

    void Activate()
    {
        Screen* current = ScreenFor(g_root);
        if (current != NULL && current->profile == Cursor::ProspectingMenu)
        {
            // Re-read the native selection and enabled state before dispatch.
            MyGUI::Widget* expected = g_index < g_items.size() ? g_items[g_index].widget : NULL;
            Rescan();
            if (g_index >= g_items.size() || g_items[g_index].widget != expected) return;
        }
        if (g_index >= g_items.size())
        {
            return;
        }

        const Widgets::Item item = g_items[g_index];
        if (!item.actionable)
        {
            Announce(false);
            return;
        }
        if (!item.enabled)
        {
            Speak(Join(item.label, L10n::T("ui.unavailable")), "cursor-disabled");
            return;
        }
        Screen* screen = ScreenFor(g_root);
        if (screen != 0 && screen->profile == Cursor::PauseMenu &&
            item.widget != Widgets::Find(g_root, "OptionsButton") &&
            item.widget != Widgets::Find(g_root, "SaveGameButton") &&
            item.widget != Widgets::Find(g_root, "LoadGameButton") &&
            item.widget != Widgets::Find(g_root, "ResumeButton"))
        {
            Speak(L10n::Format("pause.not_supported", item.label), "pause-scope");
            return;
        }
        if (screen != NULL && screen->profile == Cursor::SaveLoadMenu &&
            item.control == Widgets::ControlTableRow)
        {
            SelectSaveRow();
            StepSection(1);
            screen = ScreenFor(g_root);
            if (screen != NULL) screen->releaseKeys = true;
            return;
        }
        if (screen != 0 && screen->profile == Cursor::OptionsMenu)
        {
            OptionsWindow* options = static_cast<OptionsWindow*>(screen->visibilityContext);
            if (Options::IsBinding(options, item.widget))
            {
                screen->pendingBinding = item.widget;
                Options::ReadBindings(options, screen->bindingsBefore);
                Speak(L10n::T("options.release_key"), "options-key-release");
                return;
            }
            if (item.control == Widgets::ControlTabs) { Step(1); return; }
        }
        if (item.control == Widgets::ControlEdit)
        {
            BeginEditing(item);
            return;
        }

        std::set<MyGUI::Widget*> before;
        for (size_t i = 0; i < g_items.size(); ++i)
        {
            before.insert(g_items[i].widget);
        }

        Log::Write("Cursor: activating " +
                   (item.label.empty() ? std::string("(unlabelled)") : item.label));
        if (screen != NULL && screen->profile != Cursor::Generic) screen->releaseKeys = true;

        if (!Widgets::Activate(item))
        {
            Announce(false);
            return;
        }

        // The action may have destroyed or hidden this screen. OnFrame selects
        // its replacement; touching the old tree here would be a dangling
        // pointer risk.
        if (g_root == 0 || !g_root->getInheritedVisible() || BestVisibleScreen() != screen)
        {
            return;
        }

        Rescan();

        // Staying put is the default, and it took a bug to learn why.
        //
        // Pressing "next beginning" makes Kenshi tear down the whole
        // description datapanel and build a new one, so every line under the
        // arrows is a brand new widget. Following what appeared meant the
        // cursor left the arrow the player was using and landed on the first
        // rebuilt line -- "Difficulty" -- on every single press. The player was
        // holding a control and kept being moved off it.
        //
        // So: if the thing that was pressed is still there, stay on it and say
        // it again. Its value has just changed, and that value is what the
        // player pressed the key to find out.
        const bool survived = g_index < g_items.size() && g_items[g_index].widget == item.widget;
        if (!survived)
        {
            // It is gone. Now following what appeared is the right move, the
            // way a screen reader follows a dialog that has just opened.
            for (size_t i = 0; i < g_items.size(); ++i)
            {
                if (before.find(g_items[i].widget) == before.end())
                {
                    g_index = i;
                    break;
                }
            }
            SyncSection();
        }

        // Whether the cursor moved panel decides how much gets said: landing
        // somewhere new is worth naming, staying put is not.
        Announce(false, !survived);
    }

    void Back()
    {
        Screen* screen = ScreenFor(g_root);
        if (screen != NULL && screen->profile == Cursor::ProspectingMenu &&
            screen->root->getTypeName() == "Window")
        {
            // Kenshi_WindowCX's close button raises this exact native event.
            // The game owns hiding and any other cleanup; do not hide our copy.
            MyGUI::Window* window = static_cast<MyGUI::Window*>(screen->root);
            Log::Write("Prospecting: native close requested.");
            window->eventWindowButtonPressed(window, "close");
            return;
        }
        if (screen != NULL && screen->profile == Cursor::Confirmation)
        {
            MessageBoxManager::hideMessageBox(false);
            return;
        }
        if (screen != 0 && screen->backWidget != 0 &&
            screen->backWidget->getInheritedVisible() &&
            screen->backWidget->getInheritedEnabled())
        {
            Log::Write("Cursor: returning from the current auxiliary screen.");
            screen->backWidget->_riseMouseButtonClick();
            return;
        }
        Announce(true);
    }

    void OnKey(MyGUI::Widget* /*sender*/, MyGUI::KeyCode key, MyGUI::Char /*character*/)
    {
        try
        {
            if (g_root == 0 || g_stoodDown || AltHeld() || !GameInForeground())
            {
                return;
            }

            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            const bool shift = input != 0 && input->isShiftPressed();

            Screen* screen = ScreenFor(g_root);
            if (screen == 0 || screen != BestVisibleScreen()) return;
            if (screen->profile != Cursor::Generic)
            {
                g_lastCustomKey = key.getValue();
                if (screen->releaseKeys || screen->pendingBinding != 0 || screen->capturing)
                    return;
                if (screen->profile == Cursor::SaveLoadMenu &&
                    Keys::GameplayOf(key.getValue(), shift,
                        input != 0 && input->isControlPressed(), false) == Keys::Describe)
                {
                    SelectSaveRow();
                    Speak(SaveLoad::Details(g_root), "save-details");
                    return;
                }
                if (screen->profile == Cursor::OptionsMenu)
                {
                    OptionsWindow* options = static_cast<OptionsWindow*>(screen->visibilityContext);
                    if (options->keyConfig != 0) return; // Kenshi owns raw key capture.
                    if (Keys::GameplayOf(key.getValue(), shift,
                        input != 0 && input->isControlPressed(), false) == Keys::Describe)
                    {
                        Rescan();
                        const std::string description = g_index < g_items.size() ?
                            g_items[g_index].description : std::string();
                        Speak(description.empty() ? L10n::T("options.no_description") : description,
                              "options-description");
                        return;
                    }
                }
                if (screen->profile == Cursor::AdvancedOptionsMenu &&
                    Keys::GameplayOf(key.getValue(), shift,
                        input != 0 && input->isControlPressed(), false) == Keys::Describe)
                {
                    Rescan();
                    const Widgets::Item* item = g_index < g_items.size() ?
                        &g_items[g_index] : NULL;
                    const std::string description = item != NULL ?
                        item->description : std::string();
                    Log::Write("Advanced options: description requested for '" +
                        (item != NULL ? item->label : std::string()) + "'; " +
                        (description.empty() ? "none available." : "native text found."));
                    Speak(description.empty() ? L10n::T("options.no_description") : description,
                          "advanced-options-description");
                    return;
                }
            }
            if (screen != 0 && screen->keyHandler != 0)
            {
                if (input != 0 && input->isControlPressed()) return;
                if (screen->visibilityTest != 0 &&
                    !screen->visibilityTest(screen->visibilityContext)) return;
                g_lastCustomKey = key.getValue();
                screen->keyHandler(screen->visibilityContext, key.getValue(), shift);
                return; // The callback may have destroyed the screen.
            }

            switch (Keys::Of(key.getValue(), shift))
            {
            case Keys::Next:     Step(1); break;
            case Keys::Previous: Step(-1); break;
            case Keys::First:    Move(0); break;
            case Keys::Last:     Move(static_cast<size_t>(-1)); break;
            case Keys::SectionNext:     StepSection(1); break;
            case Keys::SectionPrevious: StepSection(-1); break;
            case Keys::Decrease: Adjust(-1); break;
            case Keys::Increase: Adjust(1); break;
            case Keys::Back:     Back(); break;
            case Keys::Activate: Activate(); break;
            case Keys::Repeat:   Rescan(); Announce(true, true); break;
            default: break;
            }
        }
        catch (...)
        {
            Log::Write("Cursor: failed while handling a key.");
        }
    }

    void HoldFocus()
    {
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input == 0 || g_catcher == 0 || g_editing != 0)
        {
            return;
        }

        MyGUI::Widget* focus = input->getKeyFocusWidget();
        Screen* screen = ScreenFor(g_root);
        if (focus == g_catcher ||
            (IsTextEntry(focus) && (screen == 0 ||
                (screen->keyHandler == 0 && screen->profile == Cursor::Generic))))
        {
            return;
        }
        input->setKeyFocusWidget(g_catcher);
    }

    void ReleaseFocus()
    {
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input != 0 && g_catcher != 0 && input->getKeyFocusWidget() == g_catcher)
        {
            input->resetKeyFocusWidget(g_catcher);
        }
    }

    // BaseLayout prefixes every widget name with the layout instance's address,
    // so a name arrives as "00000000123456780_NewGameButton". The address is
    // different on every run and useless to anybody reading the log; the tail
    // is the name the .layout file actually gives the widget, and the thing
    // rules get written against.
    std::string ShortName(const std::string& name)
    {
        const std::string::size_type underscore = name.find('_');
        if (underscore == std::string::npos)
        {
            return name;
        }
        for (std::string::size_type i = 0; i < underscore; ++i)
        {
            if (!isxdigit(static_cast<unsigned char>(name[i])))
            {
                return name;
            }
        }
        return name.substr(underscore + 1);
    }

    // The mod's black box, written once per arrival at a screen.
    //
    // What a blind player can report is what they heard. What nobody can report
    // is the widget tree behind it, and that is where every one of these bugs
    // has actually lived so far -- a value on the wrong widget, a row that did
    // not pair, a button with no caption. This turns "it says difficulty and
    // stops" into a list somebody can read.
    void DumpProspectingTree(MyGUI::Widget* widget, unsigned depth, unsigned& remaining)
    {
        if (widget == NULL || depth > 24 || remaining == 0) return;
        --remaining;
        Log::Write("Prospecting: tree " + Text::Number(depth) + " " +
            widget->getTypeName() + " " + widget->getName() +
            " visible=" + (widget->getVisible() && widget->getInheritedVisible() ? "1" : "0") +
            " own_visible=" + (widget->getVisible() ? "1" : "0") +
            " inherited_visible=" + (widget->getInheritedVisible() ? "1" : "0") +
            " enabled=" + (widget->getInheritedEnabled() ? "1" : "0") +
            " x=" + Text::Number(widget->getAbsoluteLeft()) +
            " y=" + Text::Number(widget->getAbsoluteTop()) +
            " w=" + Text::Number(widget->getWidth()) +
            " h=" + Text::Number(widget->getHeight()) +
            " caption='" + Widgets::Caption(widget) + "'");
        for (size_t i = 0; i < widget->getChildCount() && remaining != 0; ++i)
            DumpProspectingTree(widget->getChildAt(i), depth + 1, remaining);
    }

    void LogScreen(Screen* screen)
    {
        if (!Config::LogScreens() || screen == 0)
        {
            return;
        }

        try
        {
            if (screen->profile == Cursor::ProspectingMenu)
            {
                unsigned remaining = 1024;
                DumpProspectingTree(screen->root, 0, remaining);
                if (remaining == 0) Log::Write("Prospecting: tree dump reached its limit.");
            }
            Log::Write("--- screen: " +
                       (!ScreenName(screen).empty() ? ScreenName(screen) : std::string("(unnamed)")) +
                       ", " + Text::Number(g_items.size()) + " items in " +
                       Text::Number(g_sections.size()) + " sections ---");

            size_t section = g_sections.size();
            for (size_t i = 0; i < g_items.size(); ++i)
            {
                const Widgets::Item& item = g_items[i];
                if (item.section != section)
                {
                    section = item.section;
                    const std::string name = section < g_sections.size() ? g_sections[section].name : std::string();
                    Log::Write("  [section " + Text::Number(section + 1) + "] " +
                               (!name.empty() ? name : std::string("(no heading)")));
                }
                std::string line = "  " + Text::Number(i + 1) + ". ";
                line += item.widget != 0 ? item.widget->getTypeName() : std::string("?");
                line += " ";
                line += item.widget != 0 ? ShortName(item.widget->getName()) : std::string();
                line += " [";
                line += item.role;
                line += item.actionable ? " actionable" : "";
                line += item.enabled ? "" : " disabled";
                line += "] \"" + item.label + "\"";
                if (!item.value.empty()) line += " = \"" + item.value + "\"";
                if (!item.state.empty()) line += " (" + item.state + ")";
                Log::Write(line);
            }
        }
        catch (...)
        {
            Log::Write("Cursor: failed while writing the screen to the log.");
        }
    }

    void SelectScreen(Screen* screen)
    {
        MyGUI::Widget* wanted = screen != 0 ? screen->root : 0;
        if (wanted == g_root)
        {
            return;
        }

        Screen* previous = ScreenFor(g_root);
        if (previous != 0)
        {
            if (g_index < g_items.size())
            {
                previous->remembered = g_items[g_index].widget;
                previous->rememberedRow = g_items[g_index].row;
            }
            previous->pendingBinding = 0;
            previous->capturing = false;
        }
        StopEditing(false);
        ReleaseFocus();
        g_root = wanted;
        g_items.clear();
        g_index = 0;
        g_announced = false;
        g_stoodDown = false;
        g_emptyFrames = 0;

        if (screen != 0)
        {
            if (screen->profile != Cursor::Generic) screen->releaseKeys = true;
            Log::Write("Cursor: now following " +
                       (!screen->screenKey.empty() ? screen->screenKey : std::string("a rendered window")) + ".");
        }
    }

    bool ProspectingVisible(void* context)
    {
        MyGUI::Widget* root = static_cast<MyGUI::Widget*>(context);
        // The installed MyGUI can report inherited visibility for a hidden
        // root. Its own flag is also required, both on discovery and after
        // native close. Cursor's unlinker removes this borrowed context with
        // its registered root before any subsequent visibility query.
        return root != NULL && root->getVisible() && root->getInheritedVisible();
    }

    void DiscoverProspecting()
    {
        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (gui == NULL) return;
        MyGUI::EnumeratorWidgetPtr roots = gui->getEnumerator();
        while (roots.next())
        {
            MyGUI::Widget* root = roots.current();
            if (root->getTypeName() != "Window" || !ProspectingVisible(root) ||
                ScreenFor(root) != NULL) continue;
            // Four identities from the installed layout, independent of its
            // translated title. No singleton, SDK offset or constructor hook.
            if (Widgets::Find(root, "ResourcesList") == NULL ||
                Widgets::Find(root, "OverviewDatapanel1") == NULL ||
                Widgets::Find(root, "OverviewDatapanel2") == NULL ||
                Widgets::Find(root, "CameraMarker") == NULL) continue;
            Cursor::Register(root, "screen.prospecting", 0, 60, true, 0,
                ProspectingVisible, root, std::string(), 0, 0, Cursor::ProspectingMenu);
            Log::Write("Prospecting: discovered visible native window '" + root->getName() + "'.");
            // Register may create the catcher, invalidating this enumerator.
            return;
        }
    }

    void DiscoverPauseMenu()
    {
        static const std::string panelName("MainMenuPopupPanel");
        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (gui == NULL) return;
        MyGUI::EnumeratorWidgetPtr roots = gui->getEnumerator();
        while (roots.next())
        {
            MyGUI::Widget* root = roots.current();
            // The installed layout places this named panel directly under its
            // root. Do not traverse the HUD or the whole world's widget tree.
            for (size_t i = 0; i < root->getChildCount(); ++i)
            {
                MyGUI::Widget* panel = root->getChildAt(i);
                // BaseLayout's address prefix is locale-formatted (including
                // commas in the player's log). Identity uses the layout suffix,
                // never the hexadecimal-only log abbreviation in ShortName.
                const std::string& name = panel->getName();
                if (name.size() < panelName.size()) continue;
                const size_t start = name.size() - panelName.size();
                if (name.compare(start, panelName.size(), panelName) != 0 ||
                    (start != 0 && name[start - 1] != '_') || ScreenFor(panel) != 0)
                    continue;
                MyGUI::Widget* resume = Widgets::Find(panel, "ResumeButton");
                if (resume == NULL || Widgets::Find(panel, "OptionsButton") == NULL) continue;
                Cursor::Register(panel, "screen.pause", 0, 70, true, resume,
                    0, 0, std::string(), 0, 0, Cursor::PauseMenu);
                Log::Write("Cursor: discovered pause panel '" + name + "' under '" +
                    root->getName() + "'.");
                // Registration can create the key catcher and invalidate the
                // root enumerator. Any further layout can wait until next frame.
                return;
            }
        }
    }

    bool OptionsFrame(Screen* screen, bool foreground)
    {
        if (screen->profile != Cursor::OptionsMenu) return false;
        OptionsWindow* options = static_cast<OptionsWindow*>(screen->visibilityContext);
        if (!foreground)
        {
            screen->pendingBinding = 0;
            if (options->keyConfig != NULL) options->keyConfig->cancel();
            // Report cancellation when the player returns, after all keys lift.
            return true;
        }
        if (screen->pendingBinding != NULL)
        {
            if (Options::KeysDown()) return true;
            MyGUI::Widget* button = screen->pendingBinding;
            screen->pendingBinding = NULL;
            if (Options::IsBinding(options, button) && button->getInheritedEnabled() &&
                button->getInheritedVisible())
            {
                button->_riseMouseButtonClick();
                if (g_root == NULL || ScreenFor(g_root) != screen) return true;
                screen->capturing = options->keyConfig != NULL;
                Speak(L10n::T(screen->capturing ? "options.press_key" : "ui.unavailable"),
                      "options-key-capture");
            }
            return true;
        }
        if (options->keyConfig != NULL)
        {
            if (!screen->capturing)
            {
                Options::ReadBindings(options, screen->bindingsBefore);
                screen->capturing = true;
                Speak(L10n::T("options.press_key"), "options-key-capture");
            }
            return true;
        }
        if (screen->capturing)
        {
            if (Options::KeysDown()) return true;
            screen->capturing = false;
            Rescan();
            Speak(Options::ChangedBindings(options, screen->bindingsBefore), "options-key-result");
            LogScreen(screen);
        }
        return false;
    }

    void OnFrame(float /*seconds*/)
    {
        // The title/editor can emit screen notices without a MainBarGUI.
        // Deliver them on the UI thread after this frame's focus announcements.
        struct DeliverNotices
        {
            ~DeliverNotices() { if (GameInForeground()) Notices::Tick(); }
        } deliverNotices;
        try
        {
            // Alt+Tab leaves MyGUI holding a key it will never see released,
            // and it repeats that key from its own frame handler until
            // something clears it. injectKeyRelease is what clears it, and
            // Kenshi is not going to send one for a window it no longer owns.
            //
            // Done once, on the way out, rather than every frame: the release
            // reaches whichever widget has key focus, and firing that sixty
            // times a second at somebody else's widget is not a thing to do.
            const bool foreground = GameInForeground();
            if (foreground != g_hadFocus)
            {
                g_hadFocus = foreground;
                if (!foreground)
                {
                    MyGUI::InputManager* away = MyGUI::InputManager::getInstancePtr();
                    if (away != 0)
                    {
                        away->injectKeyRelease(MyGUI::KeyCode::None);
                    }
                    Log::Write("Cursor: Kenshi lost the keyboard; letting go of any held key.");
                }
            }

            DiscoverPauseMenu();
            DiscoverProspecting();
            if (!foreground && (Options::NumericEditing() || SaveLoad::Editing())) StopEditing(false, false);
            if (!Options::KeysDown()) SaveLoad::RestoreEdit();
            Screen* screen = BestVisibleScreen();
            SelectScreen(screen);
            if (screen == 0 || (screen->frameHandler == 0 && screen->profile == Cursor::Generic))
                GameplayControl(false);
            if (screen == 0 || g_root == 0)
            {
                return;
            }
            if (screen->profile != Cursor::Generic)
            {
                GameplayControl(true);
                if (screen->releaseKeys && !Options::KeysDown()) screen->releaseKeys = false;
                if (OptionsFrame(screen, foreground)) { HoldFocus(); return; }
            }

            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            const bool unknownModal = input != 0 && input->isModalAny() && !screen->modalScreen;
            if (unknownModal != g_stoodDown)
            {
                g_stoodDown = unknownModal;
                Log::Write(unknownModal ? "Cursor: an unregistered modal window is up; standing down."
                                        : "Cursor: the modal window is gone; taking over again.");
            }
            if (unknownModal)
            {
                StopEditing(false);
                ReleaseFocus();
                return;
            }

            if (screen->frameHandler != 0)
            {
                if (foreground)
                {
                    const bool entering = !g_announced;
                    g_announced = true;
                    screen->frameHandler(screen->visibilityContext, entering);
                    // A callback may rebuild or destroy its own window.
                    if (ScreenFor(g_root) == screen)
                    {
                        GameplayControl(true);
                        HoldFocus();
                    }
                }
                return;
            }

            // A screen that comes up while the player is in another program is
            // still worth announcing -- just not to an empty room. Leaving
            // g_announced alone means they hear it the moment they come back.
            if (!g_announced && foreground)
            {
                Rescan();

                // Kenshi shows a screen before it finishes filling it. The
                // character editor is visible, and empty, on the frame its
                // constructor returns -- which is how a player who pressed
                // BEGIN was told "nothing to read on this screen" about the
                // busiest screen in the game. So the arrival waits for
                // something to arrive.
                //
                // The wait is bounded: a screen that really is empty still says
                // so, about a second later, rather than never.
                const unsigned kPatienceFrames = 60;
                if (g_items.empty() && g_emptyFrames < kPatienceFrames)
                {
                    ++g_emptyFrames;
                }
                else
                {
                    g_announced = true;
                    LogScreen(screen);
                    Announce(true);
                }
            }

            HoldFocus();
        }
        catch (...)
        {
            Log::Write("Cursor: failed on a frame; standing down.");
            StopEditing(false);
            g_root = 0;
            GameplayControl(false, true);
        }
    }

    class Unlinker : public MyGUI::IUnlinkWidget
    {
    public:
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            if (widget == 0)
            {
                return;
            }
            if (widget == g_catcher)
            {
                g_catcher = 0;
            }
            Options::Unlink(widget);
            SaveLoad::Unlink(widget);
            if (widget == g_editing)
            {
                // The delegate belongs to the widget and dies with it. Removing
                // it while MyGUI is already unlinking the widget is less safe
                // than simply dropping our borrowed pointer.
                g_editing = 0;
            }
            g_wiredEdits.erase(widget);

            for (Screens::iterator it = g_screens.begin(); it != g_screens.end(); )
            {
                if (it->remembered == widget) it->remembered = 0;
                if (it->pendingBinding == widget) it->pendingBinding = 0;
                if (it->backWidget == widget)
                {
                    it->backWidget = 0;
                }
                if (it->root == widget)
                {
                    if (g_root == widget)
                    {
                        g_root = 0;
                        g_items.clear();
                        g_index = 0;
                        g_announced = false;
                    }
                    it = g_screens.erase(it);
                    continue;
                }
                ++it;
            }

            for (size_t i = 0; i < g_items.size(); ++i)
            {
                if (g_items[i].widget == widget)
                {
                    g_items.clear();
                    g_index = 0;
                    return;
                }
            }
        }
    };

    Unlinker g_unlinker;

    bool EnsureCatcher()
    {
        if (g_catcher != 0)
        {
            return true;
        }

        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (gui == 0)
        {
            Log::Write("Cursor: MyGUI is not up yet; no keyboard cursor.");
            return false;
        }

        g_catcher = gui->createWidgetT("Widget", "PanelEmpty",
                                       MyGUI::IntCoord(0, 0, 1, 1),
                                       MyGUI::Align::Default, "Main", kCatcherName);
        if (g_catcher == 0)
        {
            Log::Write("Cursor: could not create the key catcher; no keyboard cursor.");
            return false;
        }

        g_catcher->setNeedMouseFocus(false);
        g_catcher->setNeedKeyFocus(true);
        g_catcher->setVisible(true);
        g_catcher->eventKeyButtonPressed += MyGUI::newDelegate(OnKey);
        return true;
    }

    bool Wire()
    {
        if (g_wired)
        {
            return true;
        }

        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        MyGUI::WidgetManager* widgets = MyGUI::WidgetManager::getInstancePtr();
        if (gui == 0 || widgets == 0)
        {
            return false;
        }

        gui->eventFrameStart += MyGUI::newDelegate(OnFrame);
        widgets->registerUnlinker(&g_unlinker);
        g_wired = true;
        return true;
    }
}

namespace Cursor
{
    void Register(MyGUI::Widget* root, const char* screenKey,
                  const char* titleSuffix, int priority, bool modalScreen,
                  MyGUI::Widget* backWidget, VisibilityTest visibilityTest,
                  void* visibilityContext, const std::string& prologue,
                  FrameHandler frameHandler, KeyHandler keyHandler, Profile profile)
    {
        try
        {
            if (root == 0)
            {
                Log::Write("Cursor: asked to register a screen with no root; ignoring.");
                return;
            }

            Keys::Init();
            if (!EnsureCatcher() || !Wire())
            {
                if (!prologue.empty())
                {
                    Speech::Say(prologue, Speech::Queued, "startup");
                }
                return;
            }

            Screen* existing = ScreenFor(root);
            if (existing == 0)
            {
                Screen screen;
                screen.root = root;
                g_screens.push_back(screen);
                existing = &g_screens.back();
            }

            existing->screenKey = screenKey != 0 ? screenKey : "";
            existing->titleSuffix = titleSuffix != 0 ? titleSuffix : "";
            existing->priority = priority;
            existing->modalScreen = modalScreen;
            existing->backWidget = backWidget;
            existing->visibilityTest = visibilityTest;
            existing->visibilityContext = visibilityContext;
            existing->prologue = prologue;
            existing->serial = ++g_serial;
            existing->frameHandler = frameHandler;
            existing->keyHandler = keyHandler;
            existing->profile = profile;

            Log::Write("Cursor: registered " +
                       (!existing->screenKey.empty() ? existing->screenKey : std::string("a rendered window")) + ".");
        }
        catch (...)
        {
            Log::Write("Cursor: failed while registering a screen.");
        }
    }

    void Detach()
    {
        try
        {
            StopEditing(false);
            ReleaseFocus();
            GameplayControl(false, true);
        }
        catch (...)
        {
        }

        g_screens.clear();
        g_root = 0;
        g_items.clear();
        g_index = 0;
        g_announced = false;
        g_stoodDown = false;
    }

    bool OwnsGameplay()
    {
        Screen* screen = BestVisibleScreen();
        return GameplayInput::HeldBy(GameplayInput::Screen) ||
               (screen != 0 && (screen->keyHandler != 0 || screen->profile != Generic));
    }

    bool OwnsConfirmation()
    {
        Screen* screen = BestVisibleScreen();
        return screen != NULL && screen->profile == Confirmation;
    }
}
