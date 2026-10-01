// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "CrimeNotice.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Notices.h"
#include "Panels.h"
#include "StealthAccess.h"
#include "Text.h"
#include "Widgets.h"

namespace
{
    struct State
    {
        int crime;
        bool caught;
        State() : crime(0), caught(false) {}
    };
    State g_seen;
    std::string g_owner;

    bool CrimeCountdown(const std::string& caption)
    {
        // Rendered TextBox captions keep MyGUI colour tags. The live crime
        // panel supplies e.g. "#492620(20)", even though only "(20)" is drawn.
        const std::string value = Text::Clean(caption);
        // Native crime row: "Committing Crime!" / "(N)". Other statuses
        // sharing the panel must not be mistaken for it, even when their
        // bounty tooltip happens to mention the same crime.
        if (value.size() < 3 || value[0] != '(' || value[value.size() - 1] != ')') return false;
        for (size_t i = 1; i + 1 < value.size(); ++i)
            if (value[i] < '0' || value[i] > '9') return false;
        return true;
    }
}

namespace CrimeNotice
{
    void Tick(MainBarGUI* mainbar)
    {
        try
        {
            if (StealthAccess::Loading() || mainbar == NULL ||
                mainbar->mMainWidget == NULL || ::ou == NULL || ::ou->player == NULL)
                return;
            Character* who = ::ou->player->selectedCharacter.getCharacter();
            if (who == NULL || !who->isValid() || !who->isPlayerCharacter()) return;
            const std::string id = who->getHandle().toString();
            if (g_owner != id) { g_seen = State(); g_owner = id; }
            const int crime = static_cast<int>(who->crimes.committingCrime);
            if (crime == CRIME_NONE) { g_seen = State(); return; }
            if (crime < CRIME_NONE || crime >= CRIME_END) return;
            // Steam 1.0.65 Character::getGUIData uses exactly this threshold
            // for its "currently committing" / "has been caught" tooltip.
            // The changing numeric countdown must not retrigger announcements.
            const bool caught = who->crimes.crimeExpiry > 3.0f;
            if (g_seen.crime == crime && g_seen.caught == caught) return;

            MyGUI::Widget* banner = Widgets::Find(mainbar->mMainWidget, "BountyPanel");
            DatapanelGUI* panel = mainbar->getDatapanel("BountyPanel");
            MyGUI::Widget* text = banner != NULL ? Widgets::Find(banner, "BountyText") : NULL;
            if (banner == NULL || !banner->getInheritedVisible() || !banner->getVisible() ||
                text == NULL || !text->getInheritedVisible() || !text->getVisible() ||
                panel == NULL || panel->getObject().toString() != id) return;

            // Refresh only on a semantic transition, on the same UI thread as
            // the native update. Do not read a previous owner's cached tooltip.
            who->getGUIData(panel, panel->getCurrentCategory());
            Panels::Lines lines;
            Panels::ReadCurrent(panel, lines);
            const std::string label = Text::Clean(BountyManager::crimeToStr(who->crimes.committingCrime));
            std::string description;
            for (size_t i = 0; i < lines.size(); ++i)
            {
                if (lines[i].description.empty() || !CrimeCountdown(lines[i].value)) continue;
                // Other statuses share this banner. Require the native crime
                // description, not an escaped-slave or imprisoned tooltip.
                if (label.empty() || lines[i].description.find(label) == std::string::npos) continue;
                description = L10n::Format("journal.append", lines[i].label, lines[i].description);
                break;
            }
            if (description.empty()) return;
            State state;
            state.crime = crime;
            state.caught = caught;
            g_seen = state;
            const std::string notice = L10n::Format("journal.line", who->getName(), description);
            Log::Write("Crime notice: " + id + "; crime " + Text::Signed(crime) +
                       (caught ? "; caught; " : "; committing; ") + notice);
            Notices::Record(notice, true, "crime");
        }
        catch (...) { Log::Write("Crime notice: native panel unavailable; will retry."); }
    }

    void Reset() { g_seen = State(); g_owner.clear(); }
}
