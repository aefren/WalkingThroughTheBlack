// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Conversation.h"
#include "Cursor.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"
#include <vector>

namespace
{
    struct Reply
    {
        int index; // Native index, even if an earlier widget is hidden.
        std::string text;
        bool enabled;
        bool operator==(const Reply& other) const
        { return index == other.index && text == other.text && enabled == other.enabled; }
    };
    struct Snapshot
    {
        std::string speaker;
        std::string text;
        std::vector<Reply> replies;
        bool operator==(const Snapshot& other) const
        { return speaker == other.speaker && text == other.text && replies == other.replies; }
    };

    // Only copied text and indices survive frames. The window is borrowed via
    // Cursor's registration, which expires when MyGUI unlinks its root.
    Snapshot g_snapshot;
    unsigned g_revision = 0;
    unsigned g_seenRevision = 0;
    size_t g_index = 0;
    bool g_ready = false;
    bool g_waiting = false;
    bool g_enterArmed = false;
    int g_activationKey = static_cast<int>(OIS::KC_RETURN);

    bool Visible(void* context)
    {
        DialogueWindow* window = static_cast<DialogueWindow*>(context);
        return window != 0 && window->getVisible();
    }

    Snapshot Read(DialogueWindow* window)
    {
        Snapshot out;
        out.speaker = Widgets::Caption(window->conversationNPCNameText);
        out.text = Widgets::Caption(window->conversationNPCSpeech);
        for (size_t i = 0; i < window->replyTexts.size(); ++i)
        {
            MyGUI::EditBox* widget = window->replyTexts[i];
            if (widget == 0 || !widget->getInheritedVisible()) continue;
            Reply reply;
            reply.index = static_cast<int>(i);
            reply.text = Widgets::Caption(widget);
            reply.enabled = widget->getInheritedEnabled();
            if (!reply.text.empty()) out.replies.push_back(reply);
        }
        return out;
    }

    std::string Row()
    {
        if (g_snapshot.replies.empty()) return L10n::T("conversation.waiting");
        const Reply& reply = g_snapshot.replies[g_index];
        std::string text = reply.text + ". " + L10n::Format("ui.position",
            Text::Number(g_index + 1), Text::Number(g_snapshot.replies.size()));
        if (!reply.enabled) text += ". " + L10n::T("conversation.disabled");
        return text;
    }

    void Speak(bool whole)
    {
        std::string text;
        if (whole)
        {
            text = g_snapshot.speaker;
            if (!g_snapshot.text.empty()) text += ". " + g_snapshot.text;
            text += ". " + L10n::T("conversation.help") + ". ";
        }
        text += Row();
        Speech::Say(text, Speech::Interrupt, "conversation");
    }

    // Text and response widgets can be rebuilt between key events. Always
    // compare the live set before using an index, including after answering.
    bool Refresh(DialogueWindow* window)
    {
        const Snapshot current = Read(window);
        if (g_ready && current == g_snapshot &&
            (!g_waiting || g_seenRevision == g_revision))
        {
            g_seenRevision = g_revision;
            return false;
        }
        g_snapshot = current;
        g_seenRevision = g_revision;
        g_index = 0;
        g_ready = true;
        g_waiting = false;
        Log::Write("Conversation: " + current.speaker + ": " + current.text);
        for (size_t i = 0; i < current.replies.size(); ++i)
            Log::Write("Conversation: response " + Text::Number(current.replies[i].index) +
                       ": " + current.replies[i].text);
        Speak(true); // One utterance: the first response cannot cut off the NPC.
        return true;
    }

    void Frame(void* context, bool entering)
    {
        if (entering)
        {
            g_ready = false;
            g_waiting = false;
            g_enterArmed = false;
        }
        if (::key != 0 && ::key->keyboard != 0 &&
            !::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(g_activationKey)) &&
            !::key->keyboard->isKeyDown(OIS::KC_RETURN) &&
            !::key->keyboard->isKeyDown(OIS::KC_NUMPADENTER))
            g_enterArmed = true;
        Refresh(static_cast<DialogueWindow*>(context));
    }

    void Key(void* context, int code, bool shift)
    {
        DialogueWindow* window = static_cast<DialogueWindow*>(context);
        const Keys::Action action = Keys::Of(code, shift);
        if (Refresh(window)) return; // Hear the new question before choosing.
        if (action == Keys::Repeat) { Speak(true); return; }
        if (g_snapshot.replies.empty() || g_waiting) return;
        if (action == Keys::Next)
            g_index = (g_index + 1) % g_snapshot.replies.size();
        else if (action == Keys::Previous)
            g_index = (g_index + g_snapshot.replies.size() - 1) % g_snapshot.replies.size();
        else if (action == Keys::First) g_index = 0;
        else if (action == Keys::Last) g_index = g_snapshot.replies.size() - 1;
        else if (action == Keys::Activate)
        {
            if (!g_enterArmed) return;
            g_enterArmed = false;
            g_activationKey = code;
            const Reply reply = g_snapshot.replies[g_index];
            if (!reply.enabled) { Speak(false); return; }
            g_waiting = true;
            Log::Write("Conversation: choosing native response " +
                       Text::Number(reply.index) + ": " + reply.text);
            Speech::Say(L10n::Format("conversation.chosen", reply.text),
                        Speech::Interrupt, "conversation-choice");
            window->activateResponse(reply.index);
            return; // No access to the window or reply widgets after activation.
        }
        else return;
        Speak(false);
    }
}

namespace Conversation
{
    void Register(DialogueWindow* window)
    {
        if (window == 0) return;
        Cursor::Register(window->mMainWidget, "screen.conversation", 0, 60, true,
                         0, Visible, window, std::string(), Frame, Key);
    }

    void Changed() { ++g_revision; }
}
