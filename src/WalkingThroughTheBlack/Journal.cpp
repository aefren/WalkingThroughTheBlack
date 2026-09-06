// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Journal.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <deque>
#include <string>
#include <vector>

namespace
{
    // Record runs on Kenshi's message threads and the review list runs on the
    // UI thread, so the history is shared state and is guarded like it. The
    // section is created in Init, which runs alone before the hook exists.
    CRITICAL_SECTION g_lock;
    bool g_lockReady = false;

    struct Guard
    {
        Guard()  { EnterCriticalSection(&g_lock); }
        ~Guard() { LeaveCriticalSection(&g_lock); }
    };

    // Oldest first, which is the order it is written in, and reversed once when
    // the review list opens. Bounded because a campaign runs for hours and an
    // unbounded record of everything anybody said is a memory leak with a nice
    // name on it.
    typedef std::deque<std::string> Lines;
    Lines g_lines;

    // The frozen copy the cursor walks, newest first. Taken under the lock at
    // opening so an arriving line cannot move the ground under the cursor.
    std::vector<std::string> g_view;

    size_t g_index = 0;
    bool g_open = false;
    bool g_pausedByUs = false;
    bool g_savedControlEnabled = true;
    bool g_savedControlValid = false;
    bool g_controlRestorePending = false;
    int g_controlRestoreKey = 0;

    std::string Compose(const std::string& owner, const std::string& message)
    {
        // Cleaned here rather than left to Speech, because this text is also
        // stored and re-spoken later: the colour markup Kenshi wraps a name in
        // would otherwise sit in the history for the rest of the session.
        const std::string clean = Text::Clean(message);
        const std::string speaker = Text::Clean(owner);
        if (clean.empty())
        {
            return std::string();
        }
        // A line with no owner is the game talking about the world rather than
        // somebody talking in it, and prefixing those would put a colon and a
        // silence in front of every warning.
        if (speaker.empty())
        {
            return clean;
        }
        return L10n::Format("journal.line", speaker, clean);
    }

    // The one place a line enters the history, so the bound is applied once
    // however the line got here.
    void Store(const std::string& text)
    {
        const size_t keep = Config::JournalHistory();
        Guard guard;
        g_lines.push_back(text);
        while (g_lines.size() > keep)
        {
            g_lines.pop_front();
        }
    }

    std::string Position(size_t index)
    {
        return L10n::Format("ui.position", Text::Number(index + 1),
                            Text::Number(g_view.size() + 1));
    }

    std::string Guide()
    {
        const std::string count = L10n::Format(
            g_view.size() == 1 ? "journal.count_one" : "journal.count_many",
            Text::Number(g_view.size()));
        return L10n::Format("journal.append", count, Position(0));
    }

    void Announce()
    {
        const std::string text = g_index == 0
            ? Guide()
            : L10n::Format("journal.append", g_view[g_index - 1],
                           Position(g_index));
        Log::Write("Journal: " + text);
        Speech::Say(text, Speech::Interrupt, "journal-cursor");
    }

    void RestoreControl()
    {
        if (g_savedControlValid && ::key != NULL)
        {
            ::key->controlEnabled = g_savedControlEnabled;
            g_savedControlValid = false;
        }
    }

    void RestorePause()
    {
        if (g_pausedByUs && ::ou != NULL)
        {
            ::ou->userPause(false);
        }
        g_pausedByUs = false;
    }

    void Close(bool announce, int closingKey)
    {
        if (!g_open) return;
        g_open = false;
        RestorePause();
        if (closingKey != 0)
        {
            // The sonar's reasoning, unchanged: Kenshi reads the keyboard on
            // its own account as well, so gameplay input stays off until the
            // key that closed the list comes back up. Otherwise that same
            // press goes on to do whatever Kenshi does with it, behind a list
            // that is no longer there to explain it.
            g_controlRestoreKey = closingKey;
            g_controlRestorePending = true;
        }
        else
        {
            RestoreControl();
        }
        g_view.clear();
        g_index = 0;
        Log::Write("Journal: closed.");
        if (announce)
        {
            Speech::Say(L10n::T("journal.closed"), Speech::Interrupt,
                        "journal-close");
        }
    }
}

namespace Journal
{
    void Init()
    {
        if (g_lockReady)
        {
            return;
        }
        InitializeCriticalSection(&g_lock);
        g_lockReady = true;
    }

    void Record(const std::string& owner, const std::string& message, int color)
    {
        try
        {
            if (!g_lockReady)
            {
                return;
            }

            const std::string text = Compose(owner, message);
            if (text.empty())
            {
                return;
            }

            Store(text);

            Log::Write("Journal: kind " + Text::Signed(color) + ": " + text);

            // Recorded either way, spoken only when nobody is already being
            // read to: the review list speaks the past on the interrupt
            // channel, and a line arriving mid-review would talk over the line
            // the player asked for. The world is paused while that list is
            // open, so this drops next to nothing -- and what it does drop is
            // in the history the player is reading at that moment.
            if (Config::JournalSpeak() && !g_open)
            {
                Speech::Say(text, Speech::Queued, "journal");
            }
        }
        catch (...)
        {
            Log::Write("Journal: failed while recording a log line.");
        }
    }

    void Note(const std::string& line)
    {
        try
        {
            if (!g_lockReady)
            {
                return;
            }
            // Cleaned here for the same reason Record cleans: this text is
            // stored and spoken again later, so markup left in it would sit in
            // the history for the rest of the session.
            const std::string text = Text::Clean(line);
            if (text.empty())
            {
                return;
            }
            Store(text);
        }
        catch (...)
        {
            Log::Write("Journal: failed while recording a note.");
        }
    }

    bool IsOpen()
    {
        return g_open;
    }

    void Open()
    {
        try
        {
            if (g_open || !g_lockReady) return;

            g_view.clear();
            {
                Guard guard;
                // Newest first. What the log is opened for is what just
                // happened, and a list that made the player walk the whole
                // campaign to reach it is a list nobody opens twice.
                for (size_t i = g_lines.size(); i > 0; --i)
                {
                    g_view.push_back(g_lines[i - 1]);
                }
            }

            if (g_view.empty())
            {
                Log::Write("Journal: nothing recorded yet.");
                Speech::Say(L10n::T("journal.empty"), Speech::Interrupt,
                            "journal-empty");
                return;
            }

            if (::ou != NULL && !::ou->isPaused())
            {
                ::ou->userPause(true);
                g_pausedByUs = true;
            }
            if (::key != NULL)
            {
                g_savedControlEnabled = ::key->controlEnabled;
                g_savedControlValid = true;
                ::key->controlEnabled = false;
            }

            g_index = 0;
            g_open = true;
            Log::Write("Journal: opened with " + Text::Number(g_view.size()) +
                       " lines.");
            Announce();
        }
        catch (...)
        {
            RestoreControl();
            RestorePause();
            g_view.clear();
            g_open = false;
            Log::Write("Journal: failed while opening the log.");
            Speech::Say(L10n::T("journal.unavailable"), Speech::Interrupt,
                        "journal-unavailable");
        }
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;

            const Keys::Action action = Keys::Of(keyCode, shift);
            const Keys::Action verb =
                Keys::GameplayOf(keyCode, shift, control, alt);

            // The opening key closes it as well, which is what a hand already
            // resting on that key is going to do when the reading is done.
            if (action == Keys::Back || verb == Keys::Journal)
            {
                Close(true, keyCode);
                return;
            }
            if (action == Keys::First)
            {
                g_index = 0;
                Announce();
                return;
            }
            if (action == Keys::Last)
            {
                g_index = g_view.size();
                Announce();
                return;
            }
            if (action != Keys::Next && action != Keys::Previous)
            {
                return;
            }

            const int span = static_cast<int>(g_view.size() + 1);
            int next = static_cast<int>(g_index) +
                       (action == Keys::Next ? 1 : -1);
            while (next < 0) next += span;
            while (next >= span) next -= span;
            g_index = static_cast<size_t>(next);
            Announce();
        }
        catch (...)
        {
            Log::Write("Journal: failed while moving the cursor; closing it safely.");
            Close(false, 0);
        }
    }

    void Tick()
    {
        try
        {
            if (!g_controlRestorePending || ::key == NULL ||
                ::key->keyboard == NULL)
            {
                return;
            }
            if (!::key->keyboard->isKeyDown(
                    static_cast<OIS::KeyCode>(g_controlRestoreKey)))
            {
                RestoreControl();
                g_controlRestorePending = false;
                g_controlRestoreKey = 0;
            }
        }
        catch (...)
        {
            Log::Write("Journal: failed while restoring gameplay input.");
        }
    }

    void Reset()
    {
        if (g_open)
        {
            Close(false, 0);
        }
        else
        {
            RestoreControl();
            RestorePause();
        }
        g_controlRestorePending = false;
        g_controlRestoreKey = 0;
        if (g_lockReady)
        {
            Guard guard;
            g_lines.clear();
        }
    }
}
