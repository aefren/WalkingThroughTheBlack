// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Speech.h"
#include "Log.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <vector>

namespace
{
    // Tolk's C API. Bound by name at runtime rather than linked, so no import
    // library and no ABI contract with however Tolk.dll was built.
    typedef void           (*Tolk_Load_t)();
    typedef bool           (*Tolk_IsLoaded_t)();
    typedef void           (*Tolk_Unload_t)();
    typedef void           (*Tolk_TrySAPI_t)(bool);
    typedef const wchar_t* (*Tolk_DetectScreenReader_t)();
    typedef bool           (*Tolk_Output_t)(const wchar_t*, bool);

    HMODULE g_tolk = NULL;
    Tolk_Load_t               g_load = NULL;
    Tolk_IsLoaded_t           g_isLoaded = NULL;
    Tolk_Unload_t             g_unload = NULL;
    Tolk_TrySAPI_t            g_trySAPI = NULL;
    Tolk_DetectScreenReader_t g_detect = NULL;
    Tolk_Output_t             g_output = NULL;

    bool g_ready = false;
    std::wstring g_reader;

    std::string Narrow(const std::wstring& text)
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

    std::wstring Widen(const std::string& text)
    {
        if (text.empty())
        {
            return std::wstring();
        }
        const int needed = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                               static_cast<int>(text.size()), NULL, 0);
        if (needed <= 0)
        {
            return std::wstring();
        }
        std::vector<wchar_t> buffer(static_cast<size_t>(needed));
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                            &buffer[0], needed);
        return std::wstring(&buffer[0], static_cast<size_t>(needed));
    }

    // Every symbol is required; a partial bind is treated as no Tolk at all.
    bool BindTolk()
    {
        g_load     = reinterpret_cast<Tolk_Load_t>(GetProcAddress(g_tolk, "Tolk_Load"));
        g_isLoaded = reinterpret_cast<Tolk_IsLoaded_t>(GetProcAddress(g_tolk, "Tolk_IsLoaded"));
        g_unload   = reinterpret_cast<Tolk_Unload_t>(GetProcAddress(g_tolk, "Tolk_Unload"));
        g_trySAPI  = reinterpret_cast<Tolk_TrySAPI_t>(GetProcAddress(g_tolk, "Tolk_TrySAPI"));
        g_detect   = reinterpret_cast<Tolk_DetectScreenReader_t>(GetProcAddress(g_tolk, "Tolk_DetectScreenReader"));
        g_output   = reinterpret_cast<Tolk_Output_t>(GetProcAddress(g_tolk, "Tolk_Output"));

        return g_load && g_isLoaded && g_unload && g_trySAPI && g_detect && g_output;
    }
}

namespace Speech
{
    bool Init(const std::wstring& folder)
    {
        if (g_ready)
        {
            return true;
        }
        if (folder.empty())
        {
            Log::Write("Speech: no module folder, no voice.");
            return false;
        }

        try
        {
            // Tolk internally does LoadLibrary("nvdaControllerClient64.dll") with
            // a BARE name. Windows searches the executable's folder first, which
            // is the Kenshi root -- not ours -- so it would come up empty and
            // Tolk would fall silent without reporting anything.
            //
            // Pre-loading the client by absolute path fixes that: a later
            // LoadLibrary for a bare name finds the module already loaded under
            // that base name and hands back the same handle. RE_Kenshi also calls
            // AddDllDirectory on our folder before loading us, which may well be
            // enough on its own, but this does not depend on that.
            const std::wstring clientPath = folder + L"\\nvdaControllerClient64.dll";
            if (LoadLibraryW(clientPath.c_str()) == NULL)
            {
                // Not fatal: without it Tolk can still reach SAPI and other readers.
                Log::Write("Speech: could not pre-load nvdaControllerClient64.dll (error " +
                           std::to_string(GetLastError()) + "); NVDA may be unavailable.");
            }

            const std::wstring tolkPath = folder + L"\\Tolk.dll";
            g_tolk = LoadLibraryW(tolkPath.c_str());
            if (g_tolk == NULL)
            {
                Log::Write("Speech: could not load Tolk.dll (error " +
                           std::to_string(GetLastError()) + "); no voice.");
                return false;
            }

            if (!BindTolk())
            {
                Log::Write("Speech: Tolk.dll is missing expected exports; no voice.");
                FreeLibrary(g_tolk);
                g_tolk = NULL;
                return false;
            }

            // Must precede Tolk_Load. SAPI is the safety net for a player with no
            // screen reader running: better a robotic voice than silence.
            g_trySAPI(true);
            g_load();

            if (!g_isLoaded())
            {
                Log::Write("Speech: Tolk_Load did not take; no voice.");
                return false;
            }

            // Tolk owns this string. Copy it and never free it: releasing memory
            // that belongs to Tolk is what tore down the process in an earlier mod.
            const wchar_t* detected = g_detect();
            g_reader = detected ? detected : L"";

            Log::Write(g_reader.empty()
                       ? std::string("Speech: ready, but no screen reader detected (SAPI fallback).")
                       : "Speech: ready, screen reader is " + Narrow(g_reader) + ".");

            g_ready = true;
            return true;
        }
        catch (...)
        {
            Log::Write("Speech: unexpected failure during init; no voice.");
            return false;
        }
    }

    bool Say(const std::string& text, bool interrupt, const char* tag)
    {
        if (!g_ready || text.empty())
        {
            return false;
        }
        try
        {
            const std::wstring wide = Widen(text);
            if (wide.empty())
            {
                return false;
            }
            const bool spoken = g_output(wide.c_str(), interrupt);
            Log::Write(std::string("Speech: Tolk_Output[") + tag + "] returned " +
                       (spoken ? "true" : "false") + ".");
            return spoken;
        }
        catch (...)
        {
            // Silence beats a crash, always.
            return false;
        }
    }

    std::wstring ScreenReader()
    {
        return g_reader;
    }

    void Shutdown()
    {
        if (!g_ready)
        {
            return;
        }
        try
        {
            g_unload();
        }
        catch (...)
        {
        }
        g_ready = false;
    }
}
