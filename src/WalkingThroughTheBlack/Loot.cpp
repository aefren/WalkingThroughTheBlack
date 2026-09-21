// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "Loot.h"
#include "Config.h"
#include "Cursor.h"
#include "Descriptions.h"
#include "Game.h"
#include "InventoryAccess.h"
#include "Journal.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "LootReceipt.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include "World.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <float.h>
#include <set>
#include <vector>

namespace
{
    enum Phase { Idle, Requested, Opening, Browsing };
    const char kHolder[] = "loot";
    Phase g_phase = Idle;
    bool g_building = false;
    hand g_player, g_target;
    bool g_observing = false, g_nativePair = false;
    hand g_observeActor, g_observeTarget, g_observeSelection;
    std::string g_targetName;
    bool g_issued = false;
    bool g_suspended = false;
    bool g_pending = false;
    bool g_lastEligible = false;
    DWORD g_lastTick = 0;
    unsigned long long g_waited = 0;
    std::string g_lastProbe;
    size_t g_side = 0, g_index = 0;

    struct Row
    {
        hand item, owner;
        std::string section, name, text;
        bool bag;
    };
    std::vector<Row> g_rows[2]; // target, player
    struct Session
    {
        RootObject* owners[2];
        InventoryGUI* body[2];
        InventoryGUI* bag[2];
        Session()
        {
            for (int i = 0; i < 2; ++i) { owners[i] = NULL; body[i] = bag[i] = NULL; }
        }
    };
    struct Pending
    {
        LootReceipt::Snapshot source, destination;
        std::string item, name;
        bool deposit;
        Pending() : deposit(false) {}
    } g_transfer;

    bool CompanionExchange()
    {
        Character* target = g_target.isValid() ? g_target.getCharacter() : NULL;
        return !g_building && target != NULL && target->isPlayerCharacter();
    }

    const char* SessionKey(const char* key)
    {
        if (CompanionExchange())
        {
            const char* const keys[][2] = {
                { "loot.opening", "exchange.opening" },
                { "loot.opened", "exchange.opened" },
                { "loot.guide", "exchange.guide" },
                { "loot.closed", "exchange.closed" },
                { "loot.range", "exchange.range" },
                { "loot.deposit_range", "exchange.range" }
            };
            for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
                if (std::strcmp(key, keys[i][0]) == 0) return keys[i][1];
        }
        if (!g_building) return key;
        const char* const keys[][2] = {
            { "loot.opening", "resource.opening" },
            { "loot.opened", "resource.opened" },
            { "loot.target_list", "resource.target_list" },
            { "loot.guide", "resource.guide" },
            { "loot.deposited", "resource.deposited" },
            { "loot.deposit_unconfirmed", "resource.deposit_unconfirmed" },
            { "loot.deposit_main_only", "resource.deposit_main_only" },
            { "loot.deposit_range", "resource.deposit_range" },
            { "loot.own_readonly", "resource.own_readonly" },
            { "loot.closed", "resource.closed" },
            { "loot.unavailable", "resource.unavailable" },
            { "loot.open_failed", "resource.open_failed" },
            { "loot.bag_unavailable", "resource.bag_unavailable" },
            { "loot.range", "resource.range" },
            { "loot.gone", "resource.gone" },
            { "loot.selection_changed", "resource.selection_changed" },
            { "loot.busy", "resource.busy" }
        };
        for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
            if (std::strcmp(key, keys[i][0]) == 0) return keys[i][1];
        return key;
    }

    std::string SessionText(const char* key) { return L10n::T(SessionKey(key)); }

    std::string Append(const std::string& a, const std::string& b)
    {
        return a.empty() ? b : (b.empty() ? a : L10n::Format("pack.append", a, b));
    }

    void Say(const std::string& text)
    {
        Speech::Say(text, Speech::Interrupt, "loot");
    }

    void Event(const std::string& text)
    {
        Log::Write("Loot: " + text);
        Journal::Note(text);
        Say(text);
    }

    void Probe(const std::string& text)
    {
        if (text == g_lastProbe) return;
        g_lastProbe = text;
        Log::Write("Loot: native session " + text + ".");
    }

    // Only the public request that still names our exact pair may be cancelled.
    // Never close a different trade that replaced it during a native callback.
    bool OwnsNativeRequest()
    {
        return g_issued && ::gui != NULL &&
            ::gui->tradeA.toString() == g_player.toString() &&
            ::gui->tradeB.toString() == g_target.toString();
    }

    void End(const std::string& text, int key, bool nativeClose)
    {
        try
        {
            if (nativeClose && OwnsNativeRequest())
            {
                if (g_phase == Opening)
                    ::gui->showTradeWindow(g_player, g_target, TW_OFF);
                ::gui->closeTradeWindow();
            }
        }
        catch (...) { Log::Write("Loot: native close failed; releasing accessible controls."); }
        g_phase = Idle;
        g_nativePair = false;
        g_issued = g_pending = g_suspended = g_lastEligible = false;
        g_rows[0].clear();
        g_rows[1].clear();
        g_transfer = Pending();
        g_player.setNull();
        g_target.setNull();
        if (Modal::Holder() == kHolder) Modal::Leave(key);
        Log::Write("Loot: accessible session released.");
        if (!text.empty()) Event(text);
    }

    const char* Participants(Session& session)
    {
        if (::ou == NULL || ::ou->player == NULL || ::gui == NULL)
            return "loot.unavailable";
        Character* player = g_player.isValid() ? g_player.getCharacter() : NULL;
        session.owners[1] = player;
        session.owners[0] = g_target.isValid() ? g_target.getRootObject() : NULL;
        if (session.owners[0] == NULL) return "loot.gone";
        if (player == NULL || !player->isPlayerCharacter() ||
            (g_nativePair ? ::ou->player->selectedCharacter.toString() != g_observeSelection.toString() :
                           ::ou->player->selectedCharacter.getCharacter() != player))
            return "loot.selection_changed";
        if (session.owners[0] == player) return "loot.unavailable";
        if (g_building)
        {
            if (!Loot::CanOpenBuilding(g_target)) return "loot.unavailable";
        }
        else
        {
            Character* target = g_target.getCharacter();
            if (target == NULL) return "loot.gone";
            if (!g_nativePair && !target->isPlayerCharacter() &&
                !target->isDead() && !target->isUnconcious() && !target->isDown())
                return "loot.awake";
        }
        return NULL;
    }

    bool VisibleInventory(InventoryGUI* window)
    {
        return window != NULL && window->isVisible() &&
            window->getInventory() != NULL && window->getCallbackObject() != NULL;
    }

    bool Resolve(Session& session)
    {
        if (Participants(session) != NULL) return false;
        for (int side = 0; side < 2; ++side)
        {
            Inventory* inventory = session.owners[side]->getInventory();
            session.body[side] = inventory == NULL ? NULL : inventory->getInventoryGUI();
            if (!VisibleInventory(session.body[side]) ||
                session.body[side]->getInventory() != inventory ||
                session.body[side]->getCallbackObject() != session.owners[side])
            { Probe(side == 0 ? "waiting for target inventory" : "waiting for player inventory"); return false; }
            ContainerItem* backpack = session.body[side]->getBackpack();
            Inventory* contents = backpack == NULL ? NULL : backpack->getInventory();
            InventoryGUI* bag = contents == NULL ? NULL : contents->getInventoryGUI();
            if (VisibleInventory(bag) && bag->getInventory() == contents) session.bag[side] = bag;
        }
        // The SDK declares traders but does not export that global. Resolve
        // membership through reciprocal native queries instead: each body
        // must be returned as the other's registered partner. Only then ask
        // about payment (that native query assumes registered participants).
        for (int side = 0; side < 2; ++side)
        {
            InventoryGUI* other = NULL;
            InventoryGUI* otherBag = NULL;
            session.body[1 - side]->getTrader1Trader2(other, otherBag);
            if (other != session.body[side]) { Probe("partner mismatch"); return false; }
            if (session.bag[side] != otherBag) session.bag[side] = NULL;
        }
        if (session.body[0]->isTradingForMoney(session.body[1]) ||
            session.body[1]->isTradingForMoney(session.body[0]))
        { Probe("payment required"); return false; }
        Probe("both participants verified, no payment");
        return true;
    }

    bool InRange(const Session& session, int sourceSide)
    {
        return session.body[sourceSide]->isWithinRangeToTrade(session.owners[1 - sourceSide],
            session.body[sourceSide]->isStealing(session.body[1 - sourceSide]));
    }

    bool InPickupRange(const Session& session)
    {
        // Inspection is remote; taking an item needs current physical proximity.
        // Compare unrounded spatial distance, so height and the configured boundary
        // cannot be bypassed by the sonar's horizontal/rounded announcement.
        const Ogre::Vector3 player = session.owners[1]->getPosition();
        const Ogre::Vector3 target = session.owners[0]->getPosition();
        const double dx = static_cast<double>(player.x) - target.x;
        const double dy = static_cast<double>(player.y) - target.y;
        const double dz = static_cast<double>(player.z) - target.z;
        const double squared = dx * dx + dy * dy + dz * dz;
        const unsigned metres = Config::LootPickupMetres();
        const double scale = Config::SonarUnitsPerMetre();
        if (!_finite(squared) || scale <= 0.0 || metres == 0)
        {
            Log::Write("Loot: pickup distance unavailable for " + g_target.toString() + ".");
            Event(L10n::T("loot.pickup_distance_unavailable"));
            return false;
        }
        const double limit = metres * scale;
        const bool allowed = squared <= limit * limit;
        Log::Write("Loot: pickup distance check " + g_player.toString() + " -> " +
            g_target.toString() + "; spatial metres=" + Text::Decimal(std::sqrt(squared) / scale, 6) +
            ", maximum=" + Text::Number(metres) + ", allowed=" + (allowed ? "yes" : "no") + ".");
        if (!allowed) Event(L10n::Format("loot.pickup_range", Text::Number(metres)));
        return allowed;
    }

    std::string DataKey(const GameData* data)
    {
        return data == NULL ? std::string() : data->stringID;
    }

    std::string Part(const std::string& text)
    {
        return Text::Number(text.size()) + ":" + text;
    }

    std::string FloatBits(float value)
    {
        unsigned bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        return Text::Number(bits);
    }

    std::string Kind(Item* item)
    {
        const std::string data = DataKey(item->getGameData());
        if (data.empty()) return std::string();
        return Part(data) + Part(DataKey(item->manufacturerData)) +
            Part(DataKey(item->materialData)) + Part(DataKey(item->coloriseData)) +
            Part(Text::Signed(item->getLevel())) + Part(FloatBits(item->quality)) +
            Part(FloatBits(item->chargesLeft));
    }

    bool ReadInventory(Inventory* inventory, const hand& owner, bool bag,
                       LootReceipt::Snapshot& snapshot, std::vector<Row>* rows)
    {
        if (inventory == NULL) return false;
        std::set<Item*> seen;
        lektor<InventorySection*>& sections = inventory->getAllSections();
        for (unsigned s = 0; s < sections.size(); ++s)
        {
            InventorySection* section = sections[s];
            if (section == NULL || !section->getEnabled()) continue;
            const Ogre::vector<InventorySection::SectionItem>::type& items = section->getItems();
            for (size_t i = 0; i < items.size(); ++i)
            {
                Item* item = items[i].item;
                if (item == NULL || !seen.insert(item).second) continue;
                const hand handle = item->getHandle();
                const std::string id = handle.toString();
                if (!handle.isValid() || item->quantity < 1 || snapshot.find(id) != snapshot.end()) return false;
                LootReceipt::Item state;
                state.kind = Kind(item);
                state.quantity = item->quantity;
                state.equipped = section->isAnEquippedItemSection || section->containerSlot;
                state.place = InventoryAccess::SectionName(section->name);
                if (bag) state.place = Append(L10n::T("trade.in_bag"), state.place);
                snapshot.insert(std::make_pair(id, state));
                if (rows != NULL)
                {
                    Row row;
                    row.item = handle;
                    row.owner = owner;
                    row.section = section->name;
                    row.bag = bag;
                    row.name = Text::Clean(item->getName());
                    if (row.name.empty()) row.name = L10n::T("pack.unnamed");
                    row.text = Append(row.name, L10n::Format("pack.stack", Text::Signed(state.quantity)));
                    row.text = Append(row.text, state.place);
                    if (state.equipped) row.text = Append(row.text, L10n::T("pack.equipped"));
                    rows->push_back(row);
                }
            }
        }
        return true;
    }

    bool Snapshot(RootObject* who, LootReceipt::Snapshot& out, std::vector<Row>* rows = NULL)
    {
        out.clear();
        if (rows != NULL) rows->clear();
        Inventory* inventory = who->getInventory();
        if (!ReadInventory(inventory, who->getHandle(), false, out, rows)) return false;
        // Read the actual worn bag, even after a native call closes its GUI.
        InventorySection* attachment = inventory->getSection("backpack_attach");
        if (attachment == NULL) return true;
        const Ogre::vector<InventorySection::SectionItem>::type& bags = attachment->getItems();
        for (size_t i = 0; i < bags.size(); ++i)
        {
            Item* bag = bags[i].item;
            Inventory* contents = bag == NULL ? NULL : bag->getInventory();
            if (contents != NULL && contents != inventory &&
                !ReadInventory(contents, bag->getHandle(), true, out, rows)) return false;
        }
        return true;
    }

    bool Build(const Session& session, bool keepFocus)
    {
        const std::string focused = keepFocus && g_index > 0 && g_index <= g_rows[g_side].size()
            ? g_rows[g_side][g_index - 1].item.toString() : std::string();
        LootReceipt::Snapshot snapshot;
        for (int side = 0; side < 2; ++side)
            if (!Snapshot(session.owners[side], snapshot, &g_rows[side])) return false;
        g_index = (std::min)(g_index, g_rows[g_side].size());
        for (size_t i = 0; !focused.empty() && i < g_rows[g_side].size(); ++i)
            if (g_rows[g_side][i].item.toString() == focused) { g_index = i + 1; break; }
        return true;
    }

    void LogSnapshot(const char* label, const LootReceipt::Snapshot& snapshot)
    {
        for (LootReceipt::Snapshot::const_iterator it = snapshot.begin(); it != snapshot.end(); ++it)
            Log::Write(std::string("Loot: ") + label + " [" + it->first + "] quantity=" +
                Text::Signed(it->second.quantity) + ", place=" + it->second.place +
                ", kind=" + it->second.kind + ".");
    }

    void Announce(const std::string& prefix = std::string())
    {
        std::string text;
        if (g_index == 0)
        {
            text = L10n::Format(SessionKey(g_side == 0 ? "loot.target_list" : "loot.own_list"),
                g_side == 0 ? g_targetName : g_player.getCharacter()->getName(),
                Text::Number(g_rows[g_side].size()));
            if (g_building && g_side == 0 && g_rows[0].empty())
                text = Append(text, L10n::T("resource.empty"));
            text = Append(text, L10n::Format(SessionKey("loot.guide"), Keys::KeyFor(Keys::Activate),
                Keys::KeyFor(Keys::Describe), Keys::KeyFor(Keys::Back)));
        }
        else text = Append(g_rows[g_side][g_index - 1].text,
                           Ring::Position(g_index, g_rows[g_side].size()));
        Say(Append(prefix, text));
    }

    InventoryGUI* Source(const Session& session, const Row& row)
    {
        InventoryGUI* window = row.bag ? session.bag[g_side] : session.body[g_side];
        RootObject* owner = row.owner.isValid() ? row.owner.getRootObject() : NULL;
        if (owner == NULL || window == NULL || owner->getInventory() != window->getInventory()) return NULL;
        return window;
    }

    void FinishTransfer()
    {
        Session session;
        LootReceipt::Snapshot source, destination;
        LootReceipt::Item received;
        const int sourceSide = g_transfer.deposit ? 1 : 0;
        const int destinationSide = 1 - sourceSide;
        const bool confirmed = Participants(session) == NULL &&
            Snapshot(session.owners[sourceSide], source) &&
            Snapshot(session.owners[destinationSide], destination) &&
            LootReceipt::Confirm(g_transfer.source, g_transfer.destination, source,
                                 destination, g_transfer.item, received);
        const std::string text = confirmed ? (g_transfer.deposit ?
            L10n::Format(SessionKey("loot.deposited"), g_transfer.name, g_targetName, received.place) :
            L10n::Format("loot.taken", g_transfer.name,
                Append(received.place, received.equipped ? L10n::T("pack.equipped") : std::string()))) :
            SessionText(g_transfer.deposit ? "loot.deposit_unconfirmed" : "loot.unconfirmed");
        Log::Write(std::string("Loot: ") + (g_transfer.deposit ? "deposit " : "pickup ") +
            (confirmed ? "confirmed" : "unconfirmed") +
            " for " + g_transfer.item + "; source rows " + Text::Number(g_transfer.source.size()) +
            " -> " + Text::Number(source.size()) + ", destination rows " +
            Text::Number(g_transfer.destination.size()) + " -> " + Text::Number(destination.size()) + ".");
        LogSnapshot("source after", source);
        LogSnapshot("destination after", destination);
        g_pending = false;
        g_suspended = false; // Do not replace the receipt on the next HUD update.
        g_transfer = Pending();
        Event(text);
        if (!Resolve(session) || !Build(session, true)) End(std::string(), 0, true);
    }

    void Execute(const Session& session)
    {
        if (g_index == 0) { Announce(); return; }
        const bool deposit = g_side != 0;
        const bool exchange = CompanionExchange();
        if (deposit && !g_building && !exchange) { Say(SessionText("loot.own_readonly")); return; }
        const Row row = g_rows[g_side][g_index - 1];
        // Building deposits still accept only main-inventory items. Companion
        // exchanges use the same native source-window transfer as taking items.
        if (deposit && !exchange && (row.bag || row.section != "main"))
        { Say(SessionText("loot.deposit_main_only")); return; }
        InventoryGUI* from = Source(session, row);
        int x = 0, y = 0;
        Item* item = InventoryAccess::ResolveItem(row.item, row.section, from, x, y);
        if (item == NULL)
        {
            if (!Build(session, true)) End(SessionText("loot.unavailable"), 0, true);
            else Announce(L10n::T("trade.changed"));
            return;
        }
        if (!deposit && !exchange && !InPickupRange(session)) return;
        // Keep the native proximity, ownership, interior and capacity checks in
        // both directions; the custom pickup limit does not govern exchanges
        // between player characters. Match the direction of RClickAutoTrade.
        if (!InRange(session, deposit ? 1 : 0))
        { Event(SessionText(deposit ? "loot.deposit_range" : "loot.range")); return; }
        g_transfer.item = row.item.toString();
        g_transfer.name = row.name;
        g_transfer.deposit = deposit;
        const int sourceSide = deposit ? 1 : 0;
        const int destinationSide = 1 - sourceSide;
        if (!Snapshot(session.owners[sourceSide], g_transfer.source) ||
            !Snapshot(session.owners[destinationSide], g_transfer.destination))
        { End(SessionText("loot.unavailable"), 0, true); return; }
        LogSnapshot("source before", g_transfer.source);
        LogSnapshot("destination before", g_transfer.destination);
        Log::Write(std::string("Loot: attempting to ") + (deposit ? "deposit one " : "pick up one ") +
            row.name + " [" + g_transfer.item + "] from side " + Text::Signed(sourceSide) +
            " section " + row.section + " at " + Text::Signed(x) + "," + Text::Signed(y) +
            " to side " + Text::Signed(destinationSide) + ".");
        const int result = from->RClickAutoTrade(row.section, x, y,
            session.body[destinationSide], true, true).value;
        // The game may have destroyed items AND windows. Only the result value
        // and copied text survive. A rejection must not be lost to GUI closure.
        Log::Write("Loot: native result " + Text::Signed(result) + " for " + g_transfer.item + ".");
        if (result != InventoryGUI::TradeResult::OK)
        {
            const char* key = result == InventoryGUI::TradeResult::OUT_OF_RANGE ?
                (deposit ? "loot.deposit_range" : "loot.range") :
                (result == InventoryGUI::TradeResult::CONTAINER_NOT_EMPTY ? "loot.container" :
                 InventoryAccess::ErrorKey(result));
            if (std::strcmp(key, "trade.unavailable") == 0) key = "loot.unavailable";
            Event(SessionText(key));
            g_transfer = Pending();
            Session refreshed;
            if (!Resolve(refreshed) || !Build(refreshed, true)) End(std::string(), 0, true);
            return;
        }
        g_pending = true;
        if (Cursor::OwnsGameplay() || (::gui != NULL && ::gui->hasModalMessage()))
        { Log::Write("Loot: result pending native dialogue."); return; }
        FinishTransfer();
    }
}

namespace Loot
{
    bool IsOpen() { return g_phase != Idle; }

    void ObserveNativeOrder(const hand& actor, const hand& target)
    {
        if (g_phase != Idle || ::ou == NULL || ::ou->player == NULL) return;
        g_observeActor = actor;
        g_observeTarget = target;
        g_observeSelection = ::ou->player->selectedCharacter;
        g_observing = true;
        Log::Write("Loot: observing native default order " + actor.toString() + " -> " + target.toString() + ".");
    }

    static void ObserveNativePair()
    {
        if (!g_observing || ::ou == NULL || ::ou->player == NULL || ::gui == NULL) return;
        if (!g_observeActor.isValid() || !g_observeTarget.isValid() ||
            ::ou->player->selectedCharacter.toString() != g_observeSelection.toString())
        { g_observing = false; return; }
        if (::gui->_closeTradeWindowMsg ||
            ::gui->tradeA.toString() != g_observeActor.toString() ||
            ::gui->tradeB.toString() != g_observeTarget.toString()) return;
        g_player = g_observeActor;
        g_target = g_observeTarget;
        g_building = g_target.getBuilding() != NULL;
        g_nativePair = true;
        Session session;
        if (!Resolve(session) || !Modal::Enter(kHolder))
        { g_nativePair = false; g_player.setNull(); g_target.setNull(); return; }
        g_targetName = session.owners[0]->getName();
        g_phase = Opening;
        g_issued = true;
        g_observing = false;
        g_side = g_index = 0;
        g_pending = g_suspended = g_lastEligible = false;
        g_waited = 0;
        g_lastTick = GetTickCount();
        g_lastProbe.clear();
        Log::Write("Loot: adopted native default inventory pair " + g_player.toString() + " -> " + g_target.toString() + ".");
    }

    bool CanOpenBuilding(const hand& target)
    {
        Building* building = target.isValid() ? target.getBuilding() : NULL;
        return building != NULL && building->isValid() && building->isPhysical() &&
            building->getInventory() != NULL;
    }

    static void RequestInventory(const hand& target, bool building)
    {
        try
        {
            if (g_phase != Idle) { Say(SessionText("loot.busy")); return; }
            g_observing = g_nativePair = false;
            if (::gui != NULL && ::gui->_closeTradeWindowMsg) { Say(SessionText("loot.busy")); return; }
            g_building = building;
            if (::ou == NULL || ::ou->player == NULL) { Event(SessionText("loot.unavailable")); return; }
            g_player = ::ou->player->selectedCharacter;
            g_target = target;
            Session session;
            const char* error = Participants(session);
            if (error != NULL) { End(SessionText(error), 0, false); return; }
            g_targetName = session.owners[0]->getName();
            g_phase = Requested;
            g_side = g_index = 0;
            g_issued = g_pending = g_suspended = g_lastEligible = false;
            g_waited = 0;
            g_lastTick = GetTickCount();
            g_lastProbe.clear();
            Log::Write(std::string("Loot: requested ") + (g_building ? "building " : "character ") +
                g_player.toString() + " -> " + g_target.toString() + ".");
            Say(L10n::Format(SessionKey("loot.opening"), g_targetName));
        }
        catch (...) { End(SessionText("loot.unavailable"), 0, false); }
    }

    void Request(const hand& target) { RequestInventory(target, false); }
    void RequestBuilding(const hand& target) { RequestInventory(target, true); }

    void Tick(bool canQuery)
    {
        try
        {
            if (g_phase == Idle)
            {
                if (canQuery && !Cursor::OwnsGameplay() && Modal::Holder() == NULL) ObserveNativePair();
                if (g_phase == Idle) return;
            }
            const DWORD now = GetTickCount();
            const bool eligible = canQuery && !Cursor::OwnsGameplay() &&
                (Modal::Holder() == NULL || Modal::Holder() == kHolder);
            if (eligible && g_lastEligible) g_waited += static_cast<DWORD>(now - g_lastTick);
            g_lastTick = now;
            g_lastEligible = eligible;
            if (!eligible) { g_suspended = true; return; }
            if (g_pending) { FinishTransfer(); return; }
            Session session;
            const char* error = Participants(session);
            if (error != NULL) { End(SessionText(error), 0, true); return; }
            if (g_phase == Requested)
            {
                if (!Modal::Enter(kHolder)) return;
                g_phase = Opening;
                g_waited = 0;
                g_issued = true;
                ::gui->showTradeWindow(g_player, g_target, TW_LOOTING);
                // Steam 1.0.65 _showTradeWindow opens both RootObjects through
                // showInventory/createInventoryLayout, including buildings.
                // Wait for that native pair; never register traders ourselves.
                Log::Write("Loot: native opening requested (TW_LOOTING).");
                return;
            }
            if (g_phase == Opening)
            {
                if (Resolve(session))
                {
                    // Range restricts pickup, not reading the verified inventory.
                    // Each call can rebuild windows; resolve after each one.
                    for (int side = 0; side < 2; ++side)
                    {
                        if (session.body[side]->getBackpack() != NULL && session.bag[side] == NULL)
                        {
                            session.body[side]->showBackpack(true);
                            if (!Resolve(session)) { End(SessionText("loot.unavailable"), 0, true); return; }
                            if (session.bag[side] == NULL)
                            { End(SessionText("loot.bag_unavailable"), 0, true); return; }
                        }
                    }
                    if (!Build(session, false)) { End(SessionText("loot.unavailable"), 0, true); return; }
                    g_phase = Browsing;
                    g_suspended = false;
                    for (int side = 0; side < 2; ++side)
                    {
                        lektor<InventorySection*>& sections = session.owners[side]->getInventory()->getAllSections();
                        for (unsigned s = 0; s < sections.size(); ++s)
                            if (sections[s] != NULL)
                                Log::Write("Loot: inventory side " + Text::Signed(side) +
                                    " owner " + session.owners[side]->getHandle().toString() +
                                    " section " + sections[s]->name +
                                    " enabled " + (sections[s]->getEnabled() ? "yes" : "no") +
                                    " entries " + Text::Number(sections[s]->getItems().size()) + ".");
                    }
                    for (int side = 0; side < 2; ++side)
                        for (size_t i = 0; i < g_rows[side].size(); ++i)
                            Log::Write("Loot: side " + Text::Signed(side) + ", " +
                                g_rows[side][i].text + " [" + g_rows[side][i].item.toString() + "].");
                    Announce(L10n::Format(SessionKey("loot.opened"), g_targetName));
                    return;
                }
                if (g_waited >= Config::LootWaitMs()) End(SessionText("loot.open_failed"), 0, true);
                return;
            }
            if (!Resolve(session)) { End(SessionText("loot.closed"), 0, true); return; }
            if (g_suspended)
            {
                g_suspended = false;
                if (!Build(session, true)) End(SessionText("loot.unavailable"), 0, true);
                else Announce();
            }
        }
        catch (...) { Log::Write("Loot: exception during update."); End(SessionText("loot.unavailable"), 0, true); }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (g_phase == Idle || control || alt) return;
            const Keys::Action action = Keys::Of(code, shift);
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            if (action == Keys::Back) { End(SessionText("loot.closed"), code, true); return; }
            if (g_phase != Browsing || g_pending) return;
            Session session;
            const char* error = Participants(session);
            if (error != NULL) { End(SessionText(error), code, true); return; }
            if (!Resolve(session)) { End(SessionText("loot.closed"), code, true); return; }
            if (action == Keys::Activate) { Execute(session); return; }
            if (verb == Keys::Describe && g_index != 0)
            {
                const Row row = g_rows[g_side][g_index - 1];
                int x = 0, y = 0;
                Item* item = InventoryAccess::ResolveItem(row.item, row.section, Source(session, row), x, y);
                const std::string text = Descriptions::Read(item);
                Say(text.empty() ? L10n::T("trade.no_description") : text);
                return;
            }
            if (!Build(session, true)) { End(SessionText("loot.unavailable"), code, true); return; }
            if (action == Keys::Increase || action == Keys::Decrease ||
                action == Keys::SectionNext || action == Keys::SectionPrevious)
            { g_side = 1 - g_side; g_index = 0; Announce(); }
            else if (Ring::Move(action, g_index, g_rows[g_side].size()) || action == Keys::Repeat) Announce();
        }
        catch (...) { Log::Write("Loot: exception during key handling."); End(SessionText("loot.unavailable"), code, true); }
    }

    void Reset()
    {
        g_observing = g_nativePair = false;
        g_observeActor.setNull(); g_observeTarget.setNull(); g_observeSelection.setNull();
        // HUD replacement is a new campaign. Do not close its native windows.
        if (g_phase != Idle) End(std::string(), 0, false);
    }
}
