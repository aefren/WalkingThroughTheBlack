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

    // A number as text, for the log.
    //
    // Not decoration over std::to_string: the 2010 toolset only overloads it for
    // long long, unsigned long long and long double, so passing a DWORD, an
    // unsigned or a size_t is ambiguous there while compiling silently on a
    // modern one. Everything widens to one type here, in one place, so that
    // difference cannot come back the day the toolset changes.
    std::string Number(unsigned long long value);

    // The same for a value that can be below zero. Needed because the game
    // answers some questions with a negative: a success chance of -118 means
    // "no chance at all", and through the unsigned formatter that came out as
    // 18446744073709551498, which is not a number anybody can read in a bug
    // report.
    std::string Signed(long long value);

    // A float as text, for the log, with `places` digits after the point.
    //
    // This exists because casting one to an integer is how a measurement gets
    // destroyed by the instrument taking it. The watcher's first vitals trace
    // logged "hunger 2, overall health 0" for a character the screen showed at
    // 299 hunger and untouched health: a ratio below one truncates to zero and
    // a scale of hundredths truncates to its leading digit, and both come back
    // looking like readings rather than like damage. NaN and infinity are named
    // rather than printed, for the same reason.
    std::string Decimal(double value, unsigned places);

    // Turns a rendered MyGUI caption into something a screen reader can read
    // aloud: drops MyGUI's colour markup, normalises whitespace, trims.
    //
    // Defensive by contract: on any failure it returns the input untouched.
    // A cleanup bug must be able to make speech ugly, never silent.
    std::string Clean(const std::string& text);
}
