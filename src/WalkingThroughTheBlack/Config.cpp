// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Config.h"
#include "KeyValues.h"
#include "Log.h"
#include "Text.h"

#include <cstdlib>

namespace
{
    const wchar_t* const kFileName = L"\\WalkingThroughTheBlack.cfg";

    bool g_ready = false;

    std::string g_language = "en";
    unsigned g_announceDelayMs = 3000;
    unsigned g_dedupeMs = 150;
    unsigned g_queueMax = 64;

    // Clamps rather than rejects, and says so in the log. A player who typed
    // 999999 gets the maximum and an explanation, not silence and no clue.
    void ReadNumber(const KeyValues::Map& values, const char* key,
                    unsigned lowest, unsigned highest, unsigned& target)
    {
        const KeyValues::Map::const_iterator found = values.find(key);
        if (found == values.end())
        {
            return;
        }

        char* end = NULL;
        const unsigned long parsed = std::strtoul(found->second.c_str(), &end, 10);
        if (end == found->second.c_str() || (end != NULL && *end != '\0'))
        {
            Log::Write(std::string("Config: ") + key + " is not a number ('" +
                       found->second + "'); keeping " + Text::Number(target) + ".");
            return;
        }

        unsigned value = static_cast<unsigned>(parsed);
        if (parsed > highest)
        {
            value = highest;
        }
        if (value < lowest)
        {
            value = lowest;
        }
        if (value != parsed)
        {
            Log::Write(std::string("Config: ") + key + "=" + found->second +
                       " is out of range; using " + Text::Number(value) + ".");
        }
        target = value;
    }
}

namespace Config
{
    void Init(const std::wstring& folder)
    {
        if (g_ready || folder.empty())
        {
            return;
        }
        g_ready = true;

        try
        {
            KeyValues::Map values;
            if (!KeyValues::Read(folder + kFileName, values))
            {
                Log::Write("Config: no WalkingThroughTheBlack.cfg; using defaults.");
                return;
            }

            const KeyValues::Map::const_iterator language = values.find("language");
            if (language != values.end() && !language->second.empty())
            {
                g_language = language->second;
            }

            ReadNumber(values, "announce_delay_ms", 0, 60000, g_announceDelayMs);
            ReadNumber(values, "dedupe_ms", 0, 5000, g_dedupeMs);
            ReadNumber(values, "speech_queue_max", 1, 1024, g_queueMax);

            Log::Write("Config: language=" + g_language +
                       ", announce_delay_ms=" + Text::Number(g_announceDelayMs) +
                       ", dedupe_ms=" + Text::Number(g_dedupeMs) +
                       ", speech_queue_max=" + Text::Number(g_queueMax) + ".");
        }
        catch (...)
        {
            Log::Write("Config: unexpected failure while reading the file; using defaults.");
        }
    }

    const std::string& Language()     { return g_language; }
    unsigned AnnounceDelayMs()        { return g_announceDelayMs; }
    unsigned DedupeMs()               { return g_dedupeMs; }
    unsigned QueueMax()               { return g_queueMax; }
}
