// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <map>
#include <string>

// One plain-text format for both files a player may edit: the config and a
// translation. "key = value" per line, "#" comments, UTF-8, order irrelevant.
//
// Deliberately not INI, JSON or XML. Both files are edited by blind players in
// Notepad with a screen reader, where a missing brace is a silent catastrophe
// and a stray line is not. Anything unparseable is skipped, never fatal.
namespace KeyValues
{
    typedef std::map<std::string, std::string> Map;

    // Fills `out` with every well-formed line. Returns false only when the file
    // could not be opened at all -- a caller that treats a missing file as
    // "use the defaults" wants to know the difference. Never throws.
    bool Read(const std::wstring& path, Map& out);
}
