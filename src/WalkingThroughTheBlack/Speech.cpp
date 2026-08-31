// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Speech.h"
#include "Config.h"
#include "Log.h"
#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <process.h>
#include <deque>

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

    struct Utterance
    {
        std::wstring text;
        bool interrupt;
        const char* tag;   // always a string literal from a call site
    };

    // Where the voice thread has got to. Read by producers to know whether a
    // line still has somewhere to go.
    enum VoiceState
    {
        VoiceStarting,   // Tolk not loaded yet; queue and it will be spoken
        VoiceReady,
        VoiceDead        // no voice this session; stop pretending otherwise
    };

    CRITICAL_SECTION g_lock;
    bool g_lockReady = false;

    HANDLE g_wake = NULL;
    HANDLE g_thread = NULL;
    volatile LONG g_stopping = 0;
    bool g_started = false;

    std::wstring g_folder;
    std::wstring g_reader;
    VoiceState g_state = VoiceStarting;

    std::deque<Utterance> g_queue;

    std::string g_lastText;
    ULONGLONG g_lastTicks = 0;

    struct Guard
    {
        Guard()  { EnterCriticalSection(&g_lock); }
        ~Guard() { LeaveCriticalSection(&g_lock); }
    };

    bool Stopping()
    {
        return InterlockedCompareExchange(&g_stopping, 0, 0) != 0;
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

    // Runs on the speech thread, and that is the whole point: Tolk_Load may
    // create a SAPI voice through COM, and a COM object created on one thread
    // and used from another is a marshalling problem waiting for the worst
    // possible moment. Load, speak and unload all happen here, on one thread,
    // for the life of the process.
    bool LoadTolk()
    {
        // Tolk internally does LoadLibrary("nvdaControllerClient64.dll") with a
        // BARE name. Windows searches the executable's folder first, which is
        // the Kenshi root -- not ours -- so it would come up empty and Tolk
        // would fall silent without reporting anything.
        //
        // Pre-loading the client by absolute path fixes that: a later
        // LoadLibrary for a bare name finds the module already loaded under that
        // base name and hands back the same handle. RE_Kenshi also calls
        // AddDllDirectory on our folder before loading us, which may well be
        // enough on its own, but this does not depend on that.
        const std::wstring clientPath = g_folder + L"\\nvdaControllerClient64.dll";
        if (LoadLibraryW(clientPath.c_str()) == NULL)
        {
            // Not fatal: without it Tolk can still reach SAPI and other readers.
            Log::Write("Speech: could not pre-load nvdaControllerClient64.dll (error " +
                       std::to_string(GetLastError()) + "); NVDA may be unavailable.");
        }

        const std::wstring tolkPath = g_folder + L"\\Tolk.dll";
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
        const std::wstring reader = detected ? detected : L"";
        {
            Guard guard;
            g_reader = reader;
        }

        Log::Write(reader.empty()
                   ? std::string("Speech: ready, but no screen reader detected (SAPI fallback).")
                   : "Speech: ready, screen reader is " + Text::ToUtf8(reader) + ".");
        return true;
    }

    void UnloadTolk()
    {
        if (g_tolk == NULL)
        {
            return;
        }
        try
        {
            if (g_unload != NULL)
            {
                g_unload();
            }
        }
        catch (...)
        {
        }
        g_tolk = NULL;
    }

    // The consumer. One utterance at a time, in order, off the game's threads.
    unsigned __stdcall SpeechThread(void*)
    {
        const bool ok = LoadTolk();
        {
            Guard guard;
            g_state = ok ? VoiceReady : VoiceDead;
            if (!ok)
            {
                // Nothing will ever come out, so hold nothing.
                g_queue.clear();
            }
        }
        if (!ok)
        {
            return 0;
        }

        for (;;)
        {
            WaitForSingleObject(g_wake, INFINITE);

            for (;;)
            {
                if (Stopping())
                {
                    break;
                }

                Utterance item;
                {
                    Guard guard;
                    if (g_queue.empty())
                    {
                        break;
                    }
                    item = g_queue.front();
                    g_queue.pop_front();
                }

                bool spoken = false;
                try
                {
                    spoken = g_output(item.text.c_str(), item.interrupt);
                }
                catch (...)
                {
                    // Tolk is C and should not throw. If it ever does, this
                    // thread swallowing it is the difference between a mute mod
                    // and a crashed campaign.
                    spoken = false;
                }

                Log::Write(std::string("Speech: Tolk_Output[") + item.tag + "] " +
                           (item.interrupt ? "interrupt" : "queued") + " returned " +
                           (spoken ? "true" : "false") + ".");
            }

            if (Stopping())
            {
                break;
            }
        }

        {
            Guard guard;
            g_queue.clear();
        }
        UnloadTolk();
        return 0;
    }
}

namespace Speech
{
    bool Init(const std::wstring& folder)
    {
        if (g_started)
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
            g_folder = folder;

            InitializeCriticalSection(&g_lock);
            g_lockReady = true;

            // Auto-reset: every SetEvent wakes the thread exactly once, and the
            // thread drains the whole queue before waiting again, so a burst of
            // twenty events costs one wake-up rather than twenty.
            g_wake = CreateEventW(NULL, FALSE, FALSE, NULL);
            if (g_wake == NULL)
            {
                Log::Write("Speech: could not create the wake event; no voice.");
                return false;
            }

            // _beginthreadex rather than CreateThread: the CRT is linked
            // statically and this thread uses it (streams, std::string), so it
            // needs its own CRT state.
            const uintptr_t thread = _beginthreadex(NULL, 0, &SpeechThread, NULL, 0, NULL);
            if (thread == 0)
            {
                Log::Write("Speech: could not start the speech thread; no voice.");
                CloseHandle(g_wake);
                g_wake = NULL;
                return false;
            }

            g_thread = reinterpret_cast<HANDLE>(thread);
            g_started = true;
            return true;
        }
        catch (...)
        {
            Log::Write("Speech: unexpected failure during init; no voice.");
            return false;
        }
    }

    bool Say(const std::string& text, Channel channel, const char* tag)
    {
        if (!g_started || !g_lockReady || text.empty())
        {
            return false;
        }
        if (tag == NULL)
        {
            tag = "";
        }

        try
        {
            // The single cleanup point. Not in the hook, not in the caller:
            // here, once, for everything that will ever be spoken.
            const std::string cleaned = Text::Clean(text);
            if (cleaned.empty())
            {
                return false;
            }

            bool accepted = false;
            size_t interrupted = 0;
            bool overflowed = false;

            {
                Guard guard;

                if (g_state == VoiceDead)
                {
                    return false;
                }

                // De-duplication, in the voice layer, where both sources of the
                // same sentence finally meet. The window is measured from the
                // last line ACCEPTED, so a hook firing every frame is heard
                // once and not once per window.
                const ULONGLONG now = GetTickCount64();
                if (cleaned == g_lastText && now - g_lastTicks < Config::DedupeMs())
                {
                    return false;
                }
                g_lastText = cleaned;
                g_lastTicks = now;

                Utterance item;
                item.text = Text::ToWide(cleaned);
                item.interrupt = (channel == Interrupt);
                item.tag = tag;
                if (item.text.empty())
                {
                    return false;
                }

                if (channel == Interrupt)
                {
                    // The last one wins, and that means our queue too. Passing
                    // interrupt to Tolk only clears the READER's queue; anything
                    // still sitting here would be spoken afterwards and undo the
                    // interruption the caller asked for.
                    interrupted = g_queue.size();
                    g_queue.clear();
                }

                g_queue.push_back(item);

                // Safety valve, not policy. The queued channel promises to drop
                // nothing, and under any sane load it does not; if the queue has
                // grown past the configured ceiling the mod is already minutes
                // behind, and the oldest line is the one worth least.
                while (g_queue.size() > Config::QueueMax())
                {
                    g_queue.pop_front();
                    overflowed = true;
                }

                accepted = true;
            }

            if (accepted)
            {
                SetEvent(g_wake);
            }
            if (interrupted > 0)
            {
                Log::Write(std::string("Speech: interrupt[") + tag + "] dropped " +
                           std::to_string(interrupted) + " queued line(s).");
            }
            if (overflowed)
            {
                Log::Write(std::string("Speech: queue full at ") +
                           std::to_string(Config::QueueMax()) +
                           "; dropped the oldest line(s).");
            }
            return accepted;
        }
        catch (...)
        {
            // Silence beats a crash, always.
            return false;
        }
    }

    std::wstring ScreenReader()
    {
        if (!g_lockReady)
        {
            return std::wstring();
        }
        try
        {
            Guard guard;
            return g_reader;
        }
        catch (...)
        {
            return std::wstring();
        }
    }

    void Shutdown()
    {
        if (!g_started)
        {
            return;
        }

        InterlockedExchange(&g_stopping, 1);
        if (g_wake != NULL)
        {
            SetEvent(g_wake);
        }

        // Bounded. If the reader has wedged inside Tolk_Output, hanging the
        // game's shutdown on it would be a worse bug than the leak of not
        // unloading: the player would be left with a window that will not close.
        if (g_thread != NULL)
        {
            if (WaitForSingleObject(g_thread, 3000) == WAIT_OBJECT_0)
            {
                CloseHandle(g_thread);
            }
            else
            {
                Log::Write("Speech: the speech thread did not stop in time; leaving Tolk loaded.");
            }
            g_thread = NULL;
        }

        if (g_wake != NULL)
        {
            CloseHandle(g_wake);
            g_wake = NULL;
        }
        g_started = false;

        // The critical section is deliberately never deleted. Say() is called
        // from Kenshi's threads and checks g_started before it touches the lock,
        // but "checks" is not "holds": deleting a section another thread is
        // about to enter is undefined behaviour, and leaking one at shutdown
        // costs nothing at all.
    }
}
