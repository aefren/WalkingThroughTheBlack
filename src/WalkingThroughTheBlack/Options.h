// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include "Widgets.h"
class OptionsWindow;
class NewGameOptionsWindow;

namespace Options
{
    void Scan(OptionsWindow* window, Widgets::List& items, Widgets::Sections& sections);
    void Scan(NewGameOptionsWindow* window, Widgets::List& items, Widgets::Sections& sections);
    bool IsBinding(OptionsWindow* window, MyGUI::Widget* widget);
    void BeginNumericEdit(OptionsWindow* window, MyGUI::Widget* widget);
    void FinishNumericEdit(bool commit);
    bool NumericEditing();
    void Unlink(MyGUI::Widget* widget);
    bool KeysDown();
    typedef std::vector<std::string> Bindings;
    void ReadBindings(OptionsWindow* window, Bindings& result);
    std::string ChangedBindings(OptionsWindow* window, const Bindings& before);
}
