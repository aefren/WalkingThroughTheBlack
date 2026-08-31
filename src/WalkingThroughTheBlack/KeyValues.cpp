// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "KeyValues.h"

#include <fstream>
#include <string>

namespace
{
    std::string Trim(const std::string& text)
    {
        std::string::size_type first = 0;
        while (first < text.size() &&
               (text[first] == ' ' || text[first] == '\t' || text[first] == '\r'))
        {
            ++first;
        }
        std::string::size_type last = text.size();
        while (last > first &&
               (text[last - 1] == ' ' || text[last - 1] == '\t' || text[last - 1] == '\r'))
        {
            --last;
        }
        return text.substr(first, last - first);
    }
}

namespace KeyValues
{
    bool Read(const std::wstring& path, Map& out)
    {
        try
        {
            // Opened in binary and split by hand: text mode would translate line
            // endings but not tell us whether the file is CRLF, and a player's
            // editor may save either.
            std::ifstream file(path.c_str(), std::ios::binary);
            if (!file.is_open())
            {
                return false;
            }

            std::string line;
            bool firstLine = true;
            while (std::getline(file, line))
            {
                if (firstLine)
                {
                    firstLine = false;
                    // Notepad writes a UTF-8 BOM and says nothing about it. Left
                    // in place it would make the first key unmatchable, which
                    // looks exactly like "my edit was ignored".
                    if (line.size() >= 3 &&
                        static_cast<unsigned char>(line[0]) == 0xEFu &&
                        static_cast<unsigned char>(line[1]) == 0xBBu &&
                        static_cast<unsigned char>(line[2]) == 0xBFu)
                    {
                        line.erase(0, 3);
                    }
                }

                const std::string trimmed = Trim(line);
                if (trimmed.empty() || trimmed[0] == '#')
                {
                    continue;
                }

                // Only whole-line comments. A '#' inside a value is a literal:
                // spoken text may legitimately contain one, and eating the rest
                // of the line would silently truncate a translation.
                const std::string::size_type equals = trimmed.find('=');
                if (equals == std::string::npos || equals == 0)
                {
                    continue;
                }

                const std::string key = Trim(trimmed.substr(0, equals));
                const std::string value = Trim(trimmed.substr(equals + 1));
                if (!key.empty())
                {
                    out[key] = value;
                }
            }
            return true;
        }
        catch (...)
        {
            return false;
        }
    }
}
