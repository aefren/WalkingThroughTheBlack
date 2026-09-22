// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include "Bearings.h"
#include <string>
class Character;

// The world's acoustic viewpoint. Selection remains the owner of orders.
namespace Listener
{
    bool Read(Bearings::View& view);
    bool Follows(Character* character);
    // Tracking identity, independent of selected character, floor and motion.
    // Continuous movement keeps the existing radar cadence and pending rounds.
    std::string Identity();
    // Announce only native transitions between free camera and following.
    void Tick(bool available);
}
