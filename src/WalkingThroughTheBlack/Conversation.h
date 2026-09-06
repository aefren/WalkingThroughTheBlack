// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
class DialogueWindow;
namespace Conversation
{
    void Register(DialogueWindow* window);
    // Called after the game replaces NPC text or responses. No widget access.
    void Changed();
}
