// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <map>
#include <string>

namespace LootReceipt
{
    struct Item
    {
        std::string kind; // FCS identity, material, manufacturer, quality and charges
        std::string place;
        int quantity;
        bool equipped;
        Item() : quantity(0), equipped(false) {}
    };
    typedef std::map<std::string, Item> Snapshot; // keyed by full native handle

    // Confirm exactly one unit leaving the chosen source and entering the
    // destination. An old handle may vanish when Kenshi splits/merges a stack.
    // Do not infer success from a matching display name or source loss alone.
    inline bool Confirm(const Snapshot& sourceBefore, const Snapshot& destinationBefore,
                        const Snapshot& sourceAfter, const Snapshot& destinationAfter,
                        const std::string& selected, Item& received)
    {
        const Snapshot::const_iterator chosen = sourceBefore.find(selected);
        if (chosen == sourceBefore.end() || chosen->second.kind.empty() ||
            chosen->second.quantity < 1) return false;
        for (Snapshot::const_iterator it = sourceBefore.begin(); it != sourceBefore.end(); ++it)
        {
            const Snapshot::const_iterator after = sourceAfter.find(it->first);
            const int expected = it->second.quantity - (it->first == selected ? 1 : 0);
            if (after == sourceAfter.end()) { if (expected != 0) return false; }
            else if (after->second.quantity != expected || after->second.kind != it->second.kind)
                return false;
        }
        for (Snapshot::const_iterator it = sourceAfter.begin(); it != sourceAfter.end(); ++it)
            if (sourceBefore.find(it->first) == sourceBefore.end()) return false;

        for (Snapshot::const_iterator it = destinationBefore.begin(); it != destinationBefore.end(); ++it)
        {
            const Snapshot::const_iterator after = destinationAfter.find(it->first);
            if (after == destinationAfter.end() || after->second.kind != it->second.kind ||
                after->second.quantity < it->second.quantity) return false;
        }
        bool found = false;
        for (Snapshot::const_iterator it = destinationAfter.begin(); it != destinationAfter.end(); ++it)
        {
            const Snapshot::const_iterator before = destinationBefore.find(it->first);
            const long long oldCount = before == destinationBefore.end() ? 0 : before->second.quantity;
            const long long increase = static_cast<long long>(it->second.quantity) - oldCount;
            if (increase == 0) continue;
            if (increase != 1 || found || it->second.kind != chosen->second.kind) return false;
            received = it->second;
            found = true;
        }
        return found;
    }
}
