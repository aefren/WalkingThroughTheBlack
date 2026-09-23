// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "StealthAccess.h"
#include "StealthRules.h"
#include "Game.h"
#include "Bearings.h"
#include "Listener.h"
#include "L10n.h"
#include "Log.h"
#include "Text.h"
#include <algorithm>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace
{
    unsigned g_loading = 0;

    struct Arrow
    {
        std::string id;
        int state;
        bool ally;
        float subjectX, subjectZ, targetX, targetZ;
    };

    struct Snapshot
    {
        bool valid;
        std::string subject;
        int detection;
        std::vector<Arrow> arrows;
        Snapshot() : valid(false), detection(-1) {}
    };

    SRWLOCK g_snapshotLock = SRWLOCK_INIT;
    Snapshot g_snapshot;

    class SharedLock
    {
    public:
        explicit SharedLock(SRWLOCK& lock) : m_lock(lock) { AcquireSRWLockShared(&m_lock); }
        ~SharedLock() { ReleaseSRWLockShared(&m_lock); }
    private:
        SRWLOCK& m_lock;
        SharedLock(const SharedLock&);
        SharedLock& operator=(const SharedLock&);
    };

    class ExclusiveLock
    {
    public:
        explicit ExclusiveLock(SRWLOCK& lock) : m_lock(lock) { AcquireSRWLockExclusive(&m_lock); }
        ~ExclusiveLock() { ReleaseSRWLockExclusive(&m_lock); }
    private:
        SRWLOCK& m_lock;
        ExclusiveLock(const ExclusiveLock&);
        ExclusiveLock& operator=(const ExclusiveLock&);
    };

    Character* Selected()
    {
        return !g_loading && ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->selectedCharacter.getCharacter() : NULL;
    }

    void ClearSnapshot()
    {
        ExclusiveLock lock(g_snapshotLock);
        g_snapshot = Snapshot();
    }

    bool SnapshotFor(const std::string& owner, Snapshot& snapshot)
    {
        SharedLock lock(g_snapshotLock);
        if (g_snapshot.valid && g_snapshot.subject == owner) snapshot = g_snapshot;
        return snapshot.valid;
    }
}

namespace StealthAccess
{
    bool Loading() { return g_loading != 0; }

    void Capture(Character* subject)
    {
        if (g_loading || subject == NULL || Selected() != subject) return;

        Snapshot snapshot;
        snapshot.subject = subject->getHandle().toString();
        if (!subject->stealthMode)
        {
            ExclusiveLock lock(g_snapshotLock);
            g_snapshot = snapshot;
            return;
        }

        snapshot.valid = true;
        snapshot.detection = static_cast<int>(subject->stealthUnseen.key);
        const Ogre::Vector3 origin = subject->getPosition();
        if (!_finite(origin.x) || !_finite(origin.z)) snapshot.valid = false;

        if (snapshot.valid && !subject->isInCombatMode(true, true))
        {
            typedef ogre_unordered_map<hand, Character::WhoSeesMe>::type Observers;
            const Observers& observers = subject->whoSeesMeSneaking;
            size_t count = 0;
            for (Observers::const_iterator it = observers.begin();
                 it != observers.end() && ++count <= 4096; ++it)
            {
                const int state = static_cast<int>(it->second.seeState.key);
                if (state != YesNoMaybe::YES && state != YesNoMaybe::MAYBE) continue;
                Character* observer = it->first.getCharacter();
                if (observer == NULL || observer == subject || observer->isDead()) continue;
                const Ogre::Vector3 target = observer->getPosition();
                if (!_finite(target.x) || !_finite(target.z)) continue;
                Arrow arrow;
                arrow.id = it->first.toString();
                arrow.state = state;
                arrow.ally = observer->isAlly(subject, true);
                arrow.subjectX = origin.x; arrow.subjectZ = origin.z;
                arrow.targetX = target.x; arrow.targetZ = target.z;
                snapshot.arrows.push_back(arrow);
            }
        }

        ExclusiveLock lock(g_snapshotLock);
        g_snapshot = snapshot;
    }

    void Invalidate(Character* subject)
    {
        if (subject == NULL) return;
        const std::string owner = subject->getHandle().toString();
        ExclusiveLock lock(g_snapshotLock);
        if (g_snapshot.subject == owner) g_snapshot = Snapshot();
    }

    bool Detection(Character* subject, int& state)
    {
        if (g_loading || subject == NULL || !subject->stealthMode) return false;
        Snapshot snapshot;
        if (!SnapshotFor(subject->getHandle().toString(), snapshot)) return false;
        state = snapshot.detection;
        return state == YesNoMaybe::NO || state == YesNoMaybe::YES ||
               state == YesNoMaybe::MAYBE;
    }

    std::string Directions(Character* subject)
    {
        if (g_loading || subject == NULL || !subject->stealthMode) return std::string();
        Snapshot snapshot;
        const std::string owner = subject->getHandle().toString();
        if (!SnapshotFor(owner, snapshot)) return std::string();
        const int wanted = snapshot.detection == YesNoMaybe::NO ? YesNoMaybe::YES :
                           snapshot.detection == YesNoMaybe::MAYBE ? YesNoMaybe::MAYBE : -1;
        if (wanted < 0) return std::string();

        Bearings::View view;
        Listener::Read(view);
        if (!view.facingKnown) return std::string();

        std::vector<unsigned> clocks;
        for (size_t i = 0; i < snapshot.arrows.size(); ++i)
        {
            const Arrow& arrow = snapshot.arrows[i];
            if (arrow.ally || arrow.state != wanted) continue;
            const unsigned clock = Bearings::Clock(view,
                view.x + arrow.targetX - arrow.subjectX,
                view.z + arrow.targetZ - arrow.subjectZ);
            if (std::find(clocks.begin(), clocks.end(), clock) == clocks.end())
                clocks.push_back(clock);
            Log::Write("Stealth direction: subject=" + owner + " source=" + arrow.id +
                " state=" + Text::Signed(arrow.state) + " clock=" + Text::Number(clock) + ".");
        }
        std::sort(clocks.begin(), clocks.end());
        std::string text;
        for (size_t i = 0; i < clocks.size(); ++i)
            text += ", " + L10n::Format("stealth.at", Text::Number(clocks[i]));
        return text;
    }

    std::string Light(Character* subject)
    {
        if (g_loading || subject == NULL) return L10n::T("stealth.light_unknown");
        const char* key = StealthRules::LightKey(subject->getLightLevel());
        Log::Write("Stealth light: subject=" + subject->getHandle().toString() +
            " band=" + key);
        return L10n::T(key);
    }

    void Reset() { ClearSnapshot(); }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
