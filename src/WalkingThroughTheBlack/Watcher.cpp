// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Watcher.h"
#include "Bearings.h"
#include "Config.h"
#include "Game.h"
#include "Journal.h"
#include "L10n.h"
#include "Log.h"
#include "Navigation.h"
#include "Speech.h"
#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstddef>
#include <string>
#include <vector>

namespace
{
    // How loud an event is allowed to be when several arrive together. The
    // order is the order they are spoken in, and Critical is the set the
    // budget never holds back: somebody stopped being able to act.
    enum Priority
    {
        Critical = 0,
        Normal = 1
    };

    // One thing that is either true or not, watched over time.
    //
    // `confirmed` is what the player has been told. `pending` is what the game
    // has been saying lately, and `pendingSince` is since when. A change is
    // only news once it has held for the settling time, which is what keeps
    // Kenshi's flickering combat mode from becoming a stutter.
    struct Flag
    {
        bool known;
        bool confirmed;
        bool pending;
        DWORD pendingSince;

        Flag() : known(false), confirmed(false), pending(false),
                 pendingSince(0) {}
    };

    // The signals, in the order they are read. Adding one is a row in the
    // table below and two keys in L10n, which is the point of the table: this
    // list is going to grow by ear.
    enum Signal
    {
        SignalCombat = 0,
        SignalUnconscious,
        SignalDown,
        SignalDying,
        SignalBloodloss,
        SignalHungry,
        SignalCrippled,
        SignalDead,
        SignalCount
    };

    struct SignalInfo
    {
        const char* name;      // for the log, never spoken
        const char* onKey;     // said when it becomes true
        const char* offKey;    // said when it stops, or NULL to stay quiet
        Priority priority;
        bool instant;          // true skips the settling time
    };

    const SignalInfo kSignals[SignalCount] =
    {
        // Combat is the flickeriest of the lot and the reason the settling
        // time exists at all.
        { "combat",      "watch.combat_entered", "watch.combat_left", Normal,   false },
        { "unconscious", "watch.unconscious",    "watch.recovered",   Critical, false },
        // Down is read as "on the ground but awake", so that one knockout does
        // not produce two sentences about the same body.
        { "down",        "watch.down",           "watch.up",          Normal,   false },
        { "dying",       "watch.dying",          NULL,                Critical, false },
        { "bloodloss",   "watch.bloodloss",      NULL,                Critical, false },
        // Worth announcing in both directions: the second one is how the
        // player learns that feeding somebody worked.
        { "hungry",      "watch.hungry",         "watch.fed",         Normal,   false },
        { "crippled",    "watch.crippled",       NULL,                Normal,   false },
        // Death is never delayed and never withheld.
        { "dead",        "watch.died",           NULL,                Critical, true  }
    };

    // One of the player's characters, and what was last true of them.
    //
    // Identified by the handle's index and serial rather than by pointer,
    // because this is held between frames and a RootObject* points into a
    // world that unloads things. The serial is what makes a reused index a
    // different person.
    struct Watched
    {
        unsigned index;
        unsigned serial;
        std::string name;
        Flag flags[SignalCount];
        std::string goal;
        bool goalKnown;

        // The lowest blood band reached so far, as an index into the
        // configured percentages. Bands rather than a raw value, so a wound
        // that bleeds slowly says something once per step and not once per
        // drop.
        std::size_t band;
        bool bandKnown;
        bool seenThisTick;

        Watched() : index(0), serial(0), goalKnown(false), band(0), bandKnown(false),
                    seenThisTick(false) {}
    };

    // A hostile the player has already been told about, so a patrol standing
    // at the edge of the radius is announced once and not on every scan.
    struct Neighbour
    {
        unsigned index;
        unsigned serial;
        bool seenThisScan;

        Neighbour() : index(0), serial(0), seenThisScan(false) {}
    };

    // One thing to say, collected during a tick and dealt with at the end of
    // it. Recording happens for all of them; speaking happens for as many as
    // the budget allows, highest priority first.
    struct Event
    {
        std::string text;
        Priority priority;
        const char* tag;

        Event() : priority(Normal), tag("watch") {}
    };

    std::vector<Watched> g_watched;
    std::vector<Neighbour> g_neighbours;
    std::vector<Event> g_events;
    std::vector<unsigned> g_bloodBands;
    bool g_bandsParsed = false;
    DWORD g_lastScan = 0;
    DWORD g_lastVitals = 0;

    // Whether a scan has been written to the log since the last reset, and how
    // many hostiles the previous one had in the ring.
    //
    // These exist because the first session's log could not answer "did the
    // scan run and find nothing, or did it never run?" -- both looked like
    // silence, which is the exact mistake this project already paid for once
    // in the explorer, where a null meant "nothing there" and "could not ask"
    // at the same time. A scan now writes a line the first time it runs and
    // whenever the answer changes, and stays quiet only while repeating
    // itself.
    bool g_scanLogged = false;
    unsigned g_lastInRing = 0;

    // ---------------------------------------------------------------- helpers

    void Emit(const std::string& text, Priority priority, const char* tag)
    {
        if (text.empty())
        {
            return;
        }
        Event event;
        event.text = text;
        event.priority = priority;
        event.tag = tag;
        g_events.push_back(event);
    }

    // The settling machine. Returns 1 when the flag has just become true, -1
    // when it has just become false, and 0 the rest of the time -- including
    // every frame of a change that has not held still long enough yet.
    int Settle(Flag& flag, bool observed, DWORD now, DWORD settle)
    {
        if (!flag.known)
        {
            // The first sight of anybody is what they are, not what has just
            // happened to them.
            flag.known = true;
            flag.confirmed = observed;
            flag.pending = observed;
            flag.pendingSince = now;
            return 0;
        }
        if (observed != flag.pending)
        {
            flag.pending = observed;
            flag.pendingSince = now;
            return 0;
        }
        if (observed == flag.confirmed)
        {
            return 0;
        }
        if (settle != 0 && now - flag.pendingSince < settle)
        {
            return 0;
        }
        flag.confirmed = observed;
        return observed ? 1 : -1;
    }

    // watch_blood_percents, parsed once. Descending order is what the band
    // logic assumes and what the config documents; a list that arrives out of
    // order simply produces bands that never fire, which is quiet rather than
    // wrong.
    void ParseBands()
    {
        if (g_bandsParsed)
        {
            return;
        }
        g_bandsParsed = true;
        g_bloodBands.clear();

        const std::string& text = Config::WatchBloodPercents();
        std::size_t at = 0;
        while (at <= text.size())
        {
            const std::size_t comma = text.find(',', at);
            const std::size_t end =
                comma == std::string::npos ? text.size() : comma;
            std::string piece = text.substr(at, end - at);
            std::size_t first = 0;
            while (first < piece.size() && piece[first] == ' ')
            {
                ++first;
            }
            std::size_t last = piece.size();
            while (last > first && piece[last - 1] == ' ')
            {
                --last;
            }
            piece = piece.substr(first, last - first);

            if (!piece.empty())
            {
                unsigned value = 0;
                bool digits = true;
                for (std::size_t i = 0; i < piece.size(); ++i)
                {
                    if (piece[i] < '0' || piece[i] > '9')
                    {
                        digits = false;
                        break;
                    }
                    value = value * 10u + static_cast<unsigned>(piece[i] - '0');
                }
                if (digits && value > 0 && value <= 100)
                {
                    g_bloodBands.push_back(value);
                }
                else
                {
                    Log::Write("Watcher: ignoring blood percentage " + piece +
                               "; it is not a number between 1 and 100.");
                }
            }
            if (comma == std::string::npos)
            {
                break;
            }
            at = comma + 1;
        }
        Log::Write("Watcher: " + Text::Number(g_bloodBands.size()) +
                   " blood bands configured.");
    }

    // Which band a blood percentage falls into: 0 means above the highest
    // threshold, and the count means below the lowest. A higher index is
    // worse, which makes "has this got worse" a single comparison.
    std::size_t BandFor(unsigned percent)
    {
        std::size_t band = 0;
        while (band < g_bloodBands.size() && percent < g_bloodBands[band])
        {
            ++band;
        }
        return band;
    }

    Watched* Find(unsigned index, unsigned serial)
    {
        for (std::size_t i = 0; i < g_watched.size(); ++i)
        {
            if (g_watched[i].index == index && g_watched[i].serial == serial)
            {
                return &g_watched[i];
            }
        }
        return NULL;
    }

    Neighbour* FindNeighbour(unsigned index, unsigned serial)
    {
        for (std::size_t i = 0; i < g_neighbours.size(); ++i)
        {
            if (g_neighbours[i].index == index &&
                g_neighbours[i].serial == serial)
            {
                return &g_neighbours[i];
            }
        }
        return NULL;
    }

    // ------------------------------------------------------------- the people

    void ReadCharacter(Character* character, DWORD now, DWORD settle)
    {
        const hand handle = character->getHandle();
        Watched* watched = Find(handle.index, handle.serial);
        if (watched == NULL)
        {
            Watched fresh;
            fresh.index = handle.index;
            fresh.serial = handle.serial;
            fresh.name = character->getName();
            g_watched.push_back(fresh);
            watched = &g_watched[g_watched.size() - 1];
            Log::Write("Watcher: now watching " + watched->name + ".");
        }
        watched->seenThisTick = true;
        if (watched->name.empty())
        {
            watched->name = character->getName();
        }

        MedicalSystem* medical = character->getMedical();

        // Read Kenshi's goal wording, including Aimless and Operating machine.
        // Never keep a borrowed AI pointer across frames. Missing data is not
        // a new state; first observation establishes a silent baseline.
        AITaskSytem* tasks = dynamic_cast<AITaskSytem*>(character->getOrdersReciever());
        const std::string goal = tasks != NULL && !character->isDead()
            ? Text::Clean(tasks->getCurrentGoalString()) : std::string();
        if (!goal.empty())
        {
            if (watched->goalKnown && watched->goal != goal)
            {
                const std::string text = L10n::Format("watch.goal", character->getName(), goal);
                Log::Write("Watcher: " + character->getName() + " goal: " +
                           watched->goal + " -> " + goal + ".");
                // Every goal change is delivered; the burst budget for other
                // alerts must not replace these changes with a count.
                Journal::Note(text);
                if (Config::WatchSpeak())
                    Speech::Say(text, Speech::Queued, "watch-goal");
            }
            watched->goal = goal;
            watched->goalKnown = true;
        }

        bool observed[SignalCount];
        observed[SignalCombat] = character->isInCombatMode(true, true);
        observed[SignalUnconscious] = character->isUnconcious();
        // "On the ground but awake". Overlapping the two would report one
        // knockout twice, in two sentences, in the middle of a fight.
        observed[SignalDown] =
            character->isDown() && !observed[SignalUnconscious];
        observed[SignalDying] = medical != NULL && medical->isProbablyDying();
        observed[SignalBloodloss] =
            medical != NULL && medical->isInBloodlossTrauma();
        observed[SignalHungry] = medical != NULL && medical->isReallyHungry();
        observed[SignalCrippled] = medical != NULL && medical->isCrippled();
        observed[SignalDead] = character->isDead();

        for (int i = 0; i < SignalCount; ++i)
        {
            const SignalInfo& info = kSignals[i];
            const int change = Settle(watched->flags[i], observed[i], now,
                                      info.instant ? 0 : settle);
            if (change == 0)
            {
                continue;
            }
            const char* key = change > 0 ? info.onKey : info.offKey;
            Log::Write(std::string("Watcher: ") + watched->name + " " +
                       info.name + " -> " + (change > 0 ? "yes" : "no") +
                       (key == NULL ? " (not spoken)" : ""));
            if (key == NULL)
            {
                continue;
            }
            Emit(L10n::Format(key, watched->name), info.priority, "watch");
        }

        // Blood, the one number here, and a ratio on purpose: getMaxBlood is
        // the game's own scale for this character, so the percentage rests on
        // no unit anybody had to guess at.
        if (medical == NULL || g_bloodBands.empty())
        {
            return;
        }
        const float maximum = medical->getMaxBlood();
        if (maximum <= 0.0f)
        {
            return;
        }
        float ratio = medical->blood / maximum;
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 1.0f) ratio = 1.0f;
        const unsigned percent = static_cast<unsigned>(ratio * 100.0f + 0.5f);
        const std::size_t band = BandFor(percent);
        if (!watched->bandKnown)
        {
            watched->bandKnown = true;
            watched->band = band;
        }
        else if (band > watched->band)
        {
            watched->band = band;
            Log::Write("Watcher: " + watched->name + " blood " +
                       Text::Number(percent) + " per cent, " +
                       Text::Decimal(medical->blood, 3) + " of " +
                       Text::Decimal(maximum, 3) + ".");
            Emit(L10n::Format("watch.blood", watched->name,
                              Text::Number(percent)),
                 Critical, "watch-blood");
        }
        else if (band < watched->band)
        {
            // Healed back up. Silent by design -- the player asked to be told
            // about trouble, not about recovery -- but the band is released so
            // that bleeding again is news again.
            watched->band = band;
        }
    }

    void ReadPeople(DWORD now, DWORD settle)
    {
        for (std::size_t i = 0; i < g_watched.size(); ++i)
        {
            g_watched[i].seenThisTick = false;
        }

        const lektor<Character*>& squad =
            ::ou->player->getAllPlayerCharacters();
        for (std::size_t i = 0; i < squad.size(); ++i)
        {
            Character* character = squad[static_cast<unsigned int>(i)];
            if (character != NULL && character->isValid())
            {
                ReadCharacter(character, now, settle);
            }
        }

        // Somebody who has left the list is not somebody who died: they may
        // have been dismissed, enslaved away, or unloaded with their part of
        // the world. Dropped without a word, because the mod does not know
        // which of those happened and guessing out loud is worse than silence.
        for (std::size_t i = g_watched.size(); i > 0; --i)
        {
            if (!g_watched[i - 1].seenThisTick)
            {
                Log::Write("Watcher: no longer watching " +
                           g_watched[i - 1].name + ".");
                g_watched.erase(g_watched.begin() +
                                static_cast<std::ptrdiff_t>(i - 1));
            }
        }
    }

    // ----------------------------------------------------------- the hostiles

    // Hostiles are scanned around the SELECTED character and their bearings
    // are given from that character, which is a limitation worth writing down:
    // a base being approached while the player is elsewhere is not covered.
    // One query on a timer is what this costs, and the selected character is
    // the one the player is thinking about; scanning around every group is the
    // next version of this function, not this one.
    void ScanHostiles(DWORD now)
    {
        const unsigned reach = Config::WatchHostileMetres();
        if (reach == 0)
        {
            return;
        }
        const DWORD interval = Config::WatchScanSeconds() * 1000u;
        if (g_lastScan != 0 && now - g_lastScan < interval)
        {
            return;
        }
        g_lastScan = now;

        Character* selected = ::ou->player->selectedCharacter.getCharacter();
        if (selected == NULL || !selected->isValid())
        {
            return;
        }

        Bearings::View from;
        Navigation::ReadView(selected, from);
        const Ogre::Vector3 origin = selected->getPosition();
        const float radius = Bearings::Units(reach);

        for (std::size_t i = 0; i < g_neighbours.size(); ++i)
        {
            g_neighbours[i].seenThisScan = false;
        }

        // Asked for HALF AS FAR AGAIN as the announcing radius, and that is
        // the hysteresis rather than a decoration on it. Somebody already
        // announced keeps their place until they are outside this wider ring;
        // if the query stopped at the announcing radius instead, a hostile
        // standing on the boundary would fall out of the answer, be forgotten,
        // and be announced again on the next scan -- every two seconds, for as
        // long as they stood there. The forgetting has to happen further out
        // than the announcing, so the two distances cannot be the same one.
        const float keep = radius * 1.5f;
        lektor<RootObject*> found;
        ::ou->getCharactersWithinSphere(found, origin, keep, keep / 3.0f,
                                        keep / 10.0f, 64, 64, selected);

        unsigned arrivals = 0;
        unsigned inRing = 0;
        std::string nearestName;
        float nearestDistance = 0.0f;
        unsigned nearestClock = 12;
        int nearestFloors = 0;

        for (std::size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            if (object == NULL || !object->isValid())
            {
                continue;
            }
            Character* character = dynamic_cast<Character*>(object);
            if (character == NULL || !::ou->player->isEnemy(character))
            {
                continue;
            }
            // Somebody already on the floor is not an approach. They are in
            // the sonar for whoever wants them, and announcing them here would
            // turn every walk across a battlefield into a stream of arrivals.
            if (character->isDead() || character->isUnconcious())
            {
                continue;
            }

            const Ogre::Vector3 position = character->getPosition();
            const float distance = Bearings::Distance(from.x, from.z,
                                                      position.x, position.z);
            const hand handle = character->getHandle();
            Neighbour* known = FindNeighbour(handle.index, handle.serial);
            ++inRing;

            if (known != NULL)
            {
                if (distance <= keep)
                {
                    known->seenThisScan = true;
                }
                continue;
            }
            // Inside the wider ring but not yet inside the announcing one:
            // seen, not arrived. Nothing is remembered about them either, so
            // that walking in properly is still news.
            if (distance > radius)
            {
                continue;
            }

            Neighbour fresh;
            fresh.index = handle.index;
            fresh.serial = handle.serial;
            fresh.seenThisScan = true;
            g_neighbours.push_back(fresh);

            if (arrivals == 0 || distance < nearestDistance)
            {
                nearestName = character->getName();
                nearestDistance = distance;
                nearestClock = Bearings::Clock(from, position.x, position.z);
                nearestFloors = character->getFloor() - from.floor;
            }
            ++arrivals;
            Log::Write("Watcher: hostile " + character->getName() + " at " +
                       Text::Signed(static_cast<long long>(distance)) +
                       " units, floor " +
                       Text::Signed(
                           static_cast<long long>(character->getFloor())) +
                       ".");
        }

        for (std::size_t i = g_neighbours.size(); i > 0; --i)
        {
            if (!g_neighbours[i - 1].seenThisScan)
            {
                g_neighbours.erase(g_neighbours.begin() +
                                   static_cast<std::ptrdiff_t>(i - 1));
            }
        }

        // The scan says so even when the answer is nothing, at least once and
        // then whenever it changes. A watcher that only writes a line when it
        // finds something cannot be told apart from a watcher that never ran,
        // and the first thing anybody asks of a quiet session is which of the
        // two it was.
        if (!g_scanLogged || inRing != g_lastInRing || arrivals > 0)
        {
            g_scanLogged = true;
            g_lastInRing = inRing;
            Log::Write("Watcher: scanned " +
                       Text::Number(static_cast<unsigned long long>(
                           found.size())) +
                       " characters within " +
                       Text::Decimal(keep, 0) + " units of " +
                       selected->getName() + "; " + Text::Number(inRing) +
                       " hostile, " + Text::Number(arrivals) + " new.");
        }

        if (arrivals == 0)
        {
            return;
        }

        // One utterance, not one per hostile. A patrol of twelve arriving
        // together is a single fact -- twelve hostiles -- and the list is one
        // key away for whoever wants the rest of it. What the sentence has to
        // carry is the count and where the nearest one of them is.
        const std::string count = L10n::Format(
            arrivals == 1 ? "watch.hostile_one" : "watch.hostile_many",
            Text::Number(arrivals));
        if (nearestName.empty())
        {
            nearestName = L10n::T("sonar.unnamed");
        }
        const std::string where = Bearings::Append(
            nearestName,
            Bearings::Bearing(nearestClock, Bearings::Metres(nearestDistance),
                              nearestFloors));
        Emit(Bearings::Append(count, where), Normal, "watch-hostiles");
    }

    // ------------------------------------------------------------- the vitals

    // A slow trace of the selected character's raw numbers.
    //
    // This is here for one reason: hunger is spoken through Kenshi's own
    // isReallyHungry() because the unit of the raw value is unknown, and the
    // only thing that ever changes that is somebody having a session's worth
    // of readings to look at. Selected character only, and once every half
    // minute by default, because the alternative is a log nobody can read.
    void LogVitals(DWORD now)
    {
        const unsigned every = Config::WatchVitalsLogSeconds();
        if (every == 0)
        {
            return;
        }
        const DWORD interval = every * 1000u;
        if (g_lastVitals != 0 && now - g_lastVitals < interval)
        {
            return;
        }
        g_lastVitals = now;

        Character* selected = ::ou->player->selectedCharacter.getCharacter();
        if (selected == NULL || !selected->isValid())
        {
            return;
        }
        MedicalSystem* medical = selected->getMedical();
        if (medical == NULL)
        {
            return;
        }
        // Three decimal places, and that is the whole point of this line.
        // Its first version cast these floats to integers and reported
        // "hunger 2, overall health 0" for a character the screen showed at
        // 299 hunger and untouched health -- the instrument destroying the
        // measurement it was installed to take.
        Log::Write(
            "Watcher: vitals for " + selected->getName() + ": hunger " +
            Text::Decimal(medical->hunger, 3) + ", fed " +
            Text::Decimal(medical->fed, 3) + ", isFed " +
            (medical->isFed() ? "yes" : "no") + ", isReallyHungry " +
            (medical->isReallyHungry() ? "yes" : "no") + ", blood " +
            Text::Decimal(medical->blood, 3) + " of " +
            Text::Decimal(medical->getMaxBlood(), 3) + ", overall health " +
            Text::Decimal(medical->getOverallHealthRating(), 3) +
            ", probably dying " +
            (medical->isProbablyDying() ? "yes" : "no") + ".");
    }

    // -------------------------------------------------------------- the mouth

    void Deliver()
    {
        if (g_events.empty())
        {
            return;
        }

        // Everything is recorded, in the order it happened, and it goes into
        // the SAME history the game's own message log feeds. One list, because
        // a player who missed something must not have to work out which of two
        // places to go looking in.
        for (std::size_t i = 0; i < g_events.size(); ++i)
        {
            Journal::Note(g_events[i].text);
        }

        if (!Config::WatchSpeak())
        {
            g_events.clear();
            return;
        }

        // Critical first, and stable within a priority so that the order two
        // things happened in survives.
        std::vector<Event> ordered;
        for (int level = Critical; level <= Normal; ++level)
        {
            for (std::size_t i = 0; i < g_events.size(); ++i)
            {
                if (static_cast<int>(g_events[i].priority) == level)
                {
                    ordered.push_back(g_events[i]);
                }
            }
        }

        const std::size_t budget = Config::WatchMaxSpoken();
        const std::size_t spoken =
            ordered.size() < budget ? ordered.size() : budget;
        for (std::size_t i = 0; i < spoken; ++i)
        {
            Speech::Say(ordered[i].text, Speech::Queued, ordered[i].tag);
        }

        // Saying how many were held back is not politeness. Silence about a
        // dropped event is indistinguishable from nothing having happened, and
        // the whole point of this file is that the player finds out.
        const std::size_t dropped = ordered.size() - spoken;
        if (dropped > 0)
        {
            const std::string text = L10n::Format(
                dropped == 1 ? "watch.more_one" : "watch.more_many",
                Text::Number(dropped));
            Log::Write("Watcher: " + Text::Number(dropped) +
                       " events recorded but not spoken.");
            Speech::Say(text, Speech::Queued, "watch-more");
        }

        g_events.clear();
    }
}

namespace Watcher
{
    void Tick()
    {
        try
        {
            // Nothing happens in a frozen world, and this one guard is what
            // keeps the watcher quiet under the sonar, the explorer and the
            // message log as well as under the player's own pause. The
            // remembered states are left alone, so whatever changed while the
            // world was stopped is still news when it starts again.
            if (::ou == NULL || ::ou->player == NULL || ::ou->isPaused())
            {
                return;
            }

            ParseBands();

            const DWORD now = GetTickCount();
            const DWORD settle = Config::WatchSettleMs();

            ReadPeople(now, settle);
            ScanHostiles(now);
            LogVitals(now);
            Deliver();
        }
        catch (...)
        {
            g_events.clear();
            Log::Write("Watcher: failed while reading the squad; this frame "
                       "was ignored.");
        }
    }

    void Reset()
    {
        g_watched.clear();
        g_neighbours.clear();
        g_events.clear();
        g_lastScan = 0;
        g_lastVitals = 0;
        g_scanLogged = false;
        g_lastInRing = 0;
        // The bands are read from config once and survive a reload; only the
        // campaign's own state is forgotten here.
    }
}
