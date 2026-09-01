// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Keys.h"
#include "Config.h"
#include "Game.h"
#include "Log.h"
#include "Text.h"

#include <map>
#include <string>

namespace
{
    struct Named
    {
        const char* name;
        int code;
    };

    // MyGUI's key names, lowercased, plus the aliases a player is likely to
    // write. Deliberately complete rather than "the keys we happen to bind
    // today": the file is meant to be edited, and a name that is missing looks
    // exactly like a name that is broken.
    const Named kNames[] =
    {
        { "escape",       MyGUI::KeyCode::Escape },
        { "esc",          MyGUI::KeyCode::Escape },
        { "1",            MyGUI::KeyCode::One },
        { "2",            MyGUI::KeyCode::Two },
        { "3",            MyGUI::KeyCode::Three },
        { "4",            MyGUI::KeyCode::Four },
        { "5",            MyGUI::KeyCode::Five },
        { "6",            MyGUI::KeyCode::Six },
        { "7",            MyGUI::KeyCode::Seven },
        { "8",            MyGUI::KeyCode::Eight },
        { "9",            MyGUI::KeyCode::Nine },
        { "0",            MyGUI::KeyCode::Zero },
        { "minus",        MyGUI::KeyCode::Minus },
        { "equals",       MyGUI::KeyCode::Equals },
        { "backspace",    MyGUI::KeyCode::Backspace },
        { "tab",          MyGUI::KeyCode::Tab },
        { "a",            MyGUI::KeyCode::A },
        { "b",            MyGUI::KeyCode::B },
        { "c",            MyGUI::KeyCode::C },
        { "d",            MyGUI::KeyCode::D },
        { "e",            MyGUI::KeyCode::E },
        { "f",            MyGUI::KeyCode::F },
        { "g",            MyGUI::KeyCode::G },
        { "h",            MyGUI::KeyCode::H },
        { "i",            MyGUI::KeyCode::I },
        { "j",            MyGUI::KeyCode::J },
        { "k",            MyGUI::KeyCode::K },
        { "l",            MyGUI::KeyCode::L },
        { "m",            MyGUI::KeyCode::M },
        { "n",            MyGUI::KeyCode::N },
        { "o",            MyGUI::KeyCode::O },
        { "p",            MyGUI::KeyCode::P },
        { "q",            MyGUI::KeyCode::Q },
        { "r",            MyGUI::KeyCode::R },
        { "s",            MyGUI::KeyCode::S },
        { "t",            MyGUI::KeyCode::T },
        { "u",            MyGUI::KeyCode::U },
        { "v",            MyGUI::KeyCode::V },
        { "w",            MyGUI::KeyCode::W },
        { "x",            MyGUI::KeyCode::X },
        { "y",            MyGUI::KeyCode::Y },
        { "z",            MyGUI::KeyCode::Z },
        { "leftbracket",  MyGUI::KeyCode::LeftBracket },
        { "rightbracket", MyGUI::KeyCode::RightBracket },
        { "return",       MyGUI::KeyCode::Return },
        { "enter",        MyGUI::KeyCode::Return },
        { "semicolon",    MyGUI::KeyCode::Semicolon },
        { "apostrophe",   MyGUI::KeyCode::Apostrophe },
        { "grave",        MyGUI::KeyCode::Grave },
        { "backslash",    MyGUI::KeyCode::Backslash },
        { "comma",        MyGUI::KeyCode::Comma },
        { "period",       MyGUI::KeyCode::Period },
        { "slash",        MyGUI::KeyCode::Slash },
        { "space",        MyGUI::KeyCode::Space },
        { "f1",           MyGUI::KeyCode::F1 },
        { "f2",           MyGUI::KeyCode::F2 },
        { "f3",           MyGUI::KeyCode::F3 },
        { "f4",           MyGUI::KeyCode::F4 },
        { "f5",           MyGUI::KeyCode::F5 },
        { "f6",           MyGUI::KeyCode::F6 },
        { "f7",           MyGUI::KeyCode::F7 },
        { "f8",           MyGUI::KeyCode::F8 },
        { "f9",           MyGUI::KeyCode::F9 },
        { "f10",          MyGUI::KeyCode::F10 },
        { "f11",          MyGUI::KeyCode::F11 },
        { "f12",          MyGUI::KeyCode::F12 },
        { "numpad0",      MyGUI::KeyCode::Numpad0 },
        { "numpad1",      MyGUI::KeyCode::Numpad1 },
        { "numpad2",      MyGUI::KeyCode::Numpad2 },
        { "numpad3",      MyGUI::KeyCode::Numpad3 },
        { "numpad4",      MyGUI::KeyCode::Numpad4 },
        { "numpad5",      MyGUI::KeyCode::Numpad5 },
        { "numpad6",      MyGUI::KeyCode::Numpad6 },
        { "numpad7",      MyGUI::KeyCode::Numpad7 },
        { "numpad8",      MyGUI::KeyCode::Numpad8 },
        { "numpad9",      MyGUI::KeyCode::Numpad9 },
        { "numpadenter",  MyGUI::KeyCode::NumpadEnter },
        { "add",          MyGUI::KeyCode::Add },
        { "subtract",     MyGUI::KeyCode::Subtract },
        { "multiply",     MyGUI::KeyCode::Multiply },
        { "divide",       MyGUI::KeyCode::Divide },
        { "decimal",      MyGUI::KeyCode::Decimal },
        { "home",         MyGUI::KeyCode::Home },
        { "end",          MyGUI::KeyCode::End },
        { "pageup",       MyGUI::KeyCode::PageUp },
        { "pgup",         MyGUI::KeyCode::PageUp },
        { "pagedown",     MyGUI::KeyCode::PageDown },
        { "pgdn",         MyGUI::KeyCode::PageDown },
        { "insert",       MyGUI::KeyCode::Insert },
        { "delete",       MyGUI::KeyCode::Delete },
        { "arrowup",      MyGUI::KeyCode::ArrowUp },
        { "up",           MyGUI::KeyCode::ArrowUp },
        { "arrowdown",    MyGUI::KeyCode::ArrowDown },
        { "down",         MyGUI::KeyCode::ArrowDown },
        { "arrowleft",    MyGUI::KeyCode::ArrowLeft },
        { "left",         MyGUI::KeyCode::ArrowLeft },
        { "arrowright",   MyGUI::KeyCode::ArrowRight },
        { "right",        MyGUI::KeyCode::ArrowRight }
    };

    typedef std::map<int, Keys::Action> Bindings;
    typedef std::map<int, std::string> FirstNames;

    Bindings g_bindings;
    FirstNames g_firstName;
    bool g_ready = false;

    std::string Lower(const std::string& text)
    {
        std::string out = text;
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (out[i] >= 'A' && out[i] <= 'Z')
            {
                out[i] = static_cast<char>(out[i] - 'A' + 'a');
            }
        }
        return out;
    }

    std::string Trim(const std::string& text)
    {
        size_t first = 0;
        while (first < text.size() && (text[first] == ' ' || text[first] == '\t'))
        {
            ++first;
        }
        size_t last = text.size();
        while (last > first && (text[last - 1] == ' ' || text[last - 1] == '\t'))
        {
            --last;
        }
        return text.substr(first, last - first);
    }

    bool Lookup(const std::string& name, int& code)
    {
        for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); ++i)
        {
            if (name == kNames[i].name)
            {
                code = kNames[i].code;
                return true;
            }
        }
        return false;
    }

    // Later bindings win over earlier ones for the same key, so a player who
    // moves "space" from activate to repeat gets what they asked for rather
    // than one key that tries to do two things.
    void Bind(const std::string& list, Keys::Action action, const char* setting)
    {
        size_t at = 0;
        for (;;)
        {
            const size_t comma = list.find(',', at);
            const size_t count = (comma == std::string::npos) ? std::string::npos : comma - at;
            const std::string piece = Lower(Trim(list.substr(at, count)));

            if (!piece.empty())
            {
                int code = 0;
                if (Lookup(piece, code))
                {
                    g_bindings[code] = action;
                    // The first name in the list, kept as the player wrote it,
                    // because it is the one the mod will say out loud when a
                    // screen has to explain how to leave it.
                    if (g_firstName.find(action) == g_firstName.end())
                    {
                        g_firstName[action] = piece;
                    }
                }
                else
                {
                    Log::Write(std::string("Keys: ") + setting + " lists an unknown key: " +
                               piece + ". Ignoring it.");
                }
            }

            if (comma == std::string::npos)
            {
                break;
            }
            at = comma + 1;
        }
    }
}

namespace Keys
{
    void Init()
    {
        if (g_ready)
        {
            return;
        }
        g_ready = true;

        try
        {
            g_bindings.clear();
            g_firstName.clear();
            Bind(Config::KeyNext(),     Next,     "key_next");
            Bind(Config::KeyPrevious(), Previous, "key_previous");
            Bind(Config::KeyFirst(),    First,    "key_first");
            Bind(Config::KeyLast(),     Last,     "key_last");
            Bind(Config::KeySectionNext(),     SectionNext,     "key_section_next");
            Bind(Config::KeySectionPrevious(), SectionPrevious, "key_section_previous");
            Bind(Config::KeyDecrease(), Decrease, "key_decrease");
            Bind(Config::KeyIncrease(), Increase, "key_increase");
            Bind(Config::KeyBack(),     Back,     "key_back");
            Bind(Config::KeyActivate(), Activate, "key_activate");
            Bind(Config::KeyRepeat(),   Repeat,   "key_repeat");

            Log::Write("Keys: " + Text::Number(g_bindings.size()) + " keys bound.");
        }
        catch (...)
        {
            // Losing the bindings costs navigation, not the game. Everything
            // else the mod says keeps working.
            Log::Write("Keys: could not read the bindings; the cursor will not respond.");
            g_bindings.clear();
            g_firstName.clear();
        }
    }

    std::string KeyFor(Action action)
    {
        const FirstNames::const_iterator found = g_firstName.find(action);
        return found != g_firstName.end() ? found->second : std::string();
    }

    Action Of(int keyCode, bool shift)
    {
        const Bindings::const_iterator found = g_bindings.find(keyCode);
        if (found == g_bindings.end())
        {
            return None;
        }

        if (shift && found->second == Next)
        {
            return Previous;
        }
        return found->second;
    }

    const char* Name(Action action)
    {
        switch (action)
        {
        case Next:     return "next";
        case Previous: return "previous";
        case First:    return "first";
        case Last:     return "last";
        case SectionNext:     return "next section";
        case SectionPrevious: return "previous section";
        case Decrease: return "decrease";
        case Increase: return "increase";
        case Back:     return "back";
        case Activate: return "activate";
        case Repeat:   return "repeat";
        default:       return "none";
        }
    }
}
