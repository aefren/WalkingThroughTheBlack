// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Text handling for everything that is about to be spoken.
//
// Clean() is THE cleanup point. Not one hook, not one caller: here. Every mod
// in this series has re-learnt the same lesson -- cleanup scattered across
// hooks drifts apart, and the strings that reach the reader stop being
// predictable. Speech::Say calls it and nobody else needs to.
namespace Text
{
    // UTF-8 <-> UTF-16. Empty in, empty out; never throws.
    std::wstring ToWide(const std::string& utf8);
    std::string  ToUtf8(const std::wstring& text);

    // Turns a rendered MyGUI caption into something a screen reader can read
    // aloud: drops MyGUI's colour markup, normalises whitespace, trims.
    //
    // Defensive by contract: on any failure it returns the input untouched.
    // A cleanup bug must be able to make speech ugly, never silent.
    std::string Clean(const std::string& text);
}
