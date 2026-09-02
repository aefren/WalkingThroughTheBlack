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

    // The log is written from at least three threads now -- the game thread that
    // loads us, the announce thread and the speech thread -- and two half-lines
    // interleaved is exactly the evidence that would be needed on the day it
    // happens. Initialised in Init, which runs alone before any of them exist.
    CRITICAL_SECTION g_lock;

    struct Guard
    {
        Guard()  { EnterCriticalSection(&g_lock); }
        ~Guard() { LeaveCriticalSection(&g_lock); }
    };

    // One run, one log. Kenshi is played for hours at a time and this file
    // records every screen the mod reads and every line it speaks, so a log
    // that only ever grew would end up unreadable by the person it is written
    // for -- and unquotable, which is worse, because reporting a fault means
    // pasting a piece of it somewhere.
    //
    // The run before this one is kept, once, as .prev.log. A log that erases
    // itself when the game restarts is a log that never survives the crash it
    // was written to explain, and restarting after a crash is the first thing
    // anybody does.
    void StartFresh(const std::wstring& folder)
    {
        const std::wstring previous =
            folder + L"\\WalkingThroughTheBlack.prev.log";
        // Neither call is checked on purpose: there may be no log yet, and a
        // previous one that cannot be moved -- open in an editor, read-only --
        // must cost the rotation and nothing else. The worst case is two runs
        // logged into one file, which is exactly what happened before this
        // existed.
        DeleteFileW(previous.c_str());
        MoveFileW(g_path.c_str(), previous.c_str());
    }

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
            StartFresh(folder);
            InitializeCriticalSection(&g_lock);
            g_ready = true;
        }
        catch (...)
        {
            g_ready = false;
            return;
        }

        Write("--- session start ---");
    }

    void Write(const std::string& line)
    {
        if (!g_ready)
        {
            return;
        }
        try
        {
            Guard guard;
            AppendLine(line);
        }
        catch (...)
        {
            // A log that throws would take the game down with it. Never.
        }
    }
}
