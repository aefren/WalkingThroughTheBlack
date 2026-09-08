// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "SonarSettings.h"
#include "KeyValues.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Paths.h"
#include "Ring.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include "Speech.h"
#include "Text.h"

#include <fstream>

namespace
{
    const size_t kTowns = SonarCategories::FilterCount;
    const size_t kCount = kTowns + 1;
    bool g_detailed[kCount] = { false };
    bool g_loaded = false;
    bool g_open = false;
    size_t g_index = 0;

    const char* LabelKey(size_t index)
    {
        return index == kTowns ? "sonar.category.towns" :
            SonarCategories::FilterLabelKey(static_cast<SonarCategories::Filter>(index));
    }

    std::wstring SettingsPath()
    {
        const std::wstring folder = Paths::ModuleFolder();
        return folder.empty() ? std::wstring() : folder + L"\\sonar-settings.cfg";
    }

    void Load()
    {
        if (g_loaded) return;
        const std::wstring path = SettingsPath();
        if (path.empty()) return;
        KeyValues::Map values;
        KeyValues::Read(path, values);
        for (size_t i = 0; i < kCount; ++i)
        {
            const KeyValues::Map::const_iterator found = values.find(LabelKey(i));
            g_detailed[i] = found != values.end() &&
                (found->second == "1" || found->second == "true" || found->second == "on");
        }
        g_loaded = true;
    }

    bool Save()
    {
        try
        {
            const std::wstring path = SettingsPath();
            if (path.empty()) return false;
            const std::wstring temporary = path + L".tmp";
            std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
            if (!file.is_open()) return false;
            file << "# Alt+End detail: 1 = names, 0 = category count.\r\n";
            for (size_t i = 0; i < kCount; ++i)
                file << LabelKey(i) << " = " << (g_detailed[i] ? "1" : "0") << "\r\n";
            file.close();
            const bool saved = !file.fail() && MoveFileExW(temporary.c_str(),
                path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
            if (!saved) DeleteFileW(temporary.c_str());
            return saved;
        }
        catch (...) { return false; }
    }

    void Say(const std::string& text)
    {
        Log::Write("Sonar settings: " + text);
        Speech::Say(text, Speech::Interrupt, "sonar-settings");
    }

    std::string State(size_t index)
    {
        return L10n::Format("sonar.settings_state", L10n::T(LabelKey(index)),
            L10n::T(g_detailed[index] ? "sonar.settings_checked" : "sonar.settings_unchecked"));
    }

    void Announce()
    {
        if (g_index == 0)
            Say(L10n::Format("sonar.settings_guide", Text::Number(kCount),
                Keys::KeyFor(Keys::Activate), Keys::KeyFor(Keys::Back)));
        else
            Say(State(g_index - 1) + ". " + Ring::Position(g_index, kCount));
    }

    void Close(int code)
    {
        if (!g_open) return;
        g_open = false;
        g_index = 0;
        Modal::Leave(code);
    }
}

namespace SonarSettings
{
    bool Detailed(SonarCategories::Filter category)
    {
        Load();
        return category >= SonarCategories::FilterAllies &&
               category < SonarCategories::FilterCount && g_detailed[category];
    }

    bool DetailedTowns() { Load(); return g_detailed[kTowns]; }
    bool IsOpen() { return g_open; }

    void Open()
    {
        try
        {
            if (g_open) return;
            Load();
            if (!Modal::Enter("sonar settings")) return;
            g_open = true;
            g_index = 0;
            Announce();
        }
        catch (...)
        {
            Close(0);
            Say(L10n::T("sonar.settings_unavailable"));
        }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;
            if (Keys::GameplayOf(code, shift, control, alt) == Keys::SonarSettings)
            {
                Close(code);
                Say(L10n::T("sonar.settings_closed"));
                return;
            }
            if (control || alt) return;
            const Keys::Action action = Keys::Of(code, shift);
            int space = 0;
            const bool activate = action == Keys::Activate ||
                (Keys::Code("space", space) && code == space);
            if (action == Keys::Back)
            {
                Close(code);
                Say(L10n::T("sonar.settings_closed"));
            }
            else if (activate && g_index != 0)
            {
                const size_t index = g_index - 1;
                g_detailed[index] = !g_detailed[index];
                const bool saved = Save();
                Log::Write(std::string("Sonar settings: ") + LabelKey(index) +
                    (g_detailed[index] ? " = 1" : " = 0") +
                    (saved ? "; saved." : "; could not save; session only."));
                Say(State(index) + (saved ? std::string() :
                    ". " + L10n::T("sonar.settings_save_failed")));
            }
            else if (action == Keys::Repeat || activate ||
                     Ring::Move(action, g_index, kCount))
                Announce();
        }
        catch (...)
        {
            Close(0);
            Say(L10n::T("sonar.settings_unavailable"));
        }
    }

    void Reset() { Close(0); }
}
