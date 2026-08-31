// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Log.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstdio>

namespace
{
    std::wstring g_path;
    bool g_ready = false;

    // Opened and closed per line rather than held open. Kenshi can crash, and a
    // handle we are holding open is a log that loses its last -- most
    // interesting -- lines. This runs a handful of times per session, so the
    // cost does not matter.
    void AppendLine(const std::string& line)
    {
        FILE* file = NULL;
        if (_wfopen_s(&file, g_path.c_str(), L"a, ccs=UTF-8") != 0 || file == NULL)
        {
            return;
        }

        SYSTEMTIME now;
        GetLocalTime(&now);
        fwprintf(file, L"[%04u-%02u-%02u %02u:%02u:%02u.%03u] %hs\n",
                 now.wYear, now.wMonth, now.wDay,
                 now.wHour, now.wMinute, now.wSecond, now.wMilliseconds,
                 line.c_str());
        fclose(file);
    }
}

namespace Log
{
    void Init(const std::wstring& folder)
    {
        if (g_ready || folder.empty())
        {
            return;
        }

        try
        {
            g_path = folder + L"\\WalkingThroughTheBlack.log";
            g_ready = true;
        }
        catch (...)
        {
            g_ready = false;
            return;
        }

        AppendLine("--- session start ---");
    }

    void Write(const std::string& line)
    {
        if (!g_ready)
        {
            return;
        }
        try
        {
            AppendLine(line);
        }
        catch (...)
        {
            // A log that throws would take the game down with it. Never.
        }
    }
}
