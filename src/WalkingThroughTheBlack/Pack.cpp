// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Pack.h"
#include "Descriptions.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#include <set>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    // One item, as text. No Item* is kept, for the reason the sonar keeps no
    // pointers either: out beyond the widget tree nothing tells the mod when
    // something has died, and an inventory is read while the world is stopped
    // but not while it is gone.
    struct Row
    {
        std::string text;
        hand target;
    };

    // One section of the inventory: an equipment slot, the backpack, the main
    // grid. Kenshi names them itself and the mod translates the names it
    // recognises, because they arrive as internal identifiers -- "shirt",
    // "backpack_attach" -- rather than as anything drawn on screen.
    struct Section
    {
        hand owner;             // character or carried container, resolved on use
        std::string name;       // what to say
        std::string raw;        // what Kenshi called it
        std::vector<Row> rows;
        float weight;
        Section() : weight(0.0f) {}
    };

    std::vector<Section> g_sections;
    std::string g_subject;
    size_t g_section = 0;
    size_t g_index = 0;
    bool g_open = false;
    bool g_logged = false;
    hand g_owner;
    bool g_native = false;
    void RefreshWeightSummary();
    struct Choice
    {
        std::string text;
        size_t destination;     // g_sections.size() means drop
    };
    std::vector<Choice> g_choices;
    size_t g_choice = 0;
    bool g_actions = false;

    Character* Selected()
    {
        if (::ou == NULL || ::ou->player == NULL) return NULL;
        return ::ou->player->selectedCharacter.getCharacter();
    }

    Inventory* ResolveInventory(const hand& owner)
    {
        if (!owner.isValid()) return NULL;
        RootObject* object = owner.getRootObject();
        return object == NULL ? NULL : object->getInventory();
    }

    bool SameOwner(const hand& left, const hand& right)
    {
        // hand's overloaded virtual equality did not recognise copies of the
        // same character handle in the first in-game test. Compare resolved
        // identity within this call, without keeping a borrowed pointer.
        if (!left.isValid() || !right.isValid()) return false;
        RootObject* object = left.getRootObject();
        return object != NULL && object == right.getRootObject();
    }

    InventorySection* ResolveSection(const Section& section)
    {
        Inventory* inventory = ResolveInventory(section.owner);
        return inventory == NULL ? NULL : inventory->getSection(section.raw);
    }

    bool CarriesContainer(Inventory* body, Item* bag)
    {
        if (body == NULL || bag == NULL) return false;
        // Inventory::hasItem first checks an item flag and then _allItems.
        // That is not the section membership used by Build: an attached bag
        // can be listed in backpack_attach yet fail the inventory-wide query.
        // Revalidate against the live body sections, without following contents
        // or accepting a cached row from the time the accessible list opened.
        lektor<InventorySection*>& sections = body->getAllSections();
        for (unsigned i = 0; i < sections.size(); ++i)
        {
            InventorySection* section = sections[i];
            if (section != NULL && section->hasItem(bag))
            {
                Log::Write("Pack: container " + bag->getHandle().toString() +
                           " present in body section '" + section->name + "'.");
                return true;
            }
        }
        return false;
    }

    bool FitsSectionFootprint(const InventorySection* section, const Item* item)
    {
        return section != NULL && item != NULL &&
            item->itemWidth <= section->width && item->itemHeight <= section->height;
    }

    std::string SectionName(const std::string& raw)
    {
        if (raw.empty()) return L10n::T("pack.section_unnamed");
        const std::string key = "pack.section." + raw;
        const std::string translated = L10n::T(key.c_str());
        // T hands back the key when nothing defines it, which is the signal
        // that this is a section nobody has named yet. Kenshi's own identifier
        // is a better thing to say than "pack.section.leftarm".
        return translated == key ? raw : translated;
    }

    // Whatever the character has equipped, as a set of pointers to compare
    // against.
    //
    // Asked of the game through getEquippedWeapons and getEquippedArmour --
    // functions, which resolve through the import library -- rather than read
    // off Item::isEquipped, which is a member at a fixed offset. That
    // distinction stopped being pedantry this week: the stats window's member
    // offsets turned out to be wrong, most likely because the class inherits
    // from a BaseLayout whose size differs between Kenshi's build and the
    // headers, and everything after it shifted. A function cannot drift that
    // way.
    void EquippedItems(Inventory* inventory, std::set<Item*>& out)
    {
        lektor<Item*> equipped;
        inventory->getEquippedWeapons(equipped);
        for (unsigned i = 0; i < equipped.size(); ++i)
        {
            if (equipped[i] != NULL) out.insert(equipped[i]);
        }
        lektor<Item*> armour;
        inventory->getEquippedArmour(armour);
        for (unsigned i = 0; i < armour.size(); ++i)
        {
            if (armour[i] != NULL) out.insert(armour[i]);
        }
    }

    std::string Describe(Item* item, bool equipped)
    {
        const std::string name = Text::Clean(item->getName());

        // Name, then how many, then whether it is worn, then what it weighs --
        // one comma-joined sentence rather than three fragments with a full
        // stop in the middle of them. The first version read "Iron Club.
        // equipped, 3.4", which is three things and sounds like a mistake.
        std::string text = name.empty() ? L10n::T("pack.unnamed") : name;

        // The stack size. There is no getter for it, only the member, so the
        // two weights go to the log beside it: getItemWeight is the whole
        // stack and getItemWeightSingle is one of them, and their ratio says
        // whether the member is telling the truth.
        const int quantity = item->quantity;
        const float weight = item->getItemWeight();
        const float single = item->getItemWeightSingle();

        if (quantity > 1)
        {
            text = L10n::Format("pack.join", text, L10n::Format("pack.stack",
                Text::Number(static_cast<unsigned long long>(quantity))));
        }
        if (equipped)
        {
            text = L10n::Format("pack.join", text, L10n::T("pack.equipped"));
        }
        if (weight > 0.0f)
        {
            text = L10n::Format("pack.join", text, L10n::Format("pack.weight",
                Text::Decimal(weight, 1)));
        }

        Log::Write("Pack:   '" + name + "' quantity " +
                   Text::Signed(quantity) + ", weight " +
                   Text::Decimal(weight, 3) + " of which one is " +
                   Text::Decimal(single, 3) + ", footprint " +
                   Text::Signed(item->itemWidth) + " by " +
                   Text::Signed(item->itemHeight) +
                   (equipped ? ", equipped." : "."));
        return text;
    }

    // One reading of the whole inventory, taken at opening and then frozen.
    //
    // Every section at once rather than the one being looked at, unlike the
    // character sheet: the sheet's groups are eight fixed lists and this is
    // however many slots this particular body has, so the count of them is
    // itself part of the answer and has to be known before the first word.
    bool Build()
    {
        Character* who = g_owner.isValid() ? g_owner.getCharacter() : NULL;
        if (who == NULL) return false;
        Inventory* inventory = who->getInventory();
        if (inventory == NULL)
        {
            Log::Write("Pack: " + who->getName() + " has no inventory.");
            return false;
        }

        g_sections.clear();

        std::set<Item*> equipped;
        EquippedItems(inventory, equipped);

        lektor<InventorySection*>& sections = inventory->getAllSections();
        Log::Write("Pack: " + who->getName() + " has " +
                   Text::Number(sections.size()) + " sections and " +
                   Text::Signed(inventory->getNumItems()) + " items in all.");

        for (unsigned i = 0; i < sections.size(); ++i)
        {
            InventorySection* section = sections[i];
            if (section == NULL) continue;

            Section out;
            out.owner = g_owner;
            out.raw = Text::Clean(section->name);
            out.name = SectionName(out.raw);
            out.weight = section->totalWeight;

            Log::Write("Pack: section '" + out.raw + "' (" + out.name + "), " +
                       Text::Number(section->getNumItems()) + " items, " +
                       Text::Number(static_cast<unsigned long long>(section->width)) +
                       " by " +
                       Text::Number(static_cast<unsigned long long>(section->height)) +
                       ", weight " + Text::Decimal(out.weight, 3) + ".");

            const Ogre::vector<InventorySection::SectionItem>::type& items =
                section->getItems();
            for (size_t j = 0; j < items.size(); ++j)
            {
                Item* item = items[j].item;
                if (item == NULL) continue;
                Row row;
                row.text = Describe(item, equipped.find(item) != equipped.end());
                row.target = item->getHandle();
                out.rows.push_back(row);
            }

            // An empty slot is still worth landing on: "no shirt" is the
            // answer to a question somebody asked, and a list that hid its
            // empty slots would make the player count to work out which ones
            // were missing.
            g_sections.push_back(out);
        }

        // Containers have their own Inventory, not another character slot.
        // Read one level of carried bags, with their handles as owners. Never
        // recurse through arbitrary container graphs or retain game pointers.
        const size_t bodySections = g_sections.size();
        std::set<Item*> bags;
        for (size_t s = 0; s < bodySections; ++s)
        {
            const std::vector<Row> rows = g_sections[s].rows;
            for (size_t r = 0; r < rows.size(); ++r)
            {
                Item* bag = rows[r].target.isValid() ? rows[r].target.getItem() : NULL;
                if (bag == NULL || !bags.insert(bag).second) continue;
                Inventory* contents = bag->getInventory();
                if (contents == NULL || contents == inventory) continue;
                lektor<InventorySection*>& inner = contents->getAllSections();
                for (unsigned b = 0; b < inner.size(); ++b)
                {
                    InventorySection* section = inner[b];
                    if (section == NULL || !section->getEnabled()) continue;
                    Section out;
                    out.owner = bag->getHandle();
                    out.raw = section->name;
                    out.name = L10n::Format("pack.contents", bag->getName(), SectionName(out.raw));
                    out.weight = section->totalWeight;
                    const Ogre::vector<InventorySection::SectionItem>::type& items = section->getItems();
                    for (size_t j = 0; j < items.size(); ++j)
                    {
                        if (items[j].item == NULL) continue;
                        Row row;
                        row.target = items[j].item->getHandle();
                        row.text = Describe(items[j].item, false);
                        out.rows.push_back(row);
                    }
                    Log::Write("Pack: container section '" + out.name + "', " + Text::Number(out.rows.size()) + " rows.");
                    g_sections.push_back(out);
                }
            }
        }

        if (g_sections.empty())
        {
            Log::Write("Pack: the inventory reported no sections at all.");
            return false;
        }

        // The total/capacity and burden class come from the visible native
        // summary when Guide reads it, not from a sum of inventory sections.
        g_subject = who->getName();
        return true;
    }

    std::string Guide()
    {
        RefreshWeightSummary();
        const Section& section = g_sections[g_section];
        const std::string count = section.rows.empty()
            ? L10n::Format("pack.count_none", section.name)
            : L10n::Format(section.rows.size() == 1 ? "pack.count_one"
                                                    : "pack.count_many",
                           section.name,
                           Text::Number(section.rows.size()));
        return L10n::Format("pack.append",
                            L10n::Format("pack.append", count, g_subject),
                            Ring::Position(0, section.rows.size()));
    }

    std::string RowText(size_t rowIndex)
    {
        const Section& section = g_sections[g_section];
        return L10n::Format("pack.append", section.rows[rowIndex].text,
                            Ring::Position(rowIndex + 1, section.rows.size()));
    }

    void Announce()
    {
        const std::string text = g_index == 0 ? Guide() : RowText(g_index - 1);
        Log::Write("Pack: " + text);
        Speech::Say(text, Speech::Interrupt, "pack-cursor");
    }

    void ReadDescription()
    {
        bool opened = false;
        if (g_index != 0)
        {
            const Row& row = g_sections[g_section].rows[g_index - 1];
            opened = Descriptions::Open(row.target.isValid() ? row.target.getItem() : NULL);
        }
        if (!opened)
            Speech::Say(L10n::T("sheet.no_description"), Speech::Interrupt,
                        "pack-description");
    }

    void SayResult(const std::string& text)
    {
        Log::Write("Pack: " + text);
        Speech::Say(text, Speech::Interrupt, "pack-action");
    }

    void AnnounceChoice()
    {
        SayResult(g_choice == 0 ? L10n::Format("pack.actions", g_sections[g_section].rows[g_index - 1].text)
            : L10n::Format("pack.append", g_choices[g_choice - 1].text,
                           Ring::Position(g_choice, g_choices.size())));
    }

    void OpenActions()
    {
        if (g_index == 0) { SayResult(L10n::T("pack.select_item")); return; }
        const Section& source = g_sections[g_section];
        const hand target = source.rows[g_index - 1].target;
        Item* item = target.isValid() ? target.getItem() : NULL;
        InventorySection* section = ResolveSection(source);
        if (item == NULL || section == NULL || !section->hasItem(item))
        { SayResult(L10n::T("pack.changed")); return; }
        g_choices.clear();
        for (size_t i = 0; i < g_sections.size(); ++i)
        {
            if (i == g_section) continue;
            const Section& destination = g_sections[i];
            const bool equipment = SameOwner(destination.owner, g_owner) && destination.raw != "main";
            if (equipment)
            {
                InventorySection* slot = ResolveSection(destination);
                // This is the native equip path's compatibility check, which
                // consults the owner's restrictions as well as the attach slot.
                if (slot == NULL || !slot->getEnabled() ||
                    !(slot->isAnEquippedItemSection || slot->containerSlot) ||
                    !slot->isLimitedSlotCompatible(item) ||
                    !FitsSectionFootprint(slot, item)) continue;
            }
            if (!SameOwner(destination.owner, g_owner) && item->getInventory() != NULL) continue;
            Choice choice;
            choice.destination = i;
            choice.text = L10n::Format(equipment ? "pack.equip_to" :
                (section->isAnEquippedItemSection ? "pack.unequip_to" : "pack.move_to"), destination.name);
            g_choices.push_back(choice);
        }
        Choice drop;
        drop.destination = g_sections.size();
        drop.text = L10n::T("pack.drop");
        g_choices.push_back(drop);
        g_choice = 0;
        g_actions = true;
        Log::Write("Pack: actions for owner " + source.owner.toString() +
                   ", character " + g_owner.toString() + ", " +
                   Text::Number(g_choices.size()) + " choices.");
        for (size_t i = 0; i < g_choices.size(); ++i)
            Log::Write("Pack:   action " + g_choices[i].text);
        AnnounceChoice();
    }

    void ExecuteChoice()
    {
        if (g_choice == 0) { AnnounceChoice(); return; }
        Character* who = g_owner.isValid() ? g_owner.getCharacter() : NULL;
        const Section saved = g_sections[g_section];
        const hand target = saved.rows[g_index - 1].target;
        Item* item = target.isValid() ? target.getItem() : NULL;
        InventorySection* source = ResolveSection(saved);
        const bool player = who != NULL && who->isPlayerCharacter();
        const bool selected = who != NULL && who == Selected();
        const bool present = item != NULL && source != NULL && source->hasItem(item);
        if (!player || !selected || !present)
        {
            Log::Write("Pack: rejected action: player=" + Text::Signed(player ? 1 : 0) +
                       ", selected=" + Text::Signed(selected ? 1 : 0) +
                       ", item in source=" + Text::Signed(present ? 1 : 0));
            SayResult(L10n::T("pack.changed")); return;
        }
        Inventory* body = who->getInventory();
        const bool bodySource = SameOwner(saved.owner, g_owner);
        Item* sourceBag = bodySource ? NULL : saved.owner.getItem();
        if (body == NULL || (!bodySource &&
            !CarriesContainer(body, sourceBag)))
        {
            Log::Write("Pack: rejected source ownership: " + saved.owner.toString() +
                       ", character " + g_owner.toString());
            SayResult(L10n::T("pack.changed")); return;
        }
        // Locked equipment is deliberately left to the game's unlock orders.
        if (source->isAnEquippedItemSection && item->isLockedArmour() != NULL)
        { SayResult(L10n::T("pack.locked")); return; }

        const size_t destinationIndex = g_choices[g_choice - 1].destination;
        const std::string name = item->getName();
        const int quantity = item->quantity;
        if (quantity <= 0) { SayResult(L10n::T("pack.changed")); return; }
        Log::Write("Pack: action '" + g_choices[g_choice - 1].text + "' on '" + name +
                   "', quantity " + Text::Signed(quantity) + ", source '" + saved.name + "'.");
        Inventory* from = source->getInventory();
        std::string result;
        if (destinationIndex == g_sections.size())
        {
            // Inventory::dropItem asks its owner to place the item first. For a
            // container, that delegates to the character, whose dropItem marks
            // the item as no longer in an inventory before the container gets
            // a chance to remove its row. Remove it from the bag first, then use
            // the validated character for physical placement. A carried bag can
            // also lack the equipper ContainerItem::dropItem delegates through.
            if (bodySource) from->dropItem(item);
            else
            {
                int oldX = 0, oldY = 0;
                const Ogre::vector<InventorySection::SectionItem>::type& items = source->getItems();
                for (size_t i = 0; i < items.size(); ++i)
                    if (items[i].item == item) { oldX = items[i].x; oldY = items[i].y; break; }
                Item* detached = from->removeItemDontDestroy_returnsItem(item, -1, false);
                if (detached == NULL) { SayResult(L10n::T("pack.changed")); return; }
                try
                {
                    static_cast<RootObject*>(who)->dropItem(detached);
                }
                catch (...)
                {
                    if (!detached->onGround() && !source->hasItem(detached))
                        source->_addItem(detached, oldX, oldY);
                    throw;
                }
                if (!detached->onGround() && !source->hasItem(detached))
                {
                    source->_addItem(detached, oldX, oldY);
                    Log::Write("Pack: container drop did not reach the ground; restored the source row.");
                }
            }
            Item* after = target.isValid() ? target.getItem() : NULL;
            Log::Write("Pack: drop result item valid=" + Text::Signed(after != NULL ? 1 : 0) +
                       ", on ground=" + Text::Signed(after != NULL && after->onGround() ? 1 : 0) +
                       ", in source=" + Text::Signed(after != NULL && source->hasItem(after) ? 1 : 0));
            result = L10n::Format(after != NULL && after->onGround() && !source->hasItem(after)
                ? "pack.dropped" : "pack.unconfirmed", name);
        }
        else
        {
            const Section destination = g_sections[destinationIndex];
            InventorySection* to = ResolveSection(destination);
            const bool bodyDestination = SameOwner(destination.owner, g_owner);
            const bool equipment = bodyDestination && destination.raw != "main";
            Item* destinationBag = bodyDestination ? NULL : destination.owner.getItem();
            if (!bodyDestination &&
                !CarriesContainer(body, destinationBag))
            {
                Log::Write("Pack: rejected destination ownership: " + destination.owner.toString());
                SayResult(L10n::T("pack.changed")); return;
            }
            if (equipment && to != NULL && !to->isEmpty())
            { SayResult(L10n::T("pack.slot_occupied")); return; }
            if (equipment && quantity != 1)
            { SayResult(L10n::T("pack.equip_stack")); return; }
            const bool enabled = to != NULL && to->getEnabled();
            const bool compatible = to != NULL && to->isLimitedSlotCompatible(item);
            const bool footprint = FitsSectionFootprint(to, item);
            const bool nestedContainer = !bodyDestination && item->getInventory() != NULL;
            // Kenshi's native Inventory::equipItem checks the empty slot,
            // compatibility and the item's live footprint before addItem. Its
            // generic hasRoomForItem query rejects empty equipment sections.
            const bool room = to != NULL && (equipment ? footprint :
                to->hasRoomForItem(item->getGameData(), quantity));
            Log::Write("Pack: destination check '" + destination.raw +
                       "': enabled=" + Text::Signed(enabled ? 1 : 0) +
                       ", compatible=" + Text::Signed(compatible ? 1 : 0) +
                       ", footprint=" + Text::Signed(footprint ? 1 : 0) +
                       ", room=" + Text::Signed(room ? 1 : 0) +
                       ", nested container=" + Text::Signed(nestedContainer ? 1 : 0) + ".");
            if (to == NULL || to == source || !enabled || !compatible ||
                nestedContainer || !room)
            { SayResult(L10n::T("pack.no_room")); return; }
            int oldX = 0, oldY = 0;
            const Ogre::vector<InventorySection::SectionItem>::type& items = source->getItems();
            for (size_t i = 0; i < items.size(); ++i)
                if (items[i].item == item) { oldX = items[i].x; oldY = items[i].y; break; }
            Item* detached = from->removeItemDontDestroy_returnsItem(item, -1, false);
            if (detached == NULL) { SayResult(L10n::T("pack.changed")); return; }
            bool complete = false;
            try
            {
                // Native addItem's argument is EXTRA quantity: it computes
                // item->quantity + argument - 1. Passing the stack count here
                // duplicates items. A successful merge may destroy detached.
                complete = to->addItem(detached, 1);
            }
            catch (...)
            {
                Item* remaining = target.isValid() ? target.getItem() : NULL;
                if (remaining != NULL && !to->hasItem(remaining) && !source->hasItem(remaining))
                    source->_addItem(remaining, oldX, oldY);
                throw;
            }
            if (!complete)
            {
                // The native operation may have stacked SOME of the items.
                // Its remaining quantity stays on detached. Return only that
                // remainder to the footprint we just vacated, without merging.
                const int remaining = detached->quantity;
                source->_addItem(detached, oldX, oldY);
                result = remaining == quantity ? L10n::T("pack.no_room") :
                    L10n::Format("pack.partial", Text::Signed(quantity - remaining), destination.name);
            }
            else
            {
                Item* after = target.isValid() ? target.getItem() : NULL;
                const bool equipped = equipment && after != NULL && to->hasItem(after);
                Log::Write("Pack: destination '" + destination.raw + "', item present=" +
                           Text::Signed(after != NULL && to->hasItem(after) ? 1 : 0));
                result = L10n::Format(equipped ? "pack.equipped_to" : "pack.moved", name, destination.name);
            }
            to->getInventory()->recalculateTotalWeight();
        }
        from->recalculateTotalWeight();
        lektor<InventorySection*>& bodySections = body->getAllSections();
        for (unsigned i = 0; i < bodySections.size(); ++i)
            if (bodySections[i] != NULL) bodySections[i]->recalculateTotalWeight();
        body->recalculateTotalWeight();
        g_actions = false;
        g_choices.clear();
        // Rebuild all rows: merging can destroy handles and moving a bag can
        // change the set of sections. Keep the source and a neighbouring row.
        const size_t previousIndex = g_index;
        if (!Build()) throw std::runtime_error("inventory rebuild failed");
        g_section = 0;
        for (size_t i = 0; i < g_sections.size(); ++i)
            if (SameOwner(g_sections[i].owner, saved.owner) && g_sections[i].raw == saved.raw)
            { g_section = i; break; }
        g_index = (std::min)(previousIndex, g_sections[g_section].rows.size());
        SayResult(L10n::Format("pack.append", result, g_index == 0 ? Guide() : RowText(g_index - 1)));
    }

    // Resolve through the native registry every time; no window pointer survives
    // a callback or a frame. Its inventory and callback must name our owner.
    InventoryGUI* NativeWindow()
    {
        Character* who = g_owner.isValid() ? g_owner.getCharacter() : NULL;
        if (::gui == NULL || who == NULL) return NULL;
        InventoryGUI* window = ::gui->getInventoryWindow(g_owner);
        return window != NULL && window->getInventory() == who->getInventory() &&
            window->getCallbackObject() == who ? window : NULL;
    }

    struct WeightLine
    {
        int top;
        std::string label;
        std::string value;
    };

    bool WeightLineAbove(const WeightLine& left, const WeightLine& right)
    {
        return left.top < right.top;
    }

    void RefreshWeightSummary()
    {
        Character* who = g_owner.isValid() ? g_owner.getCharacter() : NULL;
        std::string summary;
        try
        {
            InventoryGUI* window = NativeWindow();
            // InventoryGUI's constructor stores layoutMgr at 0x30 in the
            // installed executable, matching the SDK. Use the layout's native
            // accessor; its BaseLayout-derived data members have a different ABI.
            InventoryLayout* layout = window == NULL ? NULL : window->layoutMgr;
            DatapanelGUI* panel = layout == NULL ? NULL : layout->getDatapanel();
            if (who != NULL && window != NULL && window->isVisible() && panel != NULL)
            {
                const int category = panel->getCurrentCategory();
                // This is a native category identifier, not a translated label.
                if (category != 15) throw std::runtime_error("unexpected inventory summary category");
                // Character::getGUIData's inventory category emits total / load
                // capacity first and the burden class second, before disguise.
                // Refresh via that same producer so moving/dropping/equipping
                // cannot leave either the visible panel or speech one frame old.
                who->getGUIData(panel, category);
                // getLineByNum enumerates the map of string keys, not the
                // vertical display order. Blank keys sort before Total Weight.
                // Copy visible captions and sort by geometry, as the player
                // sees them, without depending on translated labels.
                std::vector<WeightLine> lines;
                const int count = panel->getNumLines(category);
                for (int i = 0; i < count; ++i)
                {
                    DataPanelLine* line = panel->getLineByNum(category, i);
                    if (line == NULL || line->w2 == NULL ||
                        !line->w2->getInheritedVisible()) continue;
                    WeightLine row;
                    row.top = line->w2->getAbsoluteTop();
                    row.label = Text::Clean(Widgets::Caption(line->w1));
                    row.value = Text::Clean(Widgets::Caption(line->w2));
                    lines.push_back(row);
                }
                std::sort(lines.begin(), lines.end(), WeightLineAbove);
                for (size_t i = 0; i < lines.size(); ++i)
                    Log::Write("Pack: summary row y=" + Text::Signed(lines[i].top) +
                        " '" + lines[i].label + "' = '" + lines[i].value + "'.");
                // Reject an incomplete or ambiguous layout instead of speaking
                // a burden class and a disguise placeholder as if they were weight.
                if (lines.size() < 2 || lines[0].top == lines[1].top ||
                    lines[0].label.empty() || lines[0].value.find('/') == std::string::npos ||
                    !lines[1].label.empty() || lines[1].value.empty() || lines[1].value == "-")
                    throw std::runtime_error("incomplete inventory weight summary");
                for (size_t i = 0; i < 2; ++i)
                {
                    const std::string row = lines[i].label.empty() ? lines[i].value :
                        lines[i].label + " " + lines[i].value;
                    summary = summary.empty() ? row : L10n::Format("pack.append", summary, row);
                }
            }
        }
        catch (...)
        {
            summary.clear();
            Log::Write("Pack: could not read the native weight summary.");
        }
        if (summary.empty()) summary = L10n::T("pack.weight_unavailable");
        g_subject = who == NULL ? summary : L10n::Format("pack.append", who->getName(), summary);
        Log::Write("Pack: native weight summary: " + summary);
    }

    void Close(bool announce, int closingKey, bool closeNative = true)
    {
        if (!g_open) return;
        g_open = false;
        const bool native = g_native;
        g_native = false;
        try
        {
            if (closeNative && native && NativeWindow() != NULL)
            {
                ::gui->closeInventory(g_owner);
                Log::Write("Pack: native inventory closed for " + g_owner.toString() + ".");
            }
        }
        catch (...) { Log::Write("Pack: native close failed; releasing accessible controls."); }
        g_actions = false;
        g_choices.clear();
        g_owner = hand();
        Modal::Leave(closingKey);
        g_sections.clear();
        g_subject.clear();
        g_section = 0;
        g_index = 0;
        Log::Write("Pack: closed.");
        if (announce)
        {
            Speech::Say(L10n::T("pack.closed"), Speech::Interrupt, "pack-close");
        }
    }
}

namespace Pack
{
    bool IsOpen()
    {
        return g_open;
    }

    void Open()
    {
        try
        {
            if (g_open) return;

            if (Selected() == NULL)
            {
                Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                            "pack-no-character");
                return;
            }

            if (!Modal::Enter("the inventory")) return;

            // Mark the session before calling native code so any failure uses
            // the same cleanup path, including a partially opened window.
            g_open = true;
            g_owner = Selected()->getHandle();

            if (!Build())
            {
                Close(false, 0);
                Speech::Say(L10n::T("pack.unavailable"), Speech::Interrupt,
                            "pack-unavailable");
                return;
            }

            if (::gui == NULL) throw std::runtime_error("inventory GUI unavailable");
            g_native = true;
            ::gui->showInventory(g_owner, true, 0.0f, 0.0f);
            InventoryGUI* window = NativeWindow();
            if (window == NULL || !window->isVisible())
                throw std::runtime_error("native inventory did not become visible");
            Log::Write("Pack: native inventory visible for " + g_owner.toString() + ".");

            // Always the same section, for the sonar's reason: one remembered
            // across openings would mean I answered a question asked ten
            // minutes ago. And that section is the main grid rather than
            // Kenshi's first, which is the hip: "what am I carrying" is the
            // question this key asks, and the equipment slots answer a
            // different one. They are one press of the right arrow away.
            g_section = 0;
            for (size_t i = 0; i < g_sections.size(); ++i)
            {
                if (g_sections[i].raw == "main") { g_section = i; break; }
            }
            g_index = 0;
            g_open = true;
            g_logged = true;
            Announce();
        }
        catch (...)
        {
            Close(false, 0);
            Log::Write("Pack: failed while opening the accessible/native inventory.");
            Speech::Say(L10n::T("pack.unavailable"), Speech::Interrupt,
                        "pack-unavailable");
        }
    }

    void Tick(bool eligible)
    {
        if (!g_open || !eligible) return;
        try
        {
            InventoryGUI* window = NativeWindow();
            Character* who = g_owner.isValid() ? g_owner.getCharacter() : NULL;
            if (who == NULL || who != Selected() || window == NULL || !window->isVisible())
            {
                Log::Write("Pack: native inventory closed or owner changed; ending the list.");
                Close(true, 0);
            }
        }
        catch (...)
        {
            Log::Write("Pack: native inventory check failed; releasing the list.");
            Close(false, 0, false);
        }
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;

            const Keys::Action action = Keys::Of(keyCode, shift);
            const Keys::Action verb =
                Keys::GameplayOf(keyCode, shift, control, alt);

            if (action == Keys::Back || verb == Keys::Pack)
            {
                if (g_actions && action == Keys::Back)
                {
                    g_actions = false;
                    g_choices.clear();
                    Announce();
                    return;
                }
                Close(true, keyCode);
                return;
            }

            if (verb == Keys::Describe)
            {
                ReadDescription();
                return;
            }

            if (g_actions)
            {
                if (!control && !alt && action == Keys::Activate) ExecuteChoice();
                else if (Ring::Move(action, g_choice, g_choices.size()) || action == Keys::Repeat) AnnounceChoice();
                return;
            }
            if (!control && !alt && action == Keys::Activate)
            {
                OpenActions();
                return;
            }

            if (action == Keys::Increase || action == Keys::Decrease)
            {
                // Left and right change slot, the same way they change the
                // kind of thing in the sonar and the group in the character
                // sheet. Three lists, one pair of keys, one habit to learn.
                const int step = action == Keys::Increase ? 1 : -1;
                const int span = static_cast<int>(g_sections.size());
                int next = static_cast<int>(g_section) + step;
                while (next < 0) next += span;
                while (next >= span) next -= span;
                g_section = static_cast<size_t>(next);
                g_index = 0;
                Announce();
                return;
            }

            if (Ring::Move(action, g_index, g_sections[g_section].rows.size()))
            {
                Announce();
            }
        }
        catch (...)
        {
            Log::Write("Pack: failed while moving the cursor; closing it safely.");
            Close(false, 0);
            SayResult(L10n::T("pack.unavailable"));
        }
    }

    void Reset()
    {
        // HUD/world replacement owns destruction of the old native windows.
        Close(false, 0, false);
        g_logged = false;
    }
}
