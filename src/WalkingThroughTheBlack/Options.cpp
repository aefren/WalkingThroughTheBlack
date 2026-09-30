// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Options.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Panels.h"
#include "Text.h"

namespace
{
    // Native OptionsWindow::create and setKey use category 25 for bindings.
    const int kBindingsCategory = 25;
    MyGUI::EditBox* g_numericEdit = NULL;
    std::string g_numericBefore;
    MyGUI::EventPair<MyGUI::EventHandle_WidgetVoid, MyGUI::EventHandle_EditPtr> g_numericChanged;

    std::string Label(DataPanelLine* line)
    {
        const std::string caption = Widgets::Caption(line->w1);
        return caption.empty() ? line->s1 : caption;
    }

    std::string Description(DataPanelLine* line)
    {
        std::string result = Panels::Description(line->w1);
        if (result.empty()) result = Panels::Description(line->w2);
        for (int i = 0; result.empty() && i < line->getNumWidgets(); ++i)
            result = Panels::Description(line->getWidget(i));
        return result;
    }

    void Append(MyGUI::Widget* root, MyGUI::Widget* widget,
                const std::string& label, const std::string& description,
                Widgets::List& out)
    {
        Widgets::Item item;
        if (!Widgets::Read(root, widget, item)) return;
        if (!label.empty())
        {
            if (item.control == Widgets::ControlEdit)
                item.value = Widgets::Caption(widget);
            item.label = label;
        }
        item.description = description;
        if (!item.actionable && item.label.empty() && item.value.empty()) return;
        out.push_back(item);
    }

    void ReadLine(MyGUI::Widget* root, DataPanelLine* line,
                  bool bindingsPanel, Widgets::List& out)
    {
        if (line == NULL) return;
        const std::string label = Label(line);
        const std::string description = Description(line);
        switch (line->getType())
        {
        case DataPanelLine::DPL_CHECK:
        {
            DataPanelLine_CheckBox* check = static_cast<DataPanelLine_CheckBox*>(line);
            const size_t before = out.size();
            const std::string caption = Widgets::Caption(check->text);
            Append(root, check->button, caption.empty() ? label : caption, description, out);
            if (out.size() != before)
                out.back().state = L10n::T(check->button->getStateSelected() ?
                    "state.checked" : "state.unchecked");
            break;
        }
        case DataPanelLine::DPL_EDIT:
        {
            DataPanelLine_SliderEditable* slider = static_cast<DataPanelLine_SliderEditable*>(line);
            const std::string name = Widgets::Caption(slider->nameText);
            const size_t before = out.size();
            Append(root, slider->sliderBar, name.empty() ? label : name, description, out);
            if (out.size() != before) out.back().value = Widgets::Caption(slider->valueEditBox);
            // Keep exact numeric entry reachable as well as arrow adjustment.
            Append(root, slider->valueEditBox, name.empty() ? label : name, description, out);
            break;
        }
        case DataPanelLine::DPL_SLIDER:
            Append(root, static_cast<DataPanelLine_Slider*>(line)->slider,
                   label, description, out);
            break;
        case DataPanelLine::DPL_DROPBOX:
        {
            DataPanelLine_DropBox* drop = static_cast<DataPanelLine_DropBox*>(line);
            Append(root, drop->listBox, label, description, out);
            if (drop->hasGoBox) Append(root, drop->goBox, std::string(), description, out);
            break;
        }
        case DataPanelLine::DPL_BUTTON:
            Append(root, static_cast<DataPanelLine_Button*>(line)->button,
                   std::string(), description, out);
            break;
        case DataPanelLine::DPL_TEXT:
            Append(root, static_cast<DataPanelLine_Text*>(line)->editBox,
                   std::string(), description, out);
            break;
        case DataPanelLine::DPL_TEXT_EDIT:
            Append(root, static_cast<DataPanelLine_TextEditable*>(line)->editBox,
                   label, description, out);
            break;
        case DataPanelLine::DPL_CUSTOM:
            if (bindingsPanel)
            {
                DataPanelLine_KeyConfig* binding = static_cast<DataPanelLine_KeyConfig*>(line);
                MyGUI::Button* buttons[] = { binding->btn0, binding->btn1 };
                for (size_t slot = 0; slot < 2; ++slot)
                {
                    const size_t before = out.size();
                    Append(root, buttons[slot], L10n::Format("options.binding_slot", label,
                        Text::Number(slot + 1)), description, out);
                    if (out.size() != before)
                    {
                        out.back().value = Widgets::Caption(buttons[slot]);
                        if (Text::Clean(out.back().value).empty())
                            out.back().value = L10n::T("options.unbound");
                        out.back().state.clear();
                    }
                }
                break;
            }
            // Unknown custom rows remain discoverable, never silently dropped.
        default:
            Append(root, line->w1, std::string(), description, out);
            Append(root, line->w2, std::string(), description, out);
            for (int i = 0; i < line->getNumWidgets(); ++i)
            {
                MyGUI::Widget* widget = line->getWidget(i);
                if (widget != line->w1 && widget != line->w2)
                    Append(root, widget, std::string(), description, out);
            }
            break;
        }
    }
}

namespace Options
{
    void Scan(NewGameOptionsWindow* window, Widgets::List& items, Widgets::Sections& sections)
    {
        Widgets::List next;
        Widgets::Sections groups;
        if (window == NULL)
        {
            items.swap(next);
            sections.swap(groups);
            return;
        }

        MyGUI::Widget* root = window->mMainWidget;
        DatapanelGUI* panel = window->optionsPanel;
        if (panel != NULL)
        {
            const int category = panel->getCurrentCategory();
            const int count = panel->getNumLines(category);
            for (int i = 0; i < count; ++i)
                ReadLine(root, panel->getLineByNum(category, i), false, next);
        }
        else
        {
            Widgets::ScanOptions(root, next, groups);
        }
        if (!next.empty() && groups.empty())
        {
            Widgets::Section section;
            section.count = next.size();
            groups.push_back(section);
        }
        items.swap(next);
        sections.swap(groups);
    }

    void BeginNumericEdit(OptionsWindow* window, MyGUI::Widget* widget)
    {
        FinishNumericEdit(false);
        if (window == NULL || widget == NULL || window->tabs == NULL ||
            window->tabs->getIndexSelected() >= window->tabs->getItemCount()) return;
        DatapanelGUI** stored = window->tabs->getItemDataAt<DatapanelGUI*>(
            window->tabs->getIndexSelected(), false);
        if (stored == NULL || *stored == NULL) return;
        DatapanelGUI* panel = *stored;
        const int category = panel->getCurrentCategory();
        for (int i = 0; i < panel->getNumLines(category); ++i)
        {
            DataPanelLine* line = panel->getLineByNum(category, i);
            if (line == NULL || line->getType() != DataPanelLine::DPL_EDIT) continue;
            DataPanelLine_SliderEditable* slider = static_cast<DataPanelLine_SliderEditable*>(line);
            if (slider->valueEditBox != widget) continue;
            g_numericBefore = Widgets::Caption(widget);
            g_numericEdit = slider->valueEditBox;
            // MyGUI CMultiDelegate assignment transfers ownership, leaving the
            // source empty. Keep BOTH EventPair signatures, never clear or replace
            // the game's delegates. Kenshi clamps and refreshes on every character;
            // temporarily lend the text box to the player, then validate once.
            g_numericChanged = g_numericEdit->eventEditTextChange;
            Log::Write("Options: deferred numeric validation for '" + widget->getName() + "'.");
            return;
        }
    }

    void FinishNumericEdit(bool commit)
    {
        if (g_numericEdit == NULL) return;
        MyGUI::EditBox* edit = g_numericEdit;
        const std::string text = Widgets::Caption(edit);
        // Empty input cancels, rather than letting native parseReal turn it into zero.
        const bool apply = commit && !Text::Clean(text).empty();
        if (!apply) edit->setCaption(g_numericBefore);
        edit->eventEditTextChange = g_numericChanged;
        g_numericEdit = NULL;
        g_numericBefore.clear();
        Log::Write(std::string("Options: numeric ") + (apply ? "commit '" : "cancel '") +
            edit->getName() + "', submitted '" + text + "'.");
        // Clear our borrowed pointer before native callbacks can rebuild the GUI.
        if (apply) edit->eventEditTextChange(edit);
    }

    bool NumericEditing() { return g_numericEdit != NULL; }

    void Unlink(MyGUI::Widget* widget)
    {
        if (widget != g_numericEdit) return;
        g_numericEdit = NULL;
        g_numericBefore.clear();
        // The owner is being destroyed. Dispose of delegates without invoking them.
        g_numericChanged.m_eventObsolete.clear();
        g_numericChanged.m_event.clear();
    }

    void Scan(OptionsWindow* window, Widgets::List& items, Widgets::Sections& sections)
    {
        MyGUI::Widget* root = window->mMainWidget;
        Widgets::List next;
        DatapanelGUI* panel = NULL;
        if (window->tabs != NULL && window->tabs->getIndexSelected() < window->tabs->getItemCount())
        {
            // OptionsWindow stores its datapanel pointer on each TabItem.
            // Its own hide() reads that same Any before destroying the panel.
            // Borrow it for this scan only; never retain panels across calls.
            DatapanelGUI** stored = window->tabs->getItemDataAt<DatapanelGUI*>(
                window->tabs->getIndexSelected(), false);
            if (stored != NULL) panel = *stored;
            Widgets::Item selector;
            selector.widget = window->tabs;
            selector.control = Widgets::ControlTabs;
            selector.role = "role.tab";
            selector.actionable = true;
            selector.enabled = window->tabs->getInheritedEnabled();
            selector.label = window->tabs->getItemNameAt(window->tabs->getIndexSelected()).asUTF8();
            selector.state = L10n::Format("ui.option_position",
                Text::Number(window->tabs->getIndexSelected() + 1),
                Text::Number(window->tabs->getItemCount()));
            next.push_back(selector);
        }
        if (panel != NULL)
        {
            const int category = panel->getCurrentCategory();
            const int count = panel->getNumLines(category);
            for (int i = 0; i < count; ++i)
                ReadLine(root, panel->getLineByNum(category, i),
                         panel == window->keysDatapanel, next);
        }
        if (panel == NULL)
        {
            Widgets::Sections fallbackSections;
            Widgets::ScanOptions(root, next, fallbackSections);
        }
        else
        {
            Append(root, Widgets::Find(root, "DefaultButton"), std::string(), std::string(), next);
            Append(root, Widgets::Find(root, "CloseButton"), std::string(), std::string(), next);
        }
        Widgets::Sections groups;
        if (!next.empty())
        {
            Widgets::Section section;
            section.count = next.size();
            groups.push_back(section);
        }
        items.swap(next);
        sections.swap(groups);
    }

    bool IsBinding(OptionsWindow* window, MyGUI::Widget* widget)
    {
        if (window == NULL || widget == NULL || window->keysDatapanel == NULL) return false;
        DatapanelGUI* panel = window->keysDatapanel;
        const int count = panel->getNumLines(kBindingsCategory);
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(kBindingsCategory, i);
            if (line == NULL || line->getType() != DataPanelLine::DPL_CUSTOM) continue;
            DataPanelLine_KeyConfig* binding = static_cast<DataPanelLine_KeyConfig*>(line);
            if (binding->btn0 == widget || binding->btn1 == widget) return true;
        }
        return false;
    }

    bool KeysDown()
    {
        if (::key == NULL || ::key->keyboard == NULL) return true;
        for (int code = 1; code < 256; ++code)
            if (::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(code))) return true;
        return false;
    }

    void ReadBindings(OptionsWindow* window, Bindings& result)
    {
        result.clear();
        if (window->keysDatapanel == NULL) return;
        DatapanelGUI* panel = window->keysDatapanel;
        const int count = panel->getNumLines(kBindingsCategory);
        for (int i = 0; i < count; ++i)
        {
            DataPanelLine* line = panel->getLineByNum(kBindingsCategory, i);
            if (line == NULL || line->getType() != DataPanelLine::DPL_CUSTOM) continue;
            DataPanelLine_KeyConfig* binding = static_cast<DataPanelLine_KeyConfig*>(line);
            const std::string first = Widgets::Caption(binding->btn0);
            const std::string second = Widgets::Caption(binding->btn1);
            result.push_back(Label(line) + ", " +
                (Text::Clean(first).empty() ? L10n::T("options.unbound") : first) + ", " +
                (Text::Clean(second).empty() ? L10n::T("options.unbound") : second));
        }
    }

    std::string ChangedBindings(OptionsWindow* window, const Bindings& before)
    {
        Bindings after;
        ReadBindings(window, after);
        std::string changes;
        for (size_t i = 0; i < after.size(); ++i)
            if (i >= before.size() || after[i] != before[i])
                changes += (changes.empty() ? "" : ". ") + after[i];
        return changes.empty() ? L10n::T("options.binding_unchanged") :
            L10n::Format("options.binding_changed", changes);
    }
}
