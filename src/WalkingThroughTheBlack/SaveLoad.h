// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include "Widgets.h"

namespace SaveLoad
{
    void Scan(MyGUI::Widget* root, Widgets::List& items, Widgets::Sections& sections);
    bool Select(const Widgets::Item& item);
    std::string Details(MyGUI::Widget* root);
    void BeginEdit(MyGUI::Widget* widget);
    void FinishEdit(bool commit);
    void RestoreEdit();
    void Unlink(MyGUI::Widget* widget);
    bool Editing();
}
