// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#define WTTB_GAME_CONTEXT_GUI
#include "Game.h"
#include "ContextGui.h"
#include "Widgets.h"
#include <algorithm>

namespace
{
    bool Visible(MyGUI::Widget* widget)
    {
        // In Kenshi's MyGUI, inherited state describes the ancestors only.
        // A hidden root can still report getInheritedVisible() == true.
        return widget != NULL && widget->getVisible() && widget->getInheritedVisible();
    }

    bool Enabled(MyGUI::Widget* widget)
    {
        return widget != NULL && widget->getEnabled() && widget->getInheritedEnabled();
    }

    bool Before(MyGUI::Widget* a, MyGUI::Widget* b)
    {
        return a->getAbsoluteTop() != b->getAbsoluteTop()
            ? a->getAbsoluteTop() < b->getAbsoluteTop()
            : a->getAbsoluteLeft() < b->getAbsoluteLeft();
    }

    void Buttons(MyGUI::Widget* root, std::vector<MyGUI::Widget*>& rows)
    {
        if (!Visible(root)) return;
        // The native producer stores the task as int on the actual button.
        // Never identify a command by translated text or the shared orders
        // vector: the second panel can have a different target and task list.
        if (root->getTypeName() == "Button" && root->getUserData<int>(false) != NULL)
            rows.push_back(root);
        for (size_t i = 0; i < root->getChildCount(); ++i)
            Buttons(root->getChildAt(i), rows);
    }

    void Values(MyGUI::Widget* root, std::vector<MyGUI::Widget*>& values)
    {
        if (!Visible(root) ||
            root->getTypeName() == "Button") return;
        if (root->getTypeName() == "TextBox") values.push_back(root);
        for (size_t i = 0; i < root->getChildCount(); ++i)
            Values(root->getChildAt(i), values);
    }

    MyGUI::Widget* Resolve(ContextMenuGUI* menu, const ContextGui::Row& row)
    {
        if (ContextGui::Root(menu) == NULL ||
            menu->contextMenuTarget.toString() != row.target) return NULL;
        std::vector<MyGUI::Widget*> buttons;
        Buttons(menu->optionsList, buttons);
        for (size_t i = 0; i < buttons.size(); ++i)
            if (buttons[i]->getName() == row.widget &&
                *buttons[i]->getUserData<int>(false) == row.task) return buttons[i];
        return NULL;
    }
}

namespace ContextGui
{
    std::string Target(ContextMenuGUI* menu)
    {
        return menu != NULL ? menu->contextMenuTarget.toString() : std::string();
    }

    MyGUI::Widget* Root(ContextMenuGUI* menu)
    {
        if (menu == NULL) return NULL;
        MyGUI::Widget* root = menu->getMainWidget();
        return Visible(root) ? root : NULL;
    }

    void Read(ContextMenuGUI* menu, int panel, std::vector<Row>& rows)
    {
        if (Root(menu) == NULL) return;
        std::vector<MyGUI::Widget*> buttons;
        Buttons(menu->optionsList, buttons);
        std::stable_sort(buttons.begin(), buttons.end(), Before);
        for (size_t i = 0; i < buttons.size(); ++i)
        {
            MyGUI::Widget* button = buttons[i];
            Row row;
            row.panel = panel;
            row.task = *button->getUserData<int>(false);
            row.target = menu->contextMenuTarget.toString();
            row.owner = Widgets::Caption(menu->nameText);
            row.widget = button->getName();
            row.label = Widgets::Caption(button);
            row.enabled = Enabled(button);
            // The template names its percentage Value, but show() creates
            // unnamed TextBoxes. Read the real siblings by type/geometry.
            std::vector<MyGUI::Widget*> values;
            Values(button->getParent(), values);
            std::stable_sort(values.begin(), values.end(), Before);
            for (size_t j = 0; j < values.size(); ++j)
            {
                const std::string value = Widgets::Caption(values[j]);
                if (!value.empty()) row.label += ", " + value;
            }
            if (!row.label.empty()) rows.push_back(row);
        }
    }

    bool Focus(ContextMenuGUI* menu, const Row& row)
    {
        MyGUI::Widget* selected = Resolve(menu, row);
        if (Root(menu) == NULL) return false;
        std::vector<MyGUI::Widget*> buttons;
        Buttons(menu->optionsList, buttons);
        for (size_t i = 0; i < buttons.size(); ++i)
            static_cast<MyGUI::Button*>(buttons[i])->setStateSelected(buttons[i] == selected);
        return selected != NULL;
    }

    bool Hovered(ContextMenuGUI* menu, const Row& row)
    {
        MyGUI::Widget* button = Resolve(menu, row);
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (button == NULL || input == NULL) return false;
        for (MyGUI::Widget* at = input->getMouseFocusWidget(); at != NULL; at = at->getParent())
            if (at == button) return true;
        return false;
    }

    bool Activate(ContextMenuGUI* menu, const Row& row)
    {
        MyGUI::Widget* button = Resolve(menu, row);
        if (!Enabled(button)) return false;
        // Native release callback; the button's int and panel's hand are the
        // exact operands used by Kenshi. It also dismisses the live menu.
        menu->optionSelected(button, button->getAbsoluteLeft(), button->getAbsoluteTop(),
                             MyGUI::MouseButton::Right);
        return true; // Do not touch the menu/button after the callback.
    }
}
