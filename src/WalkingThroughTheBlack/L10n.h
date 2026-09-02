// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

// Every word the mod ADDS lives here, keyed and translatable.
//
// The rule, and it cost a full audit in Fear & Hunger 1 to learn it: no string
// that reaches the player's ears is written in a hook. Not one. English is
// compiled in as the default; a translation is a plain text file
// lang\<code>.lang next to the DLL, "key = value" per line, UTF-8.
//
// The other half of the rule matters just as much: GAME text never comes
// through here. What the player hears from Kenshi itself is the caption MyGUI
// already rendered, in whatever language the player's Kenshi is running. L10n
// translates our own connective words -- labels, counts, the words that turn
// three numbers into a sentence -- and interpolates the game's text into them.
namespace L10n
{
    // Loads lang\<languageCode>.lang unless the code is English. A missing file,
    // a partial file or a broken line all fall back to English, so a translation
    // can never make the mod mute.
    void Init(const std::wstring& folder, const std::string& languageCode);

    // The string for `key`, or the key itself when nothing defines it. Returning
    // the key on purpose: a typo that is spoken aloud gets fixed, a typo that
    // turns into silence gets shipped.
    std::string T(const char* key);

    // As T, with {0} and {1} substituted. A translation that drops a placeholder
    // simply loses that word; it never throws and never truncates the sentence.
    std::string Format(const char* key, const std::string& first);
    std::string Format(const char* key, const std::string& first, const std::string& second);
    std::string Format(const char* key, const std::string& first,
                       const std::string& second, const std::string& third);
}
