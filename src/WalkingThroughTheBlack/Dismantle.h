// Walking Through the Black - GPL-3.0-or-later
#pragma once

class hand;

// Receipts for character orders, not the building's instant UI operation.
namespace Dismantle
{
    void Install();
    void Requested(const hand& target);
    void Reset();
    void BeginLoad();
    void EndLoad();
}
