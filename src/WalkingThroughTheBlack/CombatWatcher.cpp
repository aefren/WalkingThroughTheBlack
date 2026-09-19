// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "CombatWatcher.h"
#include "HostileGroups.h"
#include "Game.h"
#include "Bearings.h"
#include "Config.h"
#include "KeyValues.h"
#include "L10n.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "Navigation.h"
#include "Paths.h"
#include "Sonar.h"
#include "Speech.h"
#include "Text.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <float.h>
#include <fstream>
#include <map>
#include <set>
#include <vector>

namespace
{
    struct Target
    {
        hand handle;
        std::string id, base, name, state;
        float x, z, distance;
    };
    struct Group
    {
        std::string centre;
        std::vector<Target> members;
        unsigned voice, sound;
        DWORD ready, last;
        bool pending;
        Group() : voice(0), sound(0), ready(0), last(0), pending(true) {}
    };
    std::vector<Group> g_groups;
    std::string g_observer;
    bool g_loaded = false, g_enabled = false, g_scanned = false;
    bool g_started = false, g_audioFailed = false, g_queryFailed = false;
    DWORD g_scanAt = 0, g_lastStarted = 0;
    unsigned g_nextVoice = 1, g_loading = 0;

    std::wstring SettingsPath() { return Paths::ModuleFolder() + L"\\combat-watch.cfg"; }
    void Load()
    {
        if (g_loaded) return;
        KeyValues::Map values;
        KeyValues::Read(SettingsPath(), values);
        const KeyValues::Map::const_iterator it = values.find("enabled");
        g_enabled = it != values.end() && (it->second == "1" || it->second == "true" || it->second == "on");
        g_loaded = true;
        Log::Write(std::string("Combat radar: preference ") + (g_enabled ? "on." : "off."));
    }
    bool Save()
    {
        const std::wstring path = SettingsPath(), temporary = path + L".tmp";
        std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;
        file << "enabled = " << (g_enabled ? "1" : "0") << "\r\n";
        file.close();
        const bool result = !file.fail() && MoveFileExW(temporary.c_str(), path.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
        if (!result) DeleteFileW(temporary.c_str());
        return result;
    }
    void Say(const std::string& text, bool interrupt = true)
    {
        Log::Write("Combat radar: " + text);
        Speech::Say(text, interrupt ? Speech::Interrupt : Speech::Queued, "combat-watch");
    }
    Character* Selected()
    {
        if (::ou == NULL || ::ou->player == NULL) return NULL;
        Character* character = ::ou->player->selectedCharacter.getCharacter();
        return character != NULL && character->isValid() ? character : NULL;
    }
    std::string Base(RootObject* object)
    {
        GameData* data = object->getGameData();
        return data != NULL ? data->stringID : std::string();
    }
    // Native flags overlap. Report one state, but keep the same identity and
    // audio turn when a fighter falls, starts dying or dies between scans.
    const char* State(Character* character)
    {
        if (character->isDead()) return "character.dead";
        MedicalSystem* medical = character->getMedical();
        if (medical != NULL && medical->isProbablyDying()) return "character.dying";
        if (character->isUnconcious()) return "character.unconscious";
        if (character->isInCombatMode(true, true)) return "character.fighting";
        return NULL;
    }
    Character* Resolve(const Target& target)
    {
        if (!target.handle.isValid() || !target.handle.canCastToRootObject()) return NULL;
        Character* character = target.handle.getCharacter();
        if (character == NULL || !character->isValid() || !character->isPhysical() ||
            Base(character) != target.base || State(character) == NULL) return NULL;
        return character;
    }
    bool Position(Character* character, const Bearings::View& view, float& x, float& z, float& distance)
    {
        const Ogre::Vector3 at = character->getPosition();
        const float units = static_cast<float>(Config::SonarUnitsPerMetre());
        x = (at.x - view.x) / units;
        z = (at.z - view.z) / units;
        distance = std::sqrt(x * x + z * z);
        return _finite(x) && _finite(z) && _finite(distance) &&
            distance <= static_cast<float>(Config::CombatWatchRadiusMetres());
    }
    struct ByDistance
    {
        bool operator()(const Target& a, const Target& b) const
        { return a.distance != b.distance ? a.distance < b.distance : a.id < b.id; }
    };
    size_t Overlap(const Group& a, const Group& b)
    {
        size_t count = 0;
        for (size_t i = 0; i < a.members.size(); ++i)
            for (size_t j = 0; j < b.members.size(); ++j)
                if (a.members[i].id == b.members[j].id) { ++count; break; }
        return count;
    }
    void ClearGroups()
    {
        MarkerAudio::Reset(MarkerAudio::Combat);
        g_groups.clear();
        g_started = false;
        g_nextVoice = 1;
    }
    bool Refresh(bool spoken)
    {
        g_scanAt = GetTickCount();
        g_scanned = true;
        try
        {
            Character* selected = Selected();
            Bearings::View view;
            std::vector<hand> handles;
            bool partial = false;
            if (selected == NULL || !Navigation::ReadView(selected, view) ||
                !Sonar::FindCharacters(Config::CombatWatchRadiusMetres(), handles, partial))
                throw 0;
            std::vector<Target> targets;
            std::set<std::string> seen;
            typedef std::pair<std::string, std::string> NameState;
            std::map<NameState, unsigned> names;
            for (size_t i = 0; i < handles.size(); ++i)
            {
                Target target;
                target.handle = handles[i];
                if (!target.handle.isValid() || !target.handle.canCastToRootObject()) continue;
                Character* character = target.handle.getCharacter();
                if (character == NULL || character == selected || !character->isValid()) continue;
                target.base = Base(character);
                if (Resolve(target) == NULL || !Position(character, view, target.x, target.z, target.distance)) continue;
                target.id = target.handle.toString();
                if (!seen.insert(target.id).second) continue;
                target.name = character->getName();
                if (target.name.empty()) target.name = L10n::T("sonar.unnamed");
                const char* state = State(character);
                if (state == NULL) continue;
                target.state = state;
                targets.push_back(target);
            }
            std::sort(targets.begin(), targets.end(), ByDistance());
            if (targets.size() > Config::SonarMaxResults())
            {
                targets.resize(Config::SonarMaxResults());
                partial = true;
            }
            for (size_t i = 0; i < targets.size(); ++i)
                ++names[NameState(targets[i].name, targets[i].state)];
            std::vector<HostileGroups::Point> points;
            for (size_t i = 0; i < targets.size(); ++i)
                points.push_back(HostileGroups::Point(targets[i].x, targets[i].z));
            const std::vector<HostileGroups::Group> cover = HostileGroups::Cover(points, Config::CombatWatchGroupMetres());
            std::vector<Group> next;
            std::vector<bool> retained(g_groups.size(), false);
            for (size_t i = 0; i < cover.size(); ++i)
            {
                Group group;
                group.centre = targets[cover[i].centre].id;
                group.ready = g_scanAt;
                for (size_t j = 0; j < cover[i].members.size(); ++j)
                    group.members.push_back(targets[cover[i].members[j]]);
                size_t best = g_groups.size(), most = 0;
                for (size_t j = 0; j < g_groups.size(); ++j)
                {
                    if (retained[j]) continue;
                    const size_t overlap = Overlap(group, g_groups[j]);
                    if (overlap > most) { most = overlap; best = j; }
                }
                if (best != g_groups.size())
                {
                    retained[best] = true;
                    group.voice = g_groups[best].voice;
                    group.sound = g_groups[best].sound;
                    group.last = g_groups[best].last;
                    // Discovery must not restart the audio cadence. A manual
                    // scan explicitly requests one new round, even when off.
                    group.pending = spoken || g_groups[best].pending;
                    if (g_groups[best].pending) group.ready = g_groups[best].ready;
                }
                else group.voice = g_nextVoice++;
                next.push_back(group);
            }
            for (size_t i = 0; i < g_groups.size(); ++i)
                if (!retained[i]) MarkerAudio::Remove(g_groups[i].voice, MarkerAudio::Combat);
            g_groups.swap(next);
            g_queryFailed = false;
            Log::Write("Combat radar: scan " + Text::Number(targets.size()) + " units, " +
                Text::Number(g_groups.size()) + " groups; radius " + Text::Number(Config::CombatWatchRadiusMetres()) +
                ", group radius " + Text::Number(Config::CombatWatchGroupMetres()) + (partial ? "; partial." : "; complete query."));
            for (size_t i = 0; i < g_groups.size(); ++i)
            {
                std::string members;
                for (size_t j = 0; j < g_groups[i].members.size(); ++j)
                    members += " " + g_groups[i].members[j].id + " (" + g_groups[i].members[j].state + ")";
                Log::Write("Combat radar: group centre " + g_groups[i].centre + "; members" + members);
            }
            if (spoken)
            {
                std::string text;
                for (std::map<NameState, unsigned>::const_iterator it = names.begin(); it != names.end(); ++it)
                {
                    const std::string part = L10n::Format("combat_watch.named_count", Text::Number(it->second), it->first.first, L10n::T(it->first.second.c_str()));
                    text = text.empty() ? part : L10n::Format("combat_watch.list", text, part);
                }
                if (text.empty()) text = L10n::T(partial ? "combat_watch.partial_empty" : "combat_watch.empty");
                else if (partial) text = L10n::Format("combat_watch.partial", text);
                Say(text);
            }
            return true;
        }
        catch (...)
        {
            ClearGroups();
            if (spoken || !g_queryFailed) Say(L10n::T("combat_watch.unavailable"), spoken);
            g_queryFailed = true;
            return false;
        }
    }
    void AudioFailed()
    {
        MarkerAudio::StopAll(MarkerAudio::Combat);
        if (!g_audioFailed) Say(L10n::T("combat_watch.audio_failed"), false);
        g_audioFailed = true;
    }
    void PlayGroups(const Bearings::View& view)
    {
        if (g_audioFailed) return;
        if (!view.facingKnown || !_finite(view.facingX) || !_finite(view.facingZ))
        { MarkerAudio::StopAll(MarkerAudio::Combat); return; }
        float rightX = 0, rightZ = 0;
        Bearings::CameraRight(view.facingX, view.facingZ, rightX, rightZ);
        const DWORD now = GetTickCount();
        size_t next = g_groups.size();
        DWORD longest = 0;
        float nearestNext = 0;
        unsigned soundNext = 0;
        std::string targetNext;
        MarkerMath::Mix mixNext = {};
        for (size_t i = 0; i < g_groups.size(); ++i)
        {
            Group& group = g_groups[i];
            bool found = false;
            const char* representativeState = NULL;
            float nearest = 0, x = 0, z = 0;
            std::string identity;
            for (size_t j = 0; j < group.members.size(); ++j)
            {
                Character* character = Resolve(group.members[j]);
                float dx = 0, dz = 0, distance = 0;
                if (character == NULL || !Position(character, view, dx, dz, distance)) continue;
                if (!found || distance < nearest)
                {
                    found = true; nearest = distance; x = dx; z = dz;
                    identity = group.members[j].id;
                    representativeState = State(character);
                }
            }
            if (!found)
            {
                MarkerAudio::Stop(group.voice, MarkerAudio::Combat);
                group.pending = false;
                continue;
            }
            const MarkerMath::Mix mix = MarkerMath::Calculate(nearest, x * rightX + z * rightZ,
                x * view.facingX + z * view.facingZ, Config::MarkerPanningStrength(), Config::MarkerPitchScale(),
                Config::MarkerPitchDistanceMetres(), Config::MarkerFadeMetres(), Config::CombatWatchNearMetres(),
                Config::CombatWatchNearMs(), Config::CombatWatchFarMs());
            if (group.sound != 0 && !MarkerAudio::Update(group.voice, mix.pan, mix.pitch, mix.volume, false, MarkerAudio::Combat))
            { AudioFailed(); return; }
            if (!group.pending && g_enabled && now - group.last >= mix.interval)
            {
                group.pending = true;
                group.ready = now;
            }
            const DWORD waited = now - group.ready;
            if (group.pending && (next == g_groups.size() || waited > longest ||
                (waited == longest && nearest < nearestNext)))
            {
                next = i; longest = waited; nearestNext = nearest; mixNext = mix; targetNext = identity;
                soundNext = representativeState != NULL &&
                    std::string(representativeState) == "character.fighting" ?
                    MarkerAudio::Combat1 : MarkerAudio::Dead1;
            }
        }
        if (next == g_groups.size() || (g_started && now - g_lastStarted < Config::CombatWatchStaggerMs())) return;
        Group& group = g_groups[next];
        if (!MarkerAudio::Prepare(group.voice, soundNext, MarkerAudio::Combat) ||
            !MarkerAudio::Update(group.voice, mixNext.pan, mixNext.pitch, mixNext.volume, true, MarkerAudio::Combat))
        { AudioFailed(); return; }
        group.sound = soundNext;
        group.pending = false;
        g_lastStarted = GetTickCount();
        group.last = g_lastStarted;
        g_started = true;
        Log::Write("Combat radar: pulse " + group.centre + "; representative " + targetNext +
            "; " + (soundNext == MarkerAudio::Combat1 ? "combat1" : "dead1") + "; metres " +
            Text::Decimal(nearestNext, 3) + "; pan " + Text::Decimal(mixNext.pan, 3) +
            "; pitch " + Text::Decimal(mixNext.pitch, 3) + "; volume " + Text::Decimal(mixNext.volume, 3) +
            "; interval_ms " + Text::Number(mixNext.interval) +
            "; waited_ms " + Text::Number(longest));
    }
}

namespace CombatWatcher
{
    void Suspend()
    {
        ClearGroups();
        g_scanned = false;
        g_observer.clear();
    }
    void Reset() { Suspend(); g_queryFailed = false; g_audioFailed = false; }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; Reset(); }
    void Toggle()
    {
        try
        {
            Load();
            g_enabled = !g_enabled;
            Reset();
            const bool saved = Save();
            Say(L10n::T(g_enabled ? "combat_watch.on" : "combat_watch.off"));
            if (!saved) Say(L10n::T("combat_watch.save_failed"), false);
            // The next HUD frame scans immediately, through the world guard.
        }
        catch (...) { Say(L10n::T("combat_watch.unavailable")); }
    }
    void Scan()
    {
        try
        {
            if (g_loading != 0) { Say(L10n::T("combat_watch.unavailable")); return; }
            Load();
            Character* selected = Selected();
            if (selected == NULL) { Suspend(); Say(L10n::T("combat_watch.unavailable")); return; }
            const std::string observer = selected->getHandle().toString();
            if (observer != g_observer) Suspend();
            g_observer = observer;
            g_audioFailed = false;
            Refresh(true);
        }
        catch (...) { Suspend(); Say(L10n::T("combat_watch.unavailable")); }
    }
    void Tick(bool available)
    {
        try
        {
            if (!available || g_loading != 0) { Suspend(); return; }
            Load();
            Character* selected = Selected();
            if (selected == NULL) { Suspend(); return; }
            const std::string observer = selected->getHandle().toString();
            if (observer != g_observer) Suspend();
            g_observer = observer;
            if (g_enabled && (!g_scanned || GetTickCount() - g_scanAt >= Config::CombatWatchScanSeconds() * 1000u))
                Refresh(false);
            Bearings::View view;
            if (Navigation::ReadView(selected, view)) PlayGroups(view);
        }
        catch (...)
        {
            Suspend();
            Log::Write("Combat radar: frame failed; audio stopped.");
        }
    }
}
