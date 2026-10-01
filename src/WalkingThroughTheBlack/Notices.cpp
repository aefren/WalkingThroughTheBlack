// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "Notices.h"
#include "Config.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <deque>
#include <vector>

namespace
{
    struct Notice
    {
        std::string text;
        std::string source;
        ULONGLONG tick;
        bool interrupt;
    };
    SRWLOCK g_lock = SRWLOCK_INIT;
    class Guard
    {
    public:
        Guard() { AcquireSRWLockExclusive(&g_lock); }
        ~Guard() { ReleaseSRWLockExclusive(&g_lock); }
    private:
        Guard(const Guard&);
        Guard& operator=(const Guard&);
    };
    std::deque<Notice> g_lines;
    std::deque<Notice> g_pending;
    // Only the UI thread owns the frozen review and its cursor.
    std::vector<std::string> g_view;
    size_t g_index = 0;
    bool g_open = false;

    void Announce()
    {
        const std::string text = g_index == 0
            ? L10n::Format("notices.guide", Text::Number(g_view.size()), Config::KeyNotices())
            : g_view[g_index - 1];
        const std::string row = L10n::Format("journal.append", text,
                                           Ring::Position(g_index, g_view.size()));
        Log::Write("Notices: " + row);
        Speech::Say(row, Speech::Interrupt, "notices-cursor");
    }
    void Close(bool announce, int key)
    {
        if (!g_open) return;
        g_open = false;
        Modal::Leave(key);
        g_view.clear();
        g_index = 0;
        Log::Write("Notices: closed.");
        if (announce)
            Speech::Say(L10n::T("notices.closed"), Speech::Interrupt, "notices-close");
    }
}

namespace Notices
{
    void Record(const std::string& message, bool interrupt, const char* source)
    {
        try
        {
            Notice notice;
            notice.text = Text::Clean(message);
            if (notice.text.empty()) return;
            notice.source = source != NULL ? source : "screen";
            notice.interrupt = interrupt;
            {
                Guard guard;
                notice.tick = GetTickCount64();
                // Native callers can retry the same failed order every frame.
                // Crime transitions already have their own semantic observer:
                // do not suppress a genuine leave/re-enter of the same crime.
                if (!interrupt)
                {
                    for (std::deque<Notice>::reverse_iterator it = g_lines.rbegin();
                         it != g_lines.rend(); ++it)
                    {
                        if (notice.tick - it->tick >= Config::NoticesRepeatMs()) break;
                        if (!it->interrupt && it->text == notice.text) return;
                    }
                }
                g_lines.push_back(notice);
                while (g_lines.size() > Config::NoticesHistory()) g_lines.pop_front();
                g_pending.push_back(notice);
                // History remains available even if presentation falls behind.
                while (g_pending.size() > Config::NoticesHistory()) g_pending.pop_front();
            }
            Log::Write("Notices: recorded [" + notice.source + "] " + notice.text);
        }
        catch (...) { Log::Write("Notices: could not record notice."); }
    }

    void Tick()
    {
        try
        {
            std::deque<Notice> pending;
            {
                Guard guard;
                pending.swap(g_pending);
            }
            if (pending.empty()) return;
            // A burst gets one complete cue, not a series of restarted buffers.
            // Independent owner: neither speech interrupts nor radar resets
            // stop this one-shot sound.
            if (Config::NoticesPingVolume() > 0)
            {
                const bool played = MarkerAudio::Prepare(1, MarkerAudio::Ping1, MarkerAudio::Notifications) &&
                    MarkerAudio::Update(1, 0.0f, 1.0f,
                        static_cast<float>(Config::NoticesPingVolume()) / 100.0f,
                        true, MarkerAudio::Notifications);
                Log::Write(played ? "Notices: ping1 played." : "Notices: ping1 playback failed.");
            }
            if (!Config::NoticesSpeak() || g_open) return;
            // Deliver one interrupting crime batch first; otherwise each crime
            // would erase the previous one, including ordinary pending notices.
            std::string urgent;
            for (size_t i = 0; i < pending.size(); ++i)
                if (pending[i].interrupt)
                    urgent = urgent.empty() ? pending[i].text :
                        L10n::Format("journal.append", urgent, pending[i].text);
            if (!urgent.empty()) Speech::Say(urgent, Speech::Interrupt, "crime-notice");
            for (size_t i = 0; i < pending.size(); ++i)
                if (!pending[i].interrupt)
                    Speech::Say(pending[i].text, Speech::Queued, "screen-notice");
        }
        catch (...) { Log::Write("Notices: announcement failed; history retained."); }
    }

    bool IsOpen() { return g_open; }

    void Open()
    {
        try
        {
            if (g_open) return;
            g_view.clear();
            {
                Guard guard;
                for (size_t i = g_lines.size(); i > 0; --i)
                    g_view.push_back(g_lines[i - 1].text);
            }
            if (g_view.empty())
            {
                Speech::Say(L10n::T("notices.empty"), Speech::Interrupt, "notices-empty");
                return;
            }
            if (!Modal::Enter("notice history")) { g_view.clear(); return; }
            g_open = true;
            g_index = 0;
            Log::Write("Notices: opened with " + Text::Number(g_view.size()) + " lines.");
            Announce();
        }
        catch (...)
        {
            Close(false, 0);
            g_view.clear();
            Log::Write("Notices: failed to open history.");
            Speech::Say(L10n::T("notices.unavailable"), Speech::Interrupt, "notices-unavailable");
        }
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;
            const Keys::Action action = Keys::Of(keyCode, shift);
            if (action == Keys::Back ||
                Keys::GameplayOf(keyCode, shift, control, alt) == Keys::Notices)
            { Close(true, keyCode); return; }
            if (Ring::Move(action, g_index, g_view.size())) Announce();
        }
        catch (...) { Close(false, 0); Log::Write("Notices: navigation failed."); }
    }

    void Reset(const char* reason)
    {
        Close(false, 0);
        size_t count;
        {
            Guard guard;
            count = g_lines.size();
            g_lines.clear();
            g_pending.clear();
        }
        MarkerAudio::Reset(MarkerAudio::Notifications);
        Log::Write("Notices: cleared " + Text::Number(count) + " lines (" +
                   (reason != NULL ? reason : "world reset") + ").");
    }
}
