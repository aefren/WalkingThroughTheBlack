// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
class hand;

namespace Loot
{
    // Deferred until the sonar has relinquished Modal and the opening key.
    void Request(const hand& target);
    // Buildings with a native inventory use the same guarded transfer/receipt.
    bool CanOpenBuilding(const hand& target);
    void RequestBuilding(const hand& target);
    // Wait for the real inventory pair opened by this native default order.
    // Does not open windows or send another order; actor may be the nearest
    // selected member chosen by Kenshi rather than the main selected member.
    void ObserveNativeOrder(const hand& actor, const hand& target);
    bool IsOpen();
    void Tick(bool canQuery);
    void HandleKey(int code, bool shift, bool control, bool alt);
    void Reset();
}
