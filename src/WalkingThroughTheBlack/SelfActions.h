// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

class Character;

namespace SelfActions
{
    // Text and complete identities only; no objects or menu widgets survive a call.
    struct Option
    {
        int task;
        std::string label;
        std::string description;
        std::string actor;
        std::string target;
        std::string dependency;
    };

    bool Build(Character* actor, std::vector<Option>& options);
    // Rebuilds the native offer, revalidates its identities, then requests one
    // ordinary order for actor alone. The result never claims completion.
    bool Request(Character* actor, const Option& option, std::string& result);
}
