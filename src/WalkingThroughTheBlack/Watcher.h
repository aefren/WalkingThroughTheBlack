// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// The half of the mod that speaks without being asked.
//
// Everything built so far is PULL: the sonar, the explorer, the HUD queries,
// the camera. The player asks and the mod answers. Kenshi is a PUSH game --
// a bandit walks up, bites you, you bleed and you fall over -- and until this
// file none of that reached a blind player at the moment it happened. The one
// exception was Journal, which only carries what Kenshi itself chooses to
// write into its own message log, and Kenshi writes almost none of this there.
//
// This watches the player's own people every frame and records their CHANGES.
// Only the primary selected character's changes speak, including with several
// portraits selected. Everyone else remains in Alt+D without spoken summaries.
// Their baselines keep updating, so changing selection does not replay history.
// Four rules decide everything below, and each of them is a failure that the
// obvious version would have had:
//
//   * Edges, never states. Speaking a condition rather than a transition means
//     saying "bleeding" sixty times a second. Every signal here is a flag with
//     a remembered value, and only a change is news.
//
//   * The first reading of anybody is the baseline. Loading a save with a
//     squadmate already unconscious must not announce it as if it had just
//     happened, and a character who walks into the squad mid-campaign is in
//     whatever state they are in.
//
//   * A change has to hold still before it counts (watch_settle_ms). Kenshi's
//     combat mode flickers on and off around a fight, and a watcher without a
//     settling time turns that flicker into speech. Death is the exception and
//     is reported instantly: it cannot flicker, and it is the one thing that
//     must never wait.
//
//   * Speech has a budget; the record does not. Among the selected character's
//     simultaneous alerts, the most serious speak first and a summary counts
//     only their remaining alerts. Background characters never use that budget
//     or count. Journal keeps everyone's changes. Task changes remain outside
//     the alert budget, but still require the primary selection.
//
// What it does NOT do, on purpose: it never invents a judgement Kenshi already
// makes. isInBloodlossTrauma, isReallyHungry, isProbablyDying, isCrippled and
// isUnconcious are the game's own opinions, and using them means the mod
// cannot disagree with the game about whether somebody is in trouble. The one
// number spoken is blood, as a percentage of getMaxBlood() -- a ratio, so it
// needs no guessed unit. That restraint is the sonar_units_per_metre lesson:
// a constant nobody measured is a constant that is wrong.
namespace Watcher
{
    // One HUD frame. Silent while the world is paused, which is also what
    // keeps it quiet under the sonar, the explorer and the message log.
    void Tick();

    // Forgets every remembered state without speaking. Called when Kenshi
    // replaces the in-game HUD: a loaded game is a different campaign and its
    // first frame is a baseline, not a pile of news.
    void Reset();
}
