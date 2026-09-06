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
                   Text::Decimal(single, 3) +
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
        float carried = 0.0f;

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
            carried += out.weight;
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

        // Added up from the sections just read, rather than taken from
        // Inventory::totalWeight. That member answered 0.0 the first time the
        // inventory was opened and 4.4 every time after -- on an unchanged
        // character carrying an iron club and a loincloth, whose own sections
        // reported 3.4 and 1.0 correctly on that very first reading. It is
        // maintained lazily, so it is right eventually and wrong exactly once:
        // the first time anybody asks. Adding up the parts is also the answer
        // a listener can check, because the parts are what they just heard.
        g_subject = L10n::Format("pack.subject", who->getName(),
                                 Text::Decimal(carried, 1));
        return true;
    }

    std::string Guide()
    {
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
        std::string text;
        if (g_index != 0)
        {
            const Row& row = g_sections[g_section].rows[g_index - 1];
            text = Descriptions::Read(row.target.isValid() ? row.target.getItem() : NULL);
        }
        Speech::Say(text.empty() ? L10n::T("sheet.no_description") : text,
                    Speech::Interrupt, "pack-description");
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
                    !slot->isLimitedSlotCompatible(item)) continue;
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
            (sourceBag == NULL || !body->hasItem(sourceBag))))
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
            // ContainerItem::dropItem delegates to its equipper, which can be
            // absent for a bag carried in main. Use our validated character
            // for physical placement, then remove from the actual inventory.
            if (bodySource) from->dropItem(item);
            else
            {
                static_cast<RootObject*>(who)->dropItem(item);
                from->removeItemDontDestroy_returnsItem(item, -1, true);
            }
            Item* after = target.isValid() ? target.getItem() : NULL;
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
                (destinationBag == NULL || !body->hasItem(destinationBag)))
            {
                Log::Write("Pack: rejected destination ownership: " + destination.owner.toString());
                SayResult(L10n::T("pack.changed")); return;
            }
            if (equipment && to != NULL && !to->isEmpty())
            { SayResult(L10n::T("pack.slot_occupied")); return; }
            if (equipment && quantity != 1)
            { SayResult(L10n::T("pack.equip_stack")); return; }
            if (to == NULL || to == source || !to->getEnabled() ||
                !to->isLimitedSlotCompatible(item) ||
                (!bodyDestination && item->getInventory() != NULL) ||
                !to->hasRoomForItem(item->getGameData(), quantity))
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

    void Close(bool announce, int closingKey)
    {
        if (!g_open) return;
        g_open = false;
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

            g_owner = Selected()->getHandle();

            if (!Build())
            {
                Modal::Abandon();
                g_sections.clear();
                Speech::Say(L10n::T("pack.unavailable"), Speech::Interrupt,
                            "pack-unavailable");
                return;
            }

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
            Modal::Abandon();
            g_sections.clear();
            g_subject.clear();
            g_open = false;
            Log::Write("Pack: failed while reading the inventory.");
            Speech::Say(L10n::T("pack.unavailable"), Speech::Interrupt,
                        "pack-unavailable");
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
        Close(false, 0);
        g_logged = false;
    }
}
