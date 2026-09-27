// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <ois/OISKeyboard.h>

// OIS delivers to Kenshi before the HUD polls keys. Kenshi's receiver injects
// into MyGUI, then handles Escape even when controlEnabled is false. Filter
// before that receiver; do not change bindings or destroy UI in a callback.
class SettingsKeyboard : public OIS::KeyListener
{
public:
    SettingsKeyboard() : keyboard_(NULL), previous_(NULL), active_(false),
        escapeDown_(false), escapePending_(false) {}

    bool Attach(OIS::Keyboard* keyboard)
    {
        if (keyboard == NULL || !keyboard->buffered()) return false;
        OIS::KeyListener* listener = keyboard->getEventCallback();
        if (listener == NULL || listener == this) return false;
        // Do not wrap a replacement receiver which might already forward to us.
        if (keyboard == keyboard_ && previous_ != NULL && listener != previous_)
            return false;
        keyboard_ = keyboard;
        previous_ = listener;
        escapeDown_ = false;
        escapePending_ = false;
        active_ = true;
        keyboard->setEventCallback(this);
        return Owns(keyboard);
    }

    bool Owns(OIS::Keyboard* keyboard) const
    {
        return active_ && keyboard != NULL && keyboard == keyboard_ &&
            keyboard->getEventCallback() == this;
    }

    void Detach(OIS::Keyboard* keyboard)
    {
        if (Owns(keyboard)) keyboard->setEventCallback(previous_);
        active_ = false;
        escapeDown_ = escapePending_ = false;
        // Keep the delegate for a receiver installed by someone else that may
        // still forward to us. Never overwrite that receiver during cleanup.
    }

    bool TakeEscape()
    {
        const bool pending = escapePending_;
        escapePending_ = false;
        return pending;
    }

    virtual bool keyPressed(const OIS::KeyEvent& event)
    {
        if (active_ && event.key == OIS::KC_ESCAPE)
        {
            if (!escapeDown_) escapePending_ = true;
            escapeDown_ = true;
            return true;
        }
        return previous_ != NULL ? previous_->keyPressed(event) : true;
    }

    virtual bool keyReleased(const OIS::KeyEvent& event)
    {
        if (active_ && event.key == OIS::KC_ESCAPE)
        {
            escapeDown_ = false;
            return true;
        }
        return previous_ != NULL ? previous_->keyReleased(event) : true;
    }

private:
    OIS::Keyboard* keyboard_;
    OIS::KeyListener* previous_;
    bool active_, escapeDown_, escapePending_;
    SettingsKeyboard(const SettingsKeyboard&);
    SettingsKeyboard& operator=(const SettingsKeyboard&);
};
