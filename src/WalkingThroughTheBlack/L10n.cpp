// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "L10n.h"
#include "KeyValues.h"
#include "Log.h"
#include "Text.h"

#include <cstring>

namespace
{
    struct Entry
    {
        const char* key;
        const char* english;
    };

    // The English defaults. Today there is exactly one, because today the mod
    // says exactly one thing; every line added in Phase 1 lands here first and
    // reaches a hook only through T() or Format().
    const Entry kEnglish[] =
    {
        { "plugin.loaded", "{0}, version {1}" }
    };

    KeyValues::Map g_overrides;
    bool g_hasOverrides = false;

    const char* EnglishFor(const char* key)
    {
        for (size_t i = 0; i < sizeof(kEnglish) / sizeof(kEnglish[0]); ++i)
        {
            if (std::strcmp(kEnglish[i].key, key) == 0)
            {
                return kEnglish[i].english;
            }
        }
        return NULL;
    }

    // Every occurrence, not just the first: a translation is free to repeat a
    // placeholder, and word order is exactly what a translator needs to move.
    // The search resumes past the inserted text, so a value that itself
    // contains "{0}" cannot loop.
    void Substitute(std::string& text, const char* placeholder, const std::string& value)
    {
        const size_t width = std::strlen(placeholder);
        std::string::size_type at = text.find(placeholder);
        while (at != std::string::npos)
        {
            text.replace(at, width, value);
            at = text.find(placeholder, at + value.size());
        }
    }
}

namespace L10n
{
    void Init(const std::wstring& folder, const std::string& languageCode)
    {
        g_overrides.clear();
        g_hasOverrides = false;

        if (folder.empty() || languageCode.empty() || languageCode == "en")
        {
            return;
        }

        try
        {
            const std::wstring path =
                folder + L"\\lang\\" + Text::ToWide(languageCode) + L".lang";

            if (!KeyValues::Read(path, g_overrides))
            {
                Log::Write("L10n: no translation for '" + languageCode + "'; speaking English.");
                g_overrides.clear();
                return;
            }

            g_hasOverrides = !g_overrides.empty();
            Log::Write("L10n: loaded " + std::to_string(g_overrides.size()) +
                       " strings for '" + languageCode + "'.");
        }
        catch (...)
        {
            g_overrides.clear();
            g_hasOverrides = false;
            Log::Write("L10n: could not load '" + languageCode + "'; speaking English.");
        }
    }

    std::string T(const char* key)
    {
        if (key == NULL || *key == '\0')
        {
            return std::string();
        }
        try
        {
            if (g_hasOverrides)
            {
                const KeyValues::Map::const_iterator found = g_overrides.find(key);
                // An empty value means the translator left the line blank. That
                // is a missing translation, not a request for silence.
                if (found != g_overrides.end() && !found->second.empty())
                {
                    return found->second;
                }
            }

            const char* english = EnglishFor(key);
            return english != NULL ? std::string(english) : std::string(key);
        }
        catch (...)
        {
            return std::string(key);
        }
    }

    std::string Format(const char* key, const std::string& first)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            return text;
        }
        catch (...)
        {
            return first;
        }
    }

    std::string Format(const char* key, const std::string& first, const std::string& second)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            Substitute(text, "{1}", second);
            return text;
        }
        catch (...)
        {
            return first + " " + second;
        }
    }
}
