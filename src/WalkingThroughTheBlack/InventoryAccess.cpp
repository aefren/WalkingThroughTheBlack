// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "InventoryAccess.h"
#include "Game.h"
#include "L10n.h"

namespace InventoryAccess
{
    Item* ResolveItem(const hand& handle, const std::string& raw,
                      InventoryGUI* gui, int& x, int& y)
    {
        Item* item = handle.isValid() ? handle.getItem() : NULL;
        Inventory* inventory = gui == NULL ? NULL : gui->getInventory();
        InventorySection* section = inventory == NULL ? NULL : inventory->getSection(raw);
        if (item == NULL || section == NULL || !section->getEnabled()) return NULL;
        const Ogre::vector<InventorySection::SectionItem>::type& items = section->getItems();
        for (size_t i = 0; i < items.size(); ++i)
        {
            if (items[i].item != item) continue;
            x = items[i].x;
            y = items[i].y;
            return section->getItemAt(x, y) == item ? item : NULL;
        }
        return NULL;
    }

    std::string SectionName(const std::string& raw)
    {
        if (raw.empty()) return L10n::T("pack.section_unnamed");
        const std::string key = "pack.section." + raw;
        const std::string translated = L10n::T(key.c_str());
        return translated == key ? raw : translated;
    }

    const char* ErrorKey(int result)
    {
        switch (result)
        {
        case InventoryGUI::TradeResult::OUT_OF_RANGE: return "trade.range";
        case InventoryGUI::TradeResult::NO_ROOM: return "trade.room";
        case InventoryGUI::TradeResult::CANT_AFFORD: return "trade.cash";
        case InventoryGUI::TradeResult::CANT_AFFORD_SHOPKEPPER: return "trade.shop_cash";
        case InventoryGUI::TradeResult::CANT_WEAR_ITEM: return "trade.wear";
        case InventoryGUI::TradeResult::INCOMPATIBLE_ITEM: return "trade.incompatible";
        case InventoryGUI::TradeResult::LOCKED: return "trade.locked";
        case InventoryGUI::TradeResult::THIEF_DETECTED: return "trade.thief";
        case InventoryGUI::TradeResult::SELLING_STOLEN_ITEM_DETECTED: return "trade.stolen";
        case InventoryGUI::TradeResult::ERROR_THATS_MINE: return "trade.mine";
        case InventoryGUI::TradeResult::ERROR_TARGET_CONSCIOUS: return "trade.conscious";
        case InventoryGUI::TradeResult::SMUGGLING_ONLY: return "trade.smuggling";
        case InventoryGUI::TradeResult::ILLEGAL_GOODS: return "trade.illegal";
        case InventoryGUI::TradeResult::UNIFORMS: return "trade.uniforms";
        case InventoryGUI::TradeResult::CONTAINER_NOT_EMPTY: return "trade.container";
        default: return "trade.unavailable";
        }
    }
}
