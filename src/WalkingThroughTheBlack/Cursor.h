// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>

namespace MyGUI { class Widget; }

// The keyboard cursor: where the player is on a screen that has no keyboard.
//
// Kenshi's UI is mouse-only. There is no focus ring, no tab order, no arrow-key
// navigation anywhere in the game, and a mouse is exactly the input device a
// blind player does not have. So the mod keeps its own idea of "where you are",
// moves it with the keyboard, reads out what it lands on, and clicks for the
// player when they press it.
//
// It is deliberately screen-agnostic. Point it at the root widget of anything
// MyGUI has built -- the title screen today, the inventory and the map later --
// and it walks whatever is there. What it needs from the caller is that root
// and a name for the screen; everything else it reads from MyGUI at the moment
// the player asks, never from a table written in advance.
//
// Two rules that are load-bearing rather than stylistic:
//
//   * Everything here runs on the game's UI thread and nowhere else. MyGUI is
//     not thread-safe and the failure mode is an intermittent hang, so the
//     cursor lives entirely inside frame and key callbacks. What it does with
//     what it finds is hand it to Speech, which queues and returns.
//   * Widget pointers are borrowed, never owned. MyGUI can destroy a screen
//     underneath us at any time -- loading a save destroys the title screen -
//     so the cursor registers with MyGUI's unlinker and drops what it is
//     holding the moment the widget goes away. A dangling widget pointer here
//     is a crash in a game with an unsaved campaign.
namespace Cursor
{
    enum Profile { Generic, PauseMenu, OptionsMenu, AdvancedOptionsMenu,
                   SaveLoadMenu, Confirmation, ProspectingMenu };
    typedef bool (*VisibilityTest)(void* context);
    typedef void (*FrameHandler)(void* context, bool entering);
    typedef void (*KeyHandler)(void* context, int keyCode, bool shift);

    // Registers one screen in the pre-game flow. Kenshi constructs several of
    // them up front and only changes visibility later, so the cursor keeps all
    // their borrowed roots and follows the highest-priority visible one.
    //
    // The spoken screen name is read from `titleSuffix` when provided, then
    // from the root Window caption, and only then from `screenKey`. That order
    // keeps game text in the game's language and uses L10n solely for screens
    // that genuinely have no rendered title.
    //
    // `modalScreen` means this registered screen is allowed to own the cursor
    // while MyGUI reports a modal widget. `backWidget` is an optional real game
    // button to press for Escape; advanced options uses the same toggle button
    // a sighted player clicks. `priority` decides which visible tree is on top.
    // `visibilityTest` is optional. Some Kenshi windows leave their root widget
    // visible even while the window itself is closed, so their own getVisible()
    // method is the only reliable source of truth.
    //
    // `prologue` is said once in front of the first announcement. It exists for
    // the startup greeting, kept in the same utterance so it cannot race the
    // screen announcement and be cut off.
    void Register(MyGUI::Widget* root, const char* screenKey,
                  const char* titleSuffix, int priority, bool modalScreen,
                  MyGUI::Widget* backWidget, VisibilityTest visibilityTest,
                  void* visibilityContext, const std::string& prologue,
                  FrameHandler frameHandler = 0, KeyHandler keyHandler = 0,
                  Profile profile = Generic);

    // Specialized in-game windows share focus and unlink protection, but read
    // their own content. Their keys must not also operate the gameplay HUD.
    bool OwnsGameplay();
    bool OwnsConfirmation();

    // Forgets every registered screen and gives the keyboard back to the game.
    // Never speaks.
    void Detach();
}
