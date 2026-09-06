// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Trade.h"
#include "Cursor.h"
#include "Descriptions.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"

#include <algorithm>
#include <set>
#include <vector>

namespace
{
    struct Row
    {
        hand item;
        std::string section;
        std::string name;
        std::string text;
        bool bag;
    };

    // Borrowed only during a call. Resolve through the live character GUI and
    // its native partners each time; shop stock is NOT Character::inventory.
    struct Session
    {
        Character* player;
        Character* trader;
        RootObject* merchant;
        InventoryGUI* own;
        InventoryGUI* shop;
        InventoryGUI* bag;
        Session() : player(NULL), trader(NULL), merchant(NULL), own(NULL), shop(NULL), bag(NULL) {}
    };

    std::vector<Row> g_rows[2]; // buy, sell
    hand g_player;
    hand g_merchant;
    size_t g_side = 0;
    size_t g_index = 0;
    bool g_open = false;
    bool g_suppressed = false;
    int g_playerCash = 0;
    int g_shopCash = 0;

    bool Resolve(Session& out)
    {
        if (::ou == NULL || ::ou->player == NULL) return false;
        out.player = ::ou->player->selectedCharacter.getCharacter();
        if (out.player == NULL || !out.player->isPlayerCharacter()) return false;
        Inventory* inventory = out.player->getInventory();
        out.own = inventory == NULL ? NULL : inventory->getInventoryGUI();
        if (out.own == NULL || !out.own->isVisible()) return false;
        out.merchant = InventoryGUI::isTradingForMoney_static();
        if (out.merchant == NULL) return false;
        InventoryGUI* otherBag = NULL;
        out.own->getTrader1Trader2(out.shop, otherBag);
        if (out.shop == NULL || out.shop == out.own || !out.shop->isVisible() ||
            out.shop->getCallbackObject() != out.merchant ||
            !out.own->isTradingForMoney(out.shop) ||
            out.own->getInventory() == NULL || out.shop->getInventory() == NULL)
            return false;
        // InventoryTraderGUI's callback object is a ShopTrader wrapper. Its
        // getHandle() is not the identity of the NPC in the world. The virtual
        // character accessor explicitly unwraps it (native RVA 0x70C970).
        out.trader = out.shop->getCallbackCharacter();
        if (out.trader == NULL) return false;
        ContainerItem* bag = out.own->getBackpack();
        Inventory* contents = bag == NULL ? NULL : bag->getInventory();
        out.bag = contents == NULL ? NULL : contents->getInventoryGUI();
        // A bag participates only if Kenshi registered it as a paid partner.
        if (out.bag != NULL && (!out.bag->isVisible() ||
            !out.bag->isTradingForMoney(out.shop))) out.bag = NULL;
        return true;
    }

    bool SameSession(const Session& session)
    {
        const bool same = g_player.isValid() && g_merchant.isValid() &&
            g_player.getCharacter() == session.player &&
            g_merchant.getCharacter() == session.trader;
        if (!same)
            Log::Write("Trade: participant identity changed; player " + g_player.toString() +
                " -> " + session.player->getHandle().toString() + ", trader " +
                g_merchant.toString() + " -> " + session.trader->getHandle().toString() + ".");
        return same;
    }

    void Say(const std::string& text)
    {
        Speech::Say(text, Speech::Interrupt, "trade");
    }

    std::string Append(const std::string& a, const std::string& b)
    {
        return a.empty() ? b : (b.empty() ? a : L10n::Format("pack.append", a, b));
    }

    std::string Prices(Item* item)
    {
        // Keep the game's labels, regional modifiers and buyback information.
        // getValueSingle alone misses the buyback polarity in RClickAutoTrade.
        Ogre::vector<StringPair>::type lines;
        item->getTooltipTradeValue(lines);
        item->getBuyBackGUIInfo(lines);
        std::string text;
        for (size_t i = 0; i < lines.size(); ++i)
        {
            const std::string label = Text::Clean(lines[i].s1);
            const std::string value = Text::Clean(lines[i].s2);
            text = Append(text, label.empty() ? value :
                (value.empty() ? label : L10n::Format("pack.join", label, value)));
        }
        return text.empty() ? L10n::T("trade.price_unavailable") : text;
    }

    void ReadRows(InventoryGUI* gui, bool bag, std::vector<Row>& out)
    {
        if (gui == NULL) return;
        Inventory* inventory = gui->getInventory();
        if (inventory == NULL) return;
        std::set<Item*> seen;
        lektor<InventorySection*>& sections = inventory->getAllSections();
        for (unsigned s = 0; s < sections.size(); ++s)
        {
            InventorySection* section = sections[s];
            if (section == NULL || !section->getEnabled()) continue;
            const Ogre::vector<InventorySection::SectionItem>::type& items = section->getItems();
            Log::Write("Trade: section '" + section->name + "', " +
                       Text::Number(items.size()) + " entries.");
            for (size_t i = 0; i < items.size(); ++i)
            {
                Item* item = items[i].item;
                if (item == NULL || !seen.insert(item).second) continue;
                Row row;
                row.item = item->getHandle();
                row.section = section->name;
                row.bag = bag;
                row.name = Text::Clean(item->getName());
                if (row.name.empty()) row.name = L10n::T("pack.unnamed");
                row.text = Append(row.name, L10n::Format("pack.stack", Text::Signed(item->quantity)));
                if (section->isAnEquippedItemSection || section->containerSlot)
                    row.text = Append(row.text, L10n::T("pack.equipped"));
                if (bag) row.text = Append(row.text, L10n::T("trade.in_bag"));
                row.text = Append(row.text, Prices(item));
                Log::Write("Trade: " + row.text + " at " + Text::Signed(items[i].x) +
                           "," + Text::Signed(items[i].y) + ".");
                out.push_back(row);
            }
        }
    }

    std::string Balances(const Session& session)
    {
        return L10n::Format("trade.balances",
            Text::Signed(session.own->getInventory()->getMoney()),
            session.merchant->getName(),
            Text::Signed(session.shop->getInventory()->getMoney()));
    }

    void Build(const Session& session)
    {
        g_playerCash = session.own->getInventory()->getMoney();
        g_shopCash = session.shop->getInventory()->getMoney();
        g_rows[0].clear();
        g_rows[1].clear();
        ReadRows(session.shop, false, g_rows[0]);
        ReadRows(session.own, false, g_rows[1]);
        if (session.bag != session.own) ReadRows(session.bag, true, g_rows[1]);
        g_index = (std::min)(g_index, g_rows[g_side].size());
        Log::Write("Trade: snapshot " + Text::Number(g_rows[0].size()) + " buy, " +
                   Text::Number(g_rows[1].size()) + " sell. " + Balances(session));
    }

    void Announce(const std::string& prefix = std::string())
    {
        std::string text;
        if (g_index == 0)
        {
            text = L10n::Format(g_side == 0 ? "trade.buy_list" : "trade.sell_list",
                               Text::Number(g_rows[g_side].size()));
            text = Append(text, L10n::Format("trade.guide", Keys::KeyFor(Keys::Activate),
                Keys::KeyFor(Keys::Describe), Keys::KeyFor(Keys::Back)));
        }
        else
        {
            text = g_rows[g_side][g_index - 1].text;
            text = Append(text, Ring::Position(g_index, g_rows[g_side].size()));
        }
        Say(Append(prefix, text));
    }

    void Close(int code, bool announce, const char* reason = "reset or user request")
    {
        if (!g_open) return;
        g_open = false;
        g_rows[0].clear();
        g_rows[1].clear();
        Modal::Leave(code);
        Log::Write(std::string("Trade: accessible session closed: ") + reason + ".");
        if (announce) Say(L10n::T("trade.closed"));
    }

    const char* Error(InventoryGUI::TradeResult::Enum value)
    {
        switch (value)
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

    Item* ResolveRow(const Row& row, InventoryGUI* gui, int& x, int& y)
    {
        Item* item = row.item.isValid() ? row.item.getItem() : NULL;
        Inventory* inventory = gui == NULL ? NULL : gui->getInventory();
        InventorySection* section = inventory == NULL ? NULL : inventory->getSection(row.section);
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

    void Execute(Session& session)
    {
        if (g_index == 0) { Announce(); return; }
        const Row row = g_rows[g_side][g_index - 1];
        InventoryGUI* from = g_side == 0 ? session.shop : (row.bag ? session.bag : session.own);
        InventoryGUI* to = g_side == 0 ? session.own : session.shop;
        int x = 0, y = 0;
        Item* item = ResolveRow(row, from, x, y);
        if (item == NULL || !from->isTradingForMoney(to))
        {
            Build(session);
            Announce(L10n::T("trade.changed"));
            return;
        }
        const int quantityBefore = item->quantity;
        const int playerBefore = session.own->getInventory()->getMoney();
        const int shopBefore = session.shop->getInventory()->getMoney();
        // One unit, with theft/uniform/contraband checks and native feedback
        // enabled. The native function splits and restores stacks itself and
        // only charges after insertion. Never edit stock or money here.
        const InventoryGUI::TradeResult result =
            from->RClickAutoTrade(row.section, x, y, to, true, true);
        // It may have merged/deleted the item or opened a native dialog. Do
        // not dereference any old pointer after the call.
        Session after;
        if (!Resolve(after) || !SameSession(after))
        {
            Close(0, true, "session ended during the native transaction");
            return;
        }
        const int playerAfter = after.own->getInventory()->getMoney();
        const int shopAfter = after.shop->getInventory()->getMoney();
        int ignoredX = 0, ignoredY = 0;
        InventoryGUI* afterFrom = g_side == 0 ? after.shop : (row.bag ? after.bag : after.own);
        Item* remaining = ResolveRow(row, afterFrom, ignoredX, ignoredY);
        const int moved = quantityBefore - (remaining == NULL ? 0 : remaining->quantity);
        Log::Write("Trade: native result " + Text::Signed(result.value) + " for '" + row.name +
            "', source count " + Text::Signed(quantityBefore) + " -> " +
            Text::Signed(quantityBefore - moved) + ", player cash " + Text::Signed(playerBefore) +
            " -> " + Text::Signed(playerAfter) + ", merchant cash " + Text::Signed(shopBefore) +
            " -> " + Text::Signed(shopAfter) + ".");
        std::string outcome = L10n::T(Error(result.value));
        if (result.value == InventoryGUI::TradeResult::OK)
        {
            const int paid = g_side == 0 ? playerBefore - playerAfter : playerAfter - playerBefore;
            const bool cashMatches = static_cast<long long>(playerBefore) + shopBefore ==
                                     static_cast<long long>(playerAfter) + shopAfter;
            outcome = moved == 1 && paid >= 0 && cashMatches ?
                L10n::Format(g_side == 0 ? "trade.bought" : "trade.sold", row.name, Text::Signed(paid)) :
                L10n::T("trade.unconfirmed");
        }
        Build(after);
        Announce(outcome);
    }
}

namespace Trade
{
    bool IsOpen() { return g_open; }

    void Tick(bool canQuery)
    {
        try
        {
            Session session;
            if (!Resolve(session))
            {
                Close(0, true, "native paid session is no longer visible or valid");
                g_suppressed = false;
                return;
            }
            if (g_open)
            {
                if (!SameSession(session)) Close(0, true, "participants changed");
                else if (canQuery && !Cursor::OwnsGameplay() &&
                    (g_playerCash != session.own->getInventory()->getMoney() ||
                     g_shopCash != session.shop->getInventory()->getMoney()))
                {
                    // A native confirmation dialog may complete a sale after
                    // RClickAutoTrade has returned. Refresh when it hands back
                    // the keyboard, without claiming our call performed it.
                    Build(session);
                    Announce();
                }
                return;
            }
            if (!canQuery || g_suppressed || Cursor::OwnsGameplay() || Modal::Holder() != NULL) return;
            if (!Modal::Enter("trade")) return;
            g_open = true;
            g_player = session.player->getHandle();
            g_merchant = session.trader->getHandle();
            Log::Write("Trade: session opened; player " + g_player.toString() +
                ", trader " + g_merchant.toString() + ", wrapper handle " +
                session.merchant->getHandle().toString() + ".");
            if (!SameSession(session))
            {
                // An unresolvable identity cannot become valid by repeatedly
                // announcing the same shop. Retry only after native closure.
                g_suppressed = true;
                Close(0, false, "participant handles could not be resolved at opening");
                Say(L10n::T("trade.unavailable"));
                return;
            }
            g_side = g_index = 0;
            // Ask the game to expose/register the worn backpack, so its stock
            // can use the same paid transfer path as the body inventory.
            if (session.own->getBackpack() != NULL)
            {
                session.own->showBackpack(true);
                Session refreshed;
                if (!Resolve(refreshed) || !SameSession(refreshed))
                {
                    Close(0, true, "session changed while opening backpack");
                    return;
                }
                session = refreshed;
            }
            Build(session);
            Announce(L10n::Format("trade.opened", session.merchant->getName()));
        }
        catch (...)
        {
            Close(0, false, "exception while reading session");
            g_suppressed = true;
            Log::Write("Trade: failed to read the paid session.");
            Say(L10n::T("trade.unavailable"));
        }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            Session session;
            if (!g_open) return;
            if (!Resolve(session) || !SameSession(session))
            {
                Close(code, true, "session validation failed before key handling");
                return;
            }
            const Keys::Action action = Keys::Of(code, shift);
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            if (verb == Keys::TimeMoney) { Say(Balances(session)); return; }
            if (control || alt) return;
            if (action == Keys::Back)
            {
                // The native close button queues the window's removal; no
                // GUI pointer is used after it. Suppress reopening meanwhile.
                g_suppressed = true;
                session.shop->windowButtonPressed(NULL, "close");
                Close(code, true);
            }
            else if (verb == Keys::Describe && g_index != 0)
            {
                const Row& row = g_rows[g_side][g_index - 1];
                int x = 0, y = 0;
                Item* item = ResolveRow(row, g_side == 0 ? session.shop :
                    (row.bag ? session.bag : session.own), x, y);
                const std::string text = Descriptions::Read(item);
                Say(text.empty() ? L10n::T("trade.no_description") : text);
            }
            else if (action == Keys::Activate) Execute(session);
            else if (action == Keys::Increase || action == Keys::Decrease ||
                     action == Keys::SectionNext || action == Keys::SectionPrevious)
            {
                g_side = 1 - g_side;
                g_index = 0;
                Build(session);
                Announce();
            }
            else if (Ring::Move(action, g_index, g_rows[g_side].size()) || action == Keys::Repeat)
                Announce();
        }
        catch (...)
        {
            Close(code, false, "exception while handling input");
            g_suppressed = true;
            Log::Write("Trade: failed to handle input; session released.");
            Say(L10n::T("trade.unavailable"));
        }
    }

    void Reset()
    {
        Close(0, false);
        g_suppressed = false;
    }
}
