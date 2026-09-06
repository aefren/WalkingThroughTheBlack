// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <vector>

namespace
{
    bool IsHexDigit(char c)
    {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    }

    // MyGUI's own markup, and the only markup a caption can carry: '#' opens a
    // six-digit colour tag (#RRGGBB) and '##' is an escaped literal '#'. See
    // MyGUI::TextIterator. Anything else stays exactly as it was -- Kenshi's
    // text is full of stray '#' characters in item and faction names, and a
    // greedy stripper would eat the words after them.
    //
    // Whitespace is normalised in the same pass: tabs and the UTF-8 no-break
    // space (C2 A0, which MyGUI emits and NVDA reads as nothing at all) become
    // ordinary spaces, and every flavour of line break becomes '\n'.
    std::string StripMarkup(const std::string& text)
    {
        std::string out;
        out.reserve(text.size());

        for (std::string::size_type i = 0; i < text.size(); )
        {
            const char c = text[i];

            if (c == '#')
            {
                if (i + 1 < text.size() && text[i + 1] == '#')
                {
                    out.push_back('#');
                    i += 2;
                    continue;
                }
                if (i + 6 < text.size() &&
                    IsHexDigit(text[i + 1]) && IsHexDigit(text[i + 2]) && IsHexDigit(text[i + 3]) &&
                    IsHexDigit(text[i + 4]) && IsHexDigit(text[i + 5]) && IsHexDigit(text[i + 6]))
                {
                    i += 7;
                    continue;
                }
                out.push_back('#');
                ++i;
                continue;
            }

            if (c == '\r')
            {
                out.push_back('\n');
                if (i + 1 < text.size() && text[i + 1] == '\n')
                {
                    ++i;
                }
                ++i;
                continue;
            }

            if (c == '\t' || c == '\v' || c == '\f')
            {
                out.push_back(' ');
                ++i;
                continue;
            }

            if (static_cast<unsigned char>(c) == 0xC2u &&
                i + 1 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0xA0u)
            {
                out.push_back(' ');
                i += 2;
                continue;
            }

            out.push_back(c);
            ++i;
        }

        return out;
    }

    // Runs of spaces become one; spaces hugging a line break disappear; three or
    // more line breaks become two, because a paragraph gap is worth hearing and
    // six blank lines are not. Line breaks survive on purpose: readers pause at
    // them, and a tooltip run together into one sentence is exhausting.
    std::string CollapseWhitespace(const std::string& text)
    {
        std::string out;
        out.reserve(text.size());

        unsigned newlines = 0;
        bool space = false;

        for (std::string::size_type i = 0; i < text.size(); ++i)
        {
            const char c = text[i];

            if (c == '\n')
            {
                space = false;
                ++newlines;
                continue;
            }
            if (c == ' ')
            {
                space = true;
                continue;
            }

            if (newlines > 0)
            {
                // Not at the start: a caption that opens with blank lines
                // must not make the reader pause before it has said anything.
                if (!out.empty())
                {
                    out.append(newlines > 1 ? 2 : 1, '\n');
                }
                newlines = 0;
                space = false;
            }
            else if (space && !out.empty())
            {
                out.push_back(' ');
            }
            space = false;

            out.push_back(c);
        }

        return out;
    }
}

namespace Text
{
    std::wstring ToWide(const std::string& utf8)
    {
        if (utf8.empty())
        {
            return std::wstring();
        }
        const int needed = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                                               static_cast<int>(utf8.size()), NULL, 0);
        if (needed <= 0)
        {
            return std::wstring();
        }
        std::vector<wchar_t> buffer(static_cast<size_t>(needed));
        MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()),
                            &buffer[0], needed);
        return std::wstring(&buffer[0], static_cast<size_t>(needed));
    }

    std::string ToUtf8(const std::wstring& text)
    {
        if (text.empty())
        {
            return std::string();
        }
        const int needed = WideCharToMultiByte(CP_UTF8, 0, text.c_str(),
                                               static_cast<int>(text.size()),
                                               NULL, 0, NULL, NULL);
        if (needed <= 0)
        {
            return std::string();
        }
        std::vector<char> buffer(static_cast<size_t>(needed));
        WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                            &buffer[0], needed, NULL, NULL);
        return std::string(&buffer[0], static_cast<size_t>(needed));
    }

    std::string Number(unsigned long long value)
    {
        // Hand-rolled rather than std::ostringstream: this is called from the
        // speech thread's logging path, and a stream carries locale machinery
        // that would format a thousands separator on some machines and not on
        // others. A log that reads differently per locale is a log that costs a
        // round trip to interpret.
        char buffer[21];
        char* end = buffer + sizeof(buffer);
        char* at = end;
        do
        {
            *--at = static_cast<char>('0' + (value % 10));
            value /= 10;
        } while (value != 0);
        return std::string(at, end);
    }

    std::string Signed(long long value)
    {
        if (value < 0)
        {
            // Negated as unsigned so the most negative value of the type does
            // not overflow on the way.
            return "-" + Number(static_cast<unsigned long long>(-(value + 1)) + 1);
        }
        return Number(static_cast<unsigned long long>(value));
    }

    std::string Decimal(double value, unsigned places)
    {
        // Written the day a log line destroyed the measurement it existed to
        // take. The watcher's vitals trace cast the game's floats to long long
        // and wrote "hunger 2, overall health 0" for a character the screen
        // showed at 299 hunger and perfect health: a value below one truncates
        // to nothing, and a scale of hundredths truncates to its first digit.
        // A number that only survives when it happens to be large is not a
        // measurement, and this project decides thresholds by measuring.
        if (places > 6)
        {
            places = 6;
        }

        // Not a number, and either infinity. Named rather than printed,
        // because "0" for a NaN is the same lie as the one above.
        if (!(value == value))
        {
            return "nan";
        }
        if (value > 1.0e18 || value < -1.0e18)
        {
            return value > 0.0 ? "+huge" : "-huge";
        }

        const bool negative = value < 0.0;
        if (negative)
        {
            value = -value;
        }

        unsigned long long scale = 1;
        for (unsigned i = 0; i < places; ++i)
        {
            scale *= 10;
        }

        // Rounded rather than truncated, so the printed digits are the nearest
        // representation of the reading and not a floor of it.
        const unsigned long long scaled =
            static_cast<unsigned long long>(value * static_cast<double>(scale) +
                                            0.5);
        const unsigned long long whole = scaled / scale;
        const unsigned long long fraction = scaled % scale;

        std::string text = negative ? "-" : "";
        text += Number(whole);
        if (places == 0)
        {
            return text;
        }
        // Padded on the left: 0.05 at two places is ".05", never ".5".
        std::string digits = Number(fraction);
        while (digits.size() < places)
        {
            digits = "0" + digits;
        }
        return text + "." + digits;
    }

    std::string Clean(const std::string& text)
    {
        if (text.empty())
        {
            return text;
        }
        try
        {
            return CollapseWhitespace(StripMarkup(text));
        }
        catch (...)
        {
            // Only bad_alloc can get here, and even then: ugly speech beats no
            // speech. The original string is always safe to hand to the reader.
            return text;
        }
    }
}
