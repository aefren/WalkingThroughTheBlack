// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>

class hand;
class Item;
class InventoryGUI;

namespace InventoryAccess
{
    // Borrowed only for the duration of the caller's UI-thread operation.
    Item* ResolveItem(const hand& item, const std::string& section,
                      InventoryGUI* gui, int& x, int& y);
    std::string SectionName(const std::string& raw);
    const char* ErrorKey(int result);
}
