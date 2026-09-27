// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "CombatWatcher.h"
#include "HostileGroups.h"
#include "RadarFloors.h"
#include "Game.h"
#include "Bearings.h"
#include "Config.h"
#include "KeyValues.h"
#include "L10n.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "Navigation.h"
#include "Listener.h"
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
        int floor;
    };
    struct Group
    {
        std::string centre;
        std::vector<Target> members;
        unsigned voice, sound;
        DWORD ready, last;
        bool pending;
        int floor;
        Group() : voice(0), sound(0), ready(0), last(0), pending(true), floor(0) {}
    };
    std::vector<Group> g_groups;
    std::vector<Group> g_fightingGroups;
    std::string g_observer;
    bool g_loaded = false, g_enabled = false, g_scanned = false;
    bool g_started = false, g_audioFailed = false, g_queryFailed = false;
    DWORD g_scanAt = 0, g_lastStarted = 0;
    unsigned g_nextVoice = 1, g_loading = 0;
    bool g_fightingEnabled = false, g_fightingScanned = false;
    bool g_fightingStarted = false, g_fightingAudioFailed = false, g_fightingQueryFailed = false;
    DWORD g_fightingScanAt = 0, g_fightingLastStarted = 0;
    unsigned g_fightingNextVoice = 1;

    enum ScanKind { Casualties, Fighting };

    const Config::CombatRadarSettings& Settings(ScanKind kind)
    { return Config::GetCombatRadarSettings(kind == Fighting); }
    std::string RadarName(ScanKind kind)
    { return kind == Fighting ? "Fighting radar: " : "Casualty radar: "; }

    std::vector<Group>& Groups(ScanKind kind) { return kind == Fighting ? g_fightingGroups : g_groups; }
    bool& Enabled(ScanKind kind) { return kind == Fighting ? g_fightingEnabled : g_enabled; }
    bool& Scanned(ScanKind kind) { return kind == Fighting ? g_fightingScanned : g_scanned; }
    bool& Started(ScanKind kind) { return kind == Fighting ? g_fightingStarted : g_started; }
    bool& AudioFailedFlag(ScanKind kind) { return kind == Fighting ? g_fightingAudioFailed : g_audioFailed; }
    bool& QueryFailedFlag(ScanKind kind) { return kind == Fighting ? g_fightingQueryFailed : g_queryFailed; }
    DWORD& ScanAt(ScanKind kind) { return kind == Fighting ? g_fightingScanAt : g_scanAt; }
    DWORD& LastStarted(ScanKind kind) { return kind == Fighting ? g_fightingLastStarted : g_lastStarted; }
    unsigned& NextVoice(ScanKind kind) { return kind == Fighting ? g_fightingNextVoice : g_nextVoice; }
    MarkerAudio::Owner AudioOwner(ScanKind kind)
    { return kind == Fighting ? MarkerAudio::Fighting : MarkerAudio::Combat; }

    std::wstring SettingsPath() { return Paths::ModuleFolder() + L"\\combat-watch.cfg"; }
    void Load()
    {
        if (g_loaded) return;
        KeyValues::Map values;
        KeyValues::Read(SettingsPath(), values);
        const KeyValues::Map::const_iterator it = values.find("enabled");
        g_enabled = it != values.end() && (it->second == "1" || it->second == "true" || it->second == "on");
        const KeyValues::Map::const_iterator fighting = values.find("fighting_enabled");
        g_fightingEnabled = fighting != values.end() &&
            (fighting->second == "1" || fighting->second == "true" || fighting->second == "on");
        g_loaded = true;
        Log::Write(std::string("Combat radar: casualty preference ") + (g_enabled ? "on" : "off") +
            "; fighting preference " + (g_fightingEnabled ? "on." : "off."));
    }
    bool Save()
    {
        const std::wstring path = SettingsPath(), temporary = path + L".tmp";
        std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;
        file << "enabled = " << (g_enabled ? "1" : "0") << "\r\n";
        file << "fighting_enabled = " << (g_fightingEnabled ? "1" : "0") << "\r\n";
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
    // Native flags overlap. Each character belongs to only one radar;
    // casualties take precedence over fighting when a character falls.
    const char* State(Character* character, ScanKind kind)
    {
        if (character->isDead()) return kind == Casualties ? "character.dead" : NULL;
        MedicalSystem* medical = character->getMedical();
        if (medical != NULL && medical->isProbablyDying())
            return kind == Casualties ? "character.dying" : NULL;
        if (character->isUnconcious()) return kind == Casualties ? "character.unconscious" : NULL;
        if (kind == Fighting && character->isInCombatMode(true, true)) return "character.fighting";
        return NULL;
    }
    Character* Resolve(const Target& target, ScanKind kind)
    {
        if (!target.handle.isValid() || !target.handle.canCastToRootObject()) return NULL;
        Character* character = target.handle.getCharacter();
        if (character == NULL || !character->isValid() || !character->isPhysical() ||
            Base(character) != target.base || State(character, kind) == NULL) return NULL;
        return character;
    }
    bool Position(Character* character, const Bearings::View& view, float& x, float& z, float& distance, ScanKind kind)
    {
        const Ogre::Vector3 at = character->getPosition();
        const float units = static_cast<float>(Config::SonarUnitsPerMetre());
        x = (at.x - view.x) / units;
        z = (at.z - view.z) / units;
        distance = std::sqrt(x * x + z * z);
        return _finite(x) && _finite(z) && _finite(distance) &&
            distance <= static_cast<float>(Settings(kind).radiusMetres);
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
    void ClearGroups(ScanKind kind)
    {
        MarkerAudio::Reset(AudioOwner(kind));
        Groups(kind).clear();
        Started(kind) = false;
        NextVoice(kind) = 1;
    }
    bool Refresh(bool spoken, ScanKind kind)
    {
        std::vector<Group>& groups = Groups(kind);
        ScanAt(kind) = GetTickCount();
        Scanned(kind) = true;
        try
        {
            Character* selected = Selected();
            Bearings::View view;
            std::vector<hand> handles;
            bool partial = false;
            if (selected == NULL || !Listener::Read(view) ||
                !Sonar::FindCharacters(Settings(kind).radiusMetres, handles, partial))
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
                if (Resolve(target, kind) == NULL || !Position(character, view, target.x, target.z, target.distance, kind)) continue;
                target.id = target.handle.toString();
                if (!seen.insert(target.id).second) continue;
                target.name = character->getName();
                if (target.name.empty()) target.name = L10n::T("sonar.unnamed");
                const char* state = State(character, kind);
                if (state == NULL) continue;
                target.state = state;
                target.floor = character->getFloor();
                targets.push_back(target);
            }
            std::sort(targets.begin(), targets.end(), ByDistance());
            if (targets.size() > Config::SonarMaxResults())
            {
                targets.resize(Config::SonarMaxResults());
                partial = true;
            }
            for (size_t i = 0; i < targets.size(); ++i)
                if (targets[i].floor == view.floor)
                    ++names[NameState(targets[i].name, targets[i].state)];
            std::vector<HostileGroups::Point> points;
            for (size_t i = 0; i < targets.size(); ++i)
                points.push_back(HostileGroups::Point(targets[i].x, targets[i].z, targets[i].floor));
            const std::vector<HostileGroups::Group> cover = HostileGroups::Cover(points, Settings(kind).groupMetres);
            std::vector<Group> next;
            std::vector<bool> retained(groups.size(), false);
            for (size_t i = 0; i < cover.size(); ++i)
            {
                Group group;
                group.centre = targets[cover[i].centre].id;
                group.floor = targets[cover[i].centre].floor;
                group.ready = ScanAt(kind);
                for (size_t j = 0; j < cover[i].members.size(); ++j)
                    group.members.push_back(targets[cover[i].members[j]]);
                size_t best = groups.size(), most = 0;
                for (size_t j = 0; j < groups.size(); ++j)
                {
                    if (retained[j]) continue;
                    const size_t overlap = Overlap(group, groups[j]);
                    if (overlap > most) { most = overlap; best = j; }
                }
                if (best != groups.size())
                {
                    retained[best] = true;
                    group.voice = groups[best].voice;
                    group.sound = groups[best].sound;
                    group.last = groups[best].last;
                    // Discovery must not restart the audio cadence. A manual
                    // scan explicitly requests one new round, even when off.
                    group.pending = spoken || groups[best].pending;
                    if (groups[best].pending) group.ready = groups[best].ready;
                }
                else group.voice = NextVoice(kind)++;
                next.push_back(group);
            }
            for (size_t i = 0; i < groups.size(); ++i)
                if (!retained[i]) MarkerAudio::Remove(groups[i].voice, AudioOwner(kind));
            groups.swap(next);
            QueryFailedFlag(kind) = false;
            Log::Write(RadarName(kind) + "scan " + Text::Number(targets.size()) + " units, " +
                Text::Number(groups.size()) + " groups; radius " + Text::Number(Settings(kind).radiusMetres) +
                ", group radius " + Text::Number(Settings(kind).groupMetres) + (partial ? "; partial." : "; complete query."));
            for (size_t i = 0; i < groups.size(); ++i)
            {
                std::string members;
                for (size_t j = 0; j < groups[i].members.size(); ++j)
                    members += " " + groups[i].members[j].id + " (" + groups[i].members[j].state + ")";
                Log::Write(RadarName(kind) + "group centre " + groups[i].centre +
                    "; floor " + Text::Signed(groups[i].floor) +
                    "; observer_floor " + Text::Signed(view.floor) + "; members" + members);
            }
            if (spoken)
            {
                std::string text;
                for (std::map<NameState, unsigned>::const_iterator it = names.begin(); it != names.end(); ++it)
                {
                    const std::string part = L10n::Format("combat_watch.named_count", Text::Number(it->second), it->first.first, L10n::T(it->first.second.c_str()));
                    text = text.empty() ? part : L10n::Format("combat_watch.list", text, part);
                }
                if (text.empty())
                {
                    const char* empty = kind == Fighting ? "combat_fighting.empty" : "combat_watch.empty";
                    const char* partialEmpty = kind == Fighting ? "combat_fighting.partial_empty" : "combat_watch.partial_empty";
                    text = L10n::T(partial ? partialEmpty : empty);
                }
                else if (partial) text = L10n::Format("combat_watch.partial", text);
                Say(text);
            }
            return true;
        }
        catch (...)
        {
            ClearGroups(kind);
            if (spoken || !QueryFailedFlag(kind)) Say(L10n::T(kind == Fighting ?
                "combat_fighting.unavailable" : "combat_watch.unavailable"), spoken);
            QueryFailedFlag(kind) = true;
            return false;
        }
    }
    void AudioFailed(ScanKind kind)
    {
        MarkerAudio::StopAll(AudioOwner(kind));
        if (!AudioFailedFlag(kind)) Say(L10n::T(kind == Fighting ?
            "combat_fighting.audio_failed" : "combat_watch.audio_failed"), false);
        AudioFailedFlag(kind) = true;
    }
    void PlayGroups(const Bearings::View& view, ScanKind kind)
    {
        std::vector<Group>& groups = Groups(kind);
        if (AudioFailedFlag(kind)) return;
        if (!view.facingKnown || !_finite(view.facingX) || !_finite(view.facingZ))
        { MarkerAudio::StopAll(AudioOwner(kind)); return; }
        float rightX = 0, rightZ = 0;
        Bearings::CameraRight(view.facingX, view.facingZ, rightX, rightZ);
        for (size_t i = 0; i < groups.size(); ++i)
            for (size_t j = 0; j < groups[i].members.size(); ++j)
            {
                Target& target = groups[i].members[j];
                Character* character = Resolve(target, kind);
                if (character != NULL) target.floor = character->getFloor();
            }
        if (RadarFloors::SplitChanged(groups, NextVoice(kind), AudioOwner(kind)))
            Log::Write(RadarName(kind) + "regrouped cached targets after floor change.");
        const DWORD now = GetTickCount();
        size_t next = groups.size();
        DWORD longest = 0;
        float nearestNext = 0;
        unsigned soundNext = 0;
        std::string targetNext;
        MarkerMath::Mix mixNext = {};
        for (size_t i = 0; i < groups.size(); ++i)
        {
            Group& group = groups[i];
            bool found = false;
            const char* representativeState = NULL;
            float nearest = 0, x = 0, z = 0;
            std::string identity;
            for (size_t j = 0; j < group.members.size(); ++j)
            {
                Character* character = Resolve(group.members[j], kind);
                float dx = 0, dz = 0, distance = 0;
                if (character == NULL || !Position(character, view, dx, dz, distance, kind)) continue;
                if (!found || distance < nearest)
                {
                    found = true; nearest = distance; x = dx; z = dz;
                    identity = group.members[j].id;
                    representativeState = State(character, kind);
                }
            }
            if (!found)
            {
                MarkerAudio::Stop(group.voice, AudioOwner(kind));
                group.pending = false;
                continue;
            }
            const MarkerMath::Mix mix = MarkerMath::Calculate(nearest, x * rightX + z * rightZ,
                x * view.facingX + z * view.facingZ, Settings(kind).panningStrength, Settings(kind).pitchScale,
                Settings(kind).pitchDistanceMetres, Settings(kind).fadeMetres, Settings(kind).nearMetres,
                Settings(kind).nearMs, Settings(kind).farMs);
            if (group.sound != 0 && !MarkerAudio::UpdateRadar(group.voice, mix.pan, mix.pitch, mix.volume, false,
                AudioOwner(kind), group.floor == view.floor ? 0 : Settings(kind).otherFloorLowPassHz))
            { AudioFailed(kind); return; }
            if (!group.pending && Enabled(kind) &&
                now - group.last >= mix.interval)
            {
                group.pending = true;
                group.ready = now;
            }
            const DWORD waited = now - group.ready;
            if (group.pending && (next == groups.size() || waited > longest ||
                (waited == longest && nearest < nearestNext)))
            {
                next = i; longest = waited; nearestNext = nearest; mixNext = mix; targetNext = identity;
                soundNext = representativeState != NULL &&
                    std::string(representativeState) == "character.fighting" ?
                    MarkerAudio::Combat1 : MarkerAudio::Dead1;
            }
        }
        if (next == groups.size() || (Started(kind) && now - LastStarted(kind) < Settings(kind).staggerMs)) return;
        Group& group = groups[next];
        if (!MarkerAudio::Prepare(group.voice, soundNext, AudioOwner(kind)) ||
            !MarkerAudio::UpdateRadar(group.voice, mixNext.pan, mixNext.pitch, mixNext.volume, true,
                AudioOwner(kind), group.floor == view.floor ? 0 : Settings(kind).otherFloorLowPassHz))
        { AudioFailed(kind); return; }
        group.sound = soundNext;
        group.pending = false;
        LastStarted(kind) = GetTickCount();
        group.last = LastStarted(kind);
        Started(kind) = true;
        Log::Write(RadarName(kind) + "pulse " + group.centre + "; representative " + targetNext +
            "; " + (soundNext == MarkerAudio::Combat1 ? "combat1" : "dead1") + "; metres " +
            Text::Decimal(nearestNext, 3) + "; pan " + Text::Decimal(mixNext.pan, 3) +
            "; pitch " + Text::Decimal(mixNext.pitch, 3) + "; volume " + Text::Decimal(mixNext.volume, 3) +
            "; interval_ms " + Text::Number(mixNext.interval) +
            "; waited_ms " + Text::Number(longest) +
            "; floor " + Text::Signed(group.floor) + "; observer_floor " + Text::Signed(view.floor) +
            "; cutoff_hz " + Text::Number(group.floor == view.floor ? 0 : Settings(kind).otherFloorLowPassHz));
    }
}

namespace CombatWatcher
{
    void Suspend()
    {
        ClearGroups(Casualties);
        ClearGroups(Fighting);
        g_scanned = false;
        g_fightingScanned = false;
        g_observer.clear();
    }
    void Reset()
    {
        Suspend();
        g_queryFailed = false;
        g_audioFailed = false;
        g_fightingQueryFailed = false;
        g_fightingAudioFailed = false;
    }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; Reset(); }
    void Toggle()
    {
        try
        {
            Load();
            g_enabled = !g_enabled;
            ClearGroups(Casualties);
            g_scanned = false;
            g_queryFailed = false;
            g_audioFailed = false;
            const bool saved = Save();
            Say(L10n::T(g_enabled ? "combat_watch.on" : "combat_watch.off"));
            if (!saved) Say(L10n::T("combat_watch.save_failed"), false);
            // The next HUD frame scans immediately, through the world guard.
        }
        catch (...) { Say(L10n::T("combat_watch.unavailable")); }
    }
    void ToggleFighting()
    {
        try
        {
            Load();
            g_fightingEnabled = !g_fightingEnabled;
            ClearGroups(Fighting);
            g_fightingScanned = false;
            g_fightingQueryFailed = false;
            g_fightingAudioFailed = false;
            const bool saved = Save();
            Say(L10n::T(g_fightingEnabled ? "combat_fighting.on" : "combat_fighting.off"));
            if (!saved) Say(L10n::T("combat_fighting.save_failed"), false);
        }
        catch (...) { Say(L10n::T("combat_fighting.unavailable")); }
    }
    void Scan()
    {
        try
        {
            if (g_loading != 0) { Say(L10n::T("combat_watch.unavailable")); return; }
            Load();
            Character* selected = Selected();
            if (selected == NULL) { Suspend(); Say(L10n::T("combat_watch.unavailable")); return; }
            const std::string observer = Listener::Identity();
            if (observer != g_observer) Suspend();
            g_observer = observer;
            g_audioFailed = false;
            Refresh(true, Casualties);
        }
        catch (...) { Suspend(); Say(L10n::T("combat_watch.unavailable")); }
    }
    void ScanFighting()
    {
        try
        {
            if (g_loading != 0) { Say(L10n::T("combat_fighting.unavailable")); return; }
            Load();
            Character* selected = Selected();
            if (selected == NULL) { Suspend(); Say(L10n::T("combat_fighting.unavailable")); return; }
            const std::string observer = Listener::Identity();
            if (observer != g_observer) Suspend();
            g_observer = observer;
            g_fightingAudioFailed = false;
            Refresh(true, Fighting);
        }
        catch (...) { Suspend(); Say(L10n::T("combat_fighting.unavailable")); }
    }
    void Tick(bool available)
    {
        try
        {
            if (!available || g_loading != 0) { Suspend(); return; }
            Load();
            Character* selected = Selected();
            if (selected == NULL) { Suspend(); return; }
            const std::string observer = Listener::Identity();
            if (observer != g_observer) Suspend();
            g_observer = observer;
            if (g_enabled && (!g_scanned || GetTickCount() - g_scanAt >= Settings(Casualties).scanSeconds * 1000u))
                Refresh(false, Casualties);
            if (g_fightingEnabled && (!g_fightingScanned ||
                GetTickCount() - g_fightingScanAt >= Settings(Fighting).scanSeconds * 1000u))
                Refresh(false, Fighting);
            Bearings::View view;
            if (Listener::Read(view))
            {
                PlayGroups(view, Casualties);
                PlayGroups(view, Fighting);
            }
        }
        catch (...)
        {
            Suspend();
            Log::Write("Combat radar: frame failed; audio stopped.");
        }
    }
}
